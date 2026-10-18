// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/roads/RoadStyleMiner.hpp>

#include <noggit/Alphamap.hpp>
#include <noggit/DBC.h>
#include <noggit/Log.h>
#include <noggit/db2/ClientDb2Table.hpp>
#include <noggit/MapHeaders.h>
#include <noggit/adt/AdtTileReader.hpp>
#include <noggit/application/NoggitApplication.hpp>

#include <ClientData.hpp>
#include <ClientFile.hpp>
#include <Listfile.hpp>

#include <algorithm>
#include <cstring>
#include <map>
#include <sstream>
#include <utility>

namespace Noggit::Roads
{
  namespace
  {
    struct TrainMap
    {
      std::uint32_t id;
      int expansion;
      char const* label;
    };

    constexpr TrainMap k_maps[] = {
      {0, 0, "Eastern Kingdoms"},
      {1, 0, "Kalimdor"},
      {530, 1, "Outland"},
      {571, 2, "Northrend"},
      {870, 4, "Pandaria"},
      {1116, 5, "Draenor"},
      {1220, 6, "Broken Isles"},
      {1642, 7, "Zandalar"},
      {1643, 7, "Kul Tiras"},
      {2222, 8, "Shadowlands"},
      {2444, 9, "Dragon Isles"},
      {2601, 10, "Khaz Algar"},
    };

    static_assert(sizeof(MapChunkHeader) == 128, "MCNK header must match the 128-byte on-disk layout");

    struct Stack
    {
      std::string center;
      std::string edge;
      std::string shoulder;

      bool operator<(Stack const& other) const
      {
        if (center != other.center) return center < other.center;
        if (edge != other.edge) return edge < other.edge;
        return shoulder < other.shoulder;
      }

      bool operator==(Stack const& other) const
      {
        return center == other.center && edge == other.edge && shoulder == other.shoulder;
      }
    };

    struct LayerSample
    {
      std::string path;
      float coverage = 0.f;
      bool road = false;
    };

    bool road_path(std::string const& path)
    {
      std::string lower = path;
      for (char& c : lower)
      {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
      }
      static constexpr char const* k_tokens[] = {
        "road", "path", "cobble", "pave", "flagstone", "trail", "brick", "dirtroad"
      };
      for (char const* token : k_tokens)
      {
        if (lower.find(token) != std::string::npos)
        {
          return true;
        }
      }
      return false;
    }

    std::string diffuse_path(std::string path)
    {
      std::string lower = path;
      for (char& c : lower)
      {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
      }
      if (lower.size() > 6 && lower.ends_with("_s.blp"))
      {
        path = path.substr(0, path.size() - 6) + ".blp";
      }
      return BlizzardArchive::ClientData::normalizeFilenameInternal(std::move(path));
    }

    template <typename Fn>
    void for_each_chunk(std::vector<char> const& buf, Fn&& fn)
    {
      std::size_t pos = 0;
      while (pos + 8 <= buf.size())
      {
        std::uint32_t fourcc = 0;
        std::uint32_t size = 0;
        std::memcpy(&fourcc, buf.data() + pos, 4);
        std::memcpy(&size, buf.data() + pos + 4, 4);
        if (pos + 8 + static_cast<std::size_t>(size) > buf.size())
        {
          break;
        }
        fn(fourcc, buf.data() + pos + 8, size, pos);
        pos += 8u + static_cast<std::size_t>(size);
      }
    }

    std::vector<std::string> read_mtex(char const* data, std::uint32_t size)
    {
      std::vector<std::string> names;
      char const* cur = data;
      char const* end = data + size;
      while (cur < end && *cur)
      {
        names.push_back(diffuse_path(std::string(cur)));
        cur += std::strlen(cur) + 1;
      }
      return names;
    }

    std::vector<std::string> read_mdid(char const* data, std::uint32_t size, BlizzardArchive::ClientData* client)
    {
      std::vector<std::string> names;
      if (size < 4 || (size % 4) != 0)
      {
        return names;
      }
      auto* listfile = client ? client->listfile() : nullptr;
      std::uint32_t const count = size / 4;
      for (std::uint32_t i = 0; i < count; ++i)
      {
        std::uint32_t fdid = 0;
        std::memcpy(&fdid, data + i * 4, 4);
        std::string path;
        if (listfile)
        {
          path = listfile->getPath(fdid);
        }
        if (path.empty())
        {
          path = "filedataid_" + std::to_string(fdid) + ".blp";
        }
        names.push_back(diffuse_path(std::move(path)));
      }
      return names;
    }

    float layer_coverage(BlizzardArchive::ClientFile& file
                        , std::size_t alpha_pos
                        , unsigned int flags
                        , bool big_alpha
                        , bool do_not_fix)
    {
      if (alpha_pos >= file.getSize())
      {
        return 0.f;
      }
      file.seek(alpha_pos);
      Alphamap amap(&file, flags, big_alpha, do_not_fix);
      double sum = 0.0;
      int hot = 0;
      for (std::size_t i = 0; i < 64u * 64u; ++i)
      {
        unsigned char const a = amap.getAlpha(i);
        sum += a;
        if (a > 16)
        {
          ++hot;
        }
      }
      if (hot < 48)
      {
        return 0.f;
      }
      return static_cast<float>(sum / (64.0 * 64.0 * 255.0));
    }

    std::vector<std::pair<int, int>> tiles_in_wdt(std::string const& wdt_path
                                                 , BlizzardArchive::ClientData* client
                                                 , bool& big_alpha)
    {
      std::vector<std::pair<int, int>> tiles;
      BlizzardArchive::ClientFile file(wdt_path, client);
      std::vector<char> buf(file.getSize());
      if (!buf.empty())
      {
        file.seek(0);
        file.read(buf.data(), buf.size());
      }

      bool saw_main = false;
      for_each_chunk(buf, [&](std::uint32_t fourcc, char const* data, std::uint32_t size, std::size_t) {
        if (fourcc == 'MPHD' && size >= 4)
        {
          std::uint32_t flags = 0;
          std::memcpy(&flags, data, 4);
          if (client && client->version() == BlizzardArchive::ClientVersion::WOTLK)
          {
            big_alpha = (flags & FLAG_BIG_ALPHA) != 0;
          }
        }
        else if (fourcc == 'MAIN')
        {
          saw_main = true;
          for (int j = 0; j < 64; ++j)
          {
            for (int i = 0; i < 64; ++i)
            {
              std::size_t const off = static_cast<std::size_t>((j * 64 + i) * 8);
              if (off + 4 > size)
              {
                return;
              }
              std::uint32_t flags = 0;
              std::memcpy(&flags, data + off, 4);
              if (flags & 1u)
              {
                tiles.emplace_back(i, j);
              }
            }
          }
        }
      });
      if (!saw_main)
      {
        tiles.clear();
      }
      return tiles;
    }

    void consider_chunk(std::vector<char> const& merged
                       , std::size_t mcnk_off
                       , char const* payload
                       , std::uint32_t payload_size
                       , std::vector<std::string> const& textures
                       , bool big_alpha
                       , BlizzardArchive::ClientFile& scratch
                       , std::uint32_t map_id
                       , std::unordered_map<std::uint32_t, AreaSnap> const& areas
                       , std::map<std::pair<std::uint32_t, std::uint32_t>, std::map<Stack, std::uint32_t>>& zone_counts
                       , std::map<std::pair<std::uint32_t, std::uint32_t>, std::map<Stack, std::uint32_t>>& sub_counts)
    {
      if (payload_size < sizeof(MapChunkHeader) || textures.empty())
      {
        return;
      }
      MapChunkHeader header{};
      std::memcpy(&header, payload, sizeof(header));
      if (header.nLayers == 0 || header.ofsLayer < 8)
      {
        return;
      }

      std::size_t const layer_pos = mcnk_off + header.ofsLayer + 8;
      std::uint32_t const n = std::min<std::uint32_t>(header.nLayers, 4u);
      if (layer_pos + n * sizeof(ENTRY_MCLY) > merged.size())
      {
        return;
      }

      bool const do_not_fix = header.flags.flags.do_not_fix_alpha_map != 0;
      std::vector<LayerSample> layers;
      layers.reserve(n);
      for (std::uint32_t i = 0; i < n; ++i)
      {
        ENTRY_MCLY mcly{};
        std::memcpy(&mcly, merged.data() + layer_pos + i * sizeof(ENTRY_MCLY), sizeof(mcly));
        if (mcly.textureID >= textures.size())
        {
          continue;
        }
        LayerSample sample;
        sample.path = textures[mcly.textureID];
        sample.road = road_path(sample.path);
        if (i == 0 || (mcly.flags & FLAG_USE_ALPHA) == 0)
        {
          sample.coverage = 1.f;
        }
        else
        {
          std::size_t const alpha_pos = mcnk_off + header.ofsAlpha + 8 + mcly.ofsAlpha;
          try
          {
            sample.coverage = layer_coverage(scratch, alpha_pos, mcly.flags, big_alpha, do_not_fix);
          }
          catch (std::exception const&)
          {
            sample.coverage = sample.road ? 0.25f : 0.f;
          }
        }
        if (sample.coverage < 0.02f)
        {
          continue;
        }
        layers.push_back(std::move(sample));
      }

      std::vector<LayerSample const*> roads;
      LayerSample const* best_ground = nullptr;
      LayerSample const* second_ground = nullptr;
      for (auto const& layer : layers)
      {
        if (layer.road)
        {
          roads.push_back(&layer);
        }
        else if (!best_ground || layer.coverage > best_ground->coverage)
        {
          second_ground = best_ground;
          best_ground = &layer;
        }
        else if (!second_ground || layer.coverage > second_ground->coverage)
        {
          second_ground = &layer;
        }
      }
      if (roads.empty())
      {
        return;
      }
      std::sort(roads.begin(), roads.end(), [](LayerSample const* a, LayerSample const* b) {
        return a->coverage > b->coverage;
      });

      Stack stack;
      stack.center = roads[0]->path;
      if (roads.size() > 1)
      {
        stack.edge = roads[1]->path;
        stack.shoulder = best_ground ? best_ground->path : stack.edge;
      }
      else
      {
        stack.edge = best_ground ? best_ground->path : std::string{};
        stack.shoulder = second_ground ? second_ground->path : stack.edge;
      }
      if (stack.center.empty())
      {
        return;
      }

      std::uint32_t const area = header.areaid;
      auto const found = areas.find(area);
      std::uint32_t const parent = found == areas.end() ? 0u : found->second.parent;
      std::uint32_t const zone = parent != 0 ? parent : area;
      zone_counts[{map_id, zone}][stack] += 1;
      if (area != zone)
      {
        sub_counts[{map_id, area}][stack] += 1;
      }
    }

    void scan_tile(std::string const& adt_path
                  , BlizzardArchive::ClientData* client
                  , bool big_alpha
                  , BlizzardArchive::ClientFile& scratch
                  , std::uint32_t map_id
                  , std::unordered_map<std::uint32_t, AreaSnap> const& areas
                  , std::map<std::pair<std::uint32_t, std::uint32_t>, std::map<Stack, std::uint32_t>>& zone_counts
                  , std::map<std::pair<std::uint32_t, std::uint32_t>, std::map<Stack, std::uint32_t>>& sub_counts)
    {
      std::string const stem = adt_path.substr(0, adt_path.size() - 4);
      std::vector<char> root;
      std::vector<char> tex0;
      if (!noggit::adt::read_archive_file(client, BlizzardArchive::Listfile::FileKey(adt_path), root) || root.empty())
      {
        return;
      }
      if (!noggit::adt::read_archive_file(client, BlizzardArchive::Listfile::FileKey(stem + "_tex0.adt"), tex0))
      {
        tex0.clear();
      }

      std::vector<char> merged = noggit::adt::merge_split_adt_tile(std::move(root), tex0, {});
      scratch.setBuffer(merged);
      scratch.seek(0);

      std::vector<std::string> mtex;
      std::vector<std::string> mdid;
      for_each_chunk(merged, [&](std::uint32_t fourcc, char const* data, std::uint32_t size, std::size_t) {
        if (fourcc == 'MTEX' && mtex.empty())
        {
          mtex = read_mtex(data, size);
        }
        else if (fourcc == 'MDID' && mdid.empty())
        {
          mdid = read_mdid(data, size, client);
        }
      });
      std::vector<std::string> const& textures = !mtex.empty() ? mtex : mdid;
      if (textures.empty())
      {
        return;
      }

      for_each_chunk(merged, [&](std::uint32_t fourcc, char const* data, std::uint32_t size, std::size_t file_off) {
        if (fourcc != 'MCNK')
        {
          return;
        }
        consider_chunk(merged, file_off, data, size, textures, big_alpha, scratch, map_id, areas, zone_counts, sub_counts);
      });
    }

    Stack winning_stack(std::map<Stack, std::uint32_t> const& counts, std::uint32_t& samples)
    {
      Stack best;
      samples = 0;
      for (auto const& [stack, count] : counts)
      {
        if (count > samples)
        {
          samples = count;
          best = stack;
        }
      }
      return best;
    }

    RoadStyle make_style(MapJob const& job
                        , std::uint32_t zone_id
                        , Stack const& stack
                        , std::uint32_t samples
                        , std::unordered_map<std::uint32_t, AreaSnap> const& areas)
    {
      RoadStyle style;
      style.map_id = job.id;
      style.expansion = job.expansion;
      style.zone_id = zone_id;
      style.map_name = job.localized_name.empty() ? job.label : job.localized_name;
      auto const found = areas.find(zone_id);
      if (found != areas.end() && !found->second.name.empty())
      {
        style.zone_name = found->second.name;
      }
      else
      {
        style.zone_name = "Area " + std::to_string(zone_id);
      }
      style.center = stack.center;
      style.edge = stack.edge;
      style.shoulder = stack.shoulder;
      style.samples = samples;
      fill_tags(style);
      return style;
    }
  }

  std::unordered_map<std::uint32_t, AreaSnap> snapshot_areas()
  {
    std::unordered_map<std::uint32_t, AreaSnap> areas;
    for (auto it = gAreaDB.begin(); it != gAreaDB.end(); ++it)
    {
      std::uint32_t const id = it->getUInt(AreaDB::AreaID);
      AreaSnap snap;
      snap.parent = it->getUInt(AreaDB::Region);
      char const* name = it->getLocalizedString(AreaDB::Name);
      if (name)
      {
        snap.name = name;
      }
      areas.emplace(id, std::move(snap));
    }
    return areas;
  }

  namespace
  {
  struct Db2MapName
  {
    std::string directory;
    std::string localized;
  };

  //! Retail Map.db2 uses Directory + MapName_lang. WotLK Map.dbc is read first.
  std::unordered_map<int, Db2MapName> load_map_db2()
  {
    std::unordered_map<int, Db2MapName> out;
    auto table = Noggit::Db2::ClientDb2Table::open("Map");
    if (!table)
    {
      return out;
    }

    table->for_each_row([&](Noggit::Db2::Row const& row) {
      Db2MapName info;
      info.directory = row.get_string("Directory");
      auto const found = row.raw().Columns.find("MapName_lang");
      if (found != row.raw().Columns.end())
      {
        for (auto const& value : found->second.Values)
        {
          if (!value.empty())
          {
            info.localized = value;
            break;
          }
        }
        if (info.localized.empty())
        {
          info.localized = found->second.Value;
        }
      }
      if (!info.directory.empty())
      {
        out.emplace(row.id(), std::move(info));
      }
    });
    return out;
  }
  }

  std::vector<MapJob> training_maps()
  {
    auto const db2 = load_map_db2();
    std::vector<MapJob> jobs;
    jobs.reserve(std::size(k_maps));
    for (TrainMap const& map : k_maps)
    {
      MapJob job;
      job.id = map.id;
      job.expansion = map.expansion;
      job.label = map.label;
      try
      {
        auto rec = gMapDB.getByID(static_cast<int>(map.id));
        char const* internal = rec.getString(MapDB::InternalName);
        if (internal)
        {
          job.internal_name = internal;
        }
        job.localized_name = MapDB::getMapName(static_cast<int>(map.id));
      }
      catch (MapDB::NotFound)
      {
      }

      if (job.internal_name.empty())
      {
        auto const found = db2.find(static_cast<int>(map.id));
        if (found != db2.end())
        {
          job.internal_name = found->second.directory;
          if (job.localized_name.empty() || job.localized_name == "Unknown map")
          {
            job.localized_name = found->second.localized;
          }
        }
      }
      jobs.push_back(std::move(job));
    }
    return jobs;
  }

  MineResult mine_road_styles(
      std::vector<MapJob> const& maps
    , std::unordered_map<std::uint32_t, AreaSnap> const& areas
    , std::function<bool(int, int, std::string const&)> const& progress)
  {
    MineResult result;
    auto* app = Noggit::Application::NoggitApplication::instance();
    if (!app || !app->hasClientData())
    {
      result.notes.emplace_back("No client data is open.");
      return result;
    }
    BlizzardArchive::ClientData* client = app->clientData();
    bool const big_alpha_default = client->version() != BlizzardArchive::ClientVersion::WOTLK;

    struct TileRef
    {
      std::uint32_t map_id = 0;
      int x = 0;
      int z = 0;
      std::string path;
      bool big_alpha = true;
    };
    std::vector<TileRef> tiles;
    std::map<std::uint32_t, MapJob const*> jobs_by_id;

    for (MapJob const& job : maps)
    {
      if (job.internal_name.empty())
      {
        result.notes.push_back(job.label + " (" + std::to_string(job.id) + ") is not in Map.dbc or Map.db2. Skipped.");
        continue;
      }
      std::string const wdt = "World\\Maps\\" + job.internal_name + "\\" + job.internal_name + ".wdt";
      if (!client->exists(wdt))
      {
        result.notes.push_back(job.label + " (" + std::to_string(job.id) + ") has no WDT in this client. Skipped.");
        continue;
      }
      bool big_alpha = big_alpha_default;
      std::vector<std::pair<int, int>> present;
      try
      {
        present = tiles_in_wdt(wdt, client, big_alpha);
      }
      catch (std::exception const& ex)
      {
        result.notes.push_back(job.label + " WDT failed: " + ex.what());
        continue;
      }
      if (present.empty())
      {
        result.notes.push_back(job.label + " has no terrain tiles. Skipped.");
        continue;
      }
      jobs_by_id.emplace(job.id, &job);
      for (auto const& [x, z] : present)
      {
        TileRef ref;
        ref.map_id = job.id;
        ref.x = x;
        ref.z = z;
        ref.big_alpha = big_alpha;
        ref.path = "World\\Maps\\" + job.internal_name + "\\" + job.internal_name
                 + "_" + std::to_string(x) + "_" + std::to_string(z) + ".adt";
        tiles.push_back(std::move(ref));
      }
    }

    int const total = static_cast<int>(tiles.size());
    if (progress && !progress(0, total, "Scanning " + std::to_string(total) + " tiles"))
    {
      result.cancelled = true;
      return result;
    }

    BlizzardArchive::ClientFile scratch(BlizzardArchive::Listfile::FileKey("road_style_scratch.adt"), client,
                                        BlizzardArchive::ClientFile::NEW_FILE);

    std::map<std::pair<std::uint32_t, std::uint32_t>, std::map<Stack, std::uint32_t>> zone_counts;
    std::map<std::pair<std::uint32_t, std::uint32_t>, std::map<Stack, std::uint32_t>> sub_counts;

    for (int i = 0; i < total; ++i)
    {
      if (progress && (i % 8) == 0)
      {
        auto const* job = jobs_by_id[tiles[i].map_id];
        std::string status = (job ? job->label : "map") + " " + std::to_string(i) + "/" + std::to_string(total);
        if (!progress(i, total, status))
        {
          result.cancelled = true;
          break;
        }
      }
      try
      {
        scan_tile(tiles[i].path, client, tiles[i].big_alpha, scratch, tiles[i].map_id, areas, zone_counts, sub_counts);
      }
      catch (std::exception const& ex)
      {
        LogError << "Road style scan failed for " << tiles[i].path << ": " << ex.what() << std::endl;
      }
    }

    std::map<std::pair<std::uint32_t, std::uint32_t>, Stack> zone_winners;
    for (auto const& [key, counts] : zone_counts)
    {
      std::uint32_t samples = 0;
      Stack const stack = winning_stack(counts, samples);
      if (samples == 0 || stack.center.empty())
      {
        continue;
      }
      zone_winners.emplace(key, stack);
      auto const* job = jobs_by_id[key.first];
      if (!job)
      {
        continue;
      }
      result.styles.push_back(make_style(*job, key.second, stack, samples, areas));
    }

    for (auto const& [key, counts] : sub_counts)
    {
      std::uint32_t samples = 0;
      Stack const stack = winning_stack(counts, samples);
      if (samples == 0 || stack.center.empty())
      {
        continue;
      }
      auto const found = areas.find(key.second);
      std::uint32_t const parent = found == areas.end() ? 0u : found->second.parent;
      std::uint32_t const zone = parent != 0 ? parent : key.second;
      auto const winner = zone_winners.find({key.first, zone});
      if (winner != zone_winners.end() && winner->second == stack)
      {
        continue;
      }
      auto const* job = jobs_by_id[key.first];
      if (!job)
      {
        continue;
      }
      result.styles.push_back(make_style(*job, key.second, stack, samples, areas));
    }

    if (progress)
    {
      progress(total, total, result.cancelled ? "Cancelled" : "Done");
    }
    return result;
  }
}
