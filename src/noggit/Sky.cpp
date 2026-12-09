// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/DBC.h>
#include <noggit/Log.h>
#include <noggit/MapHeaders.h>
#include <noggit/ModernLightTables.hpp>
#include <noggit/Model.h> // Model
#include <noggit/ModelManager.h> // ModelManager
#include <noggit/Sky.h>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/application/Configuration/NoggitApplicationConfiguration.hpp>
#include <opengl/shader.hpp>
#include <glm/glm.hpp>
#include <noggit/project/CurrentProject.hpp>
#include <math/trig.hpp>
#include <math/bounding_box.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <mutex>
#include <string>
#include <array>
#include <unordered_map>
#include <QtCore/QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <QStringList>

const float skymul = 36.0f;

namespace
{
  bool usable_fog_rgb(glm::vec3 const& c)
  {
    return std::max(c.x, std::max(c.y, c.z)) > 0.05f;
  }

  Sky* closest_local_sky(std::vector<Sky>& skies, glm::vec3 const& pos)
  {
    Sky* closest = nullptr;
    float best = std::numeric_limits<float>::max();
    for (Sky& sky : skies)
    {
      if (sky.global)
        continue;
      float const d = glm::distance(pos, sky.pos);
      if (d < best)
      {
        best = d;
        closest = &sky;
      }
    }
    return closest;
  }

  // Hover / walk stays near 4s; noggit fly speeds collapse toward 2s.
  float closest_light_blend_duration(float speed_yds)
  {
    constexpr float k_slow_yds = 20.f;
    constexpr float k_fast_yds = 160.f;
    float const t = std::clamp((speed_yds - k_slow_yds) / (k_fast_yds - k_slow_yds), 0.f, 1.f);
    return glm::mix(4.f, 2.f, t);
  }

  bool sky_has_skybox(Sky const& sky)
  {
    auto param_opt = sky.getCurrentParam();
    return param_opt.has_value() && param_opt.value()->skybox.has_value();
  }

  bool camera_inside_zone(ZoneLight const& zl, glm::vec3 const& pos)
  {
    if (zl.points.size() < 3)
      return false;

    float const z0 = std::min(zl.zMin, zl.zMax);
    float const z1 = std::max(zl.zMin, zl.zMax);
    if ((z1 - z0) > 1.f && (pos.y < z0 || pos.y > z1))
      return false;

    glm::vec2 const pos_2d(pos.x, pos.z);
    if (!math::is_inside_of_aabb_2d(pos_2d, zl._extents[0], zl._extents[1]))
      return false;

    return math::is_inside_of_polygon(pos_2d, zl.points);
  }

  template <typename SkyVec>
  auto find_sky_id(SkyVec& skies, int id) -> decltype(&skies[0])
  {
    for (auto& sky : skies)
    {
      if (sky.getId() == id)
        return &sky;
    }
    return nullptr;
  }

  // Outdoor skyboxes live on ZoneLight LightParams (e.g. 3535 → 8KUL_Sky01).
  // Closest-sphere lights often ship LightSkyboxID=0, so fog/colors stay on
  // those spheres while the dome comes from the zone the camera is in.
  // A LightParam skybox on the light actually blending this area overrides that.
  template <typename SkyVec>
  auto find_skybox_source(SkyVec& skies
                         , std::vector<ZoneLight> const& zones
                         , glm::vec3 const& pos) -> decltype(&skies[0])
  {
    using SkyPtr = decltype(&skies[0]);

    SkyPtr area = nullptr;
    float best_w = 0.f;
    for (auto& sky : skies)
    {
      if (sky.weight > 0.f && sky.weight >= best_w)
      {
        best_w = sky.weight;
        area = &sky;
      }
    }
    if (area && sky_has_skybox(*area))
      return area;

    SkyPtr best_zone = nullptr;
    float best_extent = std::numeric_limits<float>::max();
    for (auto const& zl : zones)
    {
      if (!camera_inside_zone(zl, pos))
        continue;
      SkyPtr sky = find_sky_id(skies, static_cast<int>(zl.lightId));
      if (!sky || !sky_has_skybox(*sky))
        continue;
      float const extent = std::abs(zl._extents[1].x - zl._extents[0].x)
                         * std::abs(zl._extents[1].y - zl._extents[0].y);
      if (extent < best_extent)
      {
        best_extent = extent;
        best_zone = sky;
      }
    }
    if (best_zone)
      return best_zone;

    SkyPtr nearest_zone = nullptr;
    float nearest = std::numeric_limits<float>::max();
    for (auto const& zl : zones)
    {
      SkyPtr sky = find_sky_id(skies, static_cast<int>(zl.lightId));
      if (!sky || !sky_has_skybox(*sky))
        continue;
      float const d = glm::distance(pos, sky->pos);
      if (d < nearest)
      {
        nearest = d;
        nearest_zone = sky;
      }
    }
    if (nearest_zone)
      return nearest_zone;

    SkyPtr nearest_any = nullptr;
    nearest = std::numeric_limits<float>::max();
    for (auto& sky : skies)
    {
      if (!sky_has_skybox(sky))
        continue;
      float const d = glm::distance(pos, sky.pos);
      if (d < nearest)
      {
        nearest = d;
        nearest_any = &sky;
      }
    }
    return nearest_any;
  }
}

namespace skyparams
{
  // Map to store SkyParams globally
  std::unordered_map<unsigned int, SkyParam> skyParamMap;
  
  // get or create SkyParam from the global map
  SkyParam* getOrCreateParam(unsigned int id, Noggit::NoggitRenderContext context) {
  
    if (!id)
      return nullptr;
  
    auto it = skyParamMap.find(id);
    if (it != skyParamMap.end()) {
      return &(it->second);  // Return existing SkyParam
    }
  
    SkyParam newParam = SkyParam(id, context);

    assert(newParam.Id != 0);
    if (newParam.Id == 0)
      return nullptr;
  
    auto [newIt, inserted] = skyParamMap.emplace(id, std::move(newParam));
    return &(newIt->second);  // Return newly created SkyParam
  }
}


SkyColor::SkyColor(int t, int col)
{
  time = t;
  color.z = ((col & 0x0000ff)) / 255.0f;
  color.y = ((col & 0x00ff00) >> 8) / 255.0f;
  color.x = ((col & 0xff0000) >> 16) / 255.0f;
}

SkyFloatParam::SkyFloatParam(int t, float val)
: time(t)
, value(val)
{
}

SkyParam::SkyParam(int paramId, Noggit::NoggitRenderContext context)
: _context(context)
{
  Id = paramId;

  if (Id == 0)
  {
    assert(false);
    return;
  }

  if (noggit_use_modern_sky_lights())
  {
    ModernLightTables::instance().ensure_loaded();
    if (ModernLightTables::instance().has_usable_data())
    {
      ModernLightTables::instance().init_sky_param(paramId, *this, context);
      if (has_modern_light_data())
      {
        return;
      }
    }
  }

  try
  {
    DBCFile::Record light_param = gLightParamsDB.getByID(paramId);
    int skybox_id = light_param.getInt(LightParamsDB::skybox);

    _highlight_sky = light_param.getInt(LightParamsDB::highlightSky);
    _river_shallow_alpha = light_param.getFloat(LightParamsDB::water_shallow_alpha);
    _river_deep_alpha = light_param.getFloat(LightParamsDB::water_deep_alpha);
    _ocean_shallow_alpha = light_param.getFloat(LightParamsDB::ocean_shallow_alpha);
    _ocean_deep_alpha = light_param.getFloat(LightParamsDB::ocean_deep_alpha);
    _glow = light_param.getFloat(LightParamsDB::glow);

    if (skybox_id && !skybox.has_value())
    {
      try
      {
        auto skyboxRec = gLightSkyboxDB.getByID(skybox_id);
        skybox.emplace(skyboxRec.getString(LightSkyboxDB::filename), _context);
        skyboxFlags = skyboxRec.getInt(LightSkyboxDB::flags);
      }
      catch (...)
      {
        LogError << "When trying to get the skybox id " << skybox_id << "for the param " << paramId << " in LightSkybox.dbc." << std::endl;
      }

    }
  }
  catch (...)
  {
    LogError << "When trying to initialize Params the entry " << paramId << " in LightParams.dbc." << std::endl;
    Id = 0;
  }

  // initialize colors (lightIntBand.dbc)
  int light_int_start = (paramId * NUM_SkyColorNames) - (NUM_SkyColorNames - 1);
  for (int i = 0; i < NUM_SkyColorNames; ++i)
  {
    try
    {
      DBCFile::Record rec = gLightIntBandDB.getByID(light_int_start + i);
      int entries = rec.getInt(LightIntBandDB::Entries);

      if (entries == 0)
      {
        // mmin[i] = -1;
      }
      else
      {
        // smallest/first time value
        // mmin[i] = rec.getInt(LightIntBandDB::Times);
        for (int l = 0; l < entries; l++)
        {
            SkyColor sc(rec.getInt(LightIntBandDB::Times + l), rec.getInt(LightIntBandDB::Values + l));
            colorRows[i].push_back(sc);
        }
      }
    }
    catch (...)
    {
      assert(false);
      LogError << "When trying to intialize sky, there was an error with getting an entry in LightIntBand.dbc id (" << i << "). Lightparam id : " << paramId << std::endl;
      /*
      DBCFile::Record rec = gLightIntBandDB.getByID(i);
      int entries = rec.getInt(LightIntBandDB::Entries);

      if (entries == 0)
      {
          mmin[i] = -1;
      }
      else
      {
          mmin[i] = rec.getInt(LightIntBandDB::Times);
          for (int l = 0; l < entries; l++)
          {
              SkyColor sc(rec.getInt(LightIntBandDB::Times + l), rec.getInt(LightIntBandDB::Values + l));
              colorRows[i].push_back(sc);
          }
      }*/
    }
  }

  // initialize float params
  int light_float_start = (paramId * NUM_SkyFloatParamsNames) - (NUM_SkyFloatParamsNames - 1);
  for (int i = 0; i < NUM_SkyFloatParamsNames; ++i)
    {
        try
        {
            DBCFile::Record rec = gLightFloatBandDB.getByID(light_float_start + i);
            int entries = rec.getInt(LightFloatBandDB::Entries);

            if (entries == 0)
            {
                // mmin_float[i] = -1;
            }
            else
            {
                // mmin_float[i] = rec.getInt(LightFloatBandDB::Times);
                for (int l = 0; l < entries; l++)
                {
                    SkyFloatParam sc(rec.getInt(LightFloatBandDB::Times + l), rec.getFloat(LightFloatBandDB::Values + l));
                    floatParams[i].push_back(sc);
                }
            }
        }
        catch (...)
        {
            assert(false);
            LogError << "When trying to intialize sky, there was an error with getting an entry in LightFloatBand.dbc id (" << i << "). Lightparam id : " << paramId << std::endl;
            /*
            DBCFile::Record rec = gLightFloatBandDB.getByID(i + 1);
            int entries = rec.getInt(LightFloatBandDB::Entries);

            if (entries == 0)
            {
                mmin_float[i] = -1;
            }
            else
            {
                mmin_float[i] = rec.getInt(LightFloatBandDB::Times);
                for (int l = 0; l < entries; l++)
                {
                    SkyFloatParam sc(rec.getInt(LightFloatBandDB::Times + l), rec.getFloat(LightFloatBandDB::Values + l));
                    floatParams[i].push_back(sc);
                }
            }*/
        }
    }

}

bool SkyParam::highlight_sky() const
{
  return _highlight_sky;
}

float SkyParam::river_shallow_alpha() const
{
  return _river_shallow_alpha;
}

float SkyParam::river_deep_alpha() const
{
  return _river_deep_alpha;
}

float SkyParam::ocean_shallow_alpha() const
{
  return _ocean_shallow_alpha;
}

float SkyParam::ocean_deep_alpha() const
{
  return _ocean_deep_alpha;
}

float SkyParam::glow() const
{
  return _glow;
}

void SkyParam::set_glow(float glow)
{
  _glow = glow;
}

void SkyParam::set_highlight_sky(bool state)
{
  _highlight_sky = state;
}

void SkyParam::set_river_shallow_alpha(float alpha)
{
  _river_shallow_alpha = alpha;
}

void SkyParam::set_river_deep_alpha(float alpha)
{
  _river_deep_alpha = alpha;
}

 void SkyParam::set_ocean_shallow_alpha(float alpha)
{
  _ocean_shallow_alpha = alpha;
}

void SkyParam::set_ocean_deep_alpha(float alpha)
{
  _ocean_deep_alpha = alpha;
}


Sky::Sky(DBCFile::Iterator data, Noggit::NoggitRenderContext context)
: _context(context)
, _selected(false)
{
  Id = data->getInt(LightDB::ID);
  mapId = data->getInt(LightDB::Map);
  pos = glm::vec3(data->getFloat(LightDB::PositionX) / skymul
                , data->getFloat(LightDB::PositionY) / skymul
                , data->getFloat(LightDB::PositionZ) / skymul);
  r1 = data->getFloat(LightDB::RadiusInner) / skymul;
  r2 = data->getFloat(LightDB::RadiusOuter) / skymul;

  global = (pos.x == 0.0f && pos.y == 0.0f && pos.z == 0.0f);

  for (int i = 0; i < NUM_SkyParamsNames; ++i)
  {
      int sky_param_id = data->getInt(LightDB::DataIDs + i);

      skyParams[i] = sky_param_id;
  }
}

Sky::Sky(ModernLightRecord const& data, Noggit::NoggitRenderContext context)
: _context(context)
, _selected(false)
{
  Id = data.id;
  mapId = data.map_id;
  pos = data.pos;
  r1 = data.r1;
  r2 = data.r2;
  global = data.global || (pos.x == 0.0f && pos.y == 0.0f && pos.z == 0.0f);

  for (int i = 0; i < NUM_SkyParamsNames; ++i)
    skyParams[i] = data.sky_params[i];
}

int Sky::getId() const
{
  return Id;
}

std::optional<SkyParam*> Sky::getParam(int param_index) const
{
  unsigned int param_id = skyParams[param_index];
  if (param_id == 0)
    return std::nullopt;
  
  if (cachedCurrentParam && cachedCurrentParam->Id == param_id) {
    return cachedCurrentParam;
  }
  
  SkyParam* param_ptr = skyparams::getOrCreateParam(param_id, _context);

  if (param_ptr)
  {
    cachedCurrentParam = param_ptr;
    return cachedCurrentParam;
  }
  else
  {
    cachedCurrentParam = nullptr;
    return std::nullopt;
  }
}

std::optional<SkyParam*> Sky::getCurrentParam() const
{
  return getParam(curr_sky_param);
}

std::vector<SkyColor> SkyParam::color_row_preview(int color_index) const
{
  std::vector<SkyColor> out;
  if (!has_modern_light_data() || color_index < 0 || color_index >= kModernLightColorCount)
    return out;

  out.reserve(light_data_keyframes.size());
  for (auto const& kf : light_data_keyframes)
  {
    glm::vec3 const& c = kf.colors[color_index];
    int const packed = (static_cast<int>(c.x * 255.f) << 16)
                     | (static_cast<int>(c.y * 255.f) << 8)
                     | static_cast<int>(c.z * 255.f);
    out.emplace_back(kf.time, packed);
  }
  return out;
}

bool SkyParam::interpolate_light_data(int time, LightDataKeyframe& out) const
{
  if (!has_modern_light_data())
    return false;

  auto const& kfs = light_data_keyframes;
  if (kfs.empty())
    return false;

  if (kfs.size() == 1)
  {
    out = kfs.front();
    return true;
  }

  LightDataKeyframe const* a = &kfs.back();
  LightDataKeyframe const* b = &kfs.front();
  int t_wrap = time;

  if (time < kfs.front().time)
  {
    // Before the first sample: wrap from last → first across midnight.
    a = &kfs.back();
    b = &kfs.front();
    t_wrap = time + DAY_DURATION;
  }
  else
  {
    // Find the last keyframe with time <= query (same rule as Sky::colorFor).
    // A forward scan that breaks on the first match always picks kf[0]/kf[1]
    // (often two identical night samples), so afternoon stays stuck at midnight lighting.
    bool found = false;
    for (std::size_t i = kfs.size(); i-- > 0; )
    {
      if (kfs[i].time <= time)
      {
        a = &kfs[i];
        if (i + 1 < kfs.size())
        {
          b = &kfs[i + 1];
          t_wrap = time;
        }
        else
        {
          b = &kfs.front();
          t_wrap = time;
        }
        found = true;
        break;
      }
    }
    if (!found)
    {
      a = &kfs.back();
      b = &kfs.front();
      t_wrap = time + DAY_DURATION;
    }
  }

  int t1 = a->time;
  int t2 = b->time;
  if (t2 <= t1)
    t2 += DAY_DURATION;
  if (t_wrap < t1)
    t_wrap += DAY_DURATION;
  float const tt = (t2 == t1) ? 0.f
                              : std::clamp(static_cast<float>(t_wrap - t1)
                                           / static_cast<float>(t2 - t1), 0.f, 1.f);

  out = *a;
  for (int i = 0; i < kModernLightColorCount; ++i)
    out.colors[i] = glm::mix(a->colors[i], b->colors[i], tt);

  out.fog_end = a->fog_end + (b->fog_end - a->fog_end) * tt;
  out.fog_scaler = a->fog_scaler + (b->fog_scaler - a->fog_scaler) * tt;
  out.fog_density = a->fog_density + (b->fog_density - a->fog_density) * tt;
  out.fog_height = a->fog_height + (b->fog_height - a->fog_height) * tt;
  out.fog_height_scaler = a->fog_height_scaler + (b->fog_height_scaler - a->fog_height_scaler) * tt;
  out.fog_height_density = a->fog_height_density + (b->fog_height_density - a->fog_height_density) * tt;
  out.main_fog_start = a->main_fog_start + (b->main_fog_start - a->main_fog_start) * tt;
  out.main_fog_end = a->main_fog_end + (b->main_fog_end - a->main_fog_end) * tt;
  out.fog_start_offset = a->fog_start_offset + (b->fog_start_offset - a->fog_start_offset) * tt;
  out.end_fog_color = glm::mix(a->end_fog_color, b->end_fog_color, tt);
  out.end_fog_color_distance = a->end_fog_color_distance + (b->end_fog_color_distance - a->end_fog_color_distance) * tt;
  out.sun_fog_color = glm::mix(a->sun_fog_color, b->sun_fog_color, tt);
  out.sun_fog_strength = a->sun_fog_strength + (b->sun_fog_strength - a->sun_fog_strength) * tt;
  out.fog_height_color = glm::mix(a->fog_height_color, b->fog_height_color, tt);
  out.cloud_density = a->cloud_density + (b->cloud_density - a->cloud_density) * tt;
  for (int i = 0; i < 4; ++i)
  {
    out.fog_height_coeff[i] = a->fog_height_coeff[i] + (b->fog_height_coeff[i] - a->fog_height_coeff[i]) * tt;
    out.main_fog_coeff[i] = a->main_fog_coeff[i] + (b->main_fog_coeff[i] - a->main_fog_coeff[i]) * tt;
  }
  return true;
}

bool Sky::lightDataFor(int time, LightDataKeyframe& out) const
{
  auto param_opt = getCurrentParam();
  if (!param_opt.has_value())
    return false;
  return param_opt.value()->interpolate_light_data(time, out);
}

float Sky::floatParamFor(int r, int t) const
{
  auto param_opt = getCurrentParam();
  if (!param_opt.has_value())
    return 0.0f;

  SkyParam* const sky_param = param_opt.value();

  if (r < 0 || r >= NUM_SkyFloatParamsNames)
    return 0.0f;

  auto const& params = sky_param->floatParams[r];
  if (params.empty() && sky_param->has_modern_light_data())
  {
    LightDataKeyframe kf;
    if (!sky_param->interpolate_light_data(t, kf))
      return 0.f;
    switch (r)
    {
      case SKY_FOG_DISTANCE: return kf.fog_end;
      case SKY_FOG_MULTIPLIER: return kf.fog_scaler;
      case SKY_CLOUD_DENSITY: return kf.cloud_density;
      default: break;
    }
  }

  if (params.empty())
  {
    return 0.0f;
  }
  float c1, c2;
  int t1, t2;
  int const last = static_cast<int>(params.size()) - 1;

  if (t < params.front().time)
  {
    // reverse interpolate
    c1 = params[static_cast<size_t>(last)].value;
    c2 = params[0].value;
    t1 = params[static_cast<size_t>(last)].time;
    t2 = params[0].time + DAY_DURATION;
    t += DAY_DURATION;
  }
  else
  {
    bool found = false;
    for (int i = last; i >= 0; --i)
    {
      if (params[static_cast<size_t>(i)].time <= t)
      {
        c1 = params[static_cast<size_t>(i)].value;
        t1 = params[static_cast<size_t>(i)].time;

        if (i == last)
        {
          c2 = params[0].value;
          t2 = params[0].time + DAY_DURATION;
        }
        else
        {
          c2 = params[static_cast<size_t>(i + 1)].value;
          t2 = params[static_cast<size_t>(i + 1)].time;
        }
        found = true;
        break;
      }
    }
    if (!found)
    {
      c1 = params[0].value;
      c2 = params[0].value;
      t1 = params[0].time;
      t2 = params[0].time + DAY_DURATION;
    }
  }

  float tt = (t2 == t1) ? 0.f : static_cast<float>(t - t1) / static_cast<float>(t2 - t1);
  return c1 + ((c2 - c1) * tt);
}

glm::vec3 Sky::colorFor(int r, int t) const
{
  auto param_opt = getCurrentParam();
  if (!param_opt.has_value())
    return glm::vec3(0.0f, 0.0f, 0.0f);

  SkyParam* const sky_param = param_opt.value();

  if (r < 0 || r >= NUM_SkyColorNames)
    return glm::vec3(0.0f);

  auto const& rows = sky_param->colorRows[r];
  if (rows.empty())
  {
    if (sky_param->has_modern_light_data())
    {
      LightDataKeyframe kf;
      if (sky_param->interpolate_light_data(t, kf))
        return kf.colors[r];
    }
    return glm::vec3(0.0f, 0.0f, 0.0f);
  }
  glm::vec3 c1, c2;
  int t1, t2;
  int const last = static_cast<int>(rows.size()) - 1;

  if (last == 0)
  {
      c1 = rows[0].color;
      c2 = rows[0].color;
      t1 = rows[0].time;
      t2 = rows[0].time + DAY_DURATION;
      t += DAY_DURATION;
  }
  else if (t < rows.front().time)
  {
      // reverse interpolate
      c1 = rows[static_cast<size_t>(last)].color;
      c2 = rows[0].color;
      t1 = rows[static_cast<size_t>(last)].time;
      t2 = rows[0].time + DAY_DURATION;
      t += DAY_DURATION;
  }
  else
  {
      bool found = false;
      for (int i = last; i >= 0; --i)
      {
          if (rows[static_cast<size_t>(i)].time <= t)
          {
              c1 = rows[static_cast<size_t>(i)].color;
              t1 = rows[static_cast<size_t>(i)].time;

              if (i == last)
              {
                  c2 = rows[0].color;
                  t2 = rows[0].time + DAY_DURATION;
              }
              else
              {
                  c2 = rows[static_cast<size_t>(i + 1)].color;
                  t2 = rows[static_cast<size_t>(i + 1)].time;
              }
              found = true;
              break;
          }
      }
      if (!found)
      {
          c1 = rows[0].color;
          c2 = rows[0].color;
          t1 = rows[0].time;
          t2 = rows[0].time + DAY_DURATION;
      }
  }

  float tt = (t2 == t1) ? 0.f : static_cast<float>(t - t1) / static_cast<float>(t2 - t1);
  return c1*(1.0f - tt) + c2*tt;
}

const float rad = 400.0f;

//...............................top....med....medh........horiz..........bottom
const math::degrees angles[] = { math::degrees (90.0f)
                               , math::degrees (18.0f)
                               , math::degrees (10.0f)
                               , math::degrees (3.0f)
                               , math::degrees (0.0f)
                               , math::degrees (-30.0f)
                               , math::degrees (-90.0f)
                               };
const int cnum = 7;
const int skycolors[cnum] = { SKY_COLOR_TOP, SKY_COLOR_MIDDLE, SKY_COLOR_BAND1, SKY_COLOR_BAND2, SKY_COLOR_SMOG, SKY_FOG_COLOR, SKY_FOG_COLOR };
const int hseg = 32;

namespace
{
  // wowdev Light.db2: empty map, or a continent with no (0,0,0) global, uses
  // record id 1 — Eastern Kingdoms worldwide default (Elwynn / LightParams 12).
  constexpr int kDefaultSkyLightId = 1;

  void apply_as_origin_global(Sky& sky)
  {
    sky.global = true;
    sky.r1 = 0.f;
    sky.r2 = 0.f;
    sky.pos = glm::vec3(0.f);
  }

  void log_default_light(Sky const& sky, unsigned int mapid)
  {
    LogDebug << "Client default light id " << kDefaultSkyLightId
             << " (Eastern Kingdoms global) applied to map " << mapid
             << " LightParamsID="
             << sky.skyParams[0] << "," << sky.skyParams[1] << ","
             << sky.skyParams[2] << "," << sky.skyParams[3] << ","
             << sky.skyParams[4] << "," << sky.skyParams[5] << ","
             << sky.skyParams[6] << "," << sky.skyParams[7]
             << std::endl;
  }

  bool add_default_light_from_modern(std::vector<Sky>& skies, int& numSkies, Noggit::NoggitRenderContext context)
  {
    ModernLightRecord const* const fallback =
      ModernLightTables::instance().find_light(kDefaultSkyLightId);
    if (!fallback)
      return false;

    Sky s(*fallback, context);
    apply_as_origin_global(s);
    skies.push_back(s);
    ++numSkies;
    return true;
  }

  bool add_default_light_from_dbc(std::vector<Sky>& skies, int& numSkies, Noggit::NoggitRenderContext context)
  {
    for (DBCFile::Iterator i = gLightDB.begin(); i != gLightDB.end(); ++i)
    {
      if (kDefaultSkyLightId == static_cast<int>(i->getUInt(LightDB::ID)))
      {
        Sky s(i, context);
        apply_as_origin_global(s);
        skies.push_back(s);
        ++numSkies;
        return true;
      }
    }
    return false;
  }

  bool add_default_light(std::vector<Sky>& skies
                       , int& numSkies
                       , Noggit::NoggitRenderContext context
                       , bool prefer_modern)
  {
    if (prefer_modern && add_default_light_from_modern(skies, numSkies, context))
      return true;
    return add_default_light_from_dbc(skies, numSkies, context);
  }

  bool skies_already_have_light(std::vector<Sky> const& skies, int light_id)
  {
    for (Sky const& sky : skies)
    {
      if (sky.Id == light_id)
        return true;
    }
    return false;
  }
}


void Skies::loadZoneLights(int map_id)
{
  if (noggit_use_modern_sky_lights())
  {
    ModernLightTables::instance().fill_zone_lights(map_id, zoneLightsWotlk);
    for (auto& zl : zoneLightsWotlk)
    {
      Sky* light_ptr = findSkyById(static_cast<int>(zl.lightId));
      if (light_ptr)
        light_ptr->zone_light = true;
    }
    return;
  }

  if (Noggit::Project::CurrentProject::get()->projectVersion != Noggit::Project::ProjectVersion::WOTLK)
    return;

    // read zone lights from csv file
  {
    std::string zonelight_db_path = Noggit::Application::NoggitApplication::instance()->getConfiguration()->ApplicationNoggitDefinitionsPath
      + "\\ZoneLight.3.4.3.56262.csv";
    QString qPath = QString::fromStdString(zonelight_db_path);
    QFile file(qPath);

    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
      QTextStream in(&file);

      // Skip the header line
      std::string headerLine = in.readLine().toStdString();
      assert(headerLine == "ID,Name,MapID,LightID");

      while (!in.atEnd())
      {
        QString line = in.readLine();

        // Split the line by comma
        QStringList fields = line.split(',');

        assert(fields.size() == 4);
        if (fields.size() != 4)
        {
          continue;
        }

        bool ok;
        int light_map_id = fields[2].toInt(&ok);
        assert(ok);
        // only load this map
        if (map_id != light_map_id)
          continue;

        ZoneLight zone_light_entry;
        zone_light_entry.id = fields[0].toInt(&ok);
        zone_light_entry.name = fields[1].toStdString();
        // zone_light_entry.mapId = light_map_id;
        zone_light_entry.lightId = fields[3].toInt(&ok);

        // zoneLightsWotlk[zone_light_entry.id] = zone_light_entry;
        zoneLightsWotlk.push_back(zone_light_entry);

        // get the light reference
        Sky* light_ptr = findSkyById(zone_light_entry.lightId);
        // if light was not loaded, most likely missing or not in map.
        assert(light_ptr != nullptr);
        if (!light_ptr)
          continue;
        // zoneLightsWotlk[zone_light_entry.id].light = findSkyById(zone_light_entry.lightId);
        light_ptr->zone_light = true;
      }
      file.close();
    }
    else
    {
      LogError << "Failed loading Zone Lights. Can't open " << zonelight_db_path << std::endl;
      return;
    }
  }

  // load zone light points to temporary object
  std::unordered_map<int, std::vector<ZoneLightPoint>> zoneLightPoints;
  {
    std::string zonelightpoints_db_path = Noggit::Application::NoggitApplication::instance()->getConfiguration()->ApplicationNoggitDefinitionsPath
      + "\\ZoneLightPoint.3.4.3.56262.csv";
    QString qPath = QString::fromStdString(zonelightpoints_db_path);
    QFile file(qPath);

    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
      QTextStream in(&file);

      // Skip the header line
      std::string headerLine = in.readLine().toStdString();
      assert(headerLine == "ID,Pos_0,Pos_1,PointOrder,ZoneLightID");

      while (!in.atEnd())
      {
        QString line = in.readLine();

        // Split the line by comma
        QStringList fields = line.split(',');

        assert(fields.size() == 5);
        if (fields.size() != 5)
        {
          continue;
        }

        bool ok;
        int zone_light_id = fields[4].toUInt(&ok);
        assert(ok);

        // Check if the vector contains the zone_light_id
        // if (!zoneLightsWotlk.contains(zone_light_id))
        auto it = std::find_if(zoneLightsWotlk.begin(), zoneLightsWotlk.end(),
          [zone_light_id](const ZoneLight& zoneLight) {
            return zoneLight.id == zone_light_id;
          });
        if (it == zoneLightsWotlk.end())
          continue;

        ZoneLightPoint zone_light_point_entry;
        zone_light_point_entry.id = fields[0].toUInt(&ok);
        zone_light_point_entry.zoneLightId = zone_light_id;

        // convert server to client coords
        // need to swap X and Y
        zone_light_point_entry.posX = -fields[2].toFloat(&ok) + ZEROPOINT;
        zone_light_point_entry.posY = -fields[1].toFloat(&ok) + ZEROPOINT;
        zone_light_point_entry.pointOrder = fields[3].toUInt(&ok);

        // Automatically create a vector if the key doesn't exist, and add the entry
        zoneLightPoints[zone_light_id].push_back(zone_light_point_entry);

        // bad idea, this blindly trusts the ordering
        // zoneLightsWotlk[zone_light_id].points.push_back(glm::vec2(zone_light_point_entry.posX, zone_light_point_entry.posY));

      }
      file.close();
    }
    else
    {
      LogError << "Failed loading Zone Light Points. Can't open " << zonelightpoints_db_path << std::endl;
      return;
    }
  }

  // re order points, because we don't trust the storage order
  for (auto& points_list : zoneLightPoints)
  {
    // if (!zoneLightsWotlk.contains(points_list.first))
    //   continue;

    // polygon must have at least 3 points
    assert(points_list.second.size() > 2);

    // Check for duplicate pointOrder values
    for (int i = 1; i < points_list.second.size(); ++i) {
      if (points_list.second[i].pointOrder == points_list.second[i - 1].pointOrder)
      {
        assert(false);
        continue;
      }
    }

    // Sort the vector based on pointOrder (ascending)
    std::sort(points_list.second.begin(), points_list.second.end(), [](const ZoneLightPoint& a, const ZoneLightPoint& b) {
      return a.pointOrder < b.pointOrder;
      });

  }


  for (auto& zone_light : zoneLightsWotlk)
  {
    auto& list = zoneLightPoints[zone_light.id];
    // insert reordered points
    for (auto& point : list)
    {
      zone_light.points.push_back(glm::vec2(point.posX, point.posY));
    }

    // calculate 2d extents
    math::aabb_2d const bounds (zone_light.points);

    zone_light._extents[0] = bounds.min;
    zone_light._extents[1] = bounds.max;
  }

}

Sky* Skies::findSkyById(int sky_id)
{
  for (auto& sky : skies)
  {
    if (sky.getId() == sky_id)
    {
      return &sky;
    }
  }
  return nullptr;
}

Skies::Skies(unsigned int mapid, Noggit::NoggitRenderContext context)
  : stars (ModelInstance("Environments\\Stars\\Stars.mdx", context))
  , _context(context)
  , _indices_count(0)
  , _last_pos(glm::vec3(0.0f, 0.0f, 0.0f))
{
  bool has_global = false;
  bool const use_modern_lights = noggit_use_modern_sky_lights();

  if (use_modern_lights)
  {
    for (auto const& rec : ModernLightTables::instance().lights_for_map(mapid))
    {
      Sky s(rec, _context);
      skies.push_back(s);
      ++numSkies;
      if (s.global)
        has_global = true;
    }
  }
  else
  {
    for (DBCFile::Iterator i = gLightDB.begin(); i != gLightDB.end(); ++i)
    {
      if (mapid == i->getUInt(LightDB::Map))
      {
        Sky s(i, _context);
        skies.push_back(s);
        numSkies++;

        if (s.global)
          has_global = true;
      }
    }
  }

  if (skies_already_have_light(skies, kDefaultSkyLightId))
    has_global = true;

  if (skies.empty() || !has_global)
  {
    if (skies.empty())
    {
      LogDebug << "No light data found for map " << mapid
               << "; using client default light id " << kDefaultSkyLightId << std::endl;
    }
    else
    {
      LogDebug << "No (0,0,0) global light for map " << mapid
               << "; using client default light id " << kDefaultSkyLightId << std::endl;
    }

    if (add_default_light(skies, numSkies, _context, use_modern_lights))
    {
      using_fallback_global = true;
      log_default_light(skies.back(), mapid);
    }
    else
    {
      LogError << "Failed to load default light id " << kDefaultSkyLightId
               << " for map " << mapid << std::endl;
    }
  }

  std::sort(skies.begin(), skies.end());
  loadZoneLights(mapid);
}

Sky* Skies::createNewSky(Sky*  old_sky, unsigned int new_id, glm::vec3& pos)
{
  // TODO

  Sky new_sky_copy = *old_sky;
  new_sky_copy.Id = new_id;
  new_sky_copy.pos = pos;

  new_sky_copy.weight = 0.f;
  new_sky_copy.is_new_record = true;

  new_sky_copy.save_to_dbc();

  skies.push_back(new_sky_copy);

  numSkies++;

  // refresh rendering & weights
  std::sort(skies.begin(), skies.end());
  force_update();

  for (Sky& sky : skies)
  {
    if (sky.Id == new_id)
    {
        return &sky;
    }
  }
  return nullptr;
}

// returns the global light, not the highest weight
Sky* Skies::findSkyWeights(glm::vec3 pos)
{
  // Farthest-first so later mixes (weight 1) let nearer lights win. Re-find
  // global after the sort: swapping would otherwise leave a stale pointer.
  std::sort(skies.begin(), skies.end(), [&](Sky const& a, Sky const& b)
  {
    return glm::distance(pos, a.pos) > glm::distance(pos, b.pos);
  });

  Sky* default_sky = nullptr;
  for (auto& sky : skies)
  {
    sky.weight = 0.f;
    if (!default_sky && (sky.global || sky.pos == glm::vec3(0, 0, 0)))
      default_sky = &sky;
  }

  for (auto& sky : skies)
  {
    if (&sky == default_sky)
      continue;

    float const distance_to_light = glm::distance(pos, sky.pos);
    if (distance_to_light > sky.r2)
      continue;

    float const length_of_falloff = sky.r2 - sky.r1;
    if (length_of_falloff > 1e-6f)
    {
      sky.weight = (sky.r2 - distance_to_light) / length_of_falloff;
      if (distance_to_light <= sky.r1)
        sky.weight = 1.0f;
    }
    else
      sky.weight = 1.0f;
  }

  // ZoneLight polygons were pinning Light 7759 (param 3535, apricot fog) from 2 km
  // away. The client shot is the nearest Light.db2 spheres — not that zone.
  bool any_local = false;
  for (auto const& sky : skies)
  {
    if (&sky == default_sky)
      continue;
    if (sky.weight > 0.f)
    {
      any_local = true;
      break;
    }
  }
  if (!any_local)
  {
    if (Sky* nearest = closest_local_sky(skies, pos))
      nearest->weight = 1.f;
  }

  return default_sky;
}

Sky* Skies::findClosestSkyByWeight()
{
    // gets the highest weight sky
    if (skies.size() == 0)
        return nullptr;

    Sky* closest_sky = &skies[0];
    for (auto& sky : skies)
    {
        // use >= to make sure when we have multiple with the same weight, 
        // last one has priority, because it is the closest
        // skies is sorted by distance to center
        if (sky.weight > 0.0f && sky.weight >= closest_sky->weight)
            closest_sky = &sky;
    }
    return closest_sky;
}

Sky* Skies::findClosestSkyByDistance(glm::vec3 pos)
{
    if (skies.empty())
        return nullptr;

    if (Sky* local = closest_local_sky(skies, pos))
      return local;

    Sky* closest = &skies[0];
    float distance = glm::distance(pos, closest->pos);
    for (auto& sky : skies)
    {
        float const distanceToCenter = glm::distance(pos, sky.pos);
        if (distanceToCenter < distance)
        {
            distance = distanceToCenter;
            closest = &sky;
        }
    }

    return closest;
}

void Skies::setCurrentParam(int param_id)
{
  assert(param_id < NUM_SkyParamsNames);

  for (auto& sky : skies)
  {
      Sky* skyptr = &sky;
      skyptr->curr_sky_param = param_id;
  }
}

void Skies::apply_light_data_fog(LightDataKeyframe const& kf)
{
  // Modern LightData often leaves FogEnd at 0. wowdev CalcColors still replaces
  // FogEnd with the camera far clip once it is past ~28 yards; FogStart =
  // clip * FogScaler + FogStartOffset. Skipping that left mountain peaks
  // unfogged (height fog only affects the slab below FogHeight). FogScaler 0
  // is treated as the Boralus outdoor 0.2 ramp in shading_fog_range().
  constexpr float kCullFogEndYards = 6500.f;
  constexpr float kMinDistanceFogEndYards = 10.f;
  // Client clamps FogScaler to [-1,1] before FogStart = FogEnd * FogScaler
  // (wowdev Day_night_cycle). LightData ships values up to 1000, which inverts the range.
  float const scaler_clamped = std::clamp(kf.fog_scaler, -1.f, 1.f);
  _light_fog_scaler = scaler_clamped;
  _main_fog_start = kf.main_fog_start;
  _main_fog_end = kf.main_fog_end;
  _fog_start_offset = kf.fog_start_offset;

  float distance_end = kf.fog_end;
  if (distance_end < kMinDistanceFogEndYards)
    distance_end = kf.main_fog_end;

  _has_distance_fog = true;
  _fog_distance = (distance_end < kMinDistanceFogEndYards) ? kCullFogEndYards : distance_end;
  _fog_multiplier = std::max(0.f, scaler_clamped);
  _fog_density = std::max(kf.fog_density, 0.f);
  _cloud_density = kf.cloud_density;
  _end_fog_color = kf.end_fog_color;
  _end_fog_color_distance = kf.end_fog_color_distance;
  _sun_fog_color = kf.sun_fog_color;
  _sun_fog_strength = kf.sun_fog_strength;
  _fog_height_color = kf.fog_height_color;
  _fog_height = kf.fog_height;
  _fog_height_scaler = kf.fog_height_scaler;
  _fog_height_density = kf.fog_height_density;
  _fog_z_scalar = kf.fog_z_scalar;
  for (int i = 0; i < 4; ++i)
  {
    _fog_height_coeff[i] = kf.fog_height_coeff[i];
    _main_fog_coeff[i] = kf.main_fog_coeff[i];
  }
}

void Skies::blend_light_data_fog(LightDataKeyframe const& kf, float weight, float weight_remain)
{
  float const scaler = std::clamp(kf.fog_scaler, -1.f, 1.f);
  _light_fog_scaler = _light_fog_scaler * weight_remain + scaler * weight;

  constexpr float kCullFogEndYards = 6500.f;
  float src_end = kf.fog_end;
  if (src_end < 10.f)
    src_end = kf.main_fog_end;
  if (src_end < 10.f)
    src_end = kCullFogEndYards;
  float const src_mult = std::max(0.f, scaler);
  if (!_has_distance_fog)
  {
    _has_distance_fog = true;
    _fog_distance = src_end;
    _fog_multiplier = src_mult;
  }
  else
  {
    _fog_distance = _fog_distance * weight_remain + src_end * weight;
    _fog_multiplier = _fog_multiplier * weight_remain + src_mult * weight;
  }
  _main_fog_start = _main_fog_start * weight_remain + kf.main_fog_start * weight;
  _main_fog_end = _main_fog_end * weight_remain + kf.main_fog_end * weight;
  _fog_start_offset = _fog_start_offset * weight_remain + kf.fog_start_offset * weight;
  if (kf.fog_density > 0.f)
    _fog_density = _fog_density * weight_remain + kf.fog_density * weight;
  _cloud_density = _cloud_density * weight_remain + kf.cloud_density * weight;
  // Unset LightData colors are 0. Mixing them in turns ochre fog black, then
  // density/height ease to 0 and the fog looks like it "disables itself".
  if (usable_fog_rgb(kf.end_fog_color))
    _end_fog_color = glm::mix(_end_fog_color, kf.end_fog_color, weight);
  if (kf.end_fog_color_distance != 0.f)
    _end_fog_color_distance = _end_fog_color_distance * weight_remain + kf.end_fog_color_distance * weight;
  if (usable_fog_rgb(kf.sun_fog_color))
    _sun_fog_color = glm::mix(_sun_fog_color, kf.sun_fog_color, weight);
  _sun_fog_strength = _sun_fog_strength * weight_remain + kf.sun_fog_strength * weight;
  bool const src_height_fog = kf.fog_height_density > 0.05f || kf.fog_height > 10.f;
  if (src_height_fog)
  {
    if (usable_fog_rgb(kf.fog_height_color))
      _fog_height_color = glm::mix(_fog_height_color, kf.fog_height_color, weight);
    _fog_height = _fog_height * weight_remain + kf.fog_height * weight;
    _fog_height_scaler = _fog_height_scaler * weight_remain + kf.fog_height_scaler * weight;
    _fog_height_density = _fog_height_density * weight_remain + kf.fog_height_density * weight;
    _fog_z_scalar = _fog_z_scalar * weight_remain + kf.fog_z_scalar * weight;
    for (int i = 0; i < 4; ++i)
    {
      _fog_height_coeff[i] = _fog_height_coeff[i] * weight_remain + kf.fog_height_coeff[i] * weight;
      _main_fog_coeff[i] = _main_fog_coeff[i] * weight_remain + kf.main_fog_coeff[i] * weight;
    }
  }
}

void Skies::capture_atmos_state(AtmosState& out) const
{
  out.color_set = color_set;
  out.river_shallow_alpha = _river_shallow_alpha;
  out.river_deep_alpha = _river_deep_alpha;
  out.ocean_shallow_alpha = _ocean_shallow_alpha;
  out.ocean_deep_alpha = _ocean_deep_alpha;
  out.glow = _glow;
  out.fog_distance = _fog_distance;
  out.fog_multiplier = _fog_multiplier;
  out.light_fog_scaler = _light_fog_scaler;
  out.has_distance_fog = _has_distance_fog;
  out.celestial_glow = _celestial_glow;
  out.cloud_density = _cloud_density;
  out.unknown_float_param4 = _unknown_float_param4;
  out.unknown_float_param5 = _unknown_float_param5;
  out.fog_density = _fog_density;
  out.end_fog_color = _end_fog_color;
  out.end_fog_color_distance = _end_fog_color_distance;
  out.sun_fog_color = _sun_fog_color;
  out.sun_fog_strength = _sun_fog_strength;
  out.disable_sun_fog = _disable_sun_fog;
  out.fog_height_color = _fog_height_color;
  out.fog_height = _fog_height;
  out.fog_height_scaler = _fog_height_scaler;
  out.fog_height_density = _fog_height_density;
  out.fog_z_scalar = _fog_z_scalar;
  out.main_fog_start = _main_fog_start;
  out.main_fog_end = _main_fog_end;
  out.fog_start_offset = _fog_start_offset;
  for (int i = 0; i < 4; ++i)
  {
    out.fog_height_coeff[i] = _fog_height_coeff[i];
    out.main_fog_coeff[i] = _main_fog_coeff[i];
  }
  out.fog_rate = _fog_rate;
}

void Skies::apply_atmos_state(AtmosState const& s)
{
  color_set = s.color_set;
  _river_shallow_alpha = s.river_shallow_alpha;
  _river_deep_alpha = s.river_deep_alpha;
  _ocean_shallow_alpha = s.ocean_shallow_alpha;
  _ocean_deep_alpha = s.ocean_deep_alpha;
  _glow = s.glow;
  _fog_distance = s.fog_distance;
  _fog_multiplier = s.fog_multiplier;
  _light_fog_scaler = s.light_fog_scaler;
  _has_distance_fog = s.has_distance_fog;
  _celestial_glow = s.celestial_glow;
  _cloud_density = s.cloud_density;
  _unknown_float_param4 = s.unknown_float_param4;
  _unknown_float_param5 = s.unknown_float_param5;
  _fog_density = s.fog_density;
  _end_fog_color = s.end_fog_color;
  _end_fog_color_distance = s.end_fog_color_distance;
  _sun_fog_color = s.sun_fog_color;
  _sun_fog_strength = s.sun_fog_strength;
  _disable_sun_fog = s.disable_sun_fog;
  _fog_height_color = s.fog_height_color;
  _fog_height = s.fog_height;
  _fog_height_scaler = s.fog_height_scaler;
  _fog_height_density = s.fog_height_density;
  _fog_z_scalar = s.fog_z_scalar;
  _main_fog_start = s.main_fog_start;
  _main_fog_end = s.main_fog_end;
  _fog_start_offset = s.fog_start_offset;
  for (int i = 0; i < 4; ++i)
  {
    _fog_height_coeff[i] = s.fog_height_coeff[i];
    _main_fog_coeff[i] = s.main_fog_coeff[i];
  }
  _fog_rate = s.fog_rate;
}

void Skies::mix_atmos_state(AtmosState& io, AtmosState const& target, float t)
{
  t = std::clamp(t, 0.f, 1.f);
  for (int i = 0; i < NUM_SkyColorNames; ++i)
  {
    if (i == SKY_FOG_COLOR && !usable_fog_rgb(target.color_set[i]))
      continue;
    io.color_set[i] = glm::mix(io.color_set[i], target.color_set[i], t);
  }

  io.river_shallow_alpha = glm::mix(io.river_shallow_alpha, target.river_shallow_alpha, t);
  io.river_deep_alpha = glm::mix(io.river_deep_alpha, target.river_deep_alpha, t);
  io.ocean_shallow_alpha = glm::mix(io.ocean_shallow_alpha, target.ocean_shallow_alpha, t);
  io.ocean_deep_alpha = glm::mix(io.ocean_deep_alpha, target.ocean_deep_alpha, t);
  io.glow = glm::mix(io.glow, target.glow, t);
  io.fog_distance = glm::mix(io.fog_distance, target.fog_distance, t);
  io.fog_multiplier = glm::mix(io.fog_multiplier, target.fog_multiplier, t);
  io.light_fog_scaler = glm::mix(io.light_fog_scaler, target.light_fog_scaler, t);
  io.celestial_glow = glm::mix(io.celestial_glow, target.celestial_glow, t);
  io.cloud_density = glm::mix(io.cloud_density, target.cloud_density, t);
  io.unknown_float_param4 = glm::mix(io.unknown_float_param4, target.unknown_float_param4, t);
  io.unknown_float_param5 = glm::mix(io.unknown_float_param5, target.unknown_float_param5, t);
  bool const target_has_fog = target.fog_density > 1e-3f
    || target.fog_height_density > 0.05f
    || target.fog_height > 10.f;
  if (target.fog_density > 1e-3f)
    io.fog_density = glm::mix(io.fog_density, target.fog_density, t);
  else if (!target_has_fog)
    io.fog_density = glm::mix(io.fog_density, 0.f, t);
  if (usable_fog_rgb(target.end_fog_color))
    io.end_fog_color = glm::mix(io.end_fog_color, target.end_fog_color, t);
  if (target.end_fog_color_distance > 1e-3f)
    io.end_fog_color_distance = glm::mix(io.end_fog_color_distance, target.end_fog_color_distance, t);
  if (usable_fog_rgb(target.sun_fog_color))
    io.sun_fog_color = glm::mix(io.sun_fog_color, target.sun_fog_color, t);
  io.sun_fog_strength = glm::mix(io.sun_fog_strength, target.sun_fog_strength, t);
  if (usable_fog_rgb(target.fog_height_color))
    io.fog_height_color = glm::mix(io.fog_height_color, target.fog_height_color, t);
  if (target.fog_height_density > 0.05f || target.fog_height > 10.f)
  {
    io.fog_height = glm::mix(io.fog_height, target.fog_height, t);
    io.fog_height_scaler = glm::mix(io.fog_height_scaler, target.fog_height_scaler, t);
    io.fog_height_density = glm::mix(io.fog_height_density, target.fog_height_density, t);
    io.fog_z_scalar = glm::mix(io.fog_z_scalar, target.fog_z_scalar, t);
  }
  else if (!target_has_fog)
    io.fog_height_density = glm::mix(io.fog_height_density, 0.f, t);
  io.main_fog_start = glm::mix(io.main_fog_start, target.main_fog_start, t);
  io.main_fog_end = glm::mix(io.main_fog_end, target.main_fog_end, t);
  io.fog_start_offset = glm::mix(io.fog_start_offset, target.fog_start_offset, t);
  float target_hcoeff = 0.f;
  for (int i = 0; i < 4; ++i)
    target_hcoeff += std::abs(target.fog_height_coeff[i]);
  if (target_hcoeff > 1e-5f)
  {
    for (int i = 0; i < 4; ++i)
    {
      io.fog_height_coeff[i] = glm::mix(io.fog_height_coeff[i], target.fog_height_coeff[i], t);
      io.main_fog_coeff[i] = glm::mix(io.main_fog_coeff[i], target.main_fog_coeff[i], t);
    }
  }
  io.fog_rate = glm::mix(io.fog_rate, target.fog_rate, t);

  // Flags snap mid-transition so distance/density fog mode matches the destination zone.
  if (t >= 0.35f)
  {
    io.has_distance_fog = target.has_distance_fog;
    io.disable_sun_fog = target.disable_sun_fog;
  }
}

bool Skies::atmos_state_near(AtmosState const& a, AtmosState const& b)
{
  auto nearf = [](float x, float y) { return std::abs(x - y) < 1e-3f; };
  auto nearv = [&](glm::vec3 const& x, glm::vec3 const& y) {
    return glm::length(x - y) < 2e-3f;
  };

  if (a.has_distance_fog != b.has_distance_fog || a.disable_sun_fog != b.disable_sun_fog)
    return false;
  if (!nearf(a.fog_distance, b.fog_distance) || !nearf(a.fog_multiplier, b.fog_multiplier))
    return false;
  if (!nearf(a.light_fog_scaler, b.light_fog_scaler))
    return false;
  if (!nearf(a.fog_density, b.fog_density) || !nearf(a.fog_height, b.fog_height))
    return false;
  if (!nearf(a.fog_height_density, b.fog_height_density) || !nearf(a.fog_height_scaler, b.fog_height_scaler))
    return false;
  if (!nearf(a.fog_z_scalar, b.fog_z_scalar))
    return false;
  if (!nearv(a.fog_height_color, b.fog_height_color) || !nearv(a.sun_fog_color, b.sun_fog_color))
    return false;
  if (!nearv(a.end_fog_color, b.end_fog_color) || !nearf(a.sun_fog_strength, b.sun_fog_strength))
    return false;
  if (!nearv(a.color_set[LIGHT_GLOBAL_DIFFUSE], b.color_set[LIGHT_GLOBAL_DIFFUSE]))
    return false;
  if (!nearv(a.color_set[SKY_FOG_COLOR], b.color_set[SKY_FOG_COLOR]))
    return false;
  return true;
}

//! Diagnostic: one line per sky recalc, so it is visible at a glance which fog values
//! track the clock and which are frozen. Writes next to the executable.
void Skies::dump_fog_state(int time, glm::vec3 const& pos) const
{
  static std::mutex mutex;
  std::lock_guard<std::mutex> const lock(mutex);

  static int remaining = 2000;
  if (remaining-- <= 0)
  {
    return;
  }

  static std::ofstream file(
      (QCoreApplication::applicationDirPath() + "/noggit_fog_dump.txt").toStdString()
      , std::ios::out | std::ios::trunc);

  if (!file.is_open())
  {
    return;
  }

  glm::vec3 const fog = color_set[SKY_FOG_COLOR];
  glm::vec3 const atmos = atmosphere_fog_color();

  float start = 0.f;
  float end = 0.f;
  shading_fog_range(true, kModernViewDistanceYards, start, end);

  file << "t=" << time
       << " pos=(" << int(pos.x) << "," << int(pos.y) << "," << int(pos.z) << ")"
       << " skies=" << numSkies
       << " closest_id=" << _closest_light_id
       << " speed=" << _camera_speed_yds
       << " blend=" << _atmos_blend_elapsed << "/" << _atmos_blend_duration
       << " SKY_FOG_COLOR=(" << fog.x << "," << fog.y << "," << fog.z << ")"
       << " atmos_color=(" << atmos.x << "," << atmos.y << "," << atmos.z << ")"
       << " atmos_amount=" << atmosphere_sky_amount()
       << " has_distance_fog=" << (_has_distance_fog ? 1 : 0)
       << " fog_end=" << fog_distance_end()
       << " fog_start=" << fog_distance_start()
       << " main_fog_end=" << _main_fog_end
       << " density=" << _fog_density
       << " height=" << _fog_height
       << " height_scaler=" << _fog_height_scaler
       << " height_density=" << _fog_height_density
       << " z_scalar=" << _fog_z_scalar
       << " scaler=" << _light_fog_scaler
       << " start_offset=" << _fog_start_offset
       << " fog_rate=" << _fog_rate
       << " shading_start=" << start
       << " shading_end=" << end
       << " zones=" << zoneLightsWotlk.size();
  if (Sky const* box = find_skybox_source(skies, zoneLightsWotlk, pos))
  {
    auto param_opt = box->getCurrentParam();
    file << " skybox_light=" << box->getId()
         << " skybox_param=" << (param_opt.has_value() ? param_opt.value()->Id : 0)
         << " skybox_zone=" << (box->zone_light ? 1 : 0);
  }
  file << "\n";

  std::vector<Sky const*> ordered;
  ordered.reserve(skies.size());
  for (Sky const& sky : skies)
    ordered.push_back(&sky);
  std::sort(ordered.begin(), ordered.end(), [](Sky const* a, Sky const* b)
  {
    if (a->weight != b->weight)
      return a->weight > b->weight;
    return a->getId() < b->getId();
  });

  int listed = 0;
  constexpr int k_list = 8;
  for (Sky const* sky : ordered)
  {
    if (sky->weight <= 0.f && listed >= 1)
    {
      file << "    (" << (skies.size() - listed) << " more weight=0)\n";
      break;
    }
    if (listed++ >= k_list)
    {
      file << "    (" << (skies.size() - k_list) << " more)\n";
      break;
    }

    float const dist = glm::distance(pos, sky->pos);

    file << "    light id=" << sky->getId()
         << " global=" << (sky->global ? 1 : 0)
         << " zone=" << (sky->zone_light ? 1 : 0)
         << " pos=(" << int(sky->pos.x) << "," << int(sky->pos.y) << "," << int(sky->pos.z) << ")"
         << " r1=" << sky->r1
         << " r2=" << sky->r2
         << " dist=" << dist
         << " weight=" << sky->weight
         << " has_param=" << (sky->getCurrentParam().has_value() ? 1 : 0)
         << " has_skybox=" << (sky_has_skybox(*sky) ? 1 : 0)
         << "\n";
  }

  file.flush();
}

bool Skies::update_sky_colors(glm::vec3 pos, int time, bool global_only, float animtime_ms)
{
  if (numSkies == 0)
  {
    return false;
  }

  float dt_sec = 0.f;
  if (_last_animtime_ms >= 0.f)
  {
    // animtime can wrap or jump when the map reloads; clamp to a sane frame.
    float const raw = (animtime_ms - _last_animtime_ms) * 0.001f;
    dt_sec = (raw > 0.f && raw < 0.25f) ? raw : 0.f;
  }
  _last_animtime_ms = animtime_ms;

  // Recalc spatial blend often while moving so falloff rings feed the temporal ease.
  constexpr float k_min_sky_recalc_dist_sq = 2.f * 2.f;
  glm::vec3 const delta = pos - _last_pos;
  float const dist_sq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;

  bool const force = _force_update;
  bool const need_recalc = force || _last_time != time || dist_sq >= k_min_sky_recalc_dist_sq
                           || !_atmos_initialized;

  if (!need_recalc && !_atmos_blending)
  {
    return false;
  }

  AtmosState display_before{};
  if (need_recalc && _atmos_initialized && !force)
    capture_atmos_state(display_before);

  if (need_recalc)
  {
  _force_update = false;

  if (_last_recalc_animtime_ms >= 0.f && dist_sq > 0.f)
  {
    float const move_dt = (animtime_ms - _last_recalc_animtime_ms) * 0.001f;
    if (move_dt > 1e-4f && move_dt < 5.f)
    {
      float const speed = std::sqrt(dist_sq) / move_dt;
      _camera_speed_yds = glm::mix(_camera_speed_yds, speed, 0.35f);
    }
  }
  _last_recalc_animtime_ms = animtime_ms;

  bool const modern = noggit_use_modern_sky_lights();

  Sky* default_sky = findSkyWeights(pos);

  Sky* const primary = findClosestSkyByWeight();
  int const new_closest_id = primary
    ? primary->getId()
    : (default_sky ? default_sky->getId() : 0);
  bool const closest_changed = _closest_light_id != -1 && new_closest_id != _closest_light_id;

  // initialize lightning with default(global) light
  if (default_sky && default_sky->getCurrentParam().has_value())
  {
    for (int i = 0; i < NUM_SkyColorNames; ++i)
    {
      color_set[i] = default_sky->colorFor(i, time);
    }

    if (modern)
    {
      LightDataKeyframe kf;
      if (default_sky->lightDataFor(time, kf))
        apply_light_data_fog(kf);
      else
      {
        _has_distance_fog = true;
        _fog_distance = 6500.0f;
        _fog_multiplier = 0.92f;
        _light_fog_scaler = 0.1f;
        _fog_density = 0.f;
        _sun_fog_color = glm::vec3(0.f);
        _sun_fog_strength = 1.f;
      }
    }
    else
    {
      _has_distance_fog = true;
      float fog_distance = default_sky->floatParamFor(SKY_FOG_DISTANCE, time);
      _fog_distance = fog_distance == 0.0f ? 6500.0f : fog_distance;

      float fog_multiplier = default_sky->floatParamFor(SKY_FOG_MULTIPLIER, time);
      _fog_multiplier = fog_multiplier == 0.0f ? 0.1f : fog_multiplier;
      _light_fog_scaler = _fog_multiplier;
    }

    _celestial_glow = default_sky->floatParamFor(SKY_CELESTIAL_GLOW, time);
    _cloud_density = default_sky->floatParamFor(SKY_CLOUD_DENSITY, time);
    _unknown_float_param4 = default_sky->floatParamFor(SKY_UNK_FLOAT_PARAM_4, time);
    _unknown_float_param5 = default_sky->floatParamFor(SKY_UNK_FLOAT_PARAM_5, time);

    // param values
    auto param_opt = default_sky->getCurrentParam();
    if (param_opt.has_value())
    {
      SkyParam* const default_sky_param = param_opt.value();

      _river_shallow_alpha = default_sky_param->river_shallow_alpha();
      _river_deep_alpha = default_sky_param->river_deep_alpha();
      _ocean_shallow_alpha = default_sky_param->ocean_shallow_alpha();
      _ocean_deep_alpha = default_sky_param->ocean_deep_alpha();
      _glow = default_sky_param->glow();
    }
    else
    {
      // if no param data, use some default. TODO : check how client does it.
      _river_shallow_alpha = 0.5f;
      _river_deep_alpha = 1.0f;
      _ocean_shallow_alpha = 0.75f;
      _ocean_deep_alpha = 1.0f;
      _glow = 0.5f;
    }
  }
  else
  {
    LogError << "Failed to load default light. Something went seriously wrong. Potentially corrupt Light.dbc" << std::endl;

    for (int i = 0; i < NUM_SkyColorNames; ++i)
    {
      color_set[i] = glm::vec3(1.0f, 1.0f, 1.0f);
    }

    _fog_multiplier = 0.1f;
    _light_fog_scaler = 0.1f;
    _has_distance_fog = true;
    _fog_distance = 6500.0f;
    _fog_density = 0.f;
    _end_fog_color = glm::vec3(0.f);
    _end_fog_color_distance = 0.f;
    _sun_fog_color = glm::vec3(0.f);
    _sun_fog_strength = 1.f;
    _disable_sun_fog = false;
    _celestial_glow = 1.0f;
    _cloud_density = 1.0f;
    _unknown_float_param4 = 1.0f;
    _unknown_float_param5 = 1.0f;

    _river_shallow_alpha = 0.5f;
    _river_deep_alpha = 1.0f;
    _ocean_shallow_alpha = 0.75f;
    _ocean_deep_alpha = 1.0f;
    _glow = 0.5f;

  }

  if (!global_only)
  {
    // Blending interpolation with local lights
    for (size_t j = 0; j<skies.size(); j++) 
    {
      Sky const& sky = skies[j];

      if (sky.weight > 0.f)
      {
        // now calculate the color rows
        for (int i = 0; i < NUM_SkyColorNames; ++i) 
        {
          if ((sky.colorFor(i, time).x>1.0f) || (sky.colorFor(i, time).y>1.0f) || (sky.colorFor(i, time).z>1.0f))
          {
            LogDebug << "Sky " << j << " " << i << " is out of bounds!" << std::endl;
            continue;
          }
          auto timed_color = sky.colorFor(i, time);
          if (i == SKY_FOG_COLOR && !usable_fog_rgb(timed_color))
            continue;
          color_set[i] = glm::mix(color_set[i], timed_color, sky.weight);
        }

        auto param_opt = sky.getCurrentParam();
        if (param_opt.has_value())
        {
          SkyParam* default_sky_param = param_opt.value();

          float sky_weight_remain = (1.0f - sky.weight);

          if (modern)
          {
            LightDataKeyframe kf;
            if (sky.lightDataFor(time, kf))
              blend_light_data_fog(kf, sky.weight, sky_weight_remain);
          }
          else
          {
            float fog_distance = sky.floatParamFor(SKY_FOG_DISTANCE, time);
            if (fog_distance != 0.0f)
              _fog_distance = (_fog_distance * sky_weight_remain) + (fog_distance * sky.weight);

            float fog_multiplier = sky.floatParamFor(SKY_FOG_MULTIPLIER, time);
            if (fog_multiplier != 0.0f)
            {
              _fog_multiplier = (_fog_multiplier * sky_weight_remain) + (fog_multiplier * sky.weight);
              _light_fog_scaler = _fog_multiplier;
            }
          }

          _celestial_glow = (_celestial_glow * sky_weight_remain) + (sky.floatParamFor(SKY_CELESTIAL_GLOW, time) * sky.weight);
          _cloud_density = (_cloud_density * sky_weight_remain) + (sky.floatParamFor(SKY_CLOUD_DENSITY, time) * sky.weight);
          _unknown_float_param4 = (_unknown_float_param4 * sky_weight_remain) + (sky.floatParamFor(SKY_UNK_FLOAT_PARAM_4, time) * sky.weight);
          _unknown_float_param5 = (_unknown_float_param5 * sky_weight_remain) + (sky.floatParamFor(SKY_UNK_FLOAT_PARAM_5, time) * sky.weight);

          _river_shallow_alpha = (_river_shallow_alpha * sky_weight_remain) + (default_sky_param->river_shallow_alpha() * sky.weight);
          _river_deep_alpha = (_river_deep_alpha * sky_weight_remain) + (default_sky_param->river_deep_alpha() * sky.weight);
          _ocean_shallow_alpha = (_ocean_shallow_alpha * sky_weight_remain) + (default_sky_param->ocean_shallow_alpha() * sky.weight);
          _ocean_deep_alpha = (_ocean_deep_alpha * sky_weight_remain) + (default_sky_param->ocean_deep_alpha() * sky.weight);

          _glow = (_glow * sky_weight_remain) + (default_sky_param->glow() * sky.weight);
        }
        else
        {
          // if no data for param index, it just uses default values from global light, no blending
        }

      }

    }
  }

  // Highest-weight skybox flags (sun-fog disable, etc.).
  _disable_sun_fog = false;
  {
    float best_weight = -1.f;
    for (Sky const& sky : skies)
    {
      if (sky.weight <= best_weight)
        continue;
      auto param_opt = sky.getCurrentParam();
      if (!param_opt.has_value())
        continue;
      best_weight = sky.weight;
      _disable_sun_fog = (param_opt.value()->skyboxFlags & LIGHT_SKYBOX_DISABLE_SUN_FOG) != 0;
    }
  }

  // Classic WotLK uses an exponent > 1 so fog piles up in a short range.
  // Modern: quadratic-style rate over the visual-horizon FogStart/FogEnd.
  if (noggit_use_modern_sky_lights())
  {
    _fog_rate = 2.0f;
  }
  else if (_has_distance_fog)
  {
    const float fogEnd = fog_distance_end();
    const float fogStart = fog_distance_start();
    const float fogRange = fogEnd - fogStart;

    constexpr float fogFarClip = 1583.333374f;

    if (fogRange <= fogFarClip)
    {
      _fog_rate = ((1.0f - (fogRange / fogFarClip)) * 5.5f) + 1.5f;
    }
    else
    {
      _fog_rate = 1.5f;
    }
  }
  else
  {
    // Density/height atmosphere: keep a mild classic exponent if distance fog is re-enabled mid-blend.
    _fog_rate = 1.5f;
  }

  _last_pos = pos;
  _last_time = time;

  capture_atmos_state(_atmos_target);

  if (!_atmos_initialized || force)
  {
    _atmos_initialized = true;
    _atmos_blending = false;
    _atmos_blend_elapsed = 0.f;
    _closest_light_id = new_closest_id;
  }
  else if (closest_changed)
  {
    _atmos_from = display_before;
    _atmos_blend_elapsed = 0.f;
    _atmos_blend_duration = closest_light_blend_duration(_camera_speed_yds);
    _atmos_blending = true;
    _closest_light_id = new_closest_id;
  }
  else if (!_atmos_blending)
  {
    apply_atmos_state(_atmos_target);
    _closest_light_id = new_closest_id;
  }
  else
  {
    _closest_light_id = new_closest_id;
  }
  } // need_recalc

  if (_atmos_blending)
  {
    float blend_dt = dt_sec;
    if (blend_dt <= 0.f)
      blend_dt = 1.f / 60.f;

    _atmos_blend_elapsed += blend_dt;
    float const duration = std::max(_atmos_blend_duration, 0.001f);
    float const u = std::clamp(_atmos_blend_elapsed / duration, 0.f, 1.f);
    float const s = glm::smoothstep(0.f, 1.f, u);

    AtmosState cur = _atmos_from;
    mix_atmos_state(cur, _atmos_target, s);
    apply_atmos_state(cur);

    if (u >= 1.f || atmos_state_near(cur, _atmos_target))
    {
      apply_atmos_state(_atmos_target);
      _atmos_blending = false;
      _atmos_blend_elapsed = duration;
    }
  }

  _need_color_buffer_update = true;
  dump_fog_state(time, pos);
  return true;
}

bool Skies::draw(glm::mat4x4 const& model_view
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
                , bool draw_fog
                , OpenGL::program* particles_program
                , OpenGL::program* ribbons_program
                )
{
  (void)draw_fog;
  if (numSkies == 0)
  {
    return false;
  }

  if (!_uploaded)
  {
    upload();
  }

  if (_need_color_buffer_update)
  {
    update_color_buffer();
  }

  {
    OpenGL::Scoped::use_program shader {*_program.get()};

    if(_need_vao_update)
    {
      update_vao(shader);
    }

    {
      OpenGL::Scoped::vao_binder const _ (_vao);
       
      shader.uniform("model_view_projection", projection * model_view);
      shader.uniform("camera_pos", glm::vec3(camera_pos.x, camera_pos.y, camera_pos.z));
      shader.uniform("atmos_fog_color", atmosphere_fog_color());
      shader.uniform("atmos_fog_amount", atmosphere_sky_amount());

      gl.drawElements(GL_TRIANGLES, _indices_count, GL_UNSIGNED_SHORT, nullptr);
    }
  }

  if (draw_skybox)
  {
    bool combine_flag = false;
    bool has_skybox = false;

    Sky* best_sky = find_skybox_source(skies, zoneLightsWotlk, camera_pos);

    auto const draw_sky_model = [&](ModelInstance& model, float weight, int skybox_flags)
    {
      model.model->trans = weight;
      model.pos = camera_pos;

      // The dome is centred on the camera, so its scale does not change how much sky it
      // covers — but it does decide whether the frustum eats it. A fixed 0.1 pulled the
      // cloud sheets inside the 1.0 near plane, and clipping a sheet against the near
      // plane cuts it along a straight line, which is what showed up as hard edges
      // slicing across the sky. Size it off the model's own bounds so any skybox lands
      // well clear of the near plane and still inside the far plane.
      float const radius = std::max(model.model->bounding_box_radius, 1e-3f);
      float const target = std::max(200.f, cull_distance * 0.5f);
      model.scale = target / radius;
      model.recalcExtents();

      OpenGL::M2RenderState model_render_state;
      model_render_state.tex_arrays = {0, 0};
      model_render_state.tex_indices = {0, 0};
      model_render_state.tex_unit_lookups = {-1, -1};
      // Unlit like the client. The dome is camera-centered but scaled to hundreds of
      // yards so the near plane does not slice it — world fog would otherwise replace
      // the whole skybox. Keep unfogged locked across every M2 batch.
      model_render_state.unlit = true;
      model_render_state.unfogged = true;
      model_render_state.force_unfogged = true;
      m2_shader.uniform("blend_mode", 0);
      m2_shader.uniform("unfogged", 1);
      m2_shader.uniform("unlit", 1);
      m2_shader.uniform("tex_unit_lookup_1", 0);
      m2_shader.uniform("tex_unit_lookup_2", 0);
      m2_shader.uniform("terrain_uv_mask", 0);
      m2_shader.uniform("pixel_shader", 0);
      m2_shader.uniform("sky_atmos_amount", atmosphere_sky_amount());
      m2_shader.uniform("sky_atmos_color", atmosphere_fog_color());

      // FULL_DAY skyboxes follow Time: HH:MM. Everything else loops on World::animtime
      // (scrolling clouds, particles). Sky models are not in models_to_draw, so
      // WorldRender never clears anim_calculated for them — do that here or the
      // first pose is reused forever.
      int const skyboxtime = skybox_playback_animtime(animtime, time, model.model->get_anim_lenght(0), skybox_flags);
      model.model->anim_calculated = false;

      model.model->renderer()->draw(model_view
                                   , model
                                   , m2_shader
                                   , model_render_state
                                   , frustum
                                   , 1000000
                                   , camera_pos
                                   , skyboxtime
                                   , display_mode::in_3D
                                   , true
                                   , true);

      model.model->renderer()->drawPlacementEffects(model_view
                                                   , model.transformMatrix()
                                                   , projection * model_view
                                                   , particles_program
                                                   , ribbons_program);
    };

    if (best_sky)
    {
      has_skybox = true;
      SkyParam* curr_param = best_sky->getCurrentParam().value();
      if ((curr_param->skyboxFlags & LIGHT_SKYBOX_COMBINE))
        combine_flag = true;

      float const box_weight = std::max(best_sky->weight, 1.f);
      draw_sky_model(curr_param->skybox.value(), box_weight, curr_param->skyboxFlags);

      if (curr_param->celestial_skybox.has_value())
        draw_sky_model(curr_param->celestial_skybox.value(), box_weight, curr_param->skyboxFlags);
    }
    // if it's night, draw the stars
    if (light_stats.nightIntensity > 0 && (combine_flag || !has_skybox))
    {
      stars.model->trans = light_stats.nightIntensity;
      stars.pos = camera_pos;
      stars.scale = 0.1f;
      stars.recalcExtents();
    
      OpenGL::M2RenderState model_render_state;
      model_render_state.tex_arrays = {0, 0};
      model_render_state.tex_indices = {0, 0};
      model_render_state.tex_unit_lookups = {-1, -1};
      model_render_state.unlit = true;
      model_render_state.unfogged = true;
      model_render_state.force_unfogged = true;
      m2_shader.uniform("blend_mode", 0);
      m2_shader.uniform("unfogged", 1);
      m2_shader.uniform("unlit", 1);
      m2_shader.uniform("tex_unit_lookup_1", 0);
      m2_shader.uniform("tex_unit_lookup_2", 0);
      m2_shader.uniform("terrain_uv_mask", 0);
      m2_shader.uniform("pixel_shader", 0);
      m2_shader.uniform("sky_atmos_amount", atmosphere_sky_amount());
      m2_shader.uniform("sky_atmos_color", atmosphere_fog_color());

      stars.model->anim_calculated = false;
    
      stars.model->renderer()->draw(model_view
                                   , stars
                                   , m2_shader
                                   , model_render_state
                                   , frustum
                                   , 1000000
                                   , camera_pos
                                   , animtime
                                   , display_mode::in_3D
                                   , true
                                   , true);

      stars.model->renderer()->drawPlacementEffects(model_view
                                                   , stars.transformMatrix()
                                                   , projection * model_view
                                                   , particles_program
                                                   , ribbons_program);
    }
  }

  m2_shader.uniform("sky_atmos_amount", 0.f);

  return true;
}

void Skies::drawLightingSpheres (glm::mat4x4 const& model_view
  , glm::mat4x4 const& projection
  , glm::vec3 const& camera_pos
  , math::frustum const& frustum
  , const float& cull_distance
)
{
  for (Sky& sky : skies)
  {
    if (glm::distance(sky.pos, camera_pos) <= cull_distance) // TODO: frustum cull here
    {
        glm::vec4 diffuse = { color_set[LIGHT_GLOBAL_DIFFUSE], 1.f };
        glm::vec4 ambient = { color_set[LIGHT_GLOBAL_AMBIENT], 1.f };

        Log << sky.getId() << " <=> (x,y,z) : " << sky.pos.x << "," << sky.pos.y << "," << sky.pos.z << " -- r1 : " << sky.r1 << " -- r2 : " << sky.r2 << std::endl;

        _sphere_render.draw(model_view * projection, sky.pos, ambient, sky.r1, 32, 18, 1.f);
        _sphere_render.draw(model_view * projection, sky.pos, diffuse, sky.r2, 32, 18, 1.f);
    }
  }
}

void Skies::drawLightingSphereHandles (glm::mat4x4 const& model_view
  , glm::mat4x4 const& projection
  , glm::vec3 const& camera_pos
  , math::frustum const& frustum
  , const float& cull_distance
  , bool draw_spheres)
{
  for (Sky& sky : skies)
  {
    if (glm::distance(sky.pos, camera_pos) - sky.r2 <= cull_distance) // TODO: frustum cull here
    {

      _sphere_render.draw(model_view * projection, sky.pos, {1.f, 0.f, 0.f, 1.f}, 5.f);

      if (sky.selected())
      {
        glm::vec3 diffuse = color_set[LIGHT_GLOBAL_DIFFUSE];
        glm::vec3 ambient = color_set[LIGHT_GLOBAL_AMBIENT];
        _sphere_render.draw(model_view * projection, sky.pos, {ambient.x, ambient.y, ambient.z, 0.3}, sky.r1);
        _sphere_render.draw(model_view * projection, sky.pos, {diffuse.x, diffuse.y, diffuse.z, 0.3}, sky.r2);
      }
    }
  }
}

bool Skies::hasSkies() const
{
  return numSkies > 0;
}

float Skies::river_shallow_alpha() const
{
  return _river_shallow_alpha;
}

float Skies::river_deep_alpha() const
{
  return _river_deep_alpha;
}

float Skies::ocean_shallow_alpha() const
{
  return _ocean_shallow_alpha;
}

float Skies::ocean_deep_alpha() const
{
  return _ocean_deep_alpha;
}

float Skies::fog_distance_end() const
{
  // Classic Light.dbc FogEnd is stored ×36; modern LightData FogEnd is already yards.
  // When modern FogEnd==0, `_fog_distance` is a cull/horizon fallback only.
  if (noggit_use_modern_sky_lights())
    return _fog_distance;
  return _fog_distance / 36.f;
}

float Skies::fog_distance_start() const
{
  return fog_distance_end() * _fog_multiplier;
}

float Skies::fog_distance_multiplier() const
{
  return _fog_multiplier;
}

bool Skies::has_distance_fog() const
{
  return _has_distance_fog;
}

void Skies::shading_fog_range(bool draw_fog, float view_distance, float& start, float& end) const
{
  start = 0.f;
  end = 0.f;
  if (!draw_fog)
    return;

  // wowdev CalcColors replaces FogEnd with the camera far clip once FogEnd is
  // past ~28 yards. Noggit's editor far plane is 10000 yards; using that as
  // FogEnd stretched the ramp so harbor mountains (2–4k yards) stayed sharp.
  // Complete the fade at the visual horizon; stay fully fogged to far clip.
  float const clip = std::max(view_distance, 1.f);
  end = noggit_use_modern_sky_lights()
    ? std::min(clip, kModernDistanceFogEndYards)
    : clip;

  // wowdev: FogScaler is clamped to [-1,1], then max(0) before
  // FogStart = FogEnd * FogScaler + FogStartOffset.
  float scaler = std::max(0.f, std::clamp(_light_fog_scaler, -1.f, 1.f));
  // Most Kul Tiras params store FogEnd=0 and FogScaler=0 (height fog only).
  // Boralus outdoor LightData 1629 uses FogScaler 0.2 — a slow ramp to far clip.
  constexpr float kSlowDistanceFogScaler = 0.2f;
  if (scaler < 1e-4f)
    scaler = kSlowDistanceFogScaler;

  start = end * scaler + _fog_start_offset;
  if (_main_fog_start > 0.f)
    start = std::max(start, _main_fog_start);

  if (start >= end)
    start = end * kSlowDistanceFogScaler;
  start = std::clamp(start, 0.f, end - 1.f);
}

float Skies::light_fog_scaler() const
{
  return _light_fog_scaler;
}

float Skies::celestial_glow() const
{
  return _celestial_glow;
}

float Skies::cloud_density() const
{
  return _cloud_density;
}

float Skies::unknown_float_param4() const
{
  return _unknown_float_param4;
}

float Skies::unknown_float_param5() const
{
  return _unknown_float_param5;
}

float Skies::glow() const
{
  return _glow;
}

float Skies::fogRate() const
{
  return _fog_rate;
}

glm::vec3 Skies::atmosphere_fog_color() const
{
  glm::vec3 c = color_set[SKY_FOG_COLOR];
  if (!usable_fog_rgb(c))
    c = color_set[SKY_COLOR_SMOG];
  if (!usable_fog_rgb(c))
    c = color_set[SKY_COLOR_BAND2];
  return c;
}

float Skies::atmosphere_sky_amount() const
{
  return 0.12f;
}

float Skies::fog_density() const
{
  return _fog_density;
}

glm::vec3 Skies::end_fog_color() const
{
  return _end_fog_color;
}

float Skies::end_fog_color_distance() const
{
  return _end_fog_color_distance;
}

glm::vec3 Skies::sun_fog_color() const
{
  return _sun_fog_color;
}

float Skies::sun_fog_strength() const
{
  return _sun_fog_strength;
}

bool Skies::sun_fog_enabled() const
{
  return !_disable_sun_fog;
}

glm::vec3 Skies::fog_height_color() const
{
  return _fog_height_color;
}

float Skies::fog_height() const
{
  return _fog_height;
}

float Skies::fog_height_scaler() const
{
  return _fog_height_scaler;
}

float Skies::fog_height_density() const
{
  return _fog_height_density;
}

float Skies::fog_z_scalar() const
{
  return _fog_z_scalar;
}

std::array<float, 4> Skies::fog_height_coeff() const
{
  return {_fog_height_coeff[0], _fog_height_coeff[1], _fog_height_coeff[2], _fog_height_coeff[3]};
}

std::array<float, 4> Skies::main_fog_coeff() const
{
  return {_main_fog_coeff[0], _main_fog_coeff[1], _main_fog_coeff[2], _main_fog_coeff[3]};
}

void Skies::unload()
{
  _program.reset();
  _vertex_array.unload();
  _buffers.unload();
  _sphere_render.unload();

  _uploaded = false;
  _need_vao_update = true;

}

void Skies::force_update()
{
  _force_update = true;
}

void Skies::upload()
{
  _program.reset(new OpenGL::program(
    {
        {GL_VERTEX_SHADER, R"code(
#version 330 core

uniform mat4 model_view_projection;
uniform vec3 camera_pos;

in vec3 position;
in vec3 color;

out vec3 f_color;

void main()
{
  vec4 pos = vec4(position + camera_pos, 1.f);
  gl_Position = model_view_projection * pos;
  f_color = color;
}
)code" }
        , {GL_FRAGMENT_SHADER, R"code(
#version 330 core

in vec3 f_color;

uniform vec3 atmos_fog_color;
uniform float atmos_fog_amount;

out vec4 out_color;

void main()
{
  out_color = vec4(mix(f_color, atmos_fog_color, clamp(atmos_fog_amount, 0.0, 1.0)), 1.0);
}
)code" }
    }
  ));

  _vertex_array.upload();
  _buffers.upload();

  std::vector<glm::vec3> vertices;
  std::vector<std::uint16_t> indices;

  glm::vec3 basepos1[cnum], basepos2[cnum];

  for (int h = 0; h < hseg; h++)
  {
    for (int i = 0; i < cnum; ++i)
    {
      basepos1[i] = basepos2[i] = glm::vec3(glm::cos(math::radians(angles[i])._) * rad, glm::sin(math::radians(angles[i])._)*rad, 0);

      math::rotate(0, 0, &basepos1[i].x, &basepos1[i].z, math::radians(glm::pi<float>() *2.0f / hseg * h));
      math::rotate(0, 0, &basepos2[i].x, &basepos2[i].z, math::radians(glm::pi<float>() *2.0f / hseg * (h + 1)));
    }

    for (int v = 0; v < cnum - 1; v++)
    {
      int start = static_cast<int>(vertices.size());

      vertices.push_back(basepos2[v]);
      vertices.push_back(basepos1[v]);
      vertices.push_back(basepos1[v + 1]);
      vertices.push_back(basepos2[v + 1]);

      indices.push_back(start+0);
      indices.push_back(start+1);
      indices.push_back(start+2);

      indices.push_back(start+2);
      indices.push_back(start+3);
      indices.push_back(start+0);
    }
  }

  gl.bufferData<GL_ARRAY_BUFFER, glm::vec3>(_vertices_vbo, vertices, GL_STATIC_DRAW);
  gl.bufferData<GL_ELEMENT_ARRAY_BUFFER, std::uint16_t>(_indices_vbo, indices, GL_STATIC_DRAW);

  _indices_count = static_cast<int>(indices.size());

  _uploaded = true;
  _need_vao_update = true;
}

void Skies::update_vao(OpenGL::Scoped::use_program& shader)
{
  OpenGL::Scoped::index_buffer_manual_binder indices_binder (_indices_vbo);

  {
    OpenGL::Scoped::vao_binder const _ (_vao);

    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> vertices_buffer (_vertices_vbo);
    shader.attrib("position", 3, GL_FLOAT, GL_FALSE, 0, 0);

    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> colors_buffer (_colors_vbo);
    shader.attrib("color", 3, GL_FLOAT, GL_FALSE, 0, 0);

    indices_binder.bind();
  }

  _need_vao_update = false;
}

void Skies::update_color_buffer()
{
  std::vector<glm::vec3> colors;

  for (int h = 0; h < hseg; h++)
  {
    for (int v = 0; v < cnum - 1; v++)
    {
      colors.push_back(color_set[skycolors[v]]);
      colors.push_back(color_set[skycolors[v]]);
      colors.push_back(color_set[skycolors[v + 1]]);
      colors.push_back(color_set[skycolors[v + 1]]);
    }
  }

  gl.bufferData<GL_ARRAY_BUFFER, glm::vec3>(_colors_vbo, colors, GL_STATIC_DRAW);

  _need_vao_update = true;
}


void OutdoorLightStats::interpolate(OutdoorLightStats *a, OutdoorLightStats *b, float r)
{
  static constexpr unsigned DayNight_SecondsPerDay = 86400;

  float progressDayAndNight = r / DayNight_SecondsPerDay;

  float phiValue = 0;
  const float thetaValue = 3.926991f;
  const float phiTable[4] =
    {
      2.2165682f,
      1.9198623f,
      2.2165682f,
      1.9198623f
    };

  unsigned currentPhiIndex = static_cast<unsigned>(progressDayAndNight / 0.25f);
  if (currentPhiIndex > 3)
    currentPhiIndex = 3;
  unsigned nextPhiIndex = (currentPhiIndex < 3) ? currentPhiIndex + 1 : 0;

  // Lerp between the current value of phi and the next value of phi
  {
    float transitionProgress = (progressDayAndNight / 0.25f) - currentPhiIndex;

    float currentPhiValue = phiTable[currentPhiIndex];
    float nextPhiValue = phiTable[nextPhiIndex];

    phiValue = glm::mix(currentPhiValue, nextPhiValue, transitionProgress);
  }

  // Convert from Spherical Position to Cartesian coordinates
  float sinPhi = glm::sin(phiValue);
  float cosPhi = glm::cos(phiValue);

  float sinTheta = glm::sin(thetaValue);
  float cosTheta = glm::cos(thetaValue);

  dayDir.x = sinPhi * cosTheta;
  dayDir.y = sinPhi * sinTheta;
  dayDir.z = cosPhi;

  float ir = 1.0f - progressDayAndNight;
  nightIntensity = a->nightIntensity * ir + b->nightIntensity * progressDayAndNight;
}

OutdoorLighting::OutdoorLighting()
{

  static constexpr std::array<int, 24> night_hours =
    {1, 1, 1, 1, 1, 1,
     0, 0, 0, 0, 0, 0,
     0, 0, 0, 0, 0, 0,
     0, 0, 0, 0, 1, 1};

  for (int i = 0; i < 24; ++i)
  {
    OutdoorLightStats ols;
    ols.nightIntensity = night_hours[i];
    lightStats.push_back(ols);
  }
}

OutdoorLightStats OutdoorLighting::getLightStats(int time)
{
  // ASSUME: only 24 light info records, one for each whole hour
  //! \todo  generalize this if the data file changes in the future

  int normalized_time ((static_cast<int>(time) % DAY_DURATION) / 2);

  static constexpr unsigned DayNight_SecondsPerDay = 86400;

  // time is in half-minutes (0..DAY_DURATION); each step is 30 seconds of in-game day.
  long progressDayAndNight = (static_cast<long>(time) % DAY_DURATION) * 30L;

  while (progressDayAndNight < 0 || progressDayAndNight > DayNight_SecondsPerDay)
  {
    if (progressDayAndNight > DayNight_SecondsPerDay)
      progressDayAndNight -= DayNight_SecondsPerDay;

    if (progressDayAndNight < 0)
      progressDayAndNight += DayNight_SecondsPerDay;
  }

  OutdoorLightStats out;

  OutdoorLightStats *a, *b;
  int ta = normalized_time / 60;
  int tb = (ta + 1) % 24;

  a = &lightStats[ta];
  b = &lightStats[tb];

  out.interpolate(a, b, progressDayAndNight);

  return out;
}

bool Sky::operator<(const Sky& s) const
{
  if (global) return false;
  else if (s.global) return true;
  else return r2 < s.r2;
}

bool Sky::selected() const
{
  return _selected;
}

void Sky::save_to_dbc()
{
  // Save Light.dbc record
  // find new empty ID : gLightDB.getEmptyRecordID(); .prob do it when creating new light instead.
  try 
  {
    // assuming a new unused id is already set with is_new_record
    DBCFile::Record lightDbRecord = is_new_record ? gLightDB.addRecord(Id) : gLightDB.getByID(Id);

    if (is_new_record)
        lightDbRecord.write(LightDB::Map, mapId);

    lightDbRecord.write(LightDB::PositionX, pos.x * skymul);
    lightDbRecord.write(LightDB::PositionY, pos.y * skymul);
    lightDbRecord.write(LightDB::PositionZ, pos.z * skymul);
    lightDbRecord.write(LightDB::RadiusInner, r1 * skymul);
    lightDbRecord.write(LightDB::RadiusOuter,r2 * skymul);

    bool save_param_dbc = false;
    bool save_colors_dbc = false;
    bool save_floats_dbc = false;
    bool save_skybox_dbc = false;

    for (int param_id = 0; param_id < NUM_SkyFloatParamsNames; param_id++)
    {
      auto param_opt = getCurrentParam();
      if (!param_opt.has_value())
        continue;

      SkyParam* sky_param = param_opt.value();
      if (sky_param == nullptr)
        continue;

      assert(sky_param->Id > 0);

      // This is weird. Id assignation for new records need to be done either now or before.
      // int lightParam_dbc_id = sky_param->_is_new_param_record ? gLightParamsDB.getEmptyRecordID() 
      //                                                         : sky_param->Id;
      // assuming Id was properly set
      int lightParam_dbc_id = sky_param->Id;

      lightDbRecord.write(LightDB::DataIDs + param_id, lightParam_dbc_id);

      if (lightParam_dbc_id == 0)
      {
        continue;
      }

      // save lightparams.dbc
      if (sky_param->_need_save || sky_param->_is_new_param_record)
      {
          save_param_dbc = true;
          try
                {
                    DBCFile::Record light_param = sky_param->_is_new_param_record ? gLightParamsDB.addRecord(lightParam_dbc_id)
                        : gLightParamsDB.getByID(lightParam_dbc_id);

                    light_param.write(LightParamsDB::highlightSky, int(sky_param->highlight_sky()));
                    light_param.write(LightParamsDB::water_shallow_alpha, sky_param->river_shallow_alpha());
                    light_param.write(LightParamsDB::water_deep_alpha, sky_param->river_deep_alpha());
                    light_param.write(LightParamsDB::ocean_shallow_alpha, sky_param->ocean_shallow_alpha());
                    light_param.write(LightParamsDB::ocean_deep_alpha, sky_param->ocean_deep_alpha());
                    light_param.write(LightParamsDB::glow, sky_param->glow());

                    if (sky_param->skybox.has_value()) // TODO skybox dbc
                    {
                        // try to find an existing record with those params
                        bool exists = false;
                        for (DBCFile::Iterator i = gLightSkyboxDB.begin(); i != gLightSkyboxDB.end(); ++i)
                        {
                            if (i->getString(LightSkyboxDB::filename) == sky_param->skybox.value().model->file_key().filepath()
                                && i->getInt(LightSkyboxDB::flags) == sky_param->skyboxFlags)
                            {
                                int id = i->getInt(LightSkyboxDB::ID);
                                light_param.write(LightParamsDB::skybox, id);
                                exists = true;
                                break;
                            }
                        }

                        if (!exists) // doesn't exist, create a new record
                        {
                          int new_skybox_dbc_id = gLightSkyboxDB.getEmptyRecordID();
                          DBCFile::Record rec = gLightSkyboxDB.addRecord(new_skybox_dbc_id);
                          rec.writeString(LightSkyboxDB::filename, sky_param->skybox.value().model->file_key().filepath());
                          rec.write(LightSkyboxDB::flags, sky_param->skyboxFlags);

                          gLightSkyboxDB.save();
                          
                          light_param.write(LightParamsDB::skybox, new_skybox_dbc_id);
                        }
                    }
                    else
                        light_param.write(LightParamsDB::skybox, 0);
                }
          catch (DBCFile::NotFound)
          {
              assert(false);
              LogError << "When trying to get the lightparams for the entry " << lightParam_dbc_id << " in LightParams.dbc" << std::endl;

              // failsafe, don't point to new id that couldn't be created
              if (sky_param->_is_new_param_record)
                  lightDbRecord.write(LightDB::DataIDs + param_id, 0);
          }
      }

      // save LightIntBand.dbc
      if (sky_param->_colors_need_save || sky_param->_is_new_param_record)
      {
        save_colors_dbc = true;
        int light_int_start = (lightParam_dbc_id * NUM_SkyColorNames) - (NUM_SkyColorNames - 1);

        for (int i = 0; i < NUM_SkyColorNames; ++i)
        {
          try
          {
            DBCFile::Record rec = sky_param->_is_new_param_record ? gLightIntBandDB.addRecord(light_int_start + i) 
                                                                  : gLightIntBandDB.getByID(light_int_start + i);

            int entries = static_cast<int>(sky_param->colorRows[i].size());

            rec.write(LightIntBandDB::Entries, entries); // nb of entries

            // write all entries to cleanup data
            for (int l = 0; l < 16; l++)
            {
              if (l >= entries)
              {
                rec.write(LightIntBandDB::Times + l, 0);
                rec.write(LightIntBandDB::Values + l, 0);
              }
              else
              {
                rec.write(LightIntBandDB::Times + l, sky_param->colorRows[i][l].time);
                
                int rebuilt_color_int = static_cast<int>(sky_param->colorRows[i][l].color.z * 255.0f)
                    + (static_cast<int>(sky_param->colorRows[i][l].color.y * 255.0f) << 8)
                    + (static_cast<int>(sky_param->colorRows[i][l].color.x * 255.0f) << 16);
                rec.write(LightIntBandDB::Values + l, rebuilt_color_int);
              }
            }
            // sky_param->_colors_need_save = false;
          }
          catch (...)
          {
              assert(false);
              LogError << "When trying to save sky colors, sky id : " << lightDbRecord.getInt(LightDB::ID) << std::endl;
          }
        }
      }

      // save LightFloatBand.dbc
      if (sky_param->_floats_need_save || sky_param->_is_new_param_record)
      {
        save_floats_dbc = true;
        int light_float_start = (lightParam_dbc_id * NUM_SkyFloatParamsNames) - (NUM_SkyFloatParamsNames - 1);

        for (int i = 0; i < NUM_SkyFloatParamsNames; ++i)
        {
          try
          {
            DBCFile::Record rec = sky_param->_is_new_param_record ? gLightFloatBandDB.addRecord(light_float_start + i) 
                                                                  : gLightFloatBandDB.getByID(light_float_start + i);
            int entries = static_cast<int>(sky_param->floatParams[i].size());

            rec.write(LightFloatBandDB::Entries, entries); // nb of entries

            // write all entries to cleanup data
            for (int l = 0; l < 16; l++)
            {
              if (l >= entries)
              {
                rec.write(LightFloatBandDB::Times + l, 0);
                rec.write(LightFloatBandDB::Values + l, 0.0f);
              }
              else
              {
                rec.write(LightFloatBandDB::Times + l, sky_param->floatParams[i][l].time);
                rec.write(LightFloatBandDB::Values + l, sky_param->floatParams[i][l].value);
              }
            }
            // sky_param->_floats_need_save = false;
          }
          catch (...)
          {
            LogError << "Error when trying to save sky float params, sky id : " << lightDbRecord.getInt(LightDB::ID) << std::endl;
          }
        }
      }

      // sky_param->_need_save = false;
      sky_param->_is_new_param_record = false;
    }

    gLightDB.save();
    if (save_colors_dbc)
        gLightIntBandDB.save();
    if (save_colors_dbc)
        gLightFloatBandDB.save();
    if (save_param_dbc)
        gLightParamsDB.save();

    is_new_record = false;
  }
  catch (DBCFile::AlreadyExists)
  {
    LogError << "DBCFile::AlreadyExists When trying to add light.dbc record for the entry " << Id << std::endl;
    assert(false);
  }
  catch (DBCFile::NotFound)
  {
    LogError << "DBCFile::NotFound When trying to add light.dbc record for the entry " << Id << std::endl;
    assert(false);
  }
  catch (...)
  {
    LogError << "Unknown exception When trying to add light.dbc record for the entry " << Id << std::endl;
    assert(false);
  }

}
