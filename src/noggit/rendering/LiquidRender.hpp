// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#ifndef NOGGIT_LIQUIDRENDER_HPP
#define NOGGIT_LIQUIDRENDER_HPP

#include <noggit/rendering/BaseRender.hpp>
#include <noggit/tool_enums.hpp>

#include <noggit/rendering/LiquidTextureManager.hpp>

#include <opengl/types.hpp>

#include <glm/glm.hpp>

#include <array>

namespace math
{
  class frustum;
}

namespace OpenGL::Scoped
{
  struct use_program;
}

class MapTile;


namespace Noggit::Rendering
{
  //! Denser than the 8x8 MH2O cells so Ultra-style Gerstner waves have geometry.
  inline constexpr int kLiquidMeshSubdiv = 16;
  inline constexpr int kLiquidMeshVertexCount = kLiquidMeshSubdiv * kLiquidMeshSubdiv * 6;

  class LiquidTextureManager;

  struct LiquidLayerDrawCallData
  {
    unsigned n_used_chunks = 0;
    std::array<OpenGL::LiquidChunkInstanceDataUniformBlock, 256> chunk_data;
    std::array<std::array<glm::vec4, 9 * 9>, 256> vertex_data;
    std::array<int, LiquidTextureManager::k_slot_count> texture_samplers {};
    std::array<unsigned, LiquidTextureManager::k_slot_count> slot_frames {};
    unsigned material_id = 1;
    unsigned color0 = 0;
    int sound_bank = 0;
    glm::vec2 anim2 {0.f, 0.f};
    glm::vec3 param345 {0.f, 0.f, 0.f};
    GLuint chunk_data_buf = 0;
    GLuint vertex_data_tex = 0;
  };


  class LiquidRender : public BaseRender
  {
  public:
    explicit LiquidRender(MapTile* map_tile);

    void upload() override;
    void unload() override;

    void draw(
        math::frustum const& frustum
        , const glm::vec3& camera
        , bool camera_moved
        , OpenGL::Scoped::use_program& water_shader
        , int animtime
        , int layer
        , display_mode display
        , LiquidTextureManager* tex_manager
    );

    bool needsUpdate() const { return _need_buffer_update; };
    void tagUpdate() { _need_buffer_update = true; }

  private:
    void updateLayerData(LiquidTextureManager* tex_manager);

    MapTile* _map_tile;

    std::vector<LiquidLayerDrawCallData> _render_layers;

    bool _need_buffer_update = false;

  };
}

#endif //NOGGIT_LIQUIDRENDER_HPP
