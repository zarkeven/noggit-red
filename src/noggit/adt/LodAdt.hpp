// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/MapHeaders.h>
#include <noggit/TileIndex.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

class MapTile;

namespace BlizzardArchive
{
  class ClientData;
}

namespace noggit::adt
{
  inline constexpr int kLodGrid = 129;
  inline constexpr int kLodInner = 128;
  inline constexpr int kLodCornerCount = kLodGrid * kLodGrid;
  inline constexpr int kLodInnerCount = kLodInner * kLodInner;
  // Client files (9.2.7 survey): 4 lod bands, BFS quadtree 1+4+16+64 = 85 nodes.
  // Finest leaves cover 16×16 grid units with 2-unit mid-corner fans.
  inline constexpr int kLodLevels = 4;
  inline constexpr int kLodTreeNodes = 85;
  inline constexpr std::uint16_t kLodNoChild = 0xFFFFu;
  inline constexpr float kLodSkirtDropYards = 32.f;
  inline constexpr float kLodBands[kLodLevels] = { 32.f, 16.f, 8.f, 4.f };

  [[nodiscard]] std::string lod_adt_archive_path(std::string const& map_basename, int tile_x, int tile_z);

#pragma pack(push, 1)
  struct LodHeader
  {
    std::uint32_t unknown = 0;
    float bounds[6] = {};
  };
  static_assert(sizeof(LodHeader) == 28);

  struct LodLevel
  {
    float lod = 0.f;
    std::uint32_t height_index = 0;
    std::uint32_t height_length = 0;
    std::uint32_t map_area_low_length = 0;
    std::uint32_t map_area_low_index = 0;
  };
  static_assert(sizeof(LodLevel) == 20);

  struct LodNode
  {
    std::uint32_t index = 0;
    std::uint32_t length = 0;
    std::uint32_t unk2 = 0;
    std::uint32_t unk3 = 0;
    std::uint16_t children[4] = { kLodNoChild, kLodNoChild, kLodNoChild, kLodNoChild };
  };
  static_assert(sizeof(LodNode) == 24);
#pragma pack(pop)

  struct LodAdt
  {
    LodHeader header{};
    std::vector<float> heights;
    std::vector<LodLevel> levels;
    std::vector<LodNode> nodes;
    std::vector<std::uint16_t> indices;
    std::vector<std::uint16_t> skirt_source;
    std::vector<char> opaque_tail;

    [[nodiscard]] bool empty() const { return heights.size() < static_cast<std::size_t>(kLodCornerCount); }

    [[nodiscard]] static bool parse(std::vector<char> const& buf, LodAdt& out);
    [[nodiscard]] std::vector<char> serialize() const;

    [[nodiscard]] static LodAdt build_from_tile(MapTile* tile);

    [[nodiscard]] static bool load_from_client(BlizzardArchive::ClientData* client_data
                                             , std::string const& map_basename
                                             , TileIndex const& tile
                                             , LodAdt& out);
  };

  void write_lod_adt_file(MapTile* tile
                        , std::string const& map_basename
                        , BlizzardArchive::ClientData* client_data
                        , bool verbose);
}
