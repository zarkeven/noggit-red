// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/Animated.h> // Animation::M2Value
#include <noggit/ModelHeaders.h>
#include <opengl/scoped.hpp>

#include <array>
#include <cstdint>
#include <list>
#include <memory>
#include <string>
#include <vector>

class Bone;
class Model;
class ParticleSystem;
class RibbonEmitter;

namespace OpenGL::Scoped
{
  struct use_program;
}

namespace BlizzardArchive
{
  class ClientFile;
}

struct Particle {
  glm::vec3 pos, speed, down, origin, dir;
  glm::vec3  corners[4];
  float size, size_y, life, maxlife;
  unsigned int tile;
  glm::vec4 color;
  float spin;
  float spin_speed;
};

typedef std::list<Particle> ParticleList;

class ParticleEmitter {
public:
  explicit ParticleEmitter() {}
  virtual ~ParticleEmitter() {}
  virtual Particle newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2) = 0;
};

class PlaneParticleEmitter : public ParticleEmitter {
public:
  explicit PlaneParticleEmitter() {}
  Particle newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2);
};

class SphereParticleEmitter : public ParticleEmitter {
public:
  explicit SphereParticleEmitter() {}
  Particle newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2);
};

class SplineParticleEmitter : public ParticleEmitter {
public:
  explicit SplineParticleEmitter() {}
  Particle newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2);
};

class BoneParticleEmitter : public ParticleEmitter {
public:
  explicit BoneParticleEmitter() {}
  Particle newParticle(ParticleSystem* sys, int anim, int time, int animtime, float w, float l, float spd, float var, float spr, float spr2);
};

struct TexCoordSet {
    glm::vec2 tc[4];
};

struct ParticleExtendedParams
{
  float z_source = 0.f;
  float color_mult = 1.f;
  float alpha_mult = 1.f;
  std::vector<std::int16_t> cutoff_times;
  std::vector<std::int16_t> cutoff_values;
};

class ParticleSystem 
{
  Model *model;
  int emitter_type;
  std::unique_ptr<ParticleEmitter> emitter;
  Animation::M2Value<float> speed, variation, spread, lat, gravity, lifespan, rate, areaw, areal, z_source_track;
  Animation::M2Value<uint8_t> enabled;
  std::vector<std::uint16_t> color_times;
  std::vector<glm::vec3> color_keys;
  std::vector<std::uint16_t> alpha_times;
  std::vector<float> alpha_keys;
  std::vector<std::uint16_t> scale_times;
  std::vector<glm::vec2> scale_keys;
  std::vector<std::uint16_t> head_uv_times;
  std::vector<std::uint16_t> head_uv_keys;
  std::vector<std::uint16_t> tail_uv_times;
  std::vector<std::uint16_t> tail_uv_keys;
  glm::vec2 scale_vary;
  float lifespan_variation;
  float emission_rate_variation;
  float tail_length;
  float drag;
  float base_spin, base_spin_variation, spin_speed, spin_speed_variation;
  float follow_speed1, follow_scale1, follow_speed2, follow_scale2;
  float twinkle_speed, twinkle_percent;
  glm::vec3 pos;
  std::array<std::uint16_t, 3> _texture_ids{};
  int _texture_layers = 1;
  std::array<float, 2> _multi_tex_scale{1.f, 1.f};
  std::array<glm::vec2, 2> _scroll_mid{};
  std::array<glm::vec2, 2> _scroll_range{};
  ParticleList particles;
  int blend;
  int manim, mtime;
  int manimtime;
  int rows, cols;
  std::vector<TexCoordSet> tiles;
  void initTile(glm::vec2 *tc, int num);
  bool billboard;
  bool _cata_layout;
  bool _use_m2_blend;
  int _head_or_tail; // 0 head, 1 tail, 2 both
  ParticleExtendedParams _ext;
  std::vector<glm::vec3> _spline_points;
  glm::vec3 _emitter_pos{};
  glm::vec3 _emitter_delta{};
  bool _have_emitter_pos = false;

  float rem;

  Bone *parent;
  int32_t flags;

public:
  float tofs;

  //! One-line summary of flipbook tiling and blend state for the M2 diagnostic dump.
  [[nodiscard]] std::string dump_summary() const;

  ParticleSystem(Model*, const BlizzardArchive::ClientFile& f, const ModelParticleEmitterDef &mta,
                 bool cata_layout
                 , ModelParticleEmitterDefCata const* cata
                 , ParticleExtendedParams ext
                 , int *globals, Animation::M2AnimFileList const& animation_files
                 , Noggit::NoggitRenderContext context);

  ParticleSystem(ParticleSystem const& other);
  ParticleSystem(ParticleSystem&&);
  ParticleSystem& operator= (ParticleSystem const&) = delete;
  ParticleSystem& operator= (ParticleSystem&&) = delete;

  void update(float dt);

  void setup(int anim, int time, int animtime);
  void draw( glm::mat4x4 const& model_view
           , OpenGL::Scoped::use_program& shader
           , GLuint const& transform_vbo
           , int instances_count
           );

  friend class PlaneParticleEmitter;
  friend class SphereParticleEmitter;
  friend class SplineParticleEmitter;
  friend class BoneParticleEmitter;

  void unload();

private:
  [[nodiscard]] glm::mat4x4 emitter_mat() const;
  [[nodiscard]] glm::mat4x4 emitter_rot() const;
  void finish_particle(Particle& p, int anim, int time, int animtime);
  void apply_z_source(Particle& p, glm::vec3 const& local, float spd, float var);
  void apply_lifetime_look(Particle& p) const;
  [[nodiscard]] unsigned int sample_head_tile(float life01) const;
  bool _uploaded = false;
  void upload();

  OpenGL::Scoped::deferred_upload_vertex_arrays<1> _vertex_array;
  GLuint const& _vao = _vertex_array[0];
  OpenGL::Scoped::deferred_upload_buffers<6> _buffers;
  GLuint const& _vertices_vbo = _buffers[0];
  GLuint const& _offsets_vbo = _buffers[1];
  GLuint const& _colors_vbo = _buffers[2];
  GLuint const& _texcoord_vbo = _buffers[3];
  GLuint const& _indices_vbo = _buffers[4];
  GLuint const& _life_vbo = _buffers[5];
  Noggit::NoggitRenderContext _context;
};


struct RibbonSegment 
{
  glm::vec3 pos, up, back;
  float len, len0;
  RibbonSegment (::glm::vec3 pos_, float len_)
    : pos (pos_)
    , len (len_)
  {}
};

class RibbonEmitter 
{
  Model *model;

  Animation::M2Value<glm::vec3> color;
  Animation::M2Value<float, int16_t> opacity;
  Animation::M2Value<float> above, below;

  Bone *parent;

  glm::vec3 pos;

  int manim, mtime;
  int seglen;
  float length;

  glm::vec3 tpos;
  glm::vec4 tcolor;
  float tabove, tbelow;

  std::vector<uint16_t> _texture_ids;
  std::vector<uint16_t> _material_ids;

  std::list<RibbonSegment> segs;

public:
  RibbonEmitter(Model*, const BlizzardArchive::ClientFile &f, ModelRibbonEmitterDef const& mta, int *globals
                , Animation::M2AnimFileList const& animation_files
                , Noggit::NoggitRenderContext context);

  RibbonEmitter(RibbonEmitter const& other);
  RibbonEmitter(RibbonEmitter&&);
  RibbonEmitter& operator= (RibbonEmitter const&) = delete;
  RibbonEmitter& operator= (RibbonEmitter&&) = delete;

  void setup(int anim, int time, int animtime);
  void draw( OpenGL::Scoped::use_program& shader
           , GLuint const& transform_vbo
           , int instances_count
           );

  void unload();

private:
  bool _uploaded = false;
  void upload();

  OpenGL::Scoped::deferred_upload_vertex_arrays<1> _vertex_array;
  GLuint const& _vao = _vertex_array[0];
  OpenGL::Scoped::deferred_upload_buffers<3> _buffers;
  GLuint const& _vertices_vbo = _buffers[0];
  GLuint const& _texcoord_vbo = _buffers[1];
  GLuint const& _indices_vbo = _buffers[2];
  Noggit::NoggitRenderContext _context;
};
