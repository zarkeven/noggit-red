// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/ModernLightTables.hpp>
#include <noggit/ModernLightDb2Loader.hpp>
#include <noggit/map_lights/LightTableSchema.hpp>
#include <noggit/DBC.h>
#include <noggit/Log.h>
#include <noggit/MapHeaders.h>
#include <noggit/Sky.h>

#include <math/bounding_box.hpp>
#include <math/coordinates.hpp>
#include <noggit/ModelManager.h>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/application/Configuration/NoggitApplicationConfiguration.hpp>
#include <noggit/project/CurrentProject.hpp>

#include <Listfile.hpp>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace
{
  int field_index(std::vector<QString> const& header, char const* name)
  {
    if (!name)
      return -1;
    QString const key = QString::fromUtf8(name);
    for (int i = 0; i < header.size(); ++i)
    {
      if (header[i].compare(key, Qt::CaseInsensitive) == 0)
        return i;
    }
    if (char const* alias = Noggit::LightTables::csv_field_alias(name))
    {
      QString const alias_key = QString::fromUtf8(alias);
      for (int i = 0; i < header.size(); ++i)
      {
        if (header[i].compare(alias_key, Qt::CaseInsensitive) == 0)
          return i;
      }
    }
    return -1;
  }

  float field_float(QStringList const& fields, int idx, float def = 0.f)
  {
    if (idx < 0 || idx >= fields.size())
      return def;
    bool ok = false;
    float v = fields[idx].toFloat(&ok);
    return ok ? v : def;
  }

  int field_int(QStringList const& fields, int idx, int def = 0)
  {
    if (idx < 0 || idx >= fields.size())
      return def;
    bool ok = false;
    int v = fields[idx].toInt(&ok);
    return ok ? v : def;
  }

  //! Adapts one CSV line to the shared light-table field mapping. The bundled CSVs are
  //! WoWDBDefs exports, so their headers already use the DB2 column names with array
  //! fields flattened to `Name_0`, `Name_1`, ...
  class CsvFieldSource : public Noggit::LightTables::FieldSource
  {
  public:
    CsvFieldSource(std::vector<QString> const& header, QStringList const& fields)
      : _header(header)
      , _fields(fields)
    {
    }

    [[nodiscard]] bool has(char const* column) const override
    {
      return field_index(_header, column) >= 0;
    }

    [[nodiscard]] int get_int(char const* column, int fallback) const override
    {
      return field_int(_fields, field_index(_header, column), fallback);
    }

    [[nodiscard]] float get_float(char const* column, float fallback) const override
    {
      return field_float(_fields, field_index(_header, column), fallback);
    }

    [[nodiscard]] std::string get_string(char const* column) const override
    {
      int const idx = field_index(_header, column);
      return idx >= 0 && idx < _fields.size() ? _fields[idx].trimmed().toStdString() : std::string();
    }

    [[nodiscard]] int get_int_at(char const* column, std::size_t index, int fallback) const override
    {
      return field_int(_fields, indexed_field(column, index), fallback);
    }

    [[nodiscard]] float get_float_at(char const* column, std::size_t index, float fallback) const override
    {
      return field_float(_fields, indexed_field(column, index), fallback);
    }

  private:
    [[nodiscard]] int indexed_field(char const* column, std::size_t index) const
    {
      std::string const flattened = std::string(column) + "_" + std::to_string(index);
      int idx = field_index(_header, flattened.c_str());
      if (idx >= 0)
        return idx;
      if (char const* alias = Noggit::LightTables::csv_field_alias(column))
      {
        std::string const alias_flat = std::string(alias) + "_" + std::to_string(index);
        QString const alias_key = QString::fromUtf8(alias_flat.c_str());
        for (int i = 0; i < _header.size(); ++i)
        {
          if (_header[i].compare(alias_key, Qt::CaseInsensitive) == 0)
            return i;
        }
      }
      return index == 0 ? field_index(_header, column) : -1;
    }

    std::vector<QString> const& _header;
    QStringList const& _fields;
  };
}

bool noggit_modern_features_enabled()
{
  auto* app = Noggit::Application::NoggitApplication::instance();
  return app && app->getConfiguration()->modern_features;
}

bool noggit_use_modern_sky_lights()
{
  if (!noggit_modern_features_enabled())
    return false;

  try
  {
    if (Noggit::Project::CurrentProject::get()->projectVersion
        == Noggit::Project::ProjectVersion::WOTLK)
    {
      return false;
    }
  }
  catch (...)
  {
  }

  ModernLightTables::instance().ensure_loaded();
  return ModernLightTables::instance().has_usable_data();
}

ModernLightTables& ModernLightTables::instance()
{
  static ModernLightTables tables;
  return tables;
}

void ModernLightTables::invalidate()
{
  _loaded = false;
  _loaded_from_db2 = false;
  _lights.clear();
  _params.clear();
  _skyboxes.clear();
  _zone_lights.clear();
  _zone_light_points.clear();
}

void ModernLightTables::clear_tables()
{
  _lights.clear();
  _params.clear();
  _skyboxes.clear();
  _zone_lights.clear();
  _zone_light_points.clear();
  _loaded = false;
  _loaded_from_db2 = false;
}

void ModernLightTables::ensure_loaded()
{
  if (_loaded)
    return;

  if (noggit_modern_features_enabled())
  {
    if (Noggit::ModernLightDb2::try_load_into(*this))
    {
      _loaded = true;
      return;
    }

    load_from_csv();
    if (has_usable_data())
    {
      LogDebug << "ModernLightTables: using bundled CSV light definitions." << std::endl;
      _loaded = true;
      return;
    }

    LogDebug << "ModernLightTables: no client DB2 or CSV light data; Skies will use project DBC."
             << std::endl;
    _loaded = true;
    return;
  }

  load_from_csv();
  _loaded = true;
}

std::string ModernLightTables::resolve_csv_path(char const* filename) const
{
  auto* app = Noggit::Application::NoggitApplication::instance();
  std::string const base = app
    ? app->getConfiguration()->ApplicationNoggitDefinitionsPath
    : std::string("noggit-definitions");

  std::string const primary = base + "/db2/" + filename;
  if (QFile::exists(QString::fromStdString(primary)))
    return primary;

  QDir const exe_dir(QCoreApplication::applicationDirPath());
  std::string const bundled = exe_dir.filePath("noggit-definitions/db2/" + QString::fromUtf8(filename)).toStdString();
  if (QFile::exists(QString::fromStdString(bundled)))
    return bundled;

  return primary;
}

void ModernLightTables::load_from_csv()
{
  auto load_table = [&](char const* name, auto const& fn) {
    std::string const path = resolve_csv_path(name);
    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
      LogError << "ModernLightTables: could not open " << path << std::endl;
      return;
    }
    QTextStream in(&file);
    QString header_line = in.readLine();
    std::vector<QString> header;
    for (QString const& h : header_line.split(','))
      header.push_back(h.trimmed());
    while (!in.atEnd())
    {
      QString line = in.readLine().trimmed();
      if (line.isEmpty())
        continue;
      fn(header, line.split(','));
    }
  };

  load_table("LightParams.csv", [&](std::vector<QString> const& header, QStringList const& fields) {
    auto rec = Noggit::LightTables::read_param(CsvFieldSource(header, fields));
    if (rec.id <= 0)
      return;
    _params[static_cast<unsigned>(rec.id)] = std::move(rec);
  });

  load_table("LightSkybox.csv", [&](std::vector<QString> const& header, QStringList const& fields) {
    auto rec = Noggit::LightTables::read_skybox(CsvFieldSource(header, fields));
    if (rec.id <= 0)
      return;
    _skyboxes[static_cast<unsigned>(rec.id)] = std::move(rec);
  });

  load_table("LightData.csv", [&](std::vector<QString> const& header, QStringList const& fields) {
    CsvFieldSource const source(header, fields);
    int const param_id = source.get_int(Noggit::LightTables::columns::light_param_id, 0);
    if (param_id <= 0)
      return;

    auto it = _params.find(static_cast<unsigned>(param_id));
    if (it == _params.end())
    {
      ModernLightParamRecord rec;
      rec.id = param_id;
      it = _params.emplace(static_cast<unsigned>(param_id), std::move(rec)).first;
    }

    it->second.keyframes.push_back(Noggit::LightTables::read_keyframe(source));
  });

  for (auto& pair : _params)
  {
    auto& kfs = pair.second.keyframes;
    std::sort(kfs.begin(), kfs.end(), [](LightDataKeyframe const& a, LightDataKeyframe const& b) {
      return a.time < b.time;
    });
  }

  load_table("Light.csv", [&](std::vector<QString> const& header, QStringList const& fields) {
    auto rec = Noggit::LightTables::read_light(CsvFieldSource(header, fields));
    if (rec.id <= 0)
      return;
    _lights.push_back(std::move(rec));
  });

  load_table("ZoneLight.csv", [&](std::vector<QString> const& header, QStringList const& fields) {
    namespace columns = Noggit::LightTables::columns;
    CsvFieldSource const source(header, fields);

    ZoneLight zl;
    zl.id = static_cast<unsigned>(source.get_int(columns::id, 0));
    if (zl.id == 0)
      return;

    zl.name = source.get_string(columns::name);
    zl.mapId = static_cast<unsigned>(source.get_int(columns::map_id, 0));
    zl.lightId = static_cast<unsigned>(source.get_int(columns::light_id, 0));
    zl.zMin = source.get_float(columns::z_min, zl.zMin);
    zl.zMax = source.get_float(columns::z_max, zl.zMax);
    _zone_lights.push_back(zl);
  });

  load_table("ZoneLightPoint.csv", [&](std::vector<QString> const& header, QStringList const& fields) {
    ZoneLightPoint pt;
    pt.id = static_cast<unsigned>(field_int(fields, field_index(header, "ID")));
    int const zl_id = field_index(header, "ZoneLightID") >= 0
      ? field_int(fields, field_index(header, "ZoneLightID"))
      : field_int(fields, field_index(header, "iRefID_ZoneLight"));
    pt.zoneLightId = static_cast<unsigned>(zl_id);
    float const p0 = field_float(fields, field_index(header, "Pos_0"));
    float const p1 = field_float(fields, field_index(header, "Pos_1"));
    if (field_index(header, "Position_0") >= 0)
    {
      pt.posX = -field_float(fields, field_index(header, "Position_1")) + ZEROPOINT;
      pt.posY = -field_float(fields, field_index(header, "Position_0")) + ZEROPOINT;
    }
    else
    {
      pt.posX = -p1 + ZEROPOINT;
      pt.posY = -p0 + ZEROPOINT;
    }
    pt.pointOrder = static_cast<unsigned>(field_int(fields, field_index(header, "PointOrder")));
    _zone_light_points[pt.zoneLightId].push_back(pt);
  });

  for (auto& zl : _zone_lights)
  {
    auto it = _zone_light_points.find(zl.id);
    if (it == _zone_light_points.end())
      continue;

    auto& list = it->second;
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

bool ModernLightTables::has_usable_data() const
{
  return !_lights.empty() || !_params.empty();
}

ModernLightRecord const* ModernLightTables::find_light(int light_id) const
{
  for (auto const& rec : _lights)
  {
    if (rec.id == light_id)
      return &rec;
  }
  return nullptr;
}

std::vector<ModernLightRecord> ModernLightTables::lights_for_map(unsigned map_id) const
{
  std::vector<ModernLightRecord> out;
  for (auto const& rec : _lights)
  {
    if (static_cast<unsigned>(rec.map_id) == map_id)
      out.push_back(rec);
  }
  return out;
}

ModernLightParamRecord const* ModernLightTables::param(unsigned param_id) const
{
  auto it = _params.find(param_id);
  return it == _params.end() ? nullptr : &it->second;
}

void ModernLightTables::fill_zone_lights(unsigned map_id, std::vector<ZoneLight>& out) const
{
  for (auto const& zl : _zone_lights)
  {
    if (zl.mapId == map_id && zl.points.size() >= 3)
      out.push_back(zl);
  }
}

void ModernLightTables::init_sky_param(unsigned param_id, SkyParam& param, Noggit::NoggitRenderContext context) const
{
  ModernLightParamRecord const* rec = this->param(param_id);
  if (!rec)
    return;

  param.Id = param_id;
  param.set_highlight_sky(rec->highlight_sky);
  param.set_river_shallow_alpha(rec->river_shallow_alpha);
  param.set_river_deep_alpha(rec->river_deep_alpha);
  param.set_ocean_shallow_alpha(rec->ocean_shallow_alpha);
  param.set_ocean_deep_alpha(rec->ocean_deep_alpha);
  param.set_glow(rec->glow);

  if (rec->skybox_id > 0 && !param.skybox.has_value())
  {
    auto const try_load_model = [&](int file_data_id, std::string const& path) -> std::optional<ModelInstance>
    {
      try
      {
        if (file_data_id > 0)
        {
          auto* app = Noggit::Application::NoggitApplication::instance();
          auto* listfile = app && app->hasClientData()
            ? const_cast<BlizzardArchive::Listfile::Listfile*>(app->clientData()->listfile())
            : nullptr;
          BlizzardArchive::Listfile::FileKey const key(
            static_cast<std::uint32_t>(file_data_id), listfile);
          return ModelInstance(key, context);
        }
        if (!path.empty())
          return ModelInstance(BlizzardArchive::Listfile::FileKey(path), context);
      }
      catch (...)
      {
      }
      return std::nullopt;
    };

    auto const sb_it = _skyboxes.find(static_cast<unsigned>(rec->skybox_id));
    if (sb_it != _skyboxes.end())
    {
      ModernLightSkyboxRecord const& sb = sb_it->second;
      int const flags = rec->skybox_flags != 0 ? rec->skybox_flags : sb.flags;
      if (auto main = try_load_model(sb.file_data_id, sb.name))
      {
        param.skybox = std::move(*main);
        param.skyboxFlags = flags;
      }
      if (sb.celestial_file_data_id > 0)
      {
        if (auto cel = try_load_model(sb.celestial_file_data_id, {}))
          param.celestial_skybox = std::move(*cel);
      }
    }
    else
    {
      try
      {
        auto skyboxRec = gLightSkyboxDB.getByID(rec->skybox_id);
        if (auto main = try_load_model(0, skyboxRec.getString(LightSkyboxDB::filename)))
        {
          param.skybox = std::move(*main);
          param.skyboxFlags = skyboxRec.getInt(LightSkyboxDB::flags);
        }
      }
      catch (...)
      {
        (void)rec->skybox_id;
      }
    }
  }

  param.light_data_keyframes = rec->keyframes;
  param.uses_modern_light_data = !rec->keyframes.empty();
}
