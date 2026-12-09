// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#pragma once

#include <noggit/ModelHeaders.h>

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstdint>
#include <vector>

class Model;
class World;

namespace Noggit::Rendering
{
  struct ProjectedDecalVert
  {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
  };

  //! Affine map of two model-space axes -> authored UV (ground sheets use XZ).
  struct ProjectedDecalUvMap
  {
    glm::vec3 u_row{0.f};
    glm::vec3 v_row{0.f};
    int axis_a = 0;
    int axis_b = 2;
    bool valid = false;

    [[nodiscard]] glm::vec2 apply(glm::vec3 const& model_pos) const;
  };

  struct ProjectedDecalCacheKey
  {
    std::uint64_t transform_hash = 0;
    std::uint32_t index_start = 0;
    std::vector<float> chunk_xz;
    std::vector<std::uint32_t> serials;
  };

  struct ProjectedDecalCacheEntry
  {
    ProjectedDecalCacheKey key;
    std::vector<ProjectedDecalVert> verts;
    std::vector<std::uint32_t> indices;
  };

  struct MeshFollowCacheEntry
  {
    ProjectedDecalCacheKey key;
    std::vector<ModelVertex> verts;
  };

  [[nodiscard]] std::uint64_t hash_transform_mat4(glm::mat4x4 const& m);

  [[nodiscard]] ProjectedDecalUvMap make_projected_uv_map(
      Model const* model
    , std::uint32_t index_start
    , std::uint16_t index_count
    , std::uint16_t vertex_start
    , std::uint16_t vertex_end
  );

  void projected_decal_world_aabb(
      Model const* model
    , glm::mat4x4 const& world_from_model
    , std::uint32_t index_start
    , std::uint16_t index_count
    , std::uint16_t vertex_start
    , std::uint16_t vertex_end
    , glm::vec3& aabb_min
    , glm::vec3& aabb_max
  );

  //! Stamp the projector onto the same MCNK 4-triangle fans the terrain wireframe uses.
  void stamp_projected_decal_on_terrain(
      World* world
    , glm::mat4x4 const& world_from_model
    , ProjectedDecalUvMap const& uv_map
    , glm::vec3 const& world_aabb_min
    , glm::vec3 const& world_aabb_max
    , std::vector<ProjectedDecalVert>& verts
    , std::vector<std::uint32_t>& indices
    , ProjectedDecalCacheKey& key_out
  );

  void collect_projected_decal_chunk_key(
      World* world
    , glm::vec3 const& world_aabb_min
    , glm::vec3 const& world_aabb_max
    , ProjectedDecalCacheKey& key_out
  );

  [[nodiscard]] bool projected_decal_cache_hit(
      ProjectedDecalCacheKey const& a
    , ProjectedDecalCacheKey const& b
  );

  [[nodiscard]] bool projected_decal_cache_hit(
      ProjectedDecalCacheEntry const& entry
    , ProjectedDecalCacheKey const& key
  );

  //! Keep the authored M2 triangles; lift each vertex so XZ stays put and Y
  //! tracks the heightmap (plus the mesh's own thickness). Not tessellation.
  void follow_m2_vertices_to_terrain(
      World* world
    , glm::mat4x4 const& world_from_model
    , std::vector<ModelVertex> const& src
    , std::vector<ModelVertex>& dst
    , ProjectedDecalCacheKey& key_out
  );
}
