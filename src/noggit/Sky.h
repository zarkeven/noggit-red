// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#pragma once
#include <noggit/DBCFile.h>
#include <noggit/ModelInstance.h>
#include <noggit/ContextObject.hpp>
#include <noggit/rendering/Primitives.hpp>
#include <noggit/ModernLightData.hpp>
#include <opengl/scoped.hpp>

#include <array>
#include <memory>
#include <string>
#include <vector>

constexpr int DAY_DURATION = 2880; // Time Values from 0 to 2880 where each number represents a half minute from midnight to midnight

// Map editor clock (half-minutes) onto skybox animation 0. Only for LightSkybox
// FULL_DAY (0x1). Looping skyboxes must use World::animtime or a short clip is
// stretched across 24h and looks frozen while Time is paused.
inline int skybox_animtime_from_tod(int world_time, unsigned int anim_length)
{
  int const tod = ((world_time % DAY_DURATION) + DAY_DURATION) % DAY_DURATION;
  float const day_fraction = static_cast<float>(tod) / static_cast<float>(DAY_DURATION);
  if (anim_length > 1u)
    return static_cast<int>(day_fraction * static_cast<float>(anim_length));
  return static_cast<int>(day_fraction * 86400000.f);
}

// 3.3.5 only
enum SkyColorNames
{
  LIGHT_GLOBAL_DIFFUSE,
  LIGHT_GLOBAL_AMBIENT,
  SKY_COLOR_TOP, // top
  SKY_COLOR_MIDDLE, // middle
  SKY_COLOR_BAND1, // middle to horizon
  SKY_COLOR_BAND2, // above horizon
  SKY_COLOR_SMOG, // horizon/smog
  SKY_FOG_COLOR, // fog and WDL mountains
  SHADOW_OPACITY, // Unknown / unused in 3.3.5 ? This value was moved to ShadowOpacity(17) in the new format
  SUN_COLOR, // sun, specular light, sunrays
  SUN_CLOUD_COLOR, // bigger sun halo
  CLOUD_EMISSIVE_COLOR, // cloud edge
  CLOUD_LAYER1_AMBIENT_COLOR, // cloud body
  CLOUD_LAYER2_AMBIENT_COLOR, // Unknown / unused in 3.3.5 ? This value was ported to Cloud Layer 2 Ambient Color in the new format
  OCEAN_COLOR_LIGHT, // shallow ocean
  OCEAN_COLOR_DARK, // deep ocean
  RIVER_COLOR_LIGHT, // shallow river
  RIVER_COLOR_DARK, // deep river
  NUM_SkyColorNames
};

enum SkyFloatParamsNames
{
  SKY_FOG_DISTANCE,
  SKY_FOG_MULTIPLIER,
  SKY_CELESTIAL_GLOW,
  SKY_CLOUD_DENSITY,
  SKY_UNK_FLOAT_PARAM_4,
  SKY_UNK_FLOAT_PARAM_5,
  NUM_SkyFloatParamsNames
};

enum SkyParamsNames
{
  SKY_PARAM_CLEAR,
  SKY_PARAM_CLEAR_UNDERWATER,
  SKY_PARAM_TORM,
  SKY_PARAM_STORM_UNDERWATER,
  SKY_PARAM_DEATH,
  SKY_PARAM_UNK_1,
  SKY_PARAM_UNK_2,
  SKY_PARAM_UNK_3,
  NUM_SkyParamsNames
};

enum SkyModelSkyBoxFlags
{
  LIGHT_SKYBOX_FULL_DAY = 0x1, // Full day Skybox: animation syncs with time of day (uses animation 0, time of day is just in percentage).
  LIGHT_SKYBOX_COMBINE = 0x2, // Combine Procedural And Skybox : render stars, sun and moons and clouds as well
  LIGHT_SKYBOX_PROCEDURAL_FOG_BLEND = 0x4,
  LIGHT_SKYBOX_FORCE_SUN_SHAFTS = 0x8,
  LIGHT_SKYBOX_DISABLE_SUN_FOG = 0x10, // Disable use Sun Fog Color
};

inline int skybox_playback_animtime(int world_animtime, int world_time, unsigned int anim_length, int skybox_flags)
{
  if (skybox_flags & LIGHT_SKYBOX_FULL_DAY)
    return skybox_animtime_from_tod(world_time, anim_length);
  return world_animtime;
}

namespace OpenGL
{
  struct program;
}

struct OutdoorLightStats
{
  float nightIntensity;
  glm::vec3 dayDir;

  void interpolate(OutdoorLightStats *a, OutdoorLightStats *b, float r);
};

class OutdoorLighting
{
private:
  std::vector<OutdoorLightStats> lightStats;

public:
  OutdoorLighting();

  OutdoorLightStats getLightStats(int time);
};

struct ZoneLight
{
  unsigned int id = 0;
  std::string name;
  unsigned int mapId = 0; // map.dbc
  unsigned int lightId = 0; // light.dbc reference

  std::vector< glm::vec2> points;

  // added in 8.2: the zone only applies between these heights
  float zMin = -64000.0f;
  float zMax = 64000.0f;

  std::array<glm::vec2, 2> _extents; // 2d square corners for fast bounds check before precise polygon intersection check
  // math::aabb_2d extents;

  // Sky* light = nullptr; 
  // std::vector<ZoneLightPoint> points;
};

struct ZoneLightPoint
{
    unsigned int id = 0;
    unsigned int zoneLightId = 0;
    float posX = 0.0f;
    float posY = 0.0f;
    unsigned int pointOrder;
};

struct SkyColor 
{
  glm::vec3 color;
  int time;

  SkyColor(int t, int col);
};

struct SkyFloatParam
{
  SkyFloatParam(int t, float val);

  float value;
  int time;
};

// TODO modern LightData.db
// unified timestamps for float and int data
// old data should fit in it as it does in classic
/*
struct LightData
{
  LightData(int paramId);
  
  unsigned int paramId;
  unsigned int time = 0;
  glm::vec3 colorRows[NUM_SkyColorNames] = {};
  float floatParams[NUM_SkyParamsNames] = {};
};*/

class SkyParam
{
public:
    std::optional<ModelInstance> skybox;
    std::optional<ModelInstance> celestial_skybox;
    int skyboxFlags = 0;

    int Id;

    SkyParam() = default;
    explicit SkyParam(int paramId, Noggit::NoggitRenderContext context);

    //array of 18 vectors(for each color), each vector item is a time/value. There can only be up to 16 vector items
    std::vector<SkyColor> colorRows[NUM_SkyColorNames];
    std::vector<SkyFloatParam> floatParams[NUM_SkyFloatParamsNames];

    std::vector<LightDataKeyframe> light_data_keyframes;
    bool uses_modern_light_data = false;

    [[nodiscard]] bool has_modern_light_data() const { return uses_modern_light_data && !light_data_keyframes.empty(); }
    bool interpolate_light_data(int time, LightDataKeyframe& out) const;
    [[nodiscard]] std::vector<SkyColor> color_row_preview(int color_index) const;

    bool highlight_sky() const;
    float river_shallow_alpha() const;
    float river_deep_alpha() const;
    float ocean_shallow_alpha() const;
    float ocean_deep_alpha() const;
    float glow() const;

    void set_glow(float glow);
    void set_highlight_sky(bool state);
    void set_river_shallow_alpha(float alpha);
    void set_river_deep_alpha(float alpha);
    void set_ocean_shallow_alpha(float alpha);
    void set_ocean_deep_alpha(float alpha);

    // always save them for now
    // later we can have a system to only save modified dbcs
    bool _need_save = true;
    bool _colors_need_save = true;
    bool _floats_need_save = true;
    bool _is_new_param_record = false;

private: 
    // most common settings
    bool _highlight_sky = false;
    float _river_shallow_alpha = 0.5f;
    float _river_deep_alpha = 1.0f;
    float _ocean_shallow_alpha = 0.75f;
    float _ocean_deep_alpha = 1.0f;
    float _glow = 0.5f;
    // int _cloud_type = 0; // always 0 in 3.3.5

    Noggit::NoggitRenderContext _context;
};

class Sky 
{
private:
  mutable SkyParam* cachedCurrentParam = nullptr;

public:
  // std::optional<ModelInstance> skybox;
  int Id;
  glm::vec3 pos = glm::vec3(0, 0, 0);
  float r1 = 0.f, r2 = 0.f;
  std::string name;

  explicit Sky(DBCFile::Iterator data, Noggit::NoggitRenderContext context);
  explicit Sky(ModernLightRecord const& data, Noggit::NoggitRenderContext context);

  int getId() const;;

  // std::unique_ptr<SkyParam> skyParams[NUM_SkyParamsNames];
  unsigned int skyParams[NUM_SkyParamsNames];
  int curr_sky_param = SKY_PARAM_CLEAR;


  std::optional<SkyParam*> getParam(int param_index) const;
  std::optional<SkyParam*> getCurrentParam() const;;


  glm::vec3 colorFor(int r, int t) const;
  float floatParamFor(int r, int t) const;
  bool lightDataFor(int time, LightDataKeyframe& out) const;

  float weight = 0.0f;
  bool global = false;
  bool zone_light = false;

  bool is_new_record = false;

  bool operator<(const Sky& s) const;

  bool selected() const;

  void save_to_dbc();

private:
  bool _selected;

  int mapId; // just for saving...

  Noggit::NoggitRenderContext _context;
};

class Skies 
{
private:
  void loadZoneLights(int map_id);
  void apply_light_data_fog(LightDataKeyframe const& kf);
  void blend_light_data_fog(LightDataKeyframe const& kf, float weight, float weight_remain);

  //! Snapshot of blended outdoor atmosphere (fog + colors + water alphas).
  struct AtmosState
  {
    std::array<glm::vec3, NUM_SkyColorNames> color_set{};
    float river_shallow_alpha = 0.5f;
    float river_deep_alpha = 1.0f;
    float ocean_shallow_alpha = 0.75f;
    float ocean_deep_alpha = 1.0f;
    float glow = 0.5f;
    float fog_distance = 6500.0f;
    float fog_multiplier = 0.1f;
    float light_fog_scaler = 0.1f;
    bool has_distance_fog = true;
    float celestial_glow = 1.0f;
    float cloud_density = 1.0f;
    float unknown_float_param4 = 1.0f;
    float unknown_float_param5 = 1.0f;
    float fog_density = 0.f;
    glm::vec3 end_fog_color{0.f};
    float end_fog_color_distance = 0.f;
    glm::vec3 sun_fog_color{0.f};
    float sun_fog_strength = 1.f;
    bool disable_sun_fog = false;
    glm::vec3 fog_height_color{0.f};
    float fog_height = 0.f;
    float fog_height_scaler = 0.f;
    float fog_height_density = 0.f;
    float fog_z_scalar = 0.f;
    float main_fog_start = 0.f;
    float main_fog_end = 0.f;
    float fog_start_offset = 0.f;
    float fog_height_coeff[4]{};
    float main_fog_coeff[4]{};
    float fog_rate = 1.5f;
  };

  void apply_atmos_state(AtmosState const& s);
  void capture_atmos_state(AtmosState& out) const;
  static void mix_atmos_state(AtmosState& io, AtmosState const& target, float t);
  static bool atmos_state_near(AtmosState const& a, AtmosState const& b);

  int numSkies = 0;
  int cs = -1;
  ModelInstance stars;

  bool _force_update = true;
  int _last_time = -1;
  glm::vec3 _last_pos;
  float _last_animtime_ms = -1.f;
  float _last_recalc_animtime_ms = -1.f;
  bool _atmos_initialized = false;
  bool _atmos_blending = false;
  AtmosState _atmos_target{};
  AtmosState _atmos_from{};
  int _closest_light_id = -1;
  float _atmos_blend_elapsed = 0.f;
  float _atmos_blend_duration = 3.f;
  float _camera_speed_yds = 0.f;

  // active render settings after blending between active lights
  // Look at Sky for individual light settings

  float _river_shallow_alpha = 0.5f;
  float _river_deep_alpha = 1.0f;
  float _ocean_shallow_alpha = 0.75f;
  float _ocean_deep_alpha = 1.0f;
  float _glow = 0.5f;
  // bool _highlight_sky = false; // since it's a bool and it can't be blended, just get from highest prio sky

  float _fog_rate = 1.5f;

  // float params
  float _fog_distance = 6500.0f;
  float _fog_multiplier = 0.1f;
  //! LightData FogScaler, clamped. FogEnd==0 still ramps to the far clip.
  float _light_fog_scaler = 0.1f;
  //! Classic distance fog is always on for modern lights (FogEnd==0 uses a clip-sized end).
  bool _has_distance_fog = true;
  float _celestial_glow = 1.0f;
  float _cloud_density = 1.0f;
  float _unknown_float_param4 = 1.0f;
  float _unknown_float_param5 = 1.0f;

  float _fog_density = 0.f;
  glm::vec3 _end_fog_color{0.f};
  float _end_fog_color_distance = 0.f;
  glm::vec3 _sun_fog_color{0.f};
  float _sun_fog_strength = 1.f;
  bool _disable_sun_fog = false;
  glm::vec3 _fog_height_color{0.f};
  float _fog_height = 0.f;
  float _fog_height_scaler = 0.f;
  float _fog_height_density = 0.f;
  float _fog_z_scalar = 0.f;
  float _main_fog_start = 0.f;
  float _main_fog_end = 0.f;
  float _fog_start_offset = 0.f;
  float _fog_height_coeff[4]{};
  float _main_fog_coeff[4]{};

public:
  // Light Zones
  // hardcoded in the client in 3.3.5, they were moved to a DBC in 4.0
  std::vector<ZoneLight> zoneLightsWotlk;
  // std::unordered_map<int, std::vector<ZoneLightPoint>> zoneLightPoints; // grouped by zoneLightId. <zoneLightId, points>
  // std::vector<ZoneLightPoint> zoneLightPoints = {
  //     {300, 60, 4215.8745f, 3269.2654f, 1},
  // };
  bool using_fallback_global = false; // if map doesn't have a global

  SkyParamsNames active_param;

  std::vector<Sky> skies;
  std::array<glm::vec3, NUM_SkyColorNames> color_set = { glm::vec3(1.f, 1.f, 1.f) };
  Sky* findSkyById(int sky_id);

  explicit Skies(unsigned int mapid, Noggit::NoggitRenderContext context);

  Sky* createNewSky(Sky* old_sky, unsigned int new_id, glm::vec3& pos);

  Sky* findSkyWeights(glm::vec3 pos);

  Sky* findClosestSkyByWeight();
  Sky* findClosestSkyByDistance(glm::vec3 pos);

  void setCurrentParam(int param_id);
  //! \param animtime_ms World::animtime (milliseconds) for temporal fog/light easing.
  bool update_sky_colors(glm::vec3 pos, int time, bool global_only, float animtime_ms = 0.f);
  //! Diagnostic: log the resolved fog state for this recalc.
  void dump_fog_state(int time, glm::vec3 const& pos) const;

  bool draw ( glm::mat4x4 const& model_view
            , glm::mat4x4 const& projection
            , glm::vec3 const& camera_pos
            , OpenGL::Scoped::use_program& m2_shader
            , math::frustum const& frustum
            , const float& cull_distance
            , int animtime
            , int time
            /*, bool draw_particles*/
            , bool draw_skybox
            , OutdoorLightStats const& light_stats
            , bool draw_fog = true
            , OpenGL::program* particles_program = nullptr
            , OpenGL::program* ribbons_program = nullptr
            );

  void drawLightingSpheres (glm::mat4x4 const& model_view
                          , glm::mat4x4 const& projection
                          , glm::vec3 const& camera_pos
                          , math::frustum const& frustum
                          , const float& cull_distance
                          );

  void drawLightingSphereHandles (glm::mat4x4 const& model_view
                                , glm::mat4x4 const& projection
                                , glm::vec3 const& camera_pos
                                , math::frustum const& frustum
                                , const float& cull_distance
                                , bool draw_spheres
  );


  bool hasSkies() const;

  float river_shallow_alpha() const;
  float river_deep_alpha() const;
  float ocean_shallow_alpha() const;
  float ocean_deep_alpha() const;

  float fog_distance_end() const;
  float fog_distance_start() const;
  float fog_distance_multiplier() const;
  bool has_distance_fog() const;
  //! FogStart/FogEnd written to the lighting UBO from LightData FogEnd/FogScaler.
  //! FogEnd==0 still uses the camera far clip (wowdev CalcColors).
  void shading_fog_range(bool draw_fog, float view_distance, float& start, float& end) const;
  float light_fog_scaler() const;

  float celestial_glow() const;
  float cloud_density() const;
  float unknown_float_param4() const;
  float unknown_float_param5() const;

  float glow() const;

  float fogRate() const;
  glm::vec3 atmosphere_fog_color() const;
  float atmosphere_sky_amount() const;
  float fog_density() const;
  glm::vec3 end_fog_color() const;
  float end_fog_color_distance() const;
  glm::vec3 sun_fog_color() const;
  float sun_fog_strength() const;
  bool sun_fog_enabled() const;
  glm::vec3 fog_height_color() const;
  float fog_height() const;
  float fog_height_scaler() const;
  float fog_height_density() const;
  float fog_z_scalar() const;
  std::array<float, 4> fog_height_coeff() const;
  std::array<float, 4> main_fog_coeff() const;

  void unload();

  void force_update();

private:
  bool _uploaded = false;
  bool _need_color_buffer_update = true;
  bool _need_vao_update = true;

  int _indices_count;

  void upload();
  void update_color_buffer();
  void update_vao(OpenGL::Scoped::use_program& shader);

  OpenGL::Scoped::deferred_upload_vertex_arrays<1> _vertex_array;
  GLuint const& _vao = _vertex_array[0];
  OpenGL::Scoped::deferred_upload_buffers<3> _buffers;
  GLuint const& _vertices_vbo = _buffers[0];
  GLuint const& _colors_vbo = _buffers[1];
  GLuint const& _indices_vbo = _buffers[2];

  std::unique_ptr<OpenGL::program> _program;

  Noggit::NoggitRenderContext _context;

  Noggit::Rendering::Primitives::Sphere _sphere_render;
};
