// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#pragma once

#include <noggit/ModernLightData.hpp>

#include <glm/vec3.hpp>

#include <cstddef>
#include <string>

namespace Noggit::LightTables
{
  //! WoWDBDefs table names of the modern light tables.
  namespace tables
  {
    inline constexpr char const* light = "Light";
    inline constexpr char const* light_params = "LightParams";
    inline constexpr char const* light_data = "LightData";
    inline constexpr char const* light_skybox = "LightSkybox";
    inline constexpr char const* zone_light = "ZoneLight";
    inline constexpr char const* zone_light_point = "ZoneLightPoint";
  }

  //! Column names, shared by every consumer of the light tables so reading and
  //! (future) writing cannot drift apart.
  namespace columns
  {
    // Light
    inline constexpr char const* id = "ID";
    inline constexpr char const* continent_id = "ContinentID";
    inline constexpr char const* game_coords = "GameCoords";
    inline constexpr char const* game_falloff_start = "GameFalloffStart";
    inline constexpr char const* game_falloff_end = "GameFalloffEnd";
    inline constexpr char const* light_params_id = "LightParamsID";

    // LightParams
    inline constexpr char const* highlight_sky = "HighlightSky";
    inline constexpr char const* light_skybox_id = "LightSkyboxID";
    inline constexpr char const* glow = "Glow";
    inline constexpr char const* water_shallow_alpha = "WaterShallowAlpha";
    inline constexpr char const* water_deep_alpha = "WaterDeepAlpha";
    inline constexpr char const* ocean_shallow_alpha = "OceanShallowAlpha";
    inline constexpr char const* ocean_deep_alpha = "OceanDeepAlpha";
    inline constexpr char const* flags = "Flags";
    inline constexpr char const* cloud_type_id = "CloudTypeID";
    inline constexpr char const* ssao_settings_id = "SsaoSettingsID";

    // LightSkybox
    inline constexpr char const* name = "Name";
    inline constexpr char const* skybox_file_data_id = "SkyboxFileDataID";
    inline constexpr char const* celestial_skybox_file_data_id = "CelestialSkyboxFileDataID";

    // LightData
    inline constexpr char const* light_param_id = "LightParamID";
    inline constexpr char const* time = "Time";
    inline constexpr char const* fog_end = "FogEnd";
    inline constexpr char const* fog_scaler = "FogScaler";
    inline constexpr char const* fog_density = "FogDensity";
    inline constexpr char const* fog_height = "FogHeight";
    inline constexpr char const* fog_height_scaler = "FogHeightScaler";
    inline constexpr char const* fog_height_density = "FogHeightDensity";
    inline constexpr char const* fog_z_scalar = "FogZScalar";
    inline constexpr char const* main_fog_start_dist = "MainFogStartDist";
    inline constexpr char const* main_fog_end_dist = "MainFogEndDist";
    inline constexpr char const* fog_start_offset = "FogStartOffset";
    inline constexpr char const* end_fog_color = "EndFogColor";
    inline constexpr char const* end_fog_color_distance = "EndFogColorDistance";
    inline constexpr char const* sun_fog_color = "SunFogColor";
    inline constexpr char const* sun_fog_strength = "SunFogStrength";
    inline constexpr char const* sun_fog_angle = "SunFogAngle";
    inline constexpr char const* fog_height_color = "FogHeightColor";
    inline constexpr char const* end_fog_height_color = "EndFogHeightColor";
    inline constexpr char const* fog_height_coefficients = "FogHeightCoefficients";
    inline constexpr char const* main_fog_coefficients = "MainFogCoefficients";
    inline constexpr char const* height_density_fog_coeff = "HeightDensityFogCoeff";
    inline constexpr char const* cloud_density = "CloudDensity";

    // ZoneLight / ZoneLightPoint
    inline constexpr char const* map_id = "MapID";
    inline constexpr char const* light_id = "LightID";
    inline constexpr char const* z_min = "Zmin";
    inline constexpr char const* z_max = "Zmax";
    inline constexpr char const* zone_light_id = "ZoneLightID";
    inline constexpr char const* pos = "Pos";
    inline constexpr char const* point_order = "PointOrder";
  }

  //! LightData column holding the color for a `SkyColorNames` slot, or nullptr when
  //! the modern tables have no column for it.
  [[nodiscard]] char const* color_column(int sky_color_name);

  //! LightData color integers are wowlib `CImVector` as uint32: memory order
  //! b,g,r,a so the packed value is 0xAARRGGBB (low byte blue). Same as
  //! `SkyColor` and WMO `colorFromInt`. Treating the low byte as red swapped
  //! noon SkyFogColor from cool blue into orange.
  [[nodiscard]] glm::vec3 color_from_packed(int packed);
  [[nodiscard]] int color_to_packed(glm::vec3 const& color);

  //! Field access decoupled from storage. Client DB2 rows, the bundled CSV tables and
  //! (later) editor buffers implement this, so `read_*` below stays the one place that
  //! maps table columns onto Noggit's light records.
  class FieldSource
  {
  public:
    virtual ~FieldSource() = default;

    [[nodiscard]] virtual bool has(char const* column) const = 0;
    [[nodiscard]] virtual int get_int(char const* column, int fallback) const = 0;
    [[nodiscard]] virtual float get_float(char const* column, float fallback) const = 0;
    [[nodiscard]] virtual std::string get_string(char const* column) const = 0;
    [[nodiscard]] virtual int get_int_at(char const* column, std::size_t index, int fallback) const = 0;
    [[nodiscard]] virtual float get_float_at(char const* column, std::size_t index, float fallback) const = 0;
  };

  //! Bundled LightData.csv still uses 9.x `Field_*` names for columns WoWDBDefs renamed.
  //! Returns that CSV header, or nullptr when the DB2 name is already the CSV name.
  [[nodiscard]] char const* csv_field_alias(char const* column);

  //! `record_id` is the table's record id, which sparse/non-inline layouts keep outside
  //! the row payload; pass 0 to read it from the `ID` column instead.
  [[nodiscard]] LightDataKeyframe read_keyframe(FieldSource const& source, int record_id = 0);
  [[nodiscard]] ModernLightParamRecord read_param(FieldSource const& source, int record_id = 0);
  [[nodiscard]] ModernLightSkyboxRecord read_skybox(FieldSource const& source, int record_id = 0);
  [[nodiscard]] ModernLightRecord read_light(FieldSource const& source, int record_id = 0);
}
