// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/WmoTerrainCut.hpp>

#include <math/bounding_box.hpp>
#include <noggit/WMO.h>
#include <noggit/WMOInstance.h>
#include <noggit/World.h>

#include <glm/glm.hpp>

#include <algorithm>
#include <limits>

namespace Noggit
{
  glm::vec4 transform_terrain_cut_plane(glm::vec4 const& local_plane
                                      , glm::mat4x4 const& world_from_local_inv_transpose)
  {
    return world_from_local_inv_transpose * local_plane;
  }

  TerrainCutGpuPack collect_wmo_terrain_cut_volumes(World& world
                                                  , glm::vec3 const& camera
                                                  , bool enabled
                                                  , bool draw_hidden_models
                                                  , bool flip_planes)
  {
    TerrainCutGpuPack pack;
    pack.volume_start.assign(kMaxTerrainCutVolumes, 0);
    pack.volume_nplanes.assign(kMaxTerrainCutVolumes, 0);
    pack.planes.assign(kMaxTerrainCutPlanes, glm::vec4(0.f));

    if (!enabled)
    {
      return pack;
    }

    std::vector<TerrainCutVolume> volumes;
    world.getModelInstanceStorage().for_each_wmo_instance(
      [&](WMOInstance& instance)
      {
        if (!instance.finishedLoading())
        {
          return;
        }

        WMO* wmo = instance.wmo.get();
        if (!wmo || wmo->loading_failed())
        {
          return;
        }
        if (wmo->is_hidden() && !draw_hidden_models)
        {
          return;
        }

        glm::mat4x4 const inv_transpose = glm::transpose(instance.transformMatrixInverted());
        glm::mat4x4 const transform = instance.transformMatrix();

        for (WMOGroup const& group : wmo->groups)
        {
          if (group.terrain_cut_planes().empty())
          {
            continue;
          }

          TerrainCutVolume volume;
          volume.planes.reserve(group.terrain_cut_planes().size());
          for (glm::vec4 plane : group.terrain_cut_planes())
          {
            if (flip_planes)
            {
              plane = -plane;
            }
            volume.planes.push_back(transform_terrain_cut_plane(plane, inv_transpose));
          }

          auto const corners = math::aabb(group.BoundingBoxMin, group.BoundingBoxMax).all_corners();
          glm::vec3 aabb_min(std::numeric_limits<float>::max());
          glm::vec3 aabb_max(std::numeric_limits<float>::lowest());
          for (glm::vec3 const& corner : corners)
          {
            glm::vec3 const world = glm::vec3(transform * glm::vec4(corner, 1.f));
            aabb_min = glm::min(aabb_min, world);
            aabb_max = glm::max(aabb_max, world);
          }
          volume.aabb_min = aabb_min;
          volume.aabb_max = aabb_max;
          volume.center = (aabb_min + aabb_max) * 0.5f;
          volumes.push_back(std::move(volume));
        }
      });

    std::sort(volumes.begin(), volumes.end(),
      [&](TerrainCutVolume const& a, TerrainCutVolume const& b)
      {
        return glm::distance(camera, a.center) < glm::distance(camera, b.center);
      });

    int plane_cursor = 0;
    for (TerrainCutVolume const& volume : volumes)
    {
      if (pack.volume_count >= kMaxTerrainCutVolumes)
      {
        break;
      }
      int const n = static_cast<int>(volume.planes.size());
      if (n <= 0)
      {
        continue;
      }
      if (plane_cursor + n > kMaxTerrainCutPlanes)
      {
        continue;
      }

      int const index = pack.volume_count;
      pack.volume_start[index] = plane_cursor;
      pack.volume_nplanes[index] = n;
      for (int i = 0; i < n; ++i)
      {
        pack.planes[static_cast<std::size_t>(plane_cursor + i)] = volume.planes[static_cast<std::size_t>(i)];
      }
      plane_cursor += n;
      pack.volumes.push_back(volume);
      ++pack.volume_count;
    }

    pack.enabled = pack.volume_count > 0 ? 1 : 0;
    return pack;
  }
}
