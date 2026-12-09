// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#ifndef NOGGIT_WORLDRENDER_HPP
#define NOGGIT_WORLDRENDER_HPP

#include <noggit/rendering/BaseRender.hpp>

#include <external/glm/glm.hpp>

#include <noggit/tool_enums.hpp>
#include <noggit/rendering/CursorRender.hpp>
#include <noggit/rendering/LiquidTextureManager.hpp>
#include <noggit/rendering/RealtimeGpuShadowMap.hpp>
#include <noggit/map_horizon.h>
#include <noggit/Sky.h>

#include <noggit/rendering/Primitives.hpp>
#include <noggit/rendering/LightCookieAtlas.hpp>
#include <noggit/rendering/PointLightSphereBatch.hpp>
#include <noggit/rendering/LodAdtRender.hpp>
#include <noggit/rendering/GroundEffectQuality.hpp>
#include <noggit/rendering/GroundEffects.hpp>

#include <QOpenGLFramebufferObject>

#include <limits>
#include <memory>
#include <vector>

#include <external/tsl/robin_map.h>

namespace OpenGL
{
  struct program;
}

struct TileIndex;
class World;
class Model;
class WMOInstance;
struct MinimapRenderSettings;

namespace math
{
  class frustum;
}


struct WorldRenderParams 
{
  float cursorRotation;
  CursorType cursor_type;
  BrushCursorStyle brush_cursor_style = BrushCursorStyle::TerrainWrap;
  glm::vec4 inner_cursor_outline_color = { 1.f, 1.f, 1.f, 1.f };
  glm::vec4 outer_cursor_outline_color = { 1.f, 0.f, 0.f, 1.f };
  float brush_radius;
  bool show_unpaintable_chunks;
  bool draw_only_inside_light_sphere;
  bool draw_wireframe_light_sphere;
  float alpha_light_sphere;
  bool draw_point_lights;
  bool draw_point_light_spheres;
  float point_light_sphere_opacity;
  float inner_radius_ratio;
  float angle;
  float orientation;
  bool use_ref_pos;
  bool angled_mode;
  bool draw_paintability_overlay;
  editing_mode editing_mode;
  bool camera_moved;
  bool draw_mfbo;
  bool draw_terrain;
  bool draw_lod_adt = true;
  bool draw_wmo;
  bool draw_water;
  bool draw_ground_effects = false;
  bool draw_wmo_doodads;
  bool draw_models;
  bool draw_model_animations;
  bool draw_models_with_box;
  bool draw_hidden_models;
  bool draw_sky;
  bool draw_skybox;
  bool draw_fog;
  bool draw_volumetric_fog = true;
  eTerrainType ground_editing_brush;
  int water_layer;
  display_mode display_mode;
  bool draw_occlusion_boxes;
  bool minimap_render;
  bool draw_wmo_exterior;

  bool render_select_m2_aabb;
  bool render_select_m2_collission_bbox;
  bool render_select_wmo_aabb;
  bool render_select_wmo_groups_bounds;

  /// Vertex-paint (MCCV) preview: hold Alt in mccv mode. Uses brush radius / cursor color from tool.
  bool draw_mccv_vertex_alt_viz = false;
  glm::vec3 mccv_viz_hub{};
  float mccv_viz_radius = 0.f;
  bool mccv_viz_hub_valid = false;
  glm::vec2 mccv_viz_hub_ndc{};

  /// Ramp creation tool preview (Editor menu)
  bool draw_ramp_preview = false;
  bool ramp_preview_has_a = false;
  bool ramp_preview_has_b = false;
  glm::vec3 ramp_preview_a{};
  glm::vec3 ramp_preview_b{};
  float ramp_preview_radius = 0.f;
  float ramp_preview_cap_len = 0.f;
  //! 1 = first handle, 2 = second handle
  int ramp_preview_selected = 0;

  /// Highlight quick-selected ADT chunks (Chunk Manipulator tool).
  bool draw_chunk_manipulator_selection = false;

  /// When the ImGuizmo transform gizmo is hidden, draw a simple RGB axis triad at the selection.
  bool draw_selection_axis_marker = false;
  //! If true, object axes follow local transform; otherwise world XYZ.
  bool selection_axis_local = true;

  /// Per-chunk texture layer count (0–4) as camera-facing billboards (not painted on terrain).
  bool draw_texture_layer_count_overlay = false;

  /// Terrain MCSE sound emitter markers.
  bool draw_sound_emitters = false;

  glm::vec3 selected_sound_emitter_pos{};
  bool has_selected_sound_emitter = false;

  /// Directional shadow map for M2 / WMO (fixed NW 45° sun).
  bool draw_realtime_shadows = false;

  /// WMO shader-16 terrain blend (cached; do not read QSettings in the draw loop).
  bool wmo_terrain_blend = false;

  /// WoD+ WMO MOPL terrain cutting (runtime clip; does not write ADT holes).
  bool wmo_terrain_cut = false;
  bool draw_wmo_terrain_cut_planes = false;
  bool wmo_terrain_cut_flip = false;
};

namespace Noggit::Rendering
{
  class WorldRender : public BaseRender
  {
  public:
    WorldRender(World* world);

    void upload() override;
    void unload() override;

    void draw (glm::mat4x4 const& model_view
        , glm::mat4x4 const& projection
        , glm::vec3 const& cursor_pos
        , glm::vec4 const& cursor_color
        , glm::vec3 const& ref_pos
        , glm::vec3 const& camera_pos
        , MinimapRenderSettings* minimap_render_settings
        , WorldRenderParams const& render_settings
    );

    bool saveMinimap (TileIndex const& tile_idx
                      , MinimapRenderSettings* settings
                      , std::optional<QImage>& combined_image);

    [[nodiscard]]
    OpenGL::TerrainParamsUniformBlock* getTerrainParamsUniformBlock();;

    void updateTerrainParamsUniformBlock();
    void markTerrainParamsUniformBlockDirty();;

    void invalidateRealtimeShadows();
    void invalidateLodTile(TileIndex const& tile);

    [[nodiscard]] std::unique_ptr<Skies>& skies();;

    float _view_distance;
    float cullDistance() const;

    unsigned int _frame_max_chunk_updates = 256;

    bool directional_lightning;
    bool local_lightning;
    // Settings > "Ground Clutter" (QSettings "ground_effect_quality").
    GroundEffectQuality ground_effects = ground_effect_quality (default_ground_effect_quality);
    // WaterSpec vs WaterNoSpec, the client's `specular` cvar split (chosen at
    // map load there, live here so the two can be compared side by side)
    bool water_specular = true;

  private:
    void drawMinimap ( MapTile *tile
        , glm::mat4x4 const& model_view
        , glm::mat4x4 const& projection
        , glm::vec3 const& camera_pos
        , MinimapRenderSettings* settings
    );

    void updateMVPUniformBlock(const glm::mat4x4& model_view, const glm::mat4x4& projection);
    void updateLightingUniformBlock(bool draw_fog, glm::vec3 const& camera_pos);
    void updateModernFogUniformBlock(bool draw_fog, bool draw_volumetric_fog
                                   , glm::vec3 const& camera_pos, bool camera_moved);
    void updateLightingUniformBlockMinimap(MinimapRenderSettings* settings);
    void drawVolumetricFogDebug(glm::mat4x4 const& model_view, glm::mat4x4 const& projection, glm::vec3 const& camera_pos, float cull_distance);

    void setupChunkVAO(OpenGL::Scoped::use_program& mcnk_shader);
    void setupLiquidChunkVAO(OpenGL::Scoped::use_program& water_shader);
    void setupOccluderBuffers();
    void setupChunkBuffers();
    void setupLiquidChunkBuffers();
    void captureLiquidSceneDepth();

    World* _world;
    float _cull_distance;

    // shaders
    std::unique_ptr<OpenGL::program> _mcnk_program;;
    std::unique_ptr<OpenGL::program> _mfbo_program;
    std::unique_ptr<OpenGL::program> _m2_program;
    std::unique_ptr<OpenGL::program> _m2_instanced_program;
    //! Ground clutter: placed per chunk, drawn by the regular instanced M2 pass.
    GroundEffects _ground_effects;
    std::unique_ptr<OpenGL::program> _m2_particles_program;
    std::unique_ptr<OpenGL::program> _m2_ribbons_program;
    std::unique_ptr<OpenGL::program> _m2_box_program;
    std::unique_ptr<OpenGL::program> _wmo_program;
    std::unique_ptr<OpenGL::program> _liquid_program;
    std::unique_ptr<OpenGL::program> _occluder_program;
    std::unique_ptr<OpenGL::program> _sea_level_clip_program;
    std::unique_ptr<OpenGL::program> _sun_shadow_m2_program;
    std::unique_ptr<OpenGL::program> _sun_shadow_wmo_program;
    RealtimeGpuShadowMap _gpu_sun_shadow;
    GLuint _sea_level_clip_vao = 0;
    GLuint _sea_level_clip_vbo = 0;
    /// Rebuilt each sea draw: tessellated y=0 plane (avoids huge float triangles at map scale).
    std::vector<glm::vec3> _sea_level_plane_mesh_scratch;

    // horizon && skies && lighting
    std::unique_ptr<Noggit::map_horizon::render> _horizon_render;
    Noggit::Rendering::LodAdtRenderer _lod_adt_renderer;
    std::unique_ptr<OutdoorLighting> _outdoor_lighting;
    OutdoorLightStats _outdoor_light_stats;
    std::unique_ptr<Skies> _skies;

    // cursor
    Noggit::CursorRender _cursor_render;
    Noggit::Rendering::Primitives::Sphere _sphere_render;
    Noggit::Rendering::Primitives::Square _square_render;
    Noggit::Rendering::Primitives::Line _line_render;
    Noggit::Rendering::Primitives::WireBox _wirebox_render;
    Noggit::Rendering::LightCookieAtlas _light_cookie_atlas;
    Noggit::Rendering::PointLightSphereBatch _point_light_sphere_batch;

    // buffers
    OpenGL::Scoped::deferred_upload_buffers<16> _buffers;
    GLuint const& _mvp_ubo = _buffers[0];
    GLuint const& _lighting_ubo = _buffers[1];
    GLuint const& _modern_fog_ubo = _buffers[14];
    GLuint const& _terrain_params_ubo = _buffers[2];
    GLuint const& _mapchunk_vertex = _buffers[3];
    GLuint const& _mapchunk_index = _buffers[4];
    GLuint const& _mapchunk_texcoord = _buffers[5];
    GLuint const& _liquid_chunk_vertex = _buffers[6];
    GLuint const& _occluder_index = _buffers[7];
    GLuint const& _point_lights_ubo = _buffers[8];
    GLuint const& _mccv_viz_instance_vbo = _buffers[9];
    GLuint const& _mccv_viz_quad_vbo = _buffers[10];
    GLuint const& _mccv_viz_crosshair_vbo = _buffers[11];
    GLuint const& _tex_layer_billboard_instance_vbo = _buffers[12];
    GLuint const& _tex_layer_billboard_quad_vbo = _buffers[13];
    GLuint const& _sound_emitter_instance_vbo = _buffers[15];

    // uniform blocks
    OpenGL::MVPUniformBlock _mvp_ubo_data;
    OpenGL::LightingUniformBlock _lighting_ubo_data;
    OpenGL::ModernFogUniformBlock _modern_fog_ubo_data;
    OpenGL::TerrainParamsUniformBlock _terrain_params_ubo_data;
    OpenGL::PointLightsUniformBlock _point_lights_ubo_data;

    // VAOs
    OpenGL::Scoped::deferred_upload_vertex_arrays<7> _vertex_arrays;
    GLuint const& _mapchunk_vao = _vertex_arrays[0];
    GLuint const& _liquid_chunk_vao = _vertex_arrays[1];
    GLuint const& _occluder_vao = _vertex_arrays[2];
    GLuint const& _mccv_viz_vao = _vertex_arrays[3];
    GLuint const& _mccv_crosshair_vao = _vertex_arrays[4];
    GLuint const& _tex_layer_billboard_vao = _vertex_arrays[5];
    GLuint const& _sound_emitter_billboard_vao = _vertex_arrays[6];

    LiquidTextureManager _liquid_texture_manager;
    GLuint _liquid_scene_depth_tex = 0;
    GLuint _liquid_scene_color_tex = 0;
    GLuint _liquid_scene_depth_fbo = 0;
    int _liquid_scene_depth_w = 0;
    int _liquid_scene_depth_h = 0;
    glm::vec4 _liquid_scene_depth_viewport {0.f, 0.f, 1.f, 1.f};
    bool _liquid_scene_depth_valid = false;
    bool _liquid_scene_color_valid = false;
    bool _liquid_scene_depth_copy_failed = false;
    bool _liquid_scene_color_copy_failed = false;
    GLuint _main_draw_fbo = 0;

    bool _need_terrain_params_ubo_update = false;

    void updatePointLightsUniformBlock(bool enabled, glm::vec3 const& camera_pos
                                     , glm::vec3 const& camera_forward, bool camera_moved);

    std::vector<std::size_t> _point_light_sort_order;
    glm::vec3 _point_light_sort_camera_pos = glm::vec3(std::numeric_limits<float>::max());
    std::size_t _point_light_sort_light_count = 0;
    glm::vec3 _last_modern_fog_camera_pos = glm::vec3(std::numeric_limits<float>::max());
    bool _last_draw_volumetric_fog = true;
    int _point_light_ubo_upload_frame = 0;
    tsl::robin_map<Model*, std::vector<glm::mat4x4>> _m2_through_water;
    tsl::robin_map<Model*, std::vector<glm::mat4x4>> _m2_above_water;
    std::size_t _m2_liquid_split_model_count = 0;

    void setupMccvVizBuffers();
    void setupTextureLayerBillboardResources();
    void drawTextureLayerCountBillboards ( glm::mat4x4 const& model_view
                                         , glm::mat4x4 const& projection
                                         , glm::vec3 const& camera_pos
                                         , math::frustum const& frustum
                                         , WorldRenderParams const& render_settings
                                         );

    void setupSoundEmitterBillboardResources();
    void drawSoundEmitterBillboards ( glm::mat4x4 const& model_view
                                    , glm::mat4x4 const& projection
                                    , glm::vec3 const& camera_pos
                                    , math::frustum const& frustum
                                    , WorldRenderParams const& render_settings
                                    );

    void drawMccvVertexAltViz ( glm::mat4x4 const& model_view
                              , glm::mat4x4 const& projection
                              , glm::mat4x4 const& mvp
                              , glm::vec3 const& camera_pos
                              , glm::vec4 const& cursor_color
                              , WorldRenderParams const& render_settings
                              );

    void drawRampPreview(glm::mat4x4 const& mvp, glm::vec3 const& camera_pos, WorldRenderParams const& render_settings);

    void drawBrushCursorOverlay ( glm::mat4x4 const& mvp
                                , glm::vec3 const& cursor_pos
                                , glm::vec4 const& cursor_color
                                , WorldRenderParams const& render_settings
                                );

    void drawChunkManipulatorSelection ( glm::mat4x4 const& model_view
                                       , glm::mat4x4 const& projection
                                       , WorldRenderParams const& render_settings
                                       );

    void drawSeaLevelPlane ( glm::mat4x4 const& model_view
                           , glm::mat4x4 const& projection
                           , glm::vec3 const& camera_pos
                           , float plane_radius
                           , glm::vec4 const& sea_color
                           );

    void drawSunShadowDepthPass ( glm::vec3 const& camera_pos
                                , glm::vec3 const& sun_dir
                                , float shadow_distance
                                , math::frustum const& frustum
                                , WorldRenderParams const& render_settings
                                , tsl::robin_map<Model*, std::vector<glm::mat4x4>> const& models_to_draw
                                , std::vector<WMOInstance*> const& wmos_to_draw
                                );

    void collectVisibleObjects ( int frame
                             , glm::mat4x4 const& model_view
                             , glm::vec3 const& camera_pos
                             , math::frustum const& frustum
                             , WorldRenderParams const& render_settings
                             , MinimapRenderSettings* minimap_render_settings
                             , tsl::robin_map<Model*, std::vector<glm::mat4x4>>& models_to_draw
                             , std::vector<WMOInstance*>& wmos_to_draw
                             );

    // Terrain→WMO seam blending: terrain base-color lookup (rendered top-down).
    std::unique_ptr<QOpenGLFramebufferObject> _terrain_blend_fbo;
    GLuint _terrain_blend_color_tex = 0;
    glm::vec2 _terrain_blend_origin_xz{};
    float _terrain_blend_inv_size = 0.f;
    float _terrain_blend_world_size = 533.33333f * 2.f; // 2 tiles around camera
    int _terrain_blend_tex_size = 1024;
    glm::vec2 _terrain_blend_last_center_xz{};
    bool _terrain_blend_rebake_pending = false;
    glm::vec2 _terrain_blend_pending_center_xz{};

    std::unique_ptr<OpenGL::program> _mccv_viz_program;
    std::unique_ptr<OpenGL::program> _mccv_crosshair_ndc_program;
    bool _mccv_viz_buffers_ready = false;

    std::unique_ptr<OpenGL::program> _tex_layer_billboard_program;
    GLuint _tex_layer_billboard_atlas = 0;
    bool _tex_layer_billboard_ready = false;

    std::unique_ptr<OpenGL::program> _sound_emitter_billboard_program;
    GLuint _sound_emitter_icon_texture = 0;
    bool _sound_emitter_billboard_ready = false;
  };
}

#endif //NOGGIT_WORLDRENDER_HPP
