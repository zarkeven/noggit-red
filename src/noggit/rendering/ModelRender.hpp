// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#ifndef NOGGIT_MODELRENDER_HPP
#define NOGGIT_MODELRENDER_HPP

#include <noggit/rendering/BaseRender.hpp>
#include <noggit/rendering/M2ProjectedDecal.hpp>
#include <noggit/ModelHeaders.h>
#include <noggit/tool_enums.hpp>
#include <opengl/scoped.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

namespace math
{
  class frustum;
}

namespace OpenGL
{
  struct program;
}

namespace OpenGL::Scoped
{
  struct use_program;
}

class Model;
class ModelInstance;
class World;

namespace Noggit::Rendering
{
  struct M2TerrainGroundBind
  {
    bool valid = false;
  };

  enum class M2Blend : uint16_t
  {
    Opaque,
    Alpha_Key,
    Alpha,
    No_Add_Alpha,
    Add,
    Mod,
    Mod2x,
    //! Legion+ premultiplied alpha (wowdev M2BLEND 7 -> EGxBlend 13 GxBlend_BlendAdd).
    //! Missing it made Shadowlands FX (Maw soul rivers) fall through to the opaque
    //! branch, so their black background painted a solid plate.
    Blend_Add
  };

  //! Opaque = Solid + Alpha_Key (depth write). Transparent = Alpha+.
  //! Solid / AfterWater are kept for callers that still split around water.
  enum class M2PassFilter : uint8_t
  {
    All,
    Opaque,
    Transparent,
    Solid,
    AfterWater,
    //! wowlib/wowdev projected batches: before fog/smoke so the volume composites over them.
    Projected
  };

  inline bool m2_blend_is_transparent(uint16_t blend)
  {
    return blend >= static_cast<uint16_t>(M2Blend::Alpha);
  }

  inline bool m2_pass_matches_filter(uint16_t blend, M2PassFilter filter)
  {
    if (filter == M2PassFilter::All)
    {
      return true;
    }

    bool const transparent = m2_blend_is_transparent(blend);
    if (filter == M2PassFilter::Transparent)
    {
      return transparent;
    }
    if (filter == M2PassFilter::Solid)
    {
      return blend == static_cast<uint16_t>(M2Blend::Opaque);
    }
    if (filter == M2PassFilter::AfterWater)
    {
      return blend >= static_cast<uint16_t>(M2Blend::Alpha_Key);
    }
    return !transparent;
  }

  enum class ModelPixelShader : uint16_t
  {
    Combiners_Opaque,
    Combiners_Decal,
    Combiners_Add,
    Combiners_Mod2x,
    Combiners_Fade,
    Combiners_Mod,
    Combiners_Opaque_Opaque,
    Combiners_Opaque_Add,
    Combiners_Opaque_Mod2x,
    Combiners_Opaque_Mod2xNA,
    Combiners_Opaque_AddNA,
    Combiners_Opaque_Mod,
    Combiners_Mod_Opaque,
    Combiners_Mod_Add,
    Combiners_Mod_Mod2x,
    Combiners_Mod_Mod2xNA,
    Combiners_Mod_AddNA,
    Combiners_Mod_Mod,
    Combiners_Add_Mod,
    Combiners_Mod2x_Mod2x,
    Combiners_Opaque_Mod2xNA_Alpha,
    Combiners_Opaque_AddAlpha,
    Combiners_Opaque_AddAlpha_Alpha,
    //! Three and four layer combiners. The sky models use these to fade between
    //! day/dusk/night variants of the same cloud sheet.
    Combiners_Mod_Dual_Crossfade,
    Combiners_Mod_Masked_Dual_Crossfade,
    Combiners_Mod_Mod_Mod_Const,
  };

  enum class texture_unit_lookup : int
  {
    environment = 0,
    t1 = 1,
    t2 = 2,
    none = 3,
    //! Formerly used for projected batches; kept for shader enum stability (m2_vert lookup 4).
    ground = 4,
  };


  struct ModelRenderPass : ModelTexUnit
  {
    ModelRenderPass() = delete;
    ModelRenderPass(ModelTexUnit const& tex_unit, Model* m);

    float ordering_thingy = 0.f;
    //! wowlib M2SkinSection.level extends the stored u16 index start by (level << 16).
    std::uint32_t index_start = 0;
    uint16_t index_count = 0, vertex_start = 0, vertex_end = 0;
    uint16_t blend_mode = 0;
    //! wowlib M2Batch flags2 0x2 (BfA+ only) / wowdev batch flags 0x4 and 0x20: DrawBatchProj.
    //! Texture is stamped onto MCNK fans; the M2 sheet itself is not drawn.
    bool skin_projected = false;
    //! Unflagged ground-hugging FX (vj_vortexwind): authored triangles, verts follow the heightmap.
    bool terrain_follow = false;
    //! Unlit splash/mist/waterfall cards: after liquid, no z-write.
    bool sort_after_water = false;
    //! One-shot guard for the NOGGIT_DUMP_M2 draw-state log.
    bool _draw_state_logged = false;
    //! Four layers: the crossfade combiners (sky day/dusk/night) address up to four
    //! consecutive lookup entries from the batch's base index.
    static constexpr int max_layers = 4;
    texture_unit_lookup tu_lookups[max_layers];
    uint16_t textures[max_layers];
    uint16_t uv_animations[max_layers];
    std::optional<ModelPixelShader> pixel_shader;
    //! The batch's shader table entry uses a Diffuse_EdgeFade_* vertex shader, which
    //! fades the mesh out as it turns edge-on to the viewer (wowdev
    //! s_modelShaderEffect[].vertex).
    bool edge_fade = false;


    bool prepareDraw(OpenGL::Scoped::use_program& m2_shader, Model *m, OpenGL::M2RenderState& model_render_state, M2TerrainGroundBind const* terrain_ground, bool shadow_depth_pass = false);
    void afterDraw(OpenGL::M2RenderState& model_render_state);
    void bindTexture(size_t index, Model* m, OpenGL::M2RenderState& model_render_state, OpenGL::Scoped::use_program& m2_shader, M2TerrainGroundBind const* terrain_ground);
    void initUVTypes(Model* m, ModelGeoset const* geoset = nullptr);

    bool operator< (const ModelRenderPass& m) const;
  };

  inline bool m2_render_pass_matches_filter(ModelRenderPass const& p, M2PassFilter filter)
  {
    if (filter == M2PassFilter::All)
    {
      return true;
    }

    if (p.skin_projected)
    {
      return filter == M2PassFilter::Projected || filter == M2PassFilter::AfterWater;
    }

    if (p.sort_after_water || p.terrain_follow)
    {
      return filter == M2PassFilter::Transparent || filter == M2PassFilter::AfterWater;
    }

    return m2_pass_matches_filter(p.blend_mode, filter);
  }

  class ModelRender : public BaseRender
  {
    friend struct ModelRenderPass;

  public:
    ModelRender(Model* model);

    void upload() override;
    void unload() override;

    void draw(glm::mat4x4 const& model_view
        , ModelInstance& instance
        , OpenGL::Scoped::use_program& m2_shader
        , OpenGL::M2RenderState& model_render_state
        , math::frustum const& frustum
        , const float& cull_distance
        , const glm::vec3& camera
        , int animtime
        , display_mode display
        , bool no_cull
        , bool animate
        , World* world_for_terrain_projection = nullptr
        , bool enable_terrain_texture_projection = false
        , M2PassFilter pass_filter = M2PassFilter::All
    );

    void draw (glm::mat4x4 const& model_view
        , std::vector<glm::mat4x4> const& instances
        , OpenGL::Scoped::use_program& m2_shader
        , OpenGL::M2RenderState& model_render_state
        , math::frustum const& frustum
        , const float cull_distance
        , glm::vec3 const& camera
        , int animtime
        , bool all_boxes
        , std::unordered_map<Model*, std::size_t>& model_boxes_to_draw
        , display_mode display
        , bool no_cull
        , bool animate
        , bool draw_fake_geometry_box
        , bool draw_animation_box
        , World* world_for_terrain_projection = nullptr
        , bool enable_terrain_texture_projection = false
        , bool shadow_depth_pass = false
        , M2PassFilter pass_filter = M2PassFilter::All
        , glm::mat4x4 const* projection = nullptr
    );

    [[nodiscard]] bool hasTerrainGroundProjectionPasses() const { return _has_projected_passes; }
    [[nodiscard]] bool hasTransparentPasses() const { return _has_transparent_passes; }
    //! FX-only models (waterfall, bonfire, smoke): draw after the water plane.
    [[nodiscard]] bool compositesOverWater() const { return _composites_over_water; }
    [[nodiscard]] bool hasParticles() const;
    [[nodiscard]] bool hasRibbons() const;

    //! `instance_count` form assumes `_transform_buffer` already holds that many matrices.
    void drawParticles(glm::mat4x4 const& model_view
        , OpenGL::Scoped::use_program& particles_shader
        , std::size_t instance_count
    );
    void drawParticles(glm::mat4x4 const& model_view
        , OpenGL::Scoped::use_program& particles_shader
        , std::vector<glm::mat4x4> const& instances
    );

    void drawRibbons(OpenGL::Scoped::use_program& ribbons_shader
        , std::size_t instance_count
    );
    void drawRibbons(OpenGL::Scoped::use_program& ribbons_shader
        , std::vector<glm::mat4x4> const& instances
    );

    //! Skyboxes are drawn with the non-instanced M2 program, so particles/ribbons
    //! still need the placement in the instance transform VBO.
    void drawPlacementEffects(glm::mat4x4 const& model_view
        , glm::mat4x4 const& instance_transform
        , glm::mat4x4 const& mvp
        , OpenGL::program* particles_program
        , OpenGL::program* ribbons_program
    );

    void drawBox(OpenGL::Scoped::use_program& m2_box_shader, std::size_t box_count);

    [[nodiscard]]
    std::vector<ModelRenderPass> const& renderPasses() const;;

    void updateBoneMatrices();

    //! Writes the resolved pass table to the log when NOGGIT_DUMP_M2 matches the model.
    void dumpRenderPasses(std::vector<ModelRenderPass> const& passes) const;

    //! Writes each particle emitter's flipbook tiling / blend state to the same dump.
    void dumpParticles() const;

    void initRenderPasses(ModelView const* view, ModelTexUnit const* tex_unit, ModelGeoset const* model_geosets);

  private:

    void setupVAO(OpenGL::Scoped::use_program& m2_shader);
    void setupShadowVAO(OpenGL::Scoped::use_program& m2_shader);
    //! For the m2 program built without `instanced` (skyboxes): same vertex attributes,
    //! but the placement arrives as a uniform, so no per-instance transform attribute.
    void setupSingleInstanceVAO(OpenGL::Scoped::use_program& m2_shader);
    void fixShaderIdBlendOverride(std::vector<ModelRenderPass>& passes);
    void fixShaderIDLayer(std::vector<ModelRenderPass>& passes);
    void computePixelShaderIDs(std::vector<ModelRenderPass>& passes);
    void finalizeRenderPasses(ModelView const* view, ModelGeoset const* model_geosets, std::vector<ModelRenderPass>& passes);
    void refreshPassFlags();
    void drawInstancePasses(OpenGL::Scoped::use_program& m2_shader
        , OpenGL::M2RenderState& model_render_state
        , std::vector<glm::mat4x4> const& instances
        , std::vector<ModelRenderPass>& passes
        , GLuint ibo
        , M2PassFilter pass_filter
        , bool shadow_depth_pass
        , bool skip_projected
        , bool skip_terrain_follow
    );
    bool drawProjectedDecals(glm::mat4x4 const& model_view
        , glm::mat4x4 const& projection
        , std::vector<glm::mat4x4> const& instances
        , World* world
        , M2PassFilter pass_filter
    );
    bool drawTerrainFollowMeshes(OpenGL::Scoped::use_program& m2_shader
        , OpenGL::M2RenderState& model_render_state
        , std::vector<glm::mat4x4> const& instances
        , World* world
        , M2PassFilter pass_filter
        , bool shadow_depth_pass
    );

    Model* _model;

    // buffers
    OpenGL::Scoped::deferred_upload_buffers<8> _buffers;
    OpenGL::Scoped::deferred_upload_vertex_arrays<5> _vertex_arrays;

    std::vector<uint16_t> const _box_indices = {5, 7, 3, 2, 0, 1, 3, 1, 5, 4, 0, 4, 6, 2, 6, 7};

    GLuint const& _vao = _vertex_arrays[0];
    GLuint const& _shadow_vao = _vertex_arrays[2];
    GLuint const& _single_vao = _vertex_arrays[4];
    GLuint const& _transform_buffer = _buffers[0];
    GLuint const& _vertices_buffer = _buffers[1];
    GLuint const& _indices_buffer = _buffers[3];
    GLuint const& _box_indices_buffer = _buffers[4];
    GLuint const& _bone_matrices_buffer = _buffers[5];

    GLuint const& _box_vao = _vertex_arrays[1];
    GLuint const& _box_vbo = _buffers[2];
    GLuint const& _decal_vao = _vertex_arrays[3];
    GLuint const& _decal_vbo = _buffers[6];
    GLuint const& _decal_ibo = _buffers[7];

    GLuint _bone_matrices_buf_tex;
    std::array<glm::vec3, 8> _vertex_box_points;
    std::vector<ModelRenderPass> _render_passes;

    bool _uploaded = false;
    bool _vao_setup = false;
    bool _shadow_vao_setup = false;
    bool _single_vao_setup = false;
    bool _decal_vao_setup = false;
    bool _has_transparent_passes = false;
    bool _has_projected_passes = false;
    bool _has_terrain_follow_passes = false;
    bool _composites_over_water = false;
    std::vector<ProjectedDecalCacheEntry> _decal_cache;
    std::vector<MeshFollowCacheEntry> _follow_cache;
  };
}

#endif //NOGGIT_MODELRENDER_HPP
