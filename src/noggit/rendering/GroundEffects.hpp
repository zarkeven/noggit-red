// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// Ground effects ("ground clutter", detail doodads): grass, flowers, pebbles and similar small
// models scattered over the terrain, driven by the texture layers, as the game shows them.
//
// Data (all public formats):
//  - per chunk, an 8x8 grid of cells. Each cell names its predominant texture layer (MCNK
//    "predominant texture" / doodad mapping) and can switch ground effects off (MCNK
//    "no effect doodad" bits, MCDD);
//  - each texture layer links a GroundEffectTexture row (MCLY effect id). When a layer has
//    none, the texture's FileDataID is looked up in GroundEffectIDsByTextureFileID.json
//    (noggit-definitions);
//  - GroundEffectTexture: Density plus four GroundEffectDoodad ids with weights;
//  - GroundEffectDoodad: the model (ModelFileID on Shadowlands, a path on older clients) and its
//    size variation.
//
// Placement is Noggit's own: per cell, Density x quality doodads at seeded random positions
// (the same every frame and for every editor), standing on the interpolated terrain surface,
// with a random heading and size. Holes and disabled cells get none. Placements are cached per
// chunk and rebuilt when that chunk's terrain, textures, mapping or exclusion change.
//
// Drawing goes through the regular instanced M2 pass (collect() adds instance matrices to the
// frame's model list), so clutter gets the same materials, alpha testing, lighting and fog as
// every other model.

#pragma once

#include <noggit/ModelManager.h>

#include <external/tsl/robin_map.h>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class MapChunk;
class Model;
class World;

namespace math
{
  class frustum;
}

namespace Noggit::Rendering
{
  class GroundEffects
  {
  public:
    //! Add the ground clutter of every visible chunk within `distance` (yards) of the camera to
    //! `models`. `density` scales the doodads per cell (1 = the table's Density).
    void collect(World& world, glm::vec3 const& camera, math::frustum const& frustum, float distance,
                 float density, tsl::robin_map<Model*, std::vector<glm::mat4x4>>& models);

    //! Forget cached placements and release the doodad models (map closed, GL context lost).
    void clear();

  private:
    struct EffectDoodad
    {
      std::uint32_t model_file_id = 0;
      std::string model_path;   // older clients: GroundEffectDoodad stores a path
      float size_min = 1.f;
      float size_max = 1.f;
    };
    struct Effect
    {
      std::uint32_t density = 0;
      std::array<std::uint32_t, 4> doodads {};
      std::array<std::uint32_t, 4> weights {};
    };
    struct Placement
    {
      std::uint32_t doodad = 0; // GroundEffectDoodad id
      glm::mat4x4 transform;
      glm::vec3 position;
    };
    struct ChunkPlacements
    {
      std::uint64_t signature = 0;
      std::uint64_t last_used_frame = 0;
      std::vector<Placement> placements;
    };

    void loadTables();
    void loadTextureFallback();
    Effect const* effectFor(MapChunk* chunk, unsigned layer);
    Model* modelFor(std::uint32_t doodad, World& world);
    std::uint64_t signatureOf(MapChunk* chunk, float density);
    void place(MapChunk* chunk, float density, std::vector<Placement>& out);

    bool _tables_loaded = false;
    std::unordered_map<std::uint32_t, Effect> _effects;
    std::unordered_map<std::uint32_t, EffectDoodad> _doodads;
    std::unordered_map<std::uint32_t, std::vector<std::uint32_t>> _effects_by_texture; // texture FDID -> effect ids
    std::unordered_map<std::string, std::uint32_t> _texture_fdid_cache;

    std::unordered_map<MapChunk*, ChunkPlacements> _chunks;
    std::unordered_map<std::uint32_t, scoped_model_reference> _models; // by GroundEffectDoodad id
    std::uint64_t _frame = 0;
  };
}
