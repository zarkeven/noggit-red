// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once
#include <noggit/Animated.h> // Animation::M2Value
#include <noggit/AsyncObject.h> // AsyncObject
#include <noggit/ContextObject.hpp>
#include <noggit/ModelHeaders.h>
#include <noggit/Particle.h>
#include <noggit/rendering/ModelRender.hpp>
#include <noggit/scoped_blp_texture_reference.hpp>

#include <opengl/types.hpp>

#include <ClientFile.hpp>
#include <Listfile.hpp>

#include <glm/mat4x4.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>
#include <cstdint>

class Bone;
class Model;
class ModelInstance;
class ParticleSystem;
class RibbonEmitter;

namespace Noggit::M2
{
  struct LoadedData;
}

namespace Noggit::Rendering
{
  struct ModelRenderPass;
}

namespace math
{
  struct ray;
}

enum M2Versions
{
  m2_version_pre_release = 256, // < 257
  m2_version_classic = 257, // 256-257	
  m2_version_burning_crusade = 263, // 260-263
  m2_version_wrath = 264,
  m2_version_cataclysm = 272, // 265-272
  m2_version_pandaria_draenor = 272,
  m2_version_legion_bfa_sl = 274, // 272-274 Legion, Battle for Azeroth, Shadowlands
};

enum M2GlobalFlags
{
  m2_flag_tilt_x = 0x1,
  m2_flag_tilt_y = 0x2,
  // m2_flag_unk_0x4 = 0x4,
  m2_flag_use_texture_combiner_combos = 0x8,
  // m2_flag_unk_0x10 = 0x10
  m2_flag_new_particle_record = 0x200, // wowlib GlobalFlags::NewParticleRecord (492-byte emitters)
};

glm::vec3 fixCoordSystem(glm::vec3 v);

class Bone {
  Animation::M2Value<glm::vec3> trans;
  Animation::M2Value<glm::quat, packed_quaternion> rot;
  Animation::M2Value<glm::vec3> scale;

public:
  glm::vec3 pivot;
  int parent;

  typedef struct
  {
    uint32_t flag_0x1 : 1;
    uint32_t flag_0x2 : 1;
    uint32_t flag_0x4 : 1;
    uint32_t billboard : 1;
    uint32_t cylindrical_billboard_lock_x : 1;
    uint32_t cylindrical_billboard_lock_y : 1;
    uint32_t cylindrical_billboard_lock_z : 1;
    uint32_t flag_0x80 : 1;
    uint32_t flag_0x100 : 1;
    uint32_t transformed : 1;
    uint32_t unused : 20;
  } bone_flags;

  bone_flags flags;
  glm::mat4x4 mat = glm::mat4x4();
  glm::mat4x4 mrot = glm::mat4x4();

  bool calc;
  void calcMatrix(glm::mat4x4 const& model_view
                 , Bone* allbones
                 , int anim
                 , int time
                 , int animtime
                 );

  [[nodiscard]] bool is_billboarded() const
  {
    return flags.billboard
      || flags.cylindrical_billboard_lock_x
      || flags.cylindrical_billboard_lock_y
      || flags.cylindrical_billboard_lock_z;
  }
  Bone ( const BlizzardArchive::ClientFile& f,
         const ModelBoneDef &b,
         int *global,
         const Animation::M2AnimFileList& animation_files
  );

};


class TextureAnim {
  Animation::M2Value<glm::vec3> trans;
  Animation::M2Value<glm::quat, packed_quaternion> rot;
  Animation::M2Value<glm::vec3> scale;

public:
  glm::mat4x4 mat = glm::mat4x4(1.f);

  void calc(int anim, int time, int animtime);
  TextureAnim(const BlizzardArchive::ClientFile& f, const ModelTexAnimDef &mta, int *global
              , Animation::M2AnimFileList const& animation_files = {});
};

struct ModelColor {
  Animation::M2Value<glm::vec3> color;
  Animation::M2Value<float, int16_t> opacity;

  ModelColor(const BlizzardArchive::ClientFile& f, const ModelColorDef &mcd, int *global
             , Animation::M2AnimFileList const& animation_files = {});
};

struct ModelTransparency {
  Animation::M2Value<float, int16_t> trans;

  ModelTransparency(const BlizzardArchive::ClientFile& f, const ModelTransDef &mtd, int *global
                    , Animation::M2AnimFileList const& animation_files = {});
};


struct FakeGeometry
{
  FakeGeometry(Model* m);

  std::vector<glm::vec3> vertices;
  std::vector<uint16_t> indices;
};

struct ModelLight {
  int type, parent;
  glm::vec3 pos, tpos, dir, tdir;
  Animation::M2Value<glm::vec3> diffColor, ambColor;
  Animation::M2Value<float> diffIntensity, ambIntensity;
  //Animation::M2Value<float> attStart,attEnd;
  //Animation::M2Value<bool> Enabled;

  ModelLight(const BlizzardArchive::ClientFile&  f, const ModelLightDef &mld, int *global
             , Animation::M2AnimFileList const& animation_files = {});
  void setup(int time, OpenGL::light l, int animtime);
};

class Model : public AsyncObject
{
  friend class Noggit::Rendering::ModelRender;
  friend struct Noggit::Rendering::ModelRenderPass;

public:
  template<typename T>
  static std::vector<T> M2Array(BlizzardArchive::ClientFile const& f, uint32_t offset, uint32_t count)
  {
    T const* start = reinterpret_cast<T const*>(f.getBuffer() + offset);
    return std::vector<T>(start, start + count);
  }

  Model(BlizzardArchive::Listfile::FileKey const& file_key, Noggit::NoggitRenderContext context);

  std::vector<std::pair<float, std::tuple<int, int, int>>> intersect (glm::mat4x4 const& model_view, math::ray const&, int animtime, bool calc_anims);

  void updateEmitters(float dt);

  void finishLoading() override;
  void waitForChildrenLoaded() override;
  void error_on_loading() override;

  //! GL context must be current. Unloads GPU, clears CPU caches, then begin_reload().
  void begin_overlay_reload();

  [[nodiscard]]
  bool is_hidden() const;

  void toggle_visibility();
  void show();
  void hide();

  [[nodiscard]]
  bool use_fake_geometry() const;

  [[nodiscard]]
  bool animated_mesh() const;

  [[nodiscard]]
  bool particles_only() const;

  [[nodiscard]]
  bool is_required_when_saving() const override;

  [[nodiscard]]
  Noggit::Rendering::ModelRender* renderer();

  //! Texture-lookup table index → `_textures` slot (identity if lookup is empty/OOB).
  uint16_t resolve_texture_lookup(uint16_t lookup_id) const;

  //! Refreshes bone matrices (and related animation state) for GPU skinning.
  void updateAnimationForRender (glm::mat4x4 const& model_view, int anim_id, int anim_time);

  //! Re-solves and re-uploads bone matrices. Billboard aiming uses the view
  //! matrix's camera axes, so every instance of a model can share one palette.
  void updateBonesForPlacement(glm::mat4x4 const& model_view, int anim_time);

  //! True if any bone has spherical or cylindrical billboard flags.
  [[nodiscard]] bool has_billboard_bones() const { return _has_billboard_bones; }

  uint32_t get_anim_lenght(int16_t anim_id) const;

  // only useful if model has multiple anims with varying bound sizes
  // probably never happens with world objects, but this should be more accurate than global bounds
  // If it's ever needed, store it instead of calculating every frame.
  std::optional<std::array<glm::vec3, 2>> getCurrentSequenceBounds();

  // bounding box of current transformed mesh
  // if this ends up being called everyframe just store it
  std::array<glm::vec3, 2> getAnimatedBoundingBox() const;

  // ===============================
  // Toggles
  // ===============================
  std::vector<bool> showGeosets;

  // ===============================
  // Texture data
  // ===============================
  std::vector<scoped_blp_texture_reference> _textures;
  std::vector<BlizzardArchive::Listfile::FileKey> _textureFilenames;
  std::map<std::size_t, scoped_blp_texture_reference> _replaceTextures;
  std::vector<int> _specialTextures;
  std::vector<bool> _useReplaceTextures;
  //! wowlib M2Texture.flags per texture: 0x1 wrap X, 0x2 wrap Y.
  std::vector<uint8_t> _texture_flags;
  std::vector<int16_t> _texture_unit_lookup;

  // ===============================
  // Misc ?
  // ===============================
  std::vector<Bone> bones;
  std::vector<glm::mat4x4> bone_matrices;
  // ModelHeader header; // we really don't need to store the offsets.
  std::vector<uint16_t> blend_override;

  glm::vec3 bounding_box_min;
  glm::vec3 bounding_box_max;
  float bounding_box_radius;

  // Used to store the size of the mesh
  // Useful for animated models that move like birds where the bounding boxes are much larger than the mesh.
  std::array< glm::vec3, 2> vertices_bounds; 

  // size of vertex box compared to global bounds
  float mesh_bounds_ratio = 1.0f;


  glm::vec3 collision_box_min;
  glm::vec3 collision_box_max;
  float collision_box_radius;

  uint32_t Flags;

  float trans;
  bool anim_calculated;

  // ===============================
  // Geometry
  // ===============================

  std::vector<ModelVertex> _vertices;
  // std::vector<ModelVertex> _current_vertices;

  std::vector<uint16_t> _indices;

  /// Filled when the first skin uses the modern `SKIN` (M2SkinProfile) header; used as geoset table for render passes.
  std::vector<ModelGeoset> _skin_profile_geosets;

  std::optional<FakeGeometry> _fake_geometry;

  uint32_t nBoundingTriangles;
  // std::vector<uint16_t> collision_indices;
  // std::vector<glm::vec3> collision_vertices;
  // std::vector<glm::vec3> collision_normals;

private:
  bool _per_instance_animation;
  bool _has_billboard_bones = false;
  int _current_anim_seq;
  int _anim_time;
  int _global_animtime;

  Noggit::NoggitRenderContext _context;

  void setup_missing_placeholder();
  void clear_cpu_state();
  void initCommon(const BlizzardArchive::ClientFile& f, ModelHeader& header
                , std::vector<std::uint32_t> const* texture_file_data_ids = nullptr
                , std::vector<std::uint32_t> const* skin_file_data_ids = nullptr);
  bool isAnimated(const BlizzardArchive::ClientFile& f, ModelHeader& header
                , Noggit::M2::LoadedData const* loaded = nullptr);
  void initAnimated(const BlizzardArchive::ClientFile& f, ModelHeader& header
                  , Noggit::M2::LoadedData const* loaded = nullptr);

  void animate(glm::mat4x4 const& model_view, int anim_id, int anim_time);
  void calcBones(glm::mat4x4 const& model_view, int anim, int time, int animation_time);

  //! Follow alias_next until a non-alias sequence (wowlib M2Sequence::is_alias).
  int resolve_animation_sequence(int seq_index) const;

  std::vector<ModelVertex> getTransformVertices() const;

  // size of vertex box compared to global bounds
  float calcMeshBoundsRatio() const;

  void lightsOn(OpenGL::light lbase);
  void lightsOff(OpenGL::light lbase);



  // ===============================
  // Animation
  // ===============================
  bool animated;
  bool animGeometry, animTextures, animBones;

  //! Flat sequence table (same order as MD20); track arrays index into this.
  std::vector<ModelAnimation> _animation_sequences;
  //! sequence table index per (anim_id, sub_anim_id)
  std::map<uint16_t, std::map<uint16_t, uint16_t>> _animations_seq_per_id;
  std::map<int16_t, uint32_t> _animation_length;

  std::vector<ModelRenderFlags> _render_flags;
  std::vector<ParticleSystem> _particles;
  std::vector<RibbonEmitter> _ribbons;

  std::vector<int> _global_sequences;
  std::vector<TextureAnim> _texture_animations;
  std::vector<int16_t> _texture_animation_lookups;
  std::vector<uint16_t> _texture_lookup;

  // ===============================
  // Material
  // ===============================
  std::vector<ModelColor> _colors;
  std::vector<ModelTransparency> _transparency;
  std::vector<int16_t> _transparency_lookup;
  std::vector<ModelLight> _lights;

  Noggit::Rendering::ModelRender _renderer;

  bool _hidden = false;

  //! wowlib WFV1/2/3: client waterfall shader path. Used when TextureAnim is idle.
  bool _has_waterfall_path = false;
  //! wowlib EDGF chunk. When set, M2Batch.geoset_index is BfA+ flags2.
  bool _m2_has_edgf = false;
  //! True when geoset_index is flags2 (0x2 projected, 0x8 EDGF), not a pre-BfA leftover id.
  bool _m2_geoset_index_is_flags2 = false;
  glm::mat4x4 _waterfall_uv_mat = glm::mat4x4(1.f);

};

