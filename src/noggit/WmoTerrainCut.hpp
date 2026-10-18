// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <vector>

class World;

namespace Noggit
{
  constexpr int kMaxTerrainCutVolumes = 16;
  constexpr int kMaxTerrainCutPlanes = 128;

  struct TerrainCutVolume
  {
    std::vector<glm::vec4> planes;
    glm::vec3 aabb_min{};
    glm::vec3 aabb_max{};
    glm::vec3 center{};
  };

  struct TerrainCutGpuPack
  {
    int enabled = 0;
    int volume_count = 0;
    std::vector<int> volume_start;
    std::vector<int> volume_nplanes;
    std::vector<glm::vec4> planes;
    std::vector<TerrainCutVolume> volumes;
  };

  [[nodiscard]] glm::vec4 transform_terrain_cut_plane(glm::vec4 const& local_plane
                                                    , glm::mat4x4 const& world_from_local_inv_transpose);

  // Collect nearby WMO MOPL convex volumes, nearest to camera first.
  [[nodiscard]] TerrainCutGpuPack collect_wmo_terrain_cut_volumes(World& world
                                                                , glm::vec3 const& camera
                                                                , bool enabled
                                                                , bool draw_hidden_models
                                                                , bool flip_planes);
}
