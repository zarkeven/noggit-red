// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <QtGui/QOpenGLContext>
#include <glm/mat4x4.hpp>
#include <cstdint>
#include <array>

namespace OpenGL
{
  typedef GLuint light;

  enum ubo_targets
  {
    MVP,
    LIGHTING,
    TERRAIN_OVERLAYS,
    CHUNK_INSTANCE_DATA,
    CHUNK_LIQUID_INSTANCE_INDEX,
    POINT_LIGHTS,
    MODERN_FOG
  };

  static constexpr int kMaxGpuVolumetricFogs = 8;

  struct ModernFogUniformBlock
  {
    //! meta.x: modern atmos enabled, meta.y: VFOG count,
    //! meta.z: classic distance fog active (FogEnd!=0), meta.w: sun fog enabled
    glm::ivec4 meta = { 0, 0, 0, 0 };
    //! x: FogDensity (unused for shading; wowdev obsolete), y: EndFogColorDistance,
    //! z: FogHeight, w: FogHeightScaler
    glm::vec4 fog_density_end_height = {};
    glm::vec4 end_fog_color = {};
    glm::vec4 fog_height_color_density = {};
    //! LightData FogHeightCoefficients[4]
    glm::vec4 height_coeff_01 = {};
    //! LightData MainFogCoefficients[4]
    glm::vec4 height_coeff_23 = {};
    //! xyz SunFogColor, w SunFogStrength
    glm::vec4 sun_fog_color_strength = {};
    //! x: LightData FogScaler, y: FogZScalar, zw unused
    glm::vec4 glow_pad = {};
    //! .xyz world position (client Y-up), .w max radius (culling / fallback)
    glm::vec4 vfog_pos_radius[kMaxGpuVolumetricFogs] = {};
    //! .xyz color, .w opacity (0–1); shaders convert to density via mean radius
    glm::vec4 vfog_color_intensity[kMaxGpuVolumetricFogs] = {};
    //! .xyz ellipsoid radii in server axes (wowlib fog-start radii), .w unused
    glm::vec4 vfog_radius_xyz[kMaxGpuVolumetricFogs] = {};
    //! VFOG rotation quaternion (xyzw, server space) — paired with server-axis radii
    glm::vec4 vfog_rotation[kMaxGpuVolumetricFogs] = {};
  };

  struct MVPUniformBlock
  {
  	glm::mat4x4 model_view;
    glm::mat4x4 projection;
  };

  struct LightingUniformBlock
  {
    glm::vec4 DiffuseColor_FogStart;
    glm::vec4 AmbientColor_FogEnd;
    glm::vec4 FogColor_FogOn;
    glm::vec4 LightDir_FogRate;
    glm::vec4 OceanColorLight;
    glm::vec4 OceanColorDark;
    glm::vec4 RiverColorLight;
    glm::vec4 RiverColorDark;
  };

  //! Must match point_lights UBO in terrain_frag / m2_frag / wmo_frag (std140).
  //! NVIDIA unrolls `for (i < meta.x)` to this array length, so keep it modest
  //! (256 made every lit pixel pay for hundreds of lights).
  static constexpr int kMaxGpuPointLights = 32;
  //! Lights actually shaded per fragment (must match the GLSL loop bound).
  static constexpr int kMaxShadedPointLights = kMaxGpuPointLights;

  struct PointLightsUniformBlock
  {
    // meta.x: count, meta.y: enabled (0/1)
    glm::ivec4 meta = { 0, 0, 0, 0 };

    // position_radius[i].xyz: world position, .w: attenuation_end
    glm::vec4 position_radius[kMaxGpuPointLights] = {};

    // color_intensity[i].xyz: RGB (0..1), .w: intensity
    glm::vec4 color_intensity[kMaxGpuPointLights] = {};

    // attenuation[i].x: attenuation_start, .y: attenuation_end
    glm::vec4 attenuation[kMaxGpuPointLights] = {};

    // Spot / point cookie: xyz = normalized forward (from light), w = cos(inner_angle).
    glm::vec4 spot_dir_cos_inner[kMaxGpuPointLights] = {};
    // x: cos(outer_angle), y: 1 = spot, 0 = point, zw unused.
    glm::vec4 spot_cos_outer_kind[kMaxGpuPointLights] = {};

    // cookie_layer[i].x: LightCookieAtlas layer (0 = none / white).
    glm::vec4 cookie_layer[kMaxGpuPointLights] = {};
    // cookie_quat[i]: xyzw orientation (glm::quat_cast of eulerAngleXYZ).
    glm::vec4 cookie_quat[kMaxGpuPointLights] = {};
  };

  struct TerrainParamsUniformBlock
  {
    int draw_shadows = false;
    int draw_lines = false;
    int draw_hole_lines = false;
    int draw_areaid_overlay = false;
    int draw_terrain_height_contour = false;
    int draw_wireframe = false;
    int wireframe_type;
    float wireframe_radius;
    float wireframe_width;
    int draw_impass_overlay = false;
    int draw_paintability_overlay = false;
    int draw_selection_overlay = false;
    glm::vec4 wireframe_color;
    int draw_impassible_climb = false;
    int climb_use_output_angle = false;
    int climb_use_smooth_interpolation = false;
    /// Steepest slope a player can walk, in radians (acos of the normal's Y).
    /// Blizzard confirmed 47 degrees at BlizzCon. The climb slider is milliradians;
    /// 820 is the closest step (46.98 degrees, shown as 47).
    float climb_value = 47.f * 3.14159265358979323846f / 180.f;
    int draw_vertex_color = true;
    int draw_tileset = true;
    int draw_groundeffectid_overlay = false;
    int draw_groundeffect_layerid_overlay = false;
    int draw_noeffectdoodad_overlay = false;
    int draw_only_normals = false;
    int point_normals_up = false;
    /// WoW sea surface height (world Y = 0); clip-plane pass reads this (not painted in terrain_frag).
    int draw_sea_level_plane = false;
  };

  struct ChunkInstanceDataUniformBlock
  {
    int ChunkTextureSamplers[4];
    int ChunkTextureArrayIDs[4];
    int ChunkHoles_DrawImpass_TexLayerCount_CantPaint[4];
    int ChunkTexDoAnim[4];
    int ChunkTexAnimSpeed[4];
    int AreaIDColor_Pad2_DrawSelection[4];
    int ChunkXZ_TileXZ[4];
    int ChunkTexAnimDir[4];

    // Mists Heightmapping
    int ChunkHeightTextureSamplers[4];
    int ChunkTextureUVScale[4];
    float ChunkTextureHeightScale[4];
    float ChunkTextureHeightOffset[4];

    float ChunkGroundEffectColor[4];
    int ChunkDoodadsEnabled2_ChunksLayerEnabled2[4];
  };

  struct LiquidChunkInstanceDataUniformBlock
  {
    unsigned texture_array;
    unsigned type;
    float xbase;
    float zbase;
    float anim_u;
    float anim_v;
    unsigned subchunks_1;
    unsigned subchunks_2;
    unsigned n_texture_frames;
    unsigned overlay_array;
    unsigned overlay_frames;
    unsigned color0;
    // bit 0: .ba is MH2O UVMapEntry (u16/8). Else .a is vertex foam and UV is grid/4.
    unsigned vertex_flags;
    unsigned _pad5;
    unsigned _pad6;
    unsigned _pad7;
  };

  //! No M2BLEND value: the cached blend mode describes no applied GL state, so the
  //! next pass must re-issue glEnable/glBlendFunc instead of trusting the cache.
  inline constexpr std::uint16_t m2_blend_state_unknown = 0xFFFFu;

  struct M2RenderState
  {
    std::uint16_t blend = m2_blend_state_unknown;
    bool backface_cull = true;
    bool z_buffered = false;
    bool depth_test = true;
    bool unfogged = false;
    bool unlit = false;
    //! Keep `unfogged` for every pass (skyboxes). Per-batch M2 flags would otherwise
    //! re-enable fog on a dome that is scaled far from the camera.
    bool force_unfogged = false;
    //! Alpha batches write depth (so water can occlude hanging kelp / grass).
    bool force_alpha_depth_write = false;
    //! Four layers, matching ModelRenderPass::max_layers: the crossfade combiners bind
    //! up to four textures for one batch.
    std::array<GLuint, 4> tex_arrays;
    std::array<GLuint, 4> tex_indices;
    std::array<GLint, 4> tex_unit_lookups;
    GLint pixel_shader = 0;
    //! -1 so the first pass always uploads it.
    GLint edge_fade = -1;

  };


}
