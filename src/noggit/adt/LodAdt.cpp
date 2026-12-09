// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/adt/LodAdt.hpp>

#include <noggit/adt/AdtCommon.hpp>
#include <noggit/adt/AdtTileReader.hpp>
#include <noggit/Log.h>
#include <noggit/MapChunk.h>
#include <noggit/MapHeaders.h>
#include <noggit/MapTile.h>
#include <noggit/application/NoggitApplication.hpp>

#include <ClientData.hpp>
#include <Listfile.hpp>

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <sstream>

namespace noggit::adt
{
namespace
{
  [[nodiscard]] std::uint32_t read_u32(std::vector<char> const& b, std::size_t pos)
  {
    std::uint32_t v = 0;
    std::memcpy(&v, b.data() + pos, 4);
    return v;
  }

  void append_bytes(std::vector<char>& out, void const* data, std::size_t size)
  {
    auto const* p = static_cast<char const*>(data);
    out.insert(out.end(), p, p + static_cast<std::ptrdiff_t>(size));
  }

  void append_chunk(std::vector<char>& out, std::uint32_t fourcc, void const* data, std::size_t size)
  {
    append_bytes(out, &fourcc, 4);
    auto const sz = static_cast<std::uint32_t>(size);
    append_bytes(out, &sz, 4);
    if (size && data)
    {
      append_bytes(out, data, size);
    }
  }

  [[nodiscard]] int corner_index(int gx, int gz)
  {
    return gz * kLodGrid + gx;
  }

  [[nodiscard]] int inner_index(int gx, int gz)
  {
    return kLodCornerCount + gz * kLodInner + gx;
  }

  [[nodiscard]] float sample_corner_height(MapTile* tile, int gx, int gz)
  {
    int const cx = std::min(gx / 8, 15);
    int const cz = std::min(gz / 8, 15);
    int const lx = gx - cx * 8;
    int const lz = gz - cz * 8;
    MapChunk* chunk = tile->getChunk(static_cast<unsigned>(cx), static_cast<unsigned>(cz));
    if (!chunk)
    {
      return 0.f;
    }
    return chunk->getHeightmap()[MapChunk::indexNoLoD(lz, lx)].y;
  }

  [[nodiscard]] float sample_inner_height(MapTile* tile, int gx, int gz)
  {
    int const cx = std::min(gx / 8, 15);
    int const cz = std::min(gz / 8, 15);
    int const lx = gx % 8;
    int const lz = gz % 8;
    MapChunk* chunk = tile->getChunk(static_cast<unsigned>(cx), static_cast<unsigned>(cz));
    if (!chunk)
    {
      return 0.f;
    }
    return chunk->getHeightmap()[MapChunk::indexLoD(lz, lx)].y;
  }

  [[nodiscard]] bool unit_is_hole(MapTile* tile, int gx, int gz)
  {
    if (gx < 0 || gz < 0 || gx > 127 || gz > 127)
    {
      return false;
    }
    int const cx = gx / 8;
    int const cz = gz / 8;
    int const lx = gx % 8;
    int const lz = gz % 8;
    MapChunk* chunk = tile->getChunk(static_cast<unsigned>(cx), static_cast<unsigned>(cz));
    if (!chunk)
    {
      return false;
    }
    std::uint64_t const mask = Noggit::Adt::render_holes_mask(
      chunk->header_flags
    , chunk->_holes_high_res
    , static_cast<std::uint32_t>(chunk->holes) & 0xFFFFu);
    auto const* bytes = reinterpret_cast<std::uint8_t const*>(&mask);
    return (bytes[lz] >> lx) & 1u;
  }

  void emit_mid_fan(std::vector<std::uint16_t>& indices
                  , std::uint16_t center
                  , std::uint16_t i00
                  , std::uint16_t i10
                  , std::uint16_t i01
                  , std::uint16_t i11)
  {
    indices.push_back(center); indices.push_back(i10); indices.push_back(i00);
    indices.push_back(center); indices.push_back(i11); indices.push_back(i10);
    indices.push_back(center); indices.push_back(i01); indices.push_back(i11);
    indices.push_back(center); indices.push_back(i00); indices.push_back(i01);
  }

  [[nodiscard]] bool block_is_fully_holed(MapTile* tile, int gx, int gz, int step)
  {
    for (int j = 0; j < step; ++j)
    {
      for (int i = 0; i < step; ++i)
      {
        if (!unit_is_hole(tile, gx + i, gz + j))
        {
          return false;
        }
      }
    }
    return true;
  }

  void emit_node_mesh(LodAdt& lod, LodNode& node, int x0, int z0, int size, MapTile* tile)
  {
    node.index = static_cast<std::uint32_t>(lod.indices.size());
    // Finest leaves are 16 units with step 2 (client leaf length 768 with no holes).
    int const step = (size <= 16) ? 2 : std::max(2, size / 4);
    int const half = step / 2;

    for (int j = 0; j < size; j += step)
    {
      for (int i = 0; i < size; i += step)
      {
        int const gx = x0 + i;
        int const gz = z0 + j;
        if (gx + step > 128 || gz + step > 128)
        {
          continue;
        }
        if (block_is_fully_holed(tile, gx, gz, step))
        {
          continue;
        }

        auto const center = static_cast<std::uint16_t>(corner_index(gx + half, gz + half));
        auto const i00 = static_cast<std::uint16_t>(corner_index(gx, gz));
        auto const i10 = static_cast<std::uint16_t>(corner_index(gx + step, gz));
        auto const i01 = static_cast<std::uint16_t>(corner_index(gx, gz + step));
        auto const i11 = static_cast<std::uint16_t>(corner_index(gx + step, gz + step));
        emit_mid_fan(lod.indices, center, i00, i10, i01, i11);
      }
    }

    node.length = static_cast<std::uint32_t>(lod.indices.size()) - node.index;
  }

  void create_bfs_tree(std::vector<LodNode>& nodes, std::vector<std::array<int, 4>>& layouts)
  {
    nodes.clear();
    layouts.clear();
    nodes.reserve(kLodTreeNodes);
    layouts.reserve(kLodTreeNodes);
    nodes.emplace_back();
    layouts.push_back({ 0, 0, 128, 0 });

    std::vector<std::uint16_t> queue;
    queue.push_back(0);
    for (std::size_t q = 0; q < queue.size(); ++q)
    {
      std::uint16_t const idx = queue[q];
      int const depth = layouts[idx][3];
      if (depth >= kLodLevels - 1)
      {
        continue;
      }
      int const x0 = layouts[idx][0];
      int const z0 = layouts[idx][1];
      int const size = layouts[idx][2];
      int const half = size / 2;
      int const ox[4] = { 0, half, 0, half };
      int const oz[4] = { 0, 0, half, half };
      for (int k = 0; k < 4; ++k)
      {
        auto const child = static_cast<std::uint16_t>(nodes.size());
        nodes.emplace_back();
        layouts.push_back({ x0 + ox[k], z0 + oz[k], half, depth + 1 });
        nodes[idx].children[static_cast<std::size_t>(k)] = child;
        queue.push_back(child);
      }
    }
  }
}

  std::string lod_adt_archive_path(std::string const& map_basename, int tile_x, int tile_z)
  {
    std::ostringstream ss;
    ss << "World\\Maps\\" << map_basename << "\\" << map_basename
       << "_" << tile_x << "_" << tile_z << "_lod.adt";
    return ss.str();
  }

  bool LodAdt::parse(std::vector<char> const& buf, LodAdt& out)
  {
    out = LodAdt{};
    std::size_t pos = 0;
    std::size_t opaque_from = buf.size();

    while (pos + 8 <= buf.size())
    {
      std::uint32_t const cc = read_u32(buf, pos);
      std::uint32_t const sz = read_u32(buf, pos + 4);
      std::size_t const payload = pos + 8;
      if (sz > buf.size() - payload)
      {
        return false;
      }

      switch (cc)
      {
        case 'MVER':
          break;
        case 'MLHD':
          if (sz >= sizeof(LodHeader))
          {
            std::memcpy(&out.header, buf.data() + payload, sizeof(LodHeader));
          }
          break;
        case 'MLVH':
        {
          std::size_t const n = sz / sizeof(float);
          out.heights.resize(n);
          if (n)
          {
            std::memcpy(out.heights.data(), buf.data() + payload, n * sizeof(float));
          }
          break;
        }
        case 'MLLL':
        {
          std::size_t const n = sz / sizeof(LodLevel);
          out.levels.resize(n);
          if (n)
          {
            std::memcpy(out.levels.data(), buf.data() + payload, n * sizeof(LodLevel));
          }
          break;
        }
        case 'MLND':
        {
          std::size_t const n = sz / sizeof(LodNode);
          out.nodes.resize(n);
          if (n)
          {
            std::memcpy(out.nodes.data(), buf.data() + payload, n * sizeof(LodNode));
          }
          break;
        }
        case 'MLVI':
        {
          std::size_t const n = sz / sizeof(std::uint16_t);
          out.indices.resize(n);
          if (n)
          {
            std::memcpy(out.indices.data(), buf.data() + payload, n * sizeof(std::uint16_t));
          }
          break;
        }
        case 'MLSI':
        {
          std::size_t const n = sz / sizeof(std::uint16_t);
          out.skirt_source.resize(n);
          if (n)
          {
            std::memcpy(out.skirt_source.data(), buf.data() + payload, n * sizeof(std::uint16_t));
          }
          break;
        }
        case 'MLLD':
        case 'MLLN':
        case 'MLLI':
        case 'MLLV':
          if (opaque_from > pos)
          {
            opaque_from = pos;
          }
          break;
        default:
          break;
      }

      pos = payload + sz;
    }

    if (opaque_from < buf.size())
    {
      out.opaque_tail.assign(buf.begin() + static_cast<std::ptrdiff_t>(opaque_from), buf.end());
    }

    if (out.heights.size() < static_cast<std::size_t>(kLodCornerCount))
    {
      LogDebug << "LodAdt parse: MLVH has " << out.heights.size()
               << " floats, expected at least " << kLodCornerCount << std::endl;
      return false;
    }

    std::size_t n_children = 0;
    for (auto const& n : out.nodes)
    {
      for (auto c : n.children)
      {
        if (c != kLodNoChild)
        {
          ++n_children;
        }
      }
    }
    LogDebug << "LodAdt parse: MLVH=" << out.heights.size()
             << " (corners=" << kLodCornerCount << " inner=" << kLodInnerCount
             << " extra=" << (out.heights.size() > static_cast<std::size_t>(kLodCornerCount + kLodInnerCount)
                              ? out.heights.size() - static_cast<std::size_t>(kLodCornerCount + kLodInnerCount)
                              : 0)
             << ") MLVI=" << out.indices.size()
             << " MLND=" << out.nodes.size() << " children=" << n_children
             << " MLLL=" << out.levels.size()
             << " MLSI=" << out.skirt_source.size()
             << std::endl;
    for (std::size_t i = 0; i < out.levels.size(); ++i)
    {
      auto const& lvl = out.levels[i];
      LogDebug << "  MLLL[" << i << "] lod=" << lvl.lod
               << " height=[" << lvl.height_index << "," << lvl.height_length << "]"
               << " low=[" << lvl.map_area_low_index << "," << lvl.map_area_low_length << "]"
               << std::endl;
    }
    return true;
  }

  std::vector<char> LodAdt::serialize() const
  {
    std::vector<char> out;
    out.reserve(8 + 4 + 8 + sizeof(LodHeader) + 8
                + heights.size() * 4 + 8 + levels.size() * sizeof(LodLevel)
                + 8 + nodes.size() * sizeof(LodNode)
                + 8 + indices.size() * 2
                + 8 + skirt_source.size() * 2
                + opaque_tail.size());

    std::uint32_t version = 18;
    append_chunk(out, 'MVER', &version, 4);
    append_chunk(out, 'MLHD', &header, sizeof(LodHeader));
    if (!heights.empty())
    {
      append_chunk(out, 'MLVH', heights.data(), heights.size() * sizeof(float));
    }
    if (!levels.empty())
    {
      append_chunk(out, 'MLLL', levels.data(), levels.size() * sizeof(LodLevel));
    }
    if (!nodes.empty())
    {
      append_chunk(out, 'MLND', nodes.data(), nodes.size() * sizeof(LodNode));
    }
    if (!indices.empty())
    {
      append_chunk(out, 'MLVI', indices.data(), indices.size() * sizeof(std::uint16_t));
    }
    if (!skirt_source.empty())
    {
      append_chunk(out, 'MLSI', skirt_source.data(), skirt_source.size() * sizeof(std::uint16_t));
    }
    if (!opaque_tail.empty())
    {
      out.insert(out.end(), opaque_tail.begin(), opaque_tail.end());
    }
    return out;
  }

  LodAdt LodAdt::build_from_tile(MapTile* tile)
  {
    LodAdt lod;
    if (!tile)
    {
      return lod;
    }

    lod.heights.resize(static_cast<std::size_t>(kLodCornerCount + kLodInnerCount), 0.f);

    float y_min = std::numeric_limits<float>::max();
    float y_max = std::numeric_limits<float>::lowest();

    for (int gz = 0; gz < kLodGrid; ++gz)
    {
      for (int gx = 0; gx < kLodGrid; ++gx)
      {
        float const h = sample_corner_height(tile, gx, gz);
        lod.heights[static_cast<std::size_t>(corner_index(gx, gz))] = h;
        y_min = std::min(y_min, h);
        y_max = std::max(y_max, h);
      }
    }

    for (int gz = 0; gz < kLodInner; ++gz)
    {
      for (int gx = 0; gx < kLodInner; ++gx)
      {
        float const h = sample_inner_height(tile, gx, gz);
        lod.heights[static_cast<std::size_t>(inner_index(gx, gz))] = h;
        y_min = std::min(y_min, h);
        y_max = std::max(y_max, h);
      }
    }

    if (y_min > y_max)
    {
      y_min = y_max = 0.f;
    }

    float const x0 = TILESIZE * static_cast<float>(tile->index.x);
    float const z0 = TILESIZE * static_cast<float>(tile->index.z);
    lod.header.unknown = 0;
    lod.header.bounds[0] = x0;
    lod.header.bounds[1] = y_min;
    lod.header.bounds[2] = z0;
    lod.header.bounds[3] = x0 + TILESIZE;
    lod.header.bounds[4] = y_max;
    lod.header.bounds[5] = z0 + TILESIZE;

    std::vector<std::array<int, 4>> layouts;
    create_bfs_tree(lod.nodes, layouts);

    auto push_unique_edge = [&](int gx, int gz)
    {
      auto const src = static_cast<std::uint16_t>(corner_index(gx, gz));
      if (std::find(lod.skirt_source.begin(), lod.skirt_source.end(), src) == lod.skirt_source.end())
      {
        lod.skirt_source.push_back(src);
      }
    };
    // Finest skirt spacing is 2 (client MLSI is a subset of even-ish edge verts).
    for (int x = 0; x <= 128; x += 2) { push_unique_edge(x, 0); }
    for (int x = 0; x <= 128; x += 2) { push_unique_edge(x, 128); }
    for (int z = 2; z < 128; z += 2) { push_unique_edge(0, z); }
    for (int z = 2; z < 128; z += 2) { push_unique_edge(128, z); }

    std::size_t const skirt_base = lod.heights.size();
    lod.heights.reserve(skirt_base + lod.skirt_source.size());
    for (std::uint16_t src : lod.skirt_source)
    {
      float h = (src < lod.heights.size()) ? lod.heights[src] : 0.f;
      lod.heights.push_back(h - kLodSkirtDropYards);
    }

    auto skirt_copy = [&](std::uint16_t src) -> std::uint16_t
    {
      auto it = std::find(lod.skirt_source.begin(), lod.skirt_source.end(), src);
      if (it == lod.skirt_source.end())
      {
        return src;
      }
      return static_cast<std::uint16_t>(skirt_base + static_cast<std::size_t>(it - lod.skirt_source.begin()));
    };

    auto emit_skirt_for_step = [&](int step, std::vector<std::uint16_t>& dst)
    {
      auto edge = [&](int x0, int z0, int x1, int z1)
      {
        int const dx = (x1 > x0) ? step : (x1 < x0 ? -step : 0);
        int const dz = (z1 > z0) ? step : (z1 < z0 ? -step : 0);
        int x = x0;
        int z = z0;
        while (x != x1 || z != z1)
        {
          int const nx = x + dx;
          int const nz = z + dz;
          auto const a = static_cast<std::uint16_t>(corner_index(x, z));
          auto const b = static_cast<std::uint16_t>(corner_index(nx, nz));
          auto const sa = skirt_copy(a);
          auto const sb = skirt_copy(b);
          dst.push_back(a); dst.push_back(b); dst.push_back(sb);
          dst.push_back(a); dst.push_back(sb); dst.push_back(sa);
          x = nx;
          z = nz;
        }
      };
      edge(0, 0, 128, 0);
      edge(0, 128, 128, 128);
      edge(0, 0, 0, 128);
      edge(128, 0, 128, 128);
    };

    lod.levels.resize(kLodLevels);
    for (int depth = 0; depth < kLodLevels; ++depth)
    {
      LodLevel& lvl = lod.levels[static_cast<std::size_t>(depth)];
      lvl.lod = kLodBands[depth];
      lvl.height_index = static_cast<std::uint32_t>(lod.indices.size());
      for (std::size_t i = 0; i < lod.nodes.size(); ++i)
      {
        if (layouts[i][3] != depth)
        {
          continue;
        }
        emit_node_mesh(lod, lod.nodes[i], layouts[i][0], layouts[i][1], layouts[i][2], tile);
      }
      lvl.height_length = static_cast<std::uint32_t>(lod.indices.size()) - lvl.height_index;

      if (depth == kLodLevels - 1)
      {
        lvl.map_area_low_index = 0;
        lvl.map_area_low_length = 0;
      }
      else
      {
        std::vector<std::uint16_t> skirt_indices;
        int const step = std::max(2, static_cast<int>(kLodBands[depth]));
        emit_skirt_for_step(step, skirt_indices);
        lvl.map_area_low_index = static_cast<std::uint32_t>(lod.indices.size());
        lod.indices.insert(lod.indices.end(), skirt_indices.begin(), skirt_indices.end());
        lvl.map_area_low_length = static_cast<std::uint32_t>(skirt_indices.size());
      }
    }

    return lod;
  }

  bool LodAdt::load_from_client(BlizzardArchive::ClientData* client_data
                              , std::string const& map_basename
                              , TileIndex const& tile
                              , LodAdt& out)
  {
    out = LodAdt{};
    if (!client_data || !tile.is_valid())
    {
      return false;
    }

    std::string const path = lod_adt_archive_path(map_basename, static_cast<int>(tile.x), static_cast<int>(tile.z));
    BlizzardArchive::Listfile::FileKey const key(path);
    if (!client_data->exists(key))
    {
      return false;
    }

    std::vector<char> buf;
    if (!read_archive_file(client_data, key, buf) || buf.empty())
    {
      return false;
    }
    return parse(buf, out);
  }

  void write_lod_adt_file(MapTile* tile
                        , std::string const& map_basename
                        , BlizzardArchive::ClientData* client_data
                        , bool verbose)
  {
    if (!tile || !client_data)
    {
      return;
    }

    LodAdt const lod = LodAdt::build_from_tile(tile);
    if (lod.empty())
    {
      LogError << "Failed to build _lod.adt for tile "
               << tile->index.x << "," << tile->index.z << std::endl;
      return;
    }

    auto const bytes = lod.serialize();
    std::string const path = lod_adt_archive_path(
      map_basename, static_cast<int>(tile->index.x), static_cast<int>(tile->index.z));
    // _lod is derived data; a failed write is logged and does not fail the tile save.
    (void)Noggit::Adt::write_overlay_file(path, bytes.data(), bytes.size(), client_data, verbose);
  }
}
