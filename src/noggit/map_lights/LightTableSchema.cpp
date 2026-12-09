// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/map_lights/LightTableSchema.hpp>

#include <noggit/Sky.h>
#include <math/coordinates.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace
{
  using namespace Noggit::LightTables;

  //! LightData color columns in `SkyColorNames` order.
  constexpr std::array<char const*, NUM_SkyColorNames> kColorColumns
  {
    "DirectColor",              // LIGHT_GLOBAL_DIFFUSE
    "AmbientColor",             // LIGHT_GLOBAL_AMBIENT
    "SkyTopColor",              // SKY_COLOR_TOP
    "SkyMiddleColor",           // SKY_COLOR_MIDDLE
    "SkyBand1Color",            // SKY_COLOR_BAND1
    "SkyBand2Color",            // SKY_COLOR_BAND2
    "SkySmogColor",             // SKY_COLOR_SMOG
    "SkyFogColor",              // SKY_FOG_COLOR
    "ShadowOpacity",            // SHADOW_OPACITY
    "SunColor",                 // SUN_COLOR
    "CloudSunColor",            // SUN_CLOUD_COLOR
    "CloudEmissiveColor",       // CLOUD_EMISSIVE_COLOR
    "CloudLayer1AmbientColor",  // CLOUD_LAYER1_AMBIENT_COLOR
    "CloudLayer2AmbientColor",  // CLOUD_LAYER2_AMBIENT_COLOR
    "OceanCloseColor",          // OCEAN_COLOR_LIGHT
    "OceanFarColor",            // OCEAN_COLOR_DARK
    "RiverCloseColor",          // RIVER_COLOR_LIGHT
    "RiverFarColor",            // RIVER_COLOR_DARK
  };

  static_assert(kModernLightColorCount == NUM_SkyColorNames
              , "LightDataKeyframe::colors must stay in sync with SkyColorNames");

  int record_id_of(FieldSource const& source, int record_id)
  {
    return record_id != 0 ? record_id : source.get_int(columns::id, 0);
  }

  void read_coeff_array(FieldSource const& source, char const* column, float (&out)[4])
  {
    for (std::size_t i = 0; i < 4; ++i)
      out[i] = source.get_float_at(column, i, 0.f);
  }
}

namespace Noggit::LightTables
{
  char const* csv_field_alias(char const* column)
  {
    if (!column)
      return nullptr;
    if (std::strcmp(column, columns::fog_z_scalar) == 0)
      return "Field_9_0_1_33978_026";
    if (std::strcmp(column, columns::main_fog_start_dist) == 0)
      return "Field_9_1_0_38312_027";
    if (std::strcmp(column, columns::main_fog_end_dist) == 0)
      return "Field_9_1_0_38312_028";
    if (std::strcmp(column, columns::fog_start_offset) == 0)
      return "Field_9_1_0_38312_037";
    if (std::strcmp(column, columns::end_fog_height_color) == 0)
      return "Field_9_1_0_38312_041";
    if (std::strcmp(column, columns::height_density_fog_coeff) == 0)
      return "Field_9_1_0_38312_044";
    return nullptr;
  }

  char const* color_column(int sky_color_name)
  {
    if (sky_color_name < 0 || sky_color_name >= static_cast<int>(kColorColumns.size()))
      return nullptr;
    return kColorColumns[static_cast<std::size_t>(sky_color_name)];
  }

  glm::vec3 color_from_packed(int packed)
  {
    auto const value = static_cast<unsigned int>(packed);
    return glm::vec3(((value >> 16) & 0xff) / 255.f
                   , ((value >> 8) & 0xff) / 255.f
                   , (value & 0xff) / 255.f);
  }

  int color_to_packed(glm::vec3 const& color)
  {
    auto channel = [](float v) -> unsigned int
    {
      return static_cast<unsigned int>(std::lround(std::clamp(v, 0.f, 1.f) * 255.f)) & 0xffu;
    };

    return static_cast<int>(channel(color.b) | (channel(color.g) << 8) | (channel(color.r) << 16));
  }

  LightDataKeyframe read_keyframe(FieldSource const& source, int record_id)
  {
    LightDataKeyframe kf;
    kf.id = record_id_of(source, record_id);
    kf.time = source.get_int(columns::time, 0);

    for (int i = 0; i < NUM_SkyColorNames; ++i)
    {
      if (char const* column = color_column(i))
        kf.colors[i] = color_from_packed(source.get_int(column, 0));
    }

    kf.fog_end = source.get_float(columns::fog_end, 0.f);
    kf.fog_scaler = source.get_float(columns::fog_scaler, 0.1f);
    kf.fog_density = source.get_float(columns::fog_density, 0.f);
    kf.fog_height = source.get_float(columns::fog_height, 0.f);
    kf.fog_height_scaler = source.get_float(columns::fog_height_scaler, 0.f);
    kf.fog_height_density = source.get_float(columns::fog_height_density, 0.f);
    kf.fog_z_scalar = source.get_float(columns::fog_z_scalar, 0.f);
    kf.main_fog_start = source.get_float(columns::main_fog_start_dist, 0.f);
    kf.main_fog_end = source.get_float(columns::main_fog_end_dist, 0.f);
    kf.fog_start_offset = source.get_float(columns::fog_start_offset, 0.f);
    kf.end_fog_color = color_from_packed(source.get_int(columns::end_fog_color, 0));
    kf.end_fog_color_distance = source.get_float(columns::end_fog_color_distance, 0.f);
    kf.sun_fog_color = color_from_packed(source.get_int(columns::sun_fog_color, 0));
    kf.sun_fog_strength = source.get_float(columns::sun_fog_strength, 1.f);
    kf.sun_fog_angle = source.get_float(columns::sun_fog_angle, 1.f);
    kf.fog_height_color = color_from_packed(source.get_int(columns::fog_height_color, 0));
    kf.end_fog_height_color = color_from_packed(source.get_int(columns::end_fog_height_color, 0));
    read_coeff_array(source, columns::fog_height_coefficients, kf.fog_height_coeff);
    read_coeff_array(source, columns::main_fog_coefficients, kf.main_fog_coeff);
    read_coeff_array(source, columns::height_density_fog_coeff, kf.height_density_fog_coeff);
    kf.cloud_density = source.get_float(columns::cloud_density, 1.f);

    return kf;
  }

  ModernLightParamRecord read_param(FieldSource const& source, int record_id)
  {
    ModernLightParamRecord rec;
    rec.id = record_id_of(source, record_id);
    rec.highlight_sky = source.get_int(columns::highlight_sky, 0) != 0;
    rec.river_shallow_alpha = source.get_float(columns::water_shallow_alpha, 0.5f);
    rec.river_deep_alpha = source.get_float(columns::water_deep_alpha, 1.f);
    rec.ocean_shallow_alpha = source.get_float(columns::ocean_shallow_alpha, 0.75f);
    rec.ocean_deep_alpha = source.get_float(columns::ocean_deep_alpha, 1.f);
    rec.glow = source.get_float(columns::glow, 0.5f);
    rec.skybox_id = source.get_int(columns::light_skybox_id, 0);
    rec.skybox_flags = source.get_int(columns::flags, 0);
    rec.cloud_type_id = source.get_int(columns::cloud_type_id, 0);
    rec.ssao_settings_id = source.get_int(columns::ssao_settings_id, 0);
    return rec;
  }

  ModernLightSkyboxRecord read_skybox(FieldSource const& source, int record_id)
  {
    ModernLightSkyboxRecord rec;
    rec.id = record_id_of(source, record_id);
    rec.name = source.get_string(columns::name);
    rec.flags = source.get_int(columns::flags, 0);
    rec.file_data_id = source.get_int(columns::skybox_file_data_id, 0);
    rec.celestial_file_data_id = source.get_int(columns::celestial_skybox_file_data_id, 0);
    return rec;
  }

  ModernLightRecord read_light(FieldSource const& source, int record_id)
  {
    ModernLightRecord rec;
    rec.id = record_id_of(source, record_id);
    rec.map_id = source.get_int(columns::continent_id, 0);

    // GameCoords are yard-scale server/GPS coordinates, not classic Light.dbc's *36
    // fixed point: scaling them bunched every sky light around the world origin.
    rec.game_coords = glm::vec3(source.get_float_at(columns::game_coords, 0, 0.f)
                              , source.get_float_at(columns::game_coords, 1, 0.f)
                              , source.get_float_at(columns::game_coords, 2, 0.f));
    rec.pos = math::to_client(rec.game_coords.x, rec.game_coords.y, rec.game_coords.z);

    rec.r1 = source.get_float(columns::game_falloff_start, 0.f);
    rec.r2 = source.get_float(columns::game_falloff_end, 0.f);

    // The client treats a light sitting at the map origin with no falloff radius as the
    // map-wide default rather than a sphere, which is how every retail map ships its
    // base lighting (wowdev Light.db2 notes).
    rec.global = rec.game_coords == glm::vec3(0.f) && rec.r1 == 0.f && rec.r2 == 0.f;

    for (int p = 0; p < kModernSkyParamCount; ++p)
      rec.sky_params[p] = static_cast<unsigned>(source.get_int_at(columns::light_params_id, p, 0));

    return rec;
  }
}
