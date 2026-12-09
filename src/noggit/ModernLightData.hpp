// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#pragma once

#include <glm/vec3.hpp>

#include <array>
#include <string>
#include <vector>

//! Must match NUM_SkyColorNames in Sky.h
inline constexpr int kModernLightColorCount = 18;
inline constexpr int kModernSkyParamCount = 8;

//! One LightData row: the colors and fog values of a LightParams timeline at `time`.
//! `id` is the source record id so edits can be written back to the right row.
struct LightDataKeyframe
{
  int id = 0;
  int time = 0;
  std::array<glm::vec3, kModernLightColorCount> colors{};
  float fog_end = 0.f;
  float fog_scaler = 0.1f;
  float fog_density = 0.f;
  float fog_height = 0.f;
  float fog_height_scaler = 0.f;
  float fog_height_density = 0.f;
  float fog_z_scalar = 0.f;
  float main_fog_start = 0.f;
  float main_fog_end = 0.f;
  float fog_start_offset = 0.f;
  glm::vec3 end_fog_color{0.f};
  float end_fog_color_distance = 0.f;
  glm::vec3 sun_fog_color{0.f};
  float sun_fog_strength = 1.f;
  float sun_fog_angle = 1.f;
  glm::vec3 fog_height_color{0.f};
  glm::vec3 end_fog_height_color{0.f};
  float fog_height_coeff[4]{};
  float main_fog_coeff[4]{};
  float height_density_fog_coeff[4]{};
  float cloud_density = 1.f;
};

struct ModernLightParamRecord
{
  int id = 0;
  bool highlight_sky = false;
  float river_shallow_alpha = 0.5f;
  float river_deep_alpha = 1.f;
  float ocean_shallow_alpha = 0.75f;
  float ocean_deep_alpha = 1.f;
  float glow = 0.5f;
  int skybox_id = 0;
  int skybox_flags = 0;
  int cloud_type_id = 0;
  int ssao_settings_id = 0;
  std::vector<LightDataKeyframe> keyframes;
};

struct ModernLightRecord
{
  int id = 0;
  int map_id = 0;
  //! Client-space position, derived from `game_coords`.
  glm::vec3 pos{0.f};
  //! Raw Light.db2 GameCoords, kept for global-light detection and for editing in the
  //! space the table actually stores.
  glm::vec3 game_coords{0.f};
  float r1 = 0.f;
  float r2 = 0.f;
  //! A light at the origin with no falloff covers the whole map instead of a sphere.
  bool global = false;
  unsigned int sky_params[kModernSkyParamCount]{};
};

struct ModernLightSkyboxRecord
{
  int id = 0;
  std::string name;
  int flags = 0;
  int file_data_id = 0;
  int celestial_file_data_id = 0;
};
