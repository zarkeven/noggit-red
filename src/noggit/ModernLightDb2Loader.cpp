// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/ModernLightDb2Loader.hpp>
#include <noggit/ModernLightTables.hpp>
#include <noggit/Sky.h>
#include <noggit/Log.h>
#include <noggit/MapHeaders.h>
#include <noggit/map_light_target.hpp>
#include <noggit/db2/ClientDb2Table.hpp>
#include <noggit/map_lights/LightTableSchema.hpp>
#include <math/bounding_box.hpp>

#include <algorithm>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
  using Noggit::Db2::ClientDb2Table;
  using Noggit::Db2::Row;
  namespace columns = Noggit::LightTables::columns;
  namespace tables_names = Noggit::LightTables::tables;

  //! Adapts a decoded client DB2 row to the shared light-table field mapping, so the
  //! DB2 path and the CSV path build records from the exact same column definitions.
  class Db2FieldSource : public Noggit::LightTables::FieldSource
  {
  public:
    explicit Db2FieldSource(Row const& row)
      : _row(row)
    {
    }

    [[nodiscard]] bool has(char const* column) const override
    {
      return _row.has(column);
    }

    [[nodiscard]] int get_int(char const* column, int fallback) const override
    {
      return _row.get_int(column, fallback);
    }

    [[nodiscard]] float get_float(char const* column, float fallback) const override
    {
      return _row.get_float(column, fallback);
    }

    [[nodiscard]] std::string get_string(char const* column) const override
    {
      return _row.get_string(column);
    }

    [[nodiscard]] int get_int_at(char const* column, std::size_t index, int fallback) const override
    {
      return _row.get_int_at(column, index, fallback);
    }

    [[nodiscard]] float get_float_at(char const* column, std::size_t index, float fallback) const override
    {
      return _row.get_float_at(column, index, fallback);
    }

  private:
    Row const& _row;
  };

  //! Copy-table rows are logical duplicates of another record under a new id and are
  //! never returned by Record(index); without this the ids they define resolve to
  //! nothing (wowlib db/wdc/read.cpp resolves them the same way).
  template<typename Record>
  std::size_t apply_copies(ClientDb2Table const& table, std::unordered_map<unsigned, Record>& out)
  {
    std::size_t applied = 0;

    for (auto const& [new_id, source_id] : table.copy_entries())
    {
      if (new_id <= 0 || out.contains(static_cast<unsigned>(new_id)))
        continue;

      auto const source = out.find(static_cast<unsigned>(source_id));
      if (source == out.end())
        continue;

      Record clone = source->second;
      clone.id = new_id;
      out.emplace(static_cast<unsigned>(new_id), std::move(clone));
      ++applied;
    }

    return applied;
  }

  std::size_t apply_light_copies(ClientDb2Table const& table, std::vector<ModernLightRecord>& out)
  {
    auto const copies = table.copy_entries();
    if (copies.empty())
      return 0;

    std::unordered_map<int, ModernLightRecord const*> by_id;
    by_id.reserve(out.size());
    for (auto const& light : out)
      by_id.emplace(light.id, &light);

    std::vector<ModernLightRecord> clones;
    for (auto const& [new_id, source_id] : copies)
    {
      auto const source = by_id.find(source_id);
      if (new_id <= 0 || by_id.contains(new_id) || source == by_id.end())
        continue;

      ModernLightRecord clone = *source->second;
      clone.id = new_id;
      clones.push_back(clone);
    }

    out.insert(out.end(), clones.begin(), clones.end());
    return clones.size();
  }

  void sort_keyframes(std::unordered_map<unsigned, ModernLightParamRecord>& params)
  {
    for (auto& [id, param] : params)
    {
      std::sort(param.keyframes.begin(), param.keyframes.end()
              , [](LightDataKeyframe const& a, LightDataKeyframe const& b) { return a.time < b.time; });
    }
  }

  std::size_t total_keyframes(std::unordered_map<unsigned, ModernLightParamRecord> const& params)
  {
    std::size_t count = 0;
    for (auto const& [id, param] : params)
      count += param.keyframes.size();
    return count;
  }
}

namespace Noggit::ModernLightDb2
{
  bool try_load_into(ModernLightTables& tables)
  {
    using namespace Noggit::LightTables;

    try
    {
      auto light_table = ClientDb2Table::open(tables_names::light);
      auto params_table = ClientDb2Table::open(tables_names::light_params);
      auto light_data_table = ClientDb2Table::open(tables_names::light_data);

      if (!light_table || !params_table || !light_data_table)
      {
        LogDebug << "ModernLightDb2: Light/LightParams/LightData unreadable for build "
                 << MapLightTarget::client_build_string << "; using CSV/DBC fallback." << std::endl;
        return false;
      }

      tables.clear_tables();

      if (auto skybox_table = ClientDb2Table::open(tables_names::light_skybox))
      {
        skybox_table->for_each_row([&](Row const& row) {
          if (row.id() <= 0)
            return;

          auto record = read_skybox(Db2FieldSource(row), row.id());
          tables._skyboxes[static_cast<unsigned>(record.id)] = std::move(record);
        });

        apply_copies(*skybox_table, tables._skyboxes);
      }

      params_table->for_each_row([&](Row const& row) {
        if (row.id() <= 0)
          return;

        auto record = read_param(Db2FieldSource(row), row.id());
        tables._params[static_cast<unsigned>(record.id)] = std::move(record);
      });

      apply_copies(*params_table, tables._params);

      // LightData rows carry their parent as a WDC3 relationship key, which lives in the
      // section relationship block rather than the row payload.
      std::size_t orphan_keyframes = 0;

      light_data_table->for_each_row([&](Row const& row) {
        Db2FieldSource const source(row);
        int const param_id = source.get_int(columns::light_param_id, 0);

        if (param_id <= 0)
        {
          ++orphan_keyframes;
          return;
        }

        auto param = tables._params.find(static_cast<unsigned>(param_id));
        if (param == tables._params.end())
        {
          ModernLightParamRecord placeholder;
          placeholder.id = param_id;
          param = tables._params.emplace(static_cast<unsigned>(param_id), std::move(placeholder)).first;
        }

        param->second.keyframes.push_back(read_keyframe(source, row.id()));
      });

      sort_keyframes(tables._params);

      light_table->for_each_row([&](Row const& row) {
        if (row.id() <= 0)
          return;

        tables._lights.push_back(read_light(Db2FieldSource(row), row.id()));
      });

      apply_light_copies(*light_table, tables._lights);

      if (auto zone_table = ClientDb2Table::open(tables_names::zone_light))
      {
        zone_table->for_each_row([&](Row const& row) {
          if (row.id() <= 0)
            return;

          Db2FieldSource const source(row);
          ZoneLight zl;
          zl.id = static_cast<unsigned>(row.id());
          zl.name = source.get_string(columns::name);
          zl.mapId = static_cast<unsigned>(source.get_int(columns::map_id, 0));
          zl.lightId = static_cast<unsigned>(source.get_int(columns::light_id, 0));
          zl.zMin = source.get_float(columns::z_min, zl.zMin);
          zl.zMax = source.get_float(columns::z_max, zl.zMax);
          tables._zone_lights.push_back(zl);
        });
      }

      if (auto point_table = ClientDb2Table::open(tables_names::zone_light_point))
      {
        point_table->for_each_row([&](Row const& row) {
          if (row.id() <= 0)
            return;

          Db2FieldSource const source(row);
          ZoneLightPoint pt;
          pt.id = static_cast<unsigned>(row.id());
          pt.zoneLightId = static_cast<unsigned>(source.get_int(columns::zone_light_id, 0));
          pt.posX = -source.get_float_at(columns::pos, 1, 0.f) + ZEROPOINT;
          pt.posY = -source.get_float_at(columns::pos, 0, 0.f) + ZEROPOINT;
          pt.pointOrder = static_cast<unsigned>(source.get_int(columns::point_order, 0));
          tables._zone_light_points[pt.zoneLightId].push_back(pt);
        });

        for (auto& zl : tables._zone_lights)
        {
          auto const points = tables._zone_light_points.find(zl.id);
          if (points == tables._zone_light_points.end())
            continue;

          auto& list = points->second;
          std::sort(list.begin(), list.end(), [](ZoneLightPoint const& a, ZoneLightPoint const& b) {
            return a.pointOrder < b.pointOrder;
          });

          for (auto const& pt : list)
            zl.points.push_back(glm::vec2(pt.posX, pt.posY));

          if (zl.points.size() >= 3)
          {
            math::aabb_2d const bounds(zl.points);
            zl._extents[0] = bounds.min;
            zl._extents[1] = bounds.max;
          }
        }
      }

      std::size_t const keyframes = total_keyframes(tables._params);

      // Params without a single keyframe render as black sky and no fog, which is worse
      // than the bundled CSV tables: treat it as a failed load instead.
      if (tables._lights.empty() || tables._params.empty() || keyframes == 0)
      {
        LogError << "ModernLightDb2: incomplete client tables (" << tables._lights.size()
                 << " lights, " << tables._params.size() << " params, " << keyframes
                 << " keyframes, " << orphan_keyframes
                 << " LightData rows without a parent) — using CSV/DBC fallback." << std::endl;
        tables.clear_tables();
        return false;
      }

      LogDebug << "ModernLightDb2: loaded " << tables._lights.size() << " lights, "
               << tables._params.size() << " params, " << keyframes << " keyframes, "
               << tables._skyboxes.size() << " skyboxes, " << tables._zone_lights.size()
               << " zone lights from client DB2 (build "
               << MapLightTarget::client_build_string << ")." << std::endl;

      if (ModernLightRecord const* def = tables.find_light(1))
      {
        LogDebug << "Client default light id 1 ContinentID=" << def->map_id
                 << " GameCoords=(" << def->game_coords.x << "," << def->game_coords.y
                 << "," << def->game_coords.z << ") falloff=" << def->r1 << "/" << def->r2
                 << " LightParamsID="
                 << def->sky_params[0] << "," << def->sky_params[1] << ","
                 << def->sky_params[2] << "," << def->sky_params[3] << ","
                 << def->sky_params[4] << "," << def->sky_params[5] << ","
                 << def->sky_params[6] << "," << def->sky_params[7]
                 << std::endl;
      }
      else
      {
        LogError << "Client Light.db2 has no id 1; empty-map lighting cannot match the client."
                 << std::endl;
      }

      if (orphan_keyframes)
      {
        LogDebug << "ModernLightDb2: " << orphan_keyframes
                 << " LightData rows had no LightParamID and were skipped." << std::endl;
      }

      tables._loaded_from_db2 = true;
      return true;
    }
    catch (std::exception const& e)
    {
      LogError << "ModernLightDb2: " << e.what() << " — using CSV/DBC fallback." << std::endl;
      tables.clear_tables();
      return false;
    }
    catch (...)
    {
      LogError << "ModernLightDb2: unknown error while reading client DB2 — using CSV/DBC fallback."
               << std::endl;
      tables.clear_tables();
      return false;
    }
  }
}
