// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/Misc.h>
#include <noggit/Model.h>
#include <noggit/Particle.h>
#include <noggit/TextureManager.h>
#include <noggit/rendering/ModelRender.hpp>
#include <opengl/context.hpp>
#include <opengl/context.inl>
#include <opengl/shader.hpp>
#include <opengl/texture.hpp>
#include <ClientFile.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>
#include <type_traits>


static blp_texture* resolve_m2_texture(Model* model, uint16_t tex_id)
{
  if (!model)
  {
    return nullptr;
  }

  if (tex_id >= model->_textures.size())
  {
    return nullptr;
  }

  if (tex_id < model->_specialTextures.size() && model->_specialTextures[tex_id] != -1)
  {
    auto const it = model->_replaceTextures.find(static_cast<std::size_t>(model->_specialTextures[tex_id]));
    if (it == model->_replaceTextures.end())
    {
      return nullptr;
    }
    return it->second.get();
  }

  return model->_textures[tex_id].get();
}

static bool bind_m2_array_texture(Model* model, uint16_t lookup_id, OpenGL::Scoped::use_program& shader
                                , int unit, char const* sampler_name, char const* index_name)
{
  blp_texture* tex = resolve_m2_texture(model, lookup_id);
  if (!tex)
  {
    return false;
  }

  tex->upload();
  if (!tex->is_uploaded())
  {
    return false;
  }

  OpenGL::texture::set_active_texture(unit);
  gl.bindTexture(GL_TEXTURE_2D_ARRAY, tex->texture_array());
  shader.uniform(sampler_name, unit);
  shader.uniform(index_name, tex->array_index());
  return true;
}

static const unsigned int MAX_PARTICLES = 10000;

static bool particle_vec_finite(glm::vec3 const& v)
{
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

static float fp69(std::uint16_t raw)
{
  return static_cast<std::int16_t>(raw) / 512.f;
}

static float fp25(std::int8_t raw)
{
  return static_cast<float>(raw) / 32.f;
}

static glm::vec3 decode_compressed_gravity(float bits)
{
  std::int8_t x = 0;
  std::int8_t y = 0;
  std::int16_t z = 0;
  std::memcpy(&x, &bits, 1);
  std::memcpy(&y, reinterpret_cast<char*>(&bits) + 1, 1);
  std::memcpy(&z, reinterpret_cast<char*>(&bits) + 2, 2);

  glm::vec3 dir(static_cast<float>(x) / 128.f, static_cast<float>(y) / 128.f, 0.f);
  float const xy2 = glm::dot(dir, dir);
  float zc = std::sqrt(std::max(0.f, 1.f - xy2));
  float mag = static_cast<float>(z) * 0.04238648f;
  if (mag < 0.f)
  {
    zc = -zc;
    mag = -mag;
  }
  dir.z = zc;
  return dir * mag;
}

template<typename T>
static void read_fblock(BlizzardArchive::ClientFile const& f, FakeAnimationBlock const& block
                      , std::vector<std::uint16_t>& times, std::vector<T>& keys)
{
  times.clear();
  keys.clear();
  if (block.nTimes == 0 || block.nKeys == 0)
  {
    return;
  }
  std::uint64_t const tbytes = static_cast<std::uint64_t>(block.nTimes) * sizeof(std::uint16_t);
  std::uint64_t const kbytes = static_cast<std::uint64_t>(block.nKeys) * sizeof(T);
  if (block.ofsTimes > f.getSize() || tbytes > f.getSize() - block.ofsTimes)
  {
    return;
  }
  if (block.ofsKeys > f.getSize() || kbytes > f.getSize() - block.ofsKeys)
  {
    return;
  }
  auto const* tp = f.get<std::uint16_t>(block.ofsTimes);
  auto const* kp = f.get<T>(block.ofsKeys);
  if (!tp || !kp)
  {
    return;
  }
  times.assign(tp, tp + block.nTimes);
  keys.assign(kp, kp + block.nKeys);
  std::size_t const n = std::min(times.size(), keys.size());
  times.resize(n);
  keys.resize(n);
}

template<typename TimeT, typename T>
static T sample_ramp(std::vector<TimeT> const& times, std::vector<T> const& keys, float life01)
{
  if (keys.empty())
  {
    return T{};
  }
  if (keys.size() == 1 || times.size() < 2)
  {
    return keys.front();
  }

  float const tmax = static_cast<float>(times.back() ? times.back() : 1);
  float const t = glm::clamp(life01, 0.f, 1.f) * tmax;
  std::size_t pos = 0;
  for (std::size_t i = 0; i + 1 < times.size(); ++i)
  {
    if (t >= static_cast<float>(times[i]) && t < static_cast<float>(times[i + 1]))
    {
      pos = i;
      break;
    }
    pos = i;
  }
  if (pos + 1 >= keys.size() || pos + 1 >= times.size())
  {
    return keys.back();
  }

  float const t1 = static_cast<float>(times[pos]);
  float const t2 = static_cast<float>(times[pos + 1]);
  float const u = (t2 > t1) ? (t - t1) / (t2 - t1) : 0.f;
  if constexpr (std::is_integral_v<T>)
  {
    return static_cast<T>(glm::mix(static_cast<float>(keys[pos]), static_cast<float>(keys[pos + 1]), u) + 0.5f);
  }
  else
  {
    return glm::mix(keys[pos], keys[pos + 1], u);
  }
}

static glm::vec3 color_to_unit(glm::vec3 c)
{
  float const m = std::max({c.x, c.y, c.z, 0.f});
  // Byte-range keys sit around 0..255. Glow tracks are often HDR (1..4);
  // dividing those by 255 made overlapping addites a dim yellow haze.
  if (m > 8.f)
  {
    c /= 255.f;
  }
  return glm::max(c, glm::vec3(0.f));
}

static std::unique_ptr<ParticleEmitter> make_emitter(int emitter_type)
{
  switch (emitter_type)
  {
  case 2: return std::make_unique<SphereParticleEmitter>();
  case 3: return std::make_unique<SplineParticleEmitter>();
  case 4: return std::make_unique<BoneParticleEmitter>();
  default: return std::make_unique<PlaneParticleEmitter>();
  }
}

static void apply_particle_blend(int blend, bool cata_layout, float& alpha_test)
{
  alpha_test = -1.f;
  // Depth writes stay off: the caller sets GL_FALSE. Opaque/AlphaKey z-write
  // punched holes in later additive emitters and in the water plane.

  auto apply_egx = [&](int mode)
  {
    switch (mode)
    {
    case 0: // GxBlend_Opaque
      gl.disable(GL_BLEND);
      break;
    case 1: // GxBlend_AlphaKey
      gl.disable(GL_BLEND);
      alpha_test = 0.5f;
      break;
    case 2: // GxBlend_Alpha
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      break;
    case 3: // GxBlend_Add
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE);
      break;
    case 4: // GxBlend_Mod
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_DST_COLOR, GL_ZERO);
      break;
    case 5: // GxBlend_Mod2x
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_DST_COLOR, GL_SRC_COLOR);
      break;
    case 6: // GxBlend_ModAdd
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_DST_COLOR, GL_ONE);
      break;
    case 7: // GxBlend_InvSrcAlphaAdd
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_ONE_MINUS_SRC_ALPHA, GL_ONE);
      break;
    case 10: // GxBlend_NoAlphaAdd
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_ONE, GL_ONE);
      break;
    case 13: // GxBlend_BlendAdd
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      break;
    default:
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE);
      break;
    }
  };

  // wowdev M2/Rendering: CParticleMat->blending = s_gxBlend[blendingType].
  // Recent clients map that 1:1 onto EGxBlend, so type 3 is Add (soft stacked
  // glow). The wiki "Particle Blendings" 0-4 table is vanilla-era: type 3 is
  // AlphaTest, which is why Legion glows rendered as hard mushroom sprites.
  if (cata_layout)
  {
    if (blend == 1)
    {
      // EGxBlend 1 is AlphaKey. Particle BLPs are additive-authored (RGB glow,
      // alpha=1); AlphaKey painted those black fields as solid cards.
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_COLOR, GL_ONE);
      return;
    }
    if (blend == 4)
    {
      // EGxBlend 4 is Mod. M2BLEND 4 is Add, and glow emitters still store 4.
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE);
      return;
    }
    apply_egx(blend);
    return;
  }

  if (blend >= 0 && blend <= 4)
  {
    switch (blend)
    {
    case 0:
      gl.disable(GL_BLEND);
      break;
    case 1:
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_COLOR, GL_ONE);
      break;
    case 2:
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      break;
    case 3:
      gl.disable(GL_BLEND);
      alpha_test = 0.5f;
      break;
    case 4:
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE);
      break;
    }
    return;
  }

  apply_egx(blend);
}

ParticleSystem::ParticleSystem(Model* model_
                               , const BlizzardArchive::ClientFile& f
                               , const ModelParticleEmitterDef &mta
                               , bool cata_layout
                               , ModelParticleEmitterDefCata const* cata
                               , ParticleExtendedParams ext
                               , int *globals
                               , Animation::M2AnimFileList const& animation_files
                               , Noggit::NoggitRenderContext context)
  : model (model_)
  , emitter_type(mta.EmitterType)
  , emitter (make_emitter(mta.EmitterType))
  , speed (mta.EmissionSpeed, f, globals, animation_files)
  , variation (mta.SpeedVariation, f, globals, animation_files)
  , spread (mta.VerticalRange, f, globals, animation_files)
  , lat (mta.HorizontalRange, f, globals, animation_files)
  , gravity (mta.Gravity, f, globals, animation_files)
  , lifespan (mta.Lifespan, f, globals, animation_files)
  , rate (mta.EmissionRate, f, globals, animation_files)
  , areaw (mta.EmissionAreaWidth, f, globals, animation_files)
  , areal (mta.EmissionAreaLength, f, globals, animation_files)
  , z_source_track (mta.zSource, f, globals, animation_files)
  , enabled (mta.en, f, globals, animation_files)
  , scale_vary(mta.p.scale_vary)
  , lifespan_variation(mta.lifespanVariation)
  , emission_rate_variation(mta.emissionRateVariation)
  , tail_length(mta.p.tail_length)
  , drag(mta.p.drag)
  , base_spin(mta.p.base_spin)
  , base_spin_variation(mta.p.base_spin_variation)
  , spin_speed(mta.p.spin_speed)
  , spin_speed_variation(mta.p.spin_speed_variation)
  , follow_speed1(mta.p.follow_speed1)
  , follow_scale1(mta.p.follow_scale1)
  , follow_speed2(mta.p.follow_speed2)
  , follow_scale2(mta.p.follow_scale2)
  , twinkle_speed(mta.p.twinkle_speed)
  , twinkle_percent(mta.p.twinkle_percent)
  , pos (fixCoordSystem(mta.pos))
  , blend (mta.blend)
  , manim (0)
  , mtime (0)
  , manimtime (0)
  , rows (mta.rows ? mta.rows : 1)
  , cols (mta.cols ? mta.cols : 1)
  , billboard (!(mta.flags & MODELPARTICLE_XYQUAD))
  , _cata_layout(cata_layout)
  , _use_m2_blend(cata_layout)
  , _head_or_tail(0)
  , _ext(std::move(ext))
  , rem(0)
  , parent (nullptr)
  , flags(mta.flags)
  , tofs (misc::frand())
  , _context(context)
{
  if (model && !model->bones.empty())
  {
    std::size_t const idx = (mta.bone < 0) ? 0u : static_cast<std::size_t>(mta.bone);
    parent = &model->bones[idx < model->bones.size() ? idx : 0];
  }

  if (cata_layout)
  {
    bool const head = (flags & MODELPARTICLE_HEAD_STYLE) != 0;
    bool const tail = (flags & MODELPARTICLE_TAIL_STYLE) != 0;
    if (head && tail)
      _head_or_tail = 2;
    else if (tail)
      _head_or_tail = 1;
    else
      _head_or_tail = 0;
  }
  else
  {
    _head_or_tail = mta.HeadorTail;
    if (_head_or_tail < 0 || _head_or_tail > 2)
    {
      _head_or_tail = 0;
    }
  }

  if (flags & MODELPARTICLE_MULTI_TEXTURE)
  {
    std::uint16_t const packed = static_cast<std::uint16_t>(mta.texture);
    _texture_ids[0] = packed & 0x1fu;
    _texture_ids[1] = (packed >> 5) & 0x1fu;
    _texture_ids[2] = (packed >> 10) & 0x1fu;
    _texture_layers = (flags & MODELPARTICLE_MULTITEX_3COLORS) ? 3 : 2;
    _multi_tex_scale[0] = fp25(mta.ParticleType);
    _multi_tex_scale[1] = fp25(mta.HeadorTail);
    if (_multi_tex_scale[0] == 0.f) _multi_tex_scale[0] = 1.f;
    if (_multi_tex_scale[1] == 0.f) _multi_tex_scale[1] = 1.f;
  }
  else
  {
    _texture_ids[0] = static_cast<std::uint16_t>(mta.texture);
    _texture_layers = 1;
  }

  if (cata && cata_layout)
  {
    for (int i = 0; i < 2; ++i)
    {
      _scroll_mid[i] = glm::vec2(fp69(cata->multi_tex_scroll_mid[i].x), fp69(cata->multi_tex_scroll_mid[i].y));
      _scroll_range[i] = glm::vec2(fp69(cata->multi_tex_scroll_range[i].x), fp69(cata->multi_tex_scroll_range[i].y));
    }
  }

  read_fblock(f, mta.p.color_track, color_times, color_keys);
  for (auto& c : color_keys)
  {
    c = color_to_unit(c);
  }

  std::vector<std::int16_t> alpha_raw;
  read_fblock(f, mta.p.alpha_track, alpha_times, alpha_raw);
  alpha_keys.resize(alpha_raw.size());
  for (std::size_t i = 0; i < alpha_raw.size(); ++i)
  {
    alpha_keys[i] = glm::clamp(static_cast<float>(alpha_raw[i]) / 32767.f, 0.f, 1.f);
  }

  read_fblock(f, mta.p.scale_track, scale_times, scale_keys);
  read_fblock(f, mta.p.head_uv_anim, head_uv_times, head_uv_keys);
  read_fblock(f, mta.p.tail_uv_anim, tail_uv_times, tail_uv_keys);

  if (mta.p.nSplinePoints && mta.p.ofsSplinePoints + mta.p.nSplinePoints * sizeof(glm::vec3) <= f.getSize())
  {
    auto const* sp = f.get<glm::vec3>(mta.p.ofsSplinePoints);
    if (sp)
    {
      _spline_points.resize(mta.p.nSplinePoints);
      for (std::uint32_t i = 0; i < mta.p.nSplinePoints; ++i)
      {
        _spline_points[i] = fixCoordSystem(sp[i]);
      }
    }
  }

  for (int i = 0; i < rows * cols; ++i)
  {
    TexCoordSet tc;
    initTile(tc.tc, i);
    tiles.push_back(tc);
  }
}

ParticleSystem::ParticleSystem(ParticleSystem const& other)
  : model(other.model)
  , emitter_type(other.emitter_type)
  , emitter(make_emitter(other.emitter_type))
  , speed(other.speed)
  , variation(other.variation)
  , spread(other.spread)
  , lat(other.lat)
  , gravity(other.gravity)
  , lifespan(other.lifespan)
  , rate(other.rate)
  , areaw(other.areaw)
  , areal(other.areal)
  , z_source_track(other.z_source_track)
  , enabled(other.enabled)
  , color_times(other.color_times)
  , color_keys(other.color_keys)
  , alpha_times(other.alpha_times)
  , alpha_keys(other.alpha_keys)
  , scale_times(other.scale_times)
  , scale_keys(other.scale_keys)
  , head_uv_times(other.head_uv_times)
  , head_uv_keys(other.head_uv_keys)
  , tail_uv_times(other.tail_uv_times)
  , tail_uv_keys(other.tail_uv_keys)
  , scale_vary(other.scale_vary)
  , lifespan_variation(other.lifespan_variation)
  , emission_rate_variation(other.emission_rate_variation)
  , tail_length(other.tail_length)
  , drag(other.drag)
  , base_spin(other.base_spin)
  , base_spin_variation(other.base_spin_variation)
  , spin_speed(other.spin_speed)
  , spin_speed_variation(other.spin_speed_variation)
  , follow_speed1(other.follow_speed1)
  , follow_scale1(other.follow_scale1)
  , follow_speed2(other.follow_speed2)
  , follow_scale2(other.follow_scale2)
  , twinkle_speed(other.twinkle_speed)
  , twinkle_percent(other.twinkle_percent)
  , pos(other.pos)
  , _texture_ids(other._texture_ids)
  , _texture_layers(other._texture_layers)
  , _multi_tex_scale(other._multi_tex_scale)
  , _scroll_mid(other._scroll_mid)
  , _scroll_range(other._scroll_range)
  , particles(other.particles)
  , blend(other.blend)
  , manim(other.manim)
  , mtime(other.mtime)
  , manimtime(other.manimtime)
  , rows(other.rows)
  , cols(other.cols)
  , tiles(other.tiles)
  , billboard(other.billboard)
  , rem(other.rem)
  , parent(other.parent)
  , flags(other.flags)
  , tofs(other.tofs)
  , _cata_layout(other._cata_layout)
  , _use_m2_blend(other._use_m2_blend)
  , _head_or_tail(other._head_or_tail)
  , _ext(other._ext)
  , _spline_points(other._spline_points)
  , _context(other._context)
{
}

ParticleSystem::ParticleSystem(ParticleSystem&& other)
  : model(other.model)
  , emitter_type(other.emitter_type)
  , emitter(std::move(other.emitter))
  , speed(other.speed)
  , variation(other.variation)
  , spread(other.spread)
  , lat(other.lat)
  , gravity(other.gravity)
  , lifespan(other.lifespan)
  , rate(other.rate)
  , areaw(other.areaw)
  , areal(other.areal)
  , z_source_track(other.z_source_track)
  , enabled(other.enabled)
  , color_times(std::move(other.color_times))
  , color_keys(std::move(other.color_keys))
  , alpha_times(std::move(other.alpha_times))
  , alpha_keys(std::move(other.alpha_keys))
  , scale_times(std::move(other.scale_times))
  , scale_keys(std::move(other.scale_keys))
  , head_uv_times(std::move(other.head_uv_times))
  , head_uv_keys(std::move(other.head_uv_keys))
  , tail_uv_times(std::move(other.tail_uv_times))
  , tail_uv_keys(std::move(other.tail_uv_keys))
  , scale_vary(other.scale_vary)
  , lifespan_variation(other.lifespan_variation)
  , emission_rate_variation(other.emission_rate_variation)
  , tail_length(other.tail_length)
  , drag(other.drag)
  , base_spin(other.base_spin)
  , base_spin_variation(other.base_spin_variation)
  , spin_speed(other.spin_speed)
  , spin_speed_variation(other.spin_speed_variation)
  , follow_speed1(other.follow_speed1)
  , follow_scale1(other.follow_scale1)
  , follow_speed2(other.follow_speed2)
  , follow_scale2(other.follow_scale2)
  , twinkle_speed(other.twinkle_speed)
  , twinkle_percent(other.twinkle_percent)
  , pos(other.pos)
  , _texture_ids(other._texture_ids)
  , _texture_layers(other._texture_layers)
  , _multi_tex_scale(other._multi_tex_scale)
  , _scroll_mid(other._scroll_mid)
  , _scroll_range(other._scroll_range)
  , particles(std::move(other.particles))
  , blend(other.blend)
  , manim(other.manim)
  , mtime(other.mtime)
  , manimtime(other.manimtime)
  , rows(other.rows)
  , cols(other.cols)
  , tiles(std::move(other.tiles))
  , billboard(other.billboard)
  , rem(other.rem)
  , parent(other.parent)
  , flags(other.flags)
  , tofs(other.tofs)
  , _cata_layout(other._cata_layout)
  , _use_m2_blend(other._use_m2_blend)
  , _head_or_tail(other._head_or_tail)
  , _ext(std::move(other._ext))
  , _spline_points(std::move(other._spline_points))
  , _context(other._context)
{
}

std::string ParticleSystem::dump_summary() const
{
  return "rows=" + std::to_string(rows)
       + " cols=" + std::to_string(cols)
       + " tiles=" + std::to_string(tiles.size())
       + " blend=" + std::to_string(blend)
       + " headOrTail=" + std::to_string(_head_or_tail)
       + " emitter=" + std::to_string(emitter_type)
       + " billboard=" + std::to_string(billboard ? 1 : 0)
       + " layers=" + std::to_string(_texture_layers)
       + " flags=0x" + [this]
         {
           std::ostringstream hex;
           hex << std::hex << flags;
           return hex.str();
         }()
       + " tex='" + [this]
         {
           std::uint16_t const id = _texture_ids[0];
           if (!model || id >= model->_textureFilenames.size())
           {
             return std::string("?");
           }
           return model->_textureFilenames[id].stringRepr();
         }() + "'"
       + " color0=" + (color_keys.empty() ? std::string("none")
                       : std::to_string(color_keys[0].x) + "," + std::to_string(color_keys[0].y)
                         + "," + std::to_string(color_keys[0].z))
       + " alpha_max=" + [this]
         {
           float m = alpha_keys.empty() ? 1.f : 0.f;
           for (float a : alpha_keys) m = std::max(m, a);
           return std::to_string(m);
         }();
}

void ParticleSystem::initTile(glm::vec2 *tc, int num)
{
  glm::vec2 otc[4];
  glm::vec2 a, b;
  int x = num % cols;
  int y = num / cols;
  a.x = x * (1.0f / cols);
  b.x = (x + 1) * (1.0f / cols);
  a.y = y * (1.0f / rows);
  b.y = (y + 1) * (1.0f / rows);

  otc[0] = a;
  otc[2] = b;
  otc[1].x = b.x;
  otc[1].y = a.y;
  otc[3].x = a.x;
  otc[3].y = b.y;

  for (int i = 0; i<4; ++i) {
    tc[i] = otc[i];
  }
}

glm::mat4x4 ParticleSystem::emitter_mat() const
{
  return parent ? parent->mat : glm::mat4x4(1.f);
}

glm::mat4x4 ParticleSystem::emitter_rot() const
{
  return parent ? parent->mrot : glm::mat4x4(1.f);
}

unsigned int ParticleSystem::sample_head_tile(float life01) const
{
  int const ntiles = std::max(1, rows * cols);
  if (!head_uv_keys.empty())
  {
    std::uint16_t const cell = sample_ramp(head_uv_times, head_uv_keys, life01);
    return static_cast<unsigned int>(cell) % static_cast<unsigned int>(ntiles);
  }
  if (ntiles <= 1)
  {
    return 0;
  }
  return static_cast<unsigned int>(life01 * static_cast<float>(ntiles - 1) + 0.5f) % static_cast<unsigned int>(ntiles);
}

void ParticleSystem::apply_lifetime_look(Particle& p) const
{
  float const rlife = (p.maxlife > 0.f) ? glm::clamp(p.life / p.maxlife, 0.f, 1.f) : 1.f;
  glm::vec3 rgb = sample_ramp(color_times, color_keys, rlife);
  float a = sample_ramp(alpha_times, alpha_keys, rlife);
  if (color_keys.empty())
  {
    rgb = glm::vec3(1.f);
  }
  if (alpha_keys.empty())
  {
    a = 1.f;
  }
  rgb *= _ext.color_mult;
  a *= _ext.alpha_mult;

  if (twinkle_percent > 0.f && twinkle_percent < 1.f && twinkle_speed > 0.f)
  {
    float const blink = std::fmod(p.life * twinkle_speed, 1.f);
    if (blink > twinkle_percent)
    {
      a = 0.f;
    }
  }

  p.color = glm::vec4(rgb, glm::clamp(a, 0.f, 1.f));

  glm::vec2 sc = sample_ramp(scale_times, scale_keys, rlife);
  if (scale_keys.empty())
  {
    sc = glm::vec2(1.f);
  }
  p.size = sc.x;
  p.size_y = sc.y != 0.f ? sc.y : sc.x;

  if (!(flags & MODELPARTICLE_CHOOSE_RANDOM_TEXTURE))
  {
    p.tile = sample_head_tile(rlife);
  }

  if (!_ext.cutoff_values.empty())
  {
    std::int16_t const raw = sample_ramp(_ext.cutoff_times, _ext.cutoff_values, rlife);
    float const cut = glm::clamp(static_cast<float>(raw) / 32767.f, 0.f, 1.f);
    if (p.color.a < cut)
    {
      p.color.a = 0.f;
    }
  }
}

void ParticleSystem::finish_particle(Particle& p, int anim, int time, int animtime)
{
  p.life = 0.f;
  float life = lifespan.getValue(anim, time, animtime);
  if (lifespan_variation != 0.f)
  {
    life += lifespan_variation * misc::randfloat(-1.f, 1.f);
  }
  p.maxlife = std::max(life, 0.001f);
  p.origin = p.pos;

  p.spin = base_spin + base_spin_variation * misc::randfloat(-1.f, 1.f);
  p.spin_speed = spin_speed + spin_speed_variation * misc::randfloat(-1.f, 1.f);
  if (flags & MODELPARTICLE_NEGATE_SPIN_RANDOM)
  {
    if (misc::randint(0, 1) == 0)
    {
      p.spin_speed = -p.spin_speed;
    }
  }

  if (flags & MODELPARTICLE_UNSCALED_SIZE_VARIATION)
  {
    p.size *= (1.f + scale_vary.x * misc::randfloat(-1.f, 1.f));
    p.size_y *= (1.f + scale_vary.y * misc::randfloat(-1.f, 1.f));
  }
  else if (scale_vary.x != 0.f)
  {
    float const v = 1.f + scale_vary.x * misc::randfloat(-1.f, 1.f);
    p.size *= v;
    p.size_y *= v;
  }

  int const ntiles = std::max(1, rows * cols);
  if (flags & MODELPARTICLE_RAND_FLIPBOOK_START)
  {
    p.tile = static_cast<unsigned int>(misc::randint(0, ntiles - 1));
  }
  else
  {
    p.tile = sample_head_tile(0.f);
  }
  apply_lifetime_look(p);
}

void ParticleSystem::apply_z_source(Particle& p, glm::vec3 const& local, float spd, float var)
{
  float zs = z_source_track.getValue(manim, mtime, manimtime);
  if (zs <= 0.f)
  {
    zs = _ext.z_source;
  }
  if (zs <= 0.f)
  {
    return;
  }
  glm::vec3 src = fixCoordSystem(glm::vec3(0.f, 0.f, zs));
  glm::vec3 dir = local - src;
  if (glm::dot(dir, dir) < 1e-8f)
  {
    return;
  }
  dir = glm::normalize(dir);
  if (!(flags & MODELPARTICLE_WORLDSPACE))
  {
    dir = glm::vec3(emitter_rot() * glm::vec4(dir, 0.f));
    if (glm::dot(dir, dir) > 1e-8f)
    {
      dir = glm::normalize(dir);
    }
  }
  p.dir = dir;
  p.speed = dir * spd * (1.0f + misc::randfloat(-var, var));
}

void ParticleSystem::update(float dt)
{
  float grav = gravity.getValue(manim, mtime, manimtime);
  glm::vec3 gvec = fixCoordSystem(glm::vec3(0.f, 0.f, -grav));
  if (flags & MODELPARTICLE_COMPRESSED_GRAVITY)
  {
    gvec = fixCoordSystem(decode_compressed_gravity(grav));
  }

  glm::vec3 const now_emitter = glm::vec3(emitter_mat() * glm::vec4(pos, 1.f));
  if (_have_emitter_pos)
  {
    _emitter_delta = now_emitter - _emitter_pos;
  }
  else
  {
    _emitter_delta = glm::vec3(0.f);
  }
  _emitter_pos = now_emitter;
  _have_emitter_pos = true;

  if (emitter)
  {
    float frate = rate.getValue(manim, mtime, manimtime);
    if (emission_rate_variation != 0.f)
    {
      frate += emission_rate_variation * misc::randfloat(-1.f, 1.f);
    }
        bool en = true;
    if (enabled.uses(manim))
    {
      en = enabled.getValue(manim, mtime, manimtime) != 0;
    }

    int tospawn = 0;
    if (en && frate > 0.f)
    {
      // wowlib: emissionRate is particles per second. Squirt still emits only
      // while rate > 0; leftover is dropped when the rate track returns to 0.
      float const ftospawn = dt * frate + rem;
      tospawn = static_cast<int>(ftospawn);
      rem = ftospawn - static_cast<float>(tospawn);
    }
    else
    {
      rem = 0.f;
    }

    if ((tospawn + static_cast<int>(particles.size())) > static_cast<int>(MAX_PARTICLES))
    {
      tospawn = static_cast<int>(MAX_PARTICLES) - static_cast<int>(particles.size());
    }

    if (tospawn > 0)
    {
      float w = areaw.getValue(manim, mtime, manimtime) * 0.5f;
      float l = areal.getValue(manim, mtime, manimtime) * 0.5f;
      float spd = speed.getValue(manim, mtime, manimtime);
      float var = variation.getValue(manim, mtime, manimtime);
      float spr = spread.getValue(manim, mtime, manimtime);
      float spr2 = lat.getValue(manim, mtime, manimtime);

      for (int i = 0; i < tospawn; ++i)
      {
        Particle p = emitter->newParticle(this, manim, mtime, manimtime, w, l, spd, var, spr, spr2);
        particles.push_back(p);
      }
    }
  }

  for (ParticleList::iterator it = particles.begin(); it != particles.end();)
  {
    Particle &p = *it;
    p.speed += gvec * dt;

    float mspeed = 1.0f;
    if (drag > 0)
    {
      mspeed = std::exp(-drag * p.life);
    }
    p.pos += p.speed * mspeed * dt;
    p.spin += p.spin_speed * dt;

    bool const do_follow = (flags & MODELPARTICLE_FOLLOW_POSITION) != 0
                        || follow_scale1 != 0.f
                        || follow_scale2 != 0.f;
    if (do_follow && p.life > 2.f * dt)
    {
      float const spd = glm::length(p.speed);
      float scale = follow_scale1;
      if (follow_speed2 > follow_speed1 && spd > follow_speed1)
      {
        float const u = glm::clamp((spd - follow_speed1) / (follow_speed2 - follow_speed1), 0.f, 1.f);
        scale = glm::mix(follow_scale1, follow_scale2, u);
      }
      p.pos += _emitter_delta * scale;
    }

    p.life += dt;
    apply_lifetime_look(p);

    if (p.life / p.maxlife >= 1.0f)
    {
      it = particles.erase (it);
    }
    else
    {
      ++it;
    }
  }
}

void ParticleSystem::setup(int anim, int time, int animtime)
{
  manim = anim;
  mtime = time;
  manimtime = animtime;
}

void ParticleSystem::draw( glm::mat4x4 const& model_view
                         , OpenGL::Scoped::use_program& shader
                         , GLuint const& transform_vbo
                         , int instances_count
)
{
  if (!_uploaded)
  {
    upload();
  }

  if (particles.empty())
  {
    return;
  }

  float alpha_test = -1.f;
  apply_particle_blend(blend, _cata_layout, alpha_test);

  if (!bind_m2_array_texture(model, _texture_ids[0], shader, 0, "tex", "tex_index"))
  {
    return;
  }

  // Uniform-dependent branches still sample tex1/tex2; keep those units valid.
  bind_m2_array_texture(model, _texture_ids[0], shader, 1, "tex1", "tex_index1");
  bind_m2_array_texture(model, _texture_ids[0], shader, 2, "tex2", "tex_index2");

  int layers = 1;
  if (_texture_layers >= 2
      && bind_m2_array_texture(model, _texture_ids[1], shader, 1, "tex1", "tex_index1"))
  {
    layers = 2;
    if (_texture_layers >= 3
        && bind_m2_array_texture(model, _texture_ids[2], shader, 2, "tex2", "tex_index2"))
    {
      layers = 3;
    }
  }
  shader.uniform("layer_count", layers);
  shader.uniform("modx4", (flags & MODELPARTICLE_MULTITEX_MODX4) ? 1 : 0);
  shader.uniform("multi_scale0", _multi_tex_scale[0]);
  shader.uniform("multi_scale1", _multi_tex_scale[1]);
  shader.uniform("scroll_mid0", _scroll_mid[0]);
  shader.uniform("scroll_mid1", _scroll_mid[1]);
  shader.uniform("scroll_range0", _scroll_range[0]);
  shader.uniform("scroll_range1", _scroll_range[1]);

  glm::vec3 vRight(1, 0, 0);
  glm::vec3 vUp(0, 1, 0);

  if (billboard)
  {
    // Offset is added in world space (particle_vert). glm::lookAt stores the
    // camera axes on the rows of the view matrix.
    vRight = glm::vec3(model_view[0][0], model_view[1][0], model_view[2][0]);
    vUp = glm::vec3(model_view[0][1], model_view[1][1], model_view[2][1]);
  }
  else
  {
    // XYQUAD: horizontal in Noggit (Y-up) == client XY with Z-up.
    vRight = glm::vec3(1.f, 0.f, 0.f);
    vUp = glm::vec3(0.f, 0.f, 1.f);
  }

  std::vector<Particle const*> order;
  order.reserve(particles.size());
  for (auto const& p : particles)
  {
    order.push_back(&p);
  }
  if (flags & MODELPARTICLE_SORT)
  {
    glm::vec3 const cam = glm::vec3(glm::inverse(model_view)[3]);
    std::sort(order.begin(), order.end(), [&](Particle const* a, Particle const* b)
    {
      return glm::dot(a->pos - cam, a->pos - cam) > glm::dot(b->pos - cam, b->pos - cam);
    });
  }

  std::vector<std::uint32_t> indices;
  std::vector<glm::vec3> vertices;
  std::vector<glm::vec3> offsets;
  std::vector<glm::vec4> colors_data;
  std::vector<glm::vec2> texcoords;
  std::vector<float> lives;
  indices.reserve(order.size() * 12);
  vertices.reserve(order.size() * 8);

  std::uint32_t indice = 0;
  auto add_quad_indices = [] (std::vector<std::uint32_t>& indices, std::uint32_t& start)
  {
    indices.push_back(start + 0);
    indices.push_back(start + 1);
    indices.push_back(start + 2);
    indices.push_back(start + 2);
    indices.push_back(start + 3);
    indices.push_back(start + 0);
    start += 4;
  };

  auto push_head = [&](Particle const& p, glm::vec3 right, glm::vec3 up)
  {
    if (p.tile >= tiles.size())
    {
      return;
    }
    float size_mul = 1.f;
    if ((flags & MODELPARTICLE_INHERIT_BONE_SCALE) && parent)
    {
      size_mul = glm::length(glm::vec3(parent->mat[0]));
      if (!(size_mul > 1e-8f) || !std::isfinite(size_mul))
      {
        size_mul = 1.f;
      }
    }
    glm::vec3 r = right * p.size * size_mul;
    glm::vec3 u = up * p.size_y * size_mul;
    if (p.spin != 0.f && billboard)
    {
      glm::vec3 const axis = glm::cross(right, up);
      float const axis_len2 = glm::dot(axis, axis);
      if (axis_len2 > 1e-12f)
      {
        glm::mat4 rot = glm::rotate(glm::mat4(1.f), p.spin, axis * (1.f / std::sqrt(axis_len2)));
        r = glm::vec3(rot * glm::vec4(r, 0.f));
        u = glm::vec3(rot * glm::vec4(u, 0.f));
      }
    }

    auto push = [&](glm::vec2 uv, glm::vec3 off)
    {
      texcoords.push_back(uv);
      vertices.push_back(p.pos);
      offsets.push_back(off);
      colors_data.push_back(p.color);
      lives.push_back(p.maxlife > 0.f ? p.life / p.maxlife : 1.f);
    };

    push(tiles[p.tile].tc[0], -(r + u));
    push(tiles[p.tile].tc[1], (r - u));
    push(tiles[p.tile].tc[2], (r + u));
    push(tiles[p.tile].tc[3], -(r - u));
    add_quad_indices(indices, indice);
  };

  auto push_tail = [&](Particle const& p)
  {
    if (p.tile >= tiles.size())
    {
      return;
    }
    glm::vec3 vel = p.speed;
    float vlen = glm::length(vel);
    glm::vec3 back = (vlen > 1e-5f) ? (vel / vlen) : glm::vec3(0.f, 1.f, 0.f);
    float tlen = tail_length * vlen;
    if (flags & MODELPARTICLE_CLAMP_TAIL_TO_AGE)
    {
      tlen = std::min(tlen, p.life);
    }
    if (tlen < 1e-4f)
    {
      tlen = glm::length(p.pos - p.origin);
      if (tlen < 1e-4f)
      {
        return;
      }
      back = glm::normalize(p.pos - p.origin);
    }
    glm::vec3 side = glm::cross(back, vUp);
    if (glm::dot(side, side) < 1e-8f)
    {
      side = glm::cross(back, vRight);
    }
    if (glm::dot(side, side) < 1e-8f)
    {
      side = glm::vec3(1.f, 0.f, 0.f);
    }
    side = glm::normalize(side) * p.size;

    glm::vec3 head = p.pos;
    glm::vec3 tail = p.pos - back * tlen;

    auto push = [&](glm::vec2 uv, glm::vec3 pos)
    {
      texcoords.push_back(uv);
      vertices.push_back(pos);
      offsets.push_back(glm::vec3(0.f));
      colors_data.push_back(p.color);
      lives.push_back(p.maxlife > 0.f ? p.life / p.maxlife : 1.f);
    };

    push(tiles[p.tile].tc[0], head - side);
    push(tiles[p.tile].tc[1], head + side);
    push(tiles[p.tile].tc[2], tail + side);
    push(tiles[p.tile].tc[3], tail - side);
    add_quad_indices(indices, indice);
  };

  bool const draw_head = (_head_or_tail != 1);
  bool const draw_tail = (_head_or_tail != 0);

  for (Particle const* pp : order)
  {
    Particle const& p = *pp;
    if (!particle_vec_finite(p.pos) || !std::isfinite(p.size) || !std::isfinite(p.size_y))
    {
      continue;
    }
    glm::vec3 right = vRight;
    glm::vec3 up = vUp;
    if (flags & MODELPARTICLE_VELOCITY_ORIENT)
    {
      glm::vec3 vel = p.speed;
      if (glm::dot(vel, vel) > 1e-8f)
      {
        vel = glm::normalize(vel);
        right = glm::normalize(glm::cross(vUp, vel));
        if (glm::dot(right, right) < 1e-8f)
        {
          right = vRight;
        }
        up = glm::normalize(glm::cross(vel, right));
      }
    }
    if (draw_head)
    {
      push_head(p, right, up);
    }
    if (draw_tail)
    {
      push_tail(p);
    }
  }

  if (indices.empty())
  {
    return;
  }

  gl.bufferData<GL_ARRAY_BUFFER, glm::vec3>(_vertices_vbo, vertices, GL_STREAM_DRAW);
  gl.bufferData<GL_ARRAY_BUFFER, glm::vec4>(_colors_vbo, colors_data, GL_STREAM_DRAW);
  gl.bufferData<GL_ARRAY_BUFFER, glm::vec2>(_texcoord_vbo, texcoords, GL_STREAM_DRAW);
  gl.bufferData<GL_ARRAY_BUFFER, float>(_life_vbo, lives, GL_STREAM_DRAW);
  gl.bufferData<GL_ELEMENT_ARRAY_BUFFER, std::uint32_t>(_indices_vbo, indices, GL_STREAM_DRAW);

  shader.uniform("alpha_test", alpha_test);
  bool const use_offset = billboard || (flags & MODELPARTICLE_VELOCITY_ORIENT);
  shader.uniform("billboard", use_offset ? 1 : 0);

  OpenGL::Scoped::vao_binder const _ (_vao);

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const vertices_binder (_vertices_vbo);
    shader.attrib("position", 3, GL_FLOAT, GL_FALSE, 0, 0);
  }
  if (use_offset)
  {
    gl.bufferData<GL_ARRAY_BUFFER, glm::vec3>(_offsets_vbo, offsets, GL_STREAM_DRAW);
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const offset_binder (_offsets_vbo);
    shader.attrib("offset", 3, GL_FLOAT, GL_FALSE, 0, 0);
  }
  else
  {
    for (std::size_t i = 0; i < vertices.size(); ++i)
    {
      vertices[i] += offsets[i];
    }
    gl.bufferData<GL_ARRAY_BUFFER, glm::vec3>(_vertices_vbo, vertices, GL_STREAM_DRAW);
  }
  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const texcoord_binder (_texcoord_vbo);
    shader.attrib("uv", 2, GL_FLOAT, GL_FALSE, 0, 0);
  }
  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const colors_binder (_colors_vbo);
    shader.attrib("color", 4, GL_FLOAT, GL_FALSE, 0, 0);
  }
  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const life_binder (_life_vbo);
    shader.attrib("life", 1, GL_FLOAT, GL_FALSE, 0, 0);
  }
  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder (transform_vbo);
    shader.attrib("transform", 0, 1);
  }

  OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> const indices_binder (_indices_vbo);
  gl.drawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr, instances_count);
}

void ParticleSystem::upload()
{
  _vertex_array.upload();
  _buffers.upload();
  _uploaded = true;
}

void ParticleSystem::unload()
{
  _vertex_array.unload();
  _buffers.unload();
  _uploaded = false;
}

namespace
{
  glm::mat4x4 CalcSpreadMatrix(float Spread1, float Spread2, float w, float l)
  {
    int i, j;
    float a[2], c[2], s[2];

    glm::mat4x4 SpreadMat = glm::mat4x4(1);

    a[0] = misc::randfloat(-Spread1, Spread1) / 2.0f;
    a[1] = misc::randfloat(-Spread2, Spread2) / 2.0f;

    for (i = 0; i<2; ++i)
    {
      c[i] = cos(a[i]);
      s[i] = sin(a[i]);
    }

    {
        glm::mat4x4 Temp = glm::mat4x4(1);
        Temp[1][1] = c[0];
        Temp[2][1] = s[0];
        Temp[2][2] = c[0];
        Temp[1][2] = -s[0];

       SpreadMat = SpreadMat * Temp;
    }

    {
        glm::mat4x4 Temp = glm::mat4x4(1);
      Temp[0][0]= c[1];
      Temp[1][0]= s[1];
      Temp[1][1]= c[1];
      Temp[0][1]= -s[1];

      SpreadMat = SpreadMat*Temp;
    }

    float Size = std::abs(c[0])*l + std::abs(s[0])*w;
    for (i = 0; i<3; ++i)
      for (j = 0; j<3; j++)
        SpreadMat[i][j] = SpreadMat[i][j] * Size;

    return SpreadMat;
  }
}

Particle PlaneParticleEmitter::newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2)
{
  Particle p{};
  auto mrot = sys->emitter_rot() * CalcSpreadMatrix(spr, spr2 > 0.f ? spr2 : spr, 1.0f, 1.0f);

  glm::vec3 local = sys->pos + glm::vec3(misc::randfloat(-l, l), 0.f, misc::randfloat(-w, w));
  if (sys->flags & MODELPARTICLE_WORLDSPACE)
  {
    p.pos = local;
  }
  else
  {
    p.pos = glm::vec3(sys->emitter_mat() * glm::vec4(local, 1.f));
  }

  glm::vec3 dir = glm::vec3(mrot * glm::vec4(0.f, 1.f, 0.f, 0.f));
  if (glm::dot(dir, dir) < 1e-8f)
  {
    dir = glm::vec3(0.f, 1.f, 0.f);
  }
  p.dir = glm::normalize(dir);
  p.down = glm::vec3(0.f, -1.f, 0.f);
  p.speed = p.dir * spd * (1.0f + misc::randfloat(-var, var));
  sys->apply_z_source(p, local, spd, var);

  if (!sys->billboard)
  {
    p.corners[0] = glm::vec3(mrot * glm::vec4(-1, 0, +1, 0));
    p.corners[1] = glm::vec3(mrot * glm::vec4(+1, 0, +1, 0));
    p.corners[2] = glm::vec3(mrot * glm::vec4(+1, 0, -1, 0));
    p.corners[3] = glm::vec3(mrot * glm::vec4(-1, 0, -1, 0));
  }

  sys->finish_particle(p, anim, time, animtime);
  return p;
}

Particle SphereParticleEmitter::newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2)
{
  Particle p{};
  float const rmax = std::max(w * 2.f, 0.f);
  float const rmin = std::max(l * 2.f, 0.f);
  float const radius = misc::randfloat(std::min(rmin, rmax), std::max(rmin, rmax));

  float theta = (spr == 0.f) ? misc::randfloat(0.f, glm::pi<float>()) : misc::randfloat(0.f, spr);
  float phi = (spr2 == 0.f) ? misc::randfloat(-glm::pi<float>(), glm::pi<float>()) : misc::randfloat(-spr2, spr2);

  glm::vec3 local_off(
      radius * std::sin(theta) * std::cos(phi)
    , radius * std::cos(theta)
    , radius * std::sin(theta) * std::sin(phi));

  glm::vec3 local = sys->pos + local_off;
  if (sys->flags & MODELPARTICLE_WORLDSPACE)
  {
    p.pos = local;
  }
  else
  {
    p.pos = glm::vec3(sys->emitter_mat() * glm::vec4(local, 1.f));
  }

  glm::vec3 dir = local_off;
  if (sys->flags & MODELPARTICLE_HEMISPHERE_UP)
  {
    dir = glm::vec3(0.f, 1.f, 0.f);
  }
  if (glm::dot(dir, dir) < 1e-8f)
  {
    dir = glm::vec3(0.f, 1.f, 0.f);
  }
  else if (!(sys->flags & MODELPARTICLE_WORLDSPACE))
  {
    dir = glm::vec3(sys->emitter_rot() * glm::vec4(glm::normalize(dir), 0.f));
  }
  else
  {
    dir = glm::normalize(dir);
  }
  p.dir = glm::normalize(dir);
  p.down = glm::vec3(0.f, -1.f, 0.f);
  p.speed = p.dir * spd * (1.0f + misc::randfloat(-var, var));
  sys->apply_z_source(p, local, spd, var);

  sys->finish_particle(p, anim, time, animtime);
  return p;
}

Particle SplineParticleEmitter::newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2)
{
  if (sys->_spline_points.size() < 2)
  {
    return PlaneParticleEmitter{}.newParticle(sys, anim, time, animtime, w, l, spd, var, spr, spr2);
  }

  Particle p{};
  float const t = misc::randfloat(0.f, static_cast<float>(sys->_spline_points.size() - 1));
  int const i = std::min(static_cast<int>(t), static_cast<int>(sys->_spline_points.size() - 2));
  float const f = t - static_cast<float>(i);
  glm::vec3 local = glm::mix(sys->_spline_points[i], sys->_spline_points[i + 1], f);
  glm::vec3 tangent = sys->_spline_points[i + 1] - sys->_spline_points[i];

  if (sys->flags & MODELPARTICLE_WORLDSPACE)
  {
    p.pos = local;
  }
  else
  {
    p.pos = glm::vec3(sys->emitter_mat() * glm::vec4(local, 1.f));
  }

  if (glm::dot(tangent, tangent) < 1e-8f)
  {
    tangent = glm::vec3(0.f, 1.f, 0.f);
  }
  tangent = glm::normalize(tangent);
  if (!(sys->flags & MODELPARTICLE_WORLDSPACE))
  {
    tangent = glm::vec3(sys->emitter_rot() * glm::vec4(tangent, 0.f));
    if (glm::dot(tangent, tangent) > 1e-8f)
    {
      tangent = glm::normalize(tangent);
    }
  }
  p.dir = tangent;
  p.down = glm::vec3(0.f, -1.f, 0.f);
  p.speed = p.dir * spd * (1.0f + misc::randfloat(-var, var));
  sys->apply_z_source(p, local, spd, var);
  sys->finish_particle(p, anim, time, animtime);
  return p;
}

Particle BoneParticleEmitter::newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2)
{
  Particle p{};
  glm::vec3 local = sys->pos + glm::vec3(misc::randfloat(-l, l), 0.f, misc::randfloat(-w, w));
  p.pos = glm::vec3(sys->emitter_mat() * glm::vec4(local, 1.f));

  glm::vec3 dir = glm::vec3(sys->emitter_rot() * glm::vec4(0.f, 1.f, 0.f, 0.f));
  if (glm::dot(dir, dir) < 1e-8f)
  {
    dir = glm::vec3(0.f, 1.f, 0.f);
  }
  p.dir = glm::normalize(dir);
  p.down = glm::vec3(0.f, -1.f, 0.f);
  p.speed = p.dir * spd * (1.0f + misc::randfloat(-var, var));
  sys->apply_z_source(p, local, spd, var);
  sys->finish_particle(p, anim, time, animtime);
  return p;
}

RibbonEmitter::RibbonEmitter(Model* model_
                             , const BlizzardArchive::ClientFile &f
                             , ModelRibbonEmitterDef const& mta
                             , int *globals
                             , Animation::M2AnimFileList const& animation_files
                             , Noggit::NoggitRenderContext context)
  : model (model_)
  , color (mta.color, f, globals, animation_files)
  , opacity (mta.opacity, f, globals, animation_files)
  , above (mta.above, f, globals, animation_files)
  , below (mta.below, f, globals, animation_files)
  , parent (nullptr)
  , pos (fixCoordSystem(mta.pos))
  , seglen (mta.length)
  , length (mta.res * seglen)
  , tpos (fixCoordSystem(mta.pos))
  , _context(context)
{
  if (model && !model->bones.empty())
  {
    std::size_t const idx = (mta.bone < 0) ? 0u : static_cast<std::size_t>(mta.bone);
    parent = &model->bones[idx < model->bones.size() ? idx : 0];
  }
  _texture_ids = Model::M2Array<uint16_t>(f, mta.ofsTextures, mta.nTextures);
  _material_ids = Model::M2Array<uint16_t>(f, mta.ofsMaterials, mta.nMaterials);

  segs.emplace_back(tpos, 0);
}

RibbonEmitter::RibbonEmitter(RibbonEmitter const& other)
  : model(other.model)
  , color(other.color)
  , opacity(other.opacity)
  , above(other.above)
  , below(other.below)
  , parent(other.parent)
  , pos(other.pos)
  , manim(other.manim)
  , mtime(other.mtime)
  , seglen(other.seglen)
  , length(other.length)
  , tpos(other.tpos)
  , tcolor(other.tcolor)
  , tabove(other.tabove)
  , tbelow(other.tbelow)
  , _texture_ids(other._texture_ids)
  , _material_ids(other._material_ids)
  , segs(other.segs)
  , _context(other._context)
{
}

RibbonEmitter::RibbonEmitter(RibbonEmitter&& other)
  : model(other.model)
  , color(other.color)
  , opacity(other.opacity)
  , above(other.above)
  , below(other.below)
  , parent(other.parent)
  , pos(other.pos)
  , manim(other.manim)
  , mtime(other.mtime)
  , seglen(other.seglen)
  , length(other.length)
  , tpos(other.tpos)
  , tcolor(other.tcolor)
  , tabove(other.tabove)
  , tbelow(other.tbelow)
  , _texture_ids(other._texture_ids)
  , _material_ids(other._material_ids)
  , segs(other.segs)
  , _context(other._context)
{
}

void RibbonEmitter::setup(int anim, int time, int animtime)
{
  if (!parent)
  {
    return;
  }
  glm::vec3 ntpos = parent->mat * glm::vec4(pos,0);
  glm::vec3 ntup = parent->mat * (glm::vec4(pos, 0) + glm::vec4(0, 0, 1,0));
  ntup -= ntpos;
  ntup = glm::normalize(ntup);
  float dlen = glm::distance(ntpos, tpos);

  manim = anim;
  mtime = time;

  RibbonSegment &first = *segs.begin();
  if (first.len > seglen) {
    first.back = glm::normalize((tpos - ntpos));
    first.len0 = first.len;
    RibbonSegment newseg (ntpos, dlen);
    newseg.up = ntup;
    segs.push_front(newseg);
  }
  else {
    first.up = ntup;
    first.pos = ntpos;
    first.len += dlen;
  }

  float l = 0;
  bool erasemode = false;
  for (std::list<RibbonSegment>::iterator it = segs.begin(); it != segs.end();)
  {
    if (!erasemode)
    {
      l += it->len;
      if (l > length)
      {
          it->len = l - length;
          erasemode = true;
      }

      ++it;
    }
    else
    {
      it = segs.erase(it);
    }
  }

  tpos = ntpos;
  auto col = color.getValue(anim, time, animtime);
  tcolor = glm::vec4(col.x,col.y,col.z, opacity.getValue(anim, time, animtime));

  tabove = above.getValue(anim, time, animtime);
  tbelow = below.getValue(anim, time, animtime);
}

void RibbonEmitter::draw( OpenGL::Scoped::use_program& shader
                        , GLuint const& transform_vbo
                        , int instances_count
                        )
{
  if (!_uploaded)
  {
    upload();
  }

  std::vector<std::uint32_t> indices;
  std::vector<glm::vec3> vertices;
  std::vector<glm::vec2> texcoords;

  if (_texture_ids.empty() || !bind_m2_array_texture(model, _texture_ids[0], shader, 0, "tex", "tex_index"))
  {
    return;
  }

  gl.enable(GL_BLEND);
  
  shader.uniform("color", tcolor);

  std::list<RibbonSegment>::iterator it = segs.begin();
  float l = 0;
  for (; it != segs.end(); ++it) 
  {
    float u = l / length;

    texcoords.emplace_back(u, 0);
    vertices.push_back(it->pos + tabove * it->up);
    texcoords.emplace_back(u, 1);
    vertices.push_back(it->pos - tbelow * it->up);

    l += it->len;
  }

  if (segs.size() > 1) 
  {
    --it;
    texcoords.emplace_back(1, 0);
    vertices.push_back(it->pos + tabove * it->up + (it->len / it->len0) * it->back);
    texcoords.emplace_back(1, 1);
    vertices.push_back(it->pos - tbelow * it->up + (it->len / it->len0) * it->back);
  }

  if (vertices.size() < 4)
  {
    return;
  }

  for (std::uint32_t i = 0; i + 3 < static_cast<std::uint32_t>(vertices.size()); i += 2)
  {
    indices.push_back(i + 0);
    indices.push_back(i + 1);
    indices.push_back(i + 2);
    indices.push_back(i + 2);
    indices.push_back(i + 1);
    indices.push_back(i + 3);
  }

  gl.bufferData<GL_ARRAY_BUFFER, glm::vec3>(_vertices_vbo, vertices, GL_STREAM_DRAW);
  gl.bufferData<GL_ARRAY_BUFFER, glm::vec2>(_texcoord_vbo, texcoords, GL_STREAM_DRAW);
  gl.bufferData<GL_ELEMENT_ARRAY_BUFFER, std::uint32_t>(_indices_vbo, indices, GL_STREAM_DRAW);

  OpenGL::Scoped::vao_binder const _(_vao);

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const vertices_binder(_vertices_vbo);
    shader.attrib("position", 3, GL_FLOAT, GL_FALSE, 0, 0);
  }
  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const texcoord_binder(_texcoord_vbo);
    shader.attrib("uv", 2, GL_FLOAT, GL_FALSE, 0, 0);
  }
  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder(transform_vbo);
    shader.attrib("transform", 0, 1);
  }

  OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> const indices_binder(_indices_vbo);
  gl.drawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr, instances_count);
}

void RibbonEmitter::upload()
{
  _vertex_array.upload();
  _buffers.upload();
  _uploaded = true;
}

void RibbonEmitter::unload()
{
  _vertex_array.unload();
  _buffers.unload();
  _uploaded = false;
}
