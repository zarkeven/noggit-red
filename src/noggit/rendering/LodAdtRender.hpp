// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <math/frustum.hpp>
#include <noggit/adt/LodAdt.hpp>
#include <noggit/scoped_blp_texture_reference.hpp>
#include <noggit/TileIndex.hpp>
#include <noggit/tool_enums.hpp>
#include <opengl/scoped.hpp>
#include <opengl/shader.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#include <external/glm/glm.hpp>

class World;

namespace Noggit::Rendering
{
  class LodAdtRenderer
  {
  public:
    void upload();
    void unload();

    void invalidate_tile(TileIndex const& tile);
    void invalidate_all();

    void draw(World* world
             , glm::mat4x4 const& model_view
             , glm::mat4x4 const& projection
             , glm::vec3 const& camera
             , math::frustum const& frustum
             , float view_distance
             , display_mode display);

    [[nodiscard]] bool covers_tile(int tile_x, int tile_z) const;

  private:
    struct GpuTile
    {
      bool missing = false;
      bool uploaded = false;
      std::vector<glm::vec3> vertices;
      std::vector<std::uint16_t> all_indices;
      std::vector<noggit::adt::LodNode> nodes;
      std::vector<std::pair<std::uint32_t, std::uint32_t>> level_ranges;
      std::vector<std::pair<std::uint32_t, std::uint32_t>> skirt_ranges;
      glm::vec3 origin{};
      glm::vec3 center{};
      float radius = 0.f;
      OpenGL::Scoped::deferred_upload_vertex_arrays<1> vaos;
      OpenGL::Scoped::deferred_upload_buffers<2> buffers;
      std::unique_ptr<scoped_blp_texture_reference> maptex;
    };

    GpuTile* ensure_tile(World* world, TileIndex const& tile);
    static int pick_level(float dist_xz, std::size_t level_count);
    static void walk_nodes(GpuTile const& gpu
                         , std::uint16_t node_idx
                         , int x0
                         , int z0
                         , int size
                         , glm::vec3 const& camera
                         , std::vector<std::pair<std::uint32_t, std::uint32_t>>& ranges);

    bool _ready = false;
    std::unique_ptr<OpenGL::program> _program;
    std::unordered_map<int, std::unique_ptr<GpuTile>> _tiles;
    std::array<std::array<std::uint8_t, 64>, 64> _covers{};
  };
}
