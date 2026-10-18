// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#pragma once

#include <noggit/AsyncObjectMultimap.hpp>
#include <noggit/ContextObject.hpp>
#include <noggit/ModelManager.h>
#include <noggit/rendering/WMOGroupRender.hpp>
#include <noggit/rendering/WMORender.hpp>
#include <noggit/tool_enums.hpp>
#include <noggit/wmo_liquid.hpp>

#include <array>
#include <cstdint>
#include <functional>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

struct scoped_blp_texture_reference;
class WMO;
class wmo_doodad_instance;
class WMOGroup;
class WMOInstance;
class WMOManager;
class Model;

namespace Noggit::Wmo
{
  void load_root(WMO& wmo, BlizzardArchive::ClientFile& file);
  [[nodiscard]] bool load_group(WMOGroup& group);
  void ensure_split_child_groups_loaded(WMO& wmo);
}

namespace math
{
  struct ray;
}

namespace BlizzardArchive
{
  class ClientFile;
}

struct wmo_batch
{
  int16_t unused[6];

  uint32_t index_start;
  uint16_t index_count;
  uint16_t vertex_start;
  uint16_t vertex_end;

  uint8_t flags;
  uint8_t texture;
};

union wmo_mopy_flags
{
    int8_t value;
    struct
    {
        int8_t flag_0x01 : 1; // 0x1
        int8_t no_cam_collide : 1; // 0x2
        int8_t detail : 1; // 0x4
        int8_t collision : 1; // 0x8
        int8_t hint : 1;
        int8_t render : 1;
        int8_t flag_0x40 : 1; // 0x40
        int8_t collide_hit : 1; // 0x80

    };
};
static_assert (sizeof(wmo_mopy_flags) == sizeof(std::int8_t)
    , "bitfields shall be implemented packed"
    );

struct wmo_triangle_material_info
{
    wmo_mopy_flags flags;
    uint8_t texture;

    bool isTransFace() const;
    bool isColor() const;
    bool isRenderFace() const;
    bool isCollidable() const;

    bool isCollision() const;
};

enum wmo_mobn_flags
{
    Flag_XAxis = 0x0,
    Flag_YAxis = 0x1,
    Flag_ZAxis = 0x2,
    Flag_AxisMask = 0x3,
    Flag_Leaf = 0x4,
    Flag_NoChild = 0xFFFF,
};

struct wmo_bsp_node
{
    uint16_t flags;
    int16_t negChild;      // index of bsp child node (right in this array)
    int16_t posChild;
    uint16_t nFaces;       // num of triangle faces in MOBR
    uint32_t faceStart;    // index of the first triangle index(in MOBR)
    float planeDist;
};

union wmo_group_flags
{
  uint32_t value;
  struct
  {
    uint32_t has_bsp_tree : 1; // 0x1
    uint32_t has_light_map : 1; // 0x2
    uint32_t has_vertex_color : 1; // 0x4
    uint32_t exterior : 1; // 0x8
    uint32_t flag_0x10 : 1;
    uint32_t flag_0x20 : 1;
    uint32_t exterior_lit : 1; // 0x40
    uint32_t unreacheable : 1; // 0x80
    uint32_t show_exterior_sky: 1;
    uint32_t has_light : 1; // 0x200
    uint32_t flag_0x400 : 1;
    uint32_t has_doodads : 1; // 0x800
    uint32_t has_water : 1; // 0x1000
    uint32_t indoor : 1; // 0x2000
    uint32_t flag_0x4000 : 1;
    uint32_t flag_0x8000 : 1;
    uint32_t always_draw : 1; // 0x10000
    uint32_t has_mori_morb : 1; // 0x20000, cata+ only (?)
    uint32_t skybox : 1; // 0x40000
    uint32_t ocean : 1; // 0x80000
    uint32_t flag_0x100000 : 1;
    uint32_t mount_allowed : 1; // 0x200000
    uint32_t flag_0x400000 : 1;
    uint32_t flag_0x800000 : 1;
    uint32_t use_mocv2_for_texture_blending : 1; // 0x1000000
    uint32_t has_two_motv : 1; // 0x2000000
    uint32_t antiportal : 1; // 0x4000000
    uint32_t unk : 1; // 0x8000000 requires intBatchCount == 0, extBatchCount == 0, UNREACHABLE. 
    uint32_t unused : 4;
  };
};
static_assert ( sizeof (wmo_group_flags) == sizeof (std::uint32_t)
              , "bitfields shall be implemented packed"
              );

// wowlib GroupFlags2 (MOGP.flags2 / MGI2).
union wmo_group_flags2
{
  uint32_t value;
  struct
  {
    uint32_t can_cut_terrain : 1; // 0x1, WoD+ MOPL
    uint32_t unk_0x2 : 1;
    uint32_t unk_0x4 : 1;
    uint32_t unk_0x8 : 1;
    uint32_t unk_0x10 : 1;
    uint32_t unk_0x20 : 1;
    uint32_t is_split_group_parent : 1; // 0x40, 9.2+
    uint32_t is_split_group_child : 1; // 0x80, 9.2+
    uint32_t attachment_mesh : 1; // 0x100, 9.2–11.0
    uint32_t unused : 23;
  };
};
static_assert ( sizeof (wmo_group_flags2) == sizeof (std::uint32_t)
              , "bitfields shall be implemented packed"
              );

struct wmo_group_header
{
  uint32_t group_name; // offset into MOGN
  uint32_t descriptive_group_name; // offset into MOGN
  wmo_group_flags flags;
  float box1[3];
  float box2[3];
  uint16_t portal_start;
  uint16_t portal_count;
  uint16_t transparency_batches_count;
  uint16_t interior_batch_count;
  uint16_t exterior_batch_count;
  uint16_t padding_or_batch_type_d; // probably padding, but might be data?
  uint8_t fogs[4];
  uint32_t group_liquid; // used for MLIQ
  uint32_t id;
  wmo_group_flags2 flags2;
  int16_t parent_or_first_child_split_group_index;
  int16_t next_split_child_group_index;
};
static_assert ( sizeof (wmo_group_header) == 0x44
              , "MOGP header is 0x44 bytes (wowlib SMOGroupHeader)"
              );

class WMOGroup 
{
  friend class Noggit::Rendering::WMOGroupRender;
  friend void Noggit::Wmo::load_root(WMO& wmo, BlizzardArchive::ClientFile& file);
  friend bool Noggit::Wmo::load_group(WMOGroup& group);
  friend void Noggit::Wmo::ensure_split_child_groups_loaded(WMO& wmo);

public:
  WMOGroup(WMO *wmo, BlizzardArchive::ClientFile* f, int num, char const* names);
  WMOGroup(WMOGroup const&);

  void load();

  /*
  void drawLiquid ( glm::mat4x4 const& transform
                  , liquid_render& render
                  , bool draw_fog
                  , int animtime
                  );

  */

  void setupFog (bool draw_fog, std::function<void (bool)> setup_fog);

  void intersect (math::ray const&, std::vector<float>* results) const;

  // todo: portal culling
  [[nodiscard]]
  bool is_visible( glm::mat4x4 const& transform_matrix
                 , math::frustum const& frustum
                 , float const& cull_distance
                 , glm::vec3 const& camera
                 , display_mode display
                 ) const;

  // Frustum-only test for this group's own mesh. Deliberately has no distance
  // term: the owning WMOInstance is already distance-culled as a whole, and
  // re-testing per group makes the far side of a large building vanish while
  // the near side keeps drawing.
  [[nodiscard]]
  bool is_mesh_in_frustum( glm::mat4x4 const& transform_matrix
                         , math::frustum const& frustum
                         ) const;

  [[nodiscard]]
  std::vector<uint16_t> const& doodad_ref() const;

  [[nodiscard]]
  wmo_liquid* liquid() const { return lq.get(); }

  glm::vec3 BoundingBoxMin;
  glm::vec3 BoundingBoxMax;
  glm::vec3 VertexBoxMin;
  glm::vec3 VertexBoxMax;

  bool use_outdoor_lights;
  std::string name;

  [[nodiscard]]
  bool has_skybox() const;

  [[nodiscard]]
  bool is_indoor() const;

  [[nodiscard]]
  bool has_drawable_mesh() const;

  [[nodiscard]]
  bool is_antiportal() const { return header.flags.antiportal; }

  // wowlib MOPL: local-space C4Planes converted to Noggit axes (xyz=normal, w=distance).
  [[nodiscard]]
  std::vector<glm::vec4> const& terrain_cut_planes() const { return _terrain_cut_planes; }

  [[nodiscard]]
  bool can_cut_terrain() const
  {
    return header.flags2.can_cut_terrain && !_terrain_cut_planes.empty();
  }

  [[nodiscard]]
  Noggit::Rendering::WMOGroupRender* renderer();;
  ::glm::vec3 center;

private:
  void load_mocv(BlizzardArchive::ClientFile& f, uint32_t size);
  void fix_vertex_color_alpha();

  WMO *wmo;
  wmo_group_header header;
  float rad;
  int32_t num;
  int32_t fog;
  std::vector<uint16_t> _doodad_ref;
  std::unique_ptr<wmo_liquid> lq;

  std::vector <wmo_triangle_material_info> _material_infos;
  std::vector<std::uint16_t> _mpy2_flags;
  std::vector<std::uint16_t> _mpy2_material_ids;
  std::vector<wmo_batch> _batches;

  std::vector<::glm::vec3> _vertices;
  std::vector<::glm::vec3> _normals;
  std::vector<glm::vec2> _texcoords;
  std::vector<glm::vec2> _texcoords_2;
  std::vector<glm::vec4> _vertex_colors;
  //! MOVI (u16) or MOVX (u32, SL 9.0+); always stored as u32 for drawing.
  std::vector<uint32_t> _indices;
  //! MOPL terrain-cut planes, Noggit Y-up, `dot(n, p) + d = 0`. Cap 32.
  std::vector<glm::vec4> _terrain_cut_planes;

  std::optional<std::vector<wmo_bsp_node>> _bsp_tree_nodes;
  std::optional<std::vector<uint16_t>> _bsp_indices;

  Noggit::Rendering::WMOGroupRender _renderer;
};

struct WMOLight {
  uint32_t flags, color;
  glm::vec3 pos;
  float intensity;
  float unk[5];
  float r;

  glm::vec4 fcolor;

  void init(BlizzardArchive::ClientFile* f);
  void setup(GLint light);

  static void setupOnce(GLint light, glm::vec3 dir, glm::vec3 light_color);
};

struct WMOPV {
  glm::vec3 a, b, c, d;
};

struct WMOPR {
  int16_t portal, group, dir, reserved;
};

struct WMODoodadSet {
  char name[0x14];
  int32_t start;
  int32_t size;
  int32_t unused;
};

struct WMOFog {
  unsigned int flags;
  glm::vec3 pos;
  float r1, r2, fogend, fogstart;
  unsigned int color1;
  float f2;
  float f3;
  unsigned int color2;
  // read to here (0x30 bytes)
  glm::vec4 color;
  void init(BlizzardArchive::ClientFile* f);
  void setup();
};

union mohd_flags
{
  std::uint16_t flags;
  struct
  {
    std::uint16_t do_not_attenuate_vertices_based_on_distance_to_portal : 1;
    std::uint16_t use_unified_render_path : 1;
    std::uint16_t use_liquid_type_dbc_id : 1;
    std::uint16_t do_not_fix_vertex_color_alpha : 1;
    std::uint16_t unused : 12;
  };
};
static_assert ( sizeof (mohd_flags) == sizeof (std::uint16_t)
              , "bitfields shall be implemented packed"
              );

struct WMOAmbientVolume
{
  glm::vec3 pos{};
  float start = 0.f;
  float end = 0.f;
  glm::vec4 color1{0.f};
  glm::vec4 color2{0.f};
  glm::vec4 color3{0.f};
  std::uint32_t flags = 0;
  std::uint16_t doodad_set_id = 0;
};

class WMO : public AsyncObject
{
  friend class Noggit::Rendering::WMORender;
  friend void Noggit::Wmo::load_root(WMO& wmo, BlizzardArchive::ClientFile& file);
  friend void Noggit::Wmo::ensure_split_child_groups_loaded(WMO& wmo);

public:
  explicit WMO(BlizzardArchive::Listfile::FileKey const& file_key, Noggit::NoggitRenderContext context );
  ~WMO();

  [[nodiscard]]
  std::vector<float> intersect (math::ray const&, bool do_exterior = true) const;

  void finishLoading() override;
  void waitForChildrenLoaded() override;
  void error_on_loading() override;

  //! GL context must be current. Unloads group GPU, drops CPU chunks, then begin_reload().
  void begin_overlay_reload();

  [[nodiscard]]
  std::map<uint32_t, std::vector<wmo_doodad_instance>> doodads_per_group(uint16_t doodadset) const;

  //! wowlib SMODoodadSet: set 0 is always shown; `sets` are additional exclusive ranges.
  [[nodiscard]]
  std::map<uint32_t, std::vector<wmo_doodad_instance>> doodads_per_groups(std::vector<uint16_t> const& sets) const;

  //! First MODS index with doodads, else 0. Used when placing a WMO that has an empty DefaultGlobal.
  [[nodiscard]]
  std::uint16_t suggested_doodad_set_index() const;

  std::vector<WMOGroup> groups;
  std::vector<WMOMaterial> materials;
  //! wowlib MOUV (7.3+): per-material UV translation speeds, two layers (xy / zw).
  std::vector<std::array<float, 4>> material_uv_speed;
  glm::vec3 extents[2]; // local extents, not axis aligned
  std::vector<scoped_blp_texture_reference> textures;
  std::vector<std::string> models;
  std::vector<wmo_doodad_instance> modelis;
  std::vector<glm::vec3> model_nearest_light_vector;

  std::vector<WMOLight> lights;
  glm::vec4 ambient_light_color;

  uint32_t WmoId;

  mohd_flags flags;

  std::vector<WMOFog> fogs;

  std::vector<WMODoodadSet> doodadsets;

  bool uses_modi_doodads = false;
  std::vector<std::uint32_t> doodad_file_data_ids;
  std::vector<std::uint32_t> doodad_color_mult;
  std::vector<std::uint32_t> group_file_data_ids;
  std::vector<WMOAmbientVolume> global_ambient_volumes;
  std::vector<WMOAmbientVolume> doodad_ambient_volumes;

  std::optional<scoped_model_reference> skybox;

  Noggit::NoggitRenderContext _context;

  [[nodiscard]]
  bool is_hidden() const;

  void toggle_visibility();
  void show();
  void hide();


  [[nodiscard]]
  bool is_required_when_saving() const override;

  [[nodiscard]]
  Noggit::Rendering::WMORender* renderer();

private:
  bool _hidden = false;

  Noggit::Rendering::WMORender _renderer;

  void setup_missing_placeholder();
};

class WMOManager
{
public:
  static void report();
  static void clear_hidden_wmos();
  static void unload_all(Noggit::NoggitRenderContext context);
  static void visit(Noggit::NoggitRenderContext context
                  , std::function<void (BlizzardArchive::Listfile::FileKey const&, WMO&)> fun);
private:
  friend struct scoped_wmo_reference;
  static Noggit::AsyncObjectMultimap<WMO> _;
};

struct scoped_wmo_reference
{
  scoped_wmo_reference (BlizzardArchive::Listfile::FileKey const& file_key, Noggit::NoggitRenderContext context)
    : _valid(true)
    , _file_key(file_key)
    , _context(context)
    , _wmo (WMOManager::_.emplace(file_key, context))
  {}

  scoped_wmo_reference (scoped_wmo_reference const& other)
    : _valid(other._valid)
    , _file_key(other._file_key)
    , _wmo(WMOManager::_.emplace(_file_key, other._context))
    , _context(other._context)
  {}
  scoped_wmo_reference& operator= (scoped_wmo_reference const& other)
  {
    _valid = other._valid;
    _file_key = other._file_key;
    _wmo = WMOManager::_.emplace(_file_key, other._context);
    _context = other._context;
    return *this;
  }

  scoped_wmo_reference (scoped_wmo_reference&& other)
    : _valid (other._valid)
    , _file_key (other._file_key)
    , _wmo (other._wmo)
    , _context (other._context)
  {
    other._valid = false;
  }
  scoped_wmo_reference& operator= (scoped_wmo_reference&& other)
  {
    std::swap(_valid, other._valid);
    std::swap(_file_key, other._file_key);
    std::swap(_wmo, other._wmo);
    std::swap(_context, other._context);
    other._valid = false;
    return *this;
  }

  ~scoped_wmo_reference()
  {
    if (_valid)
    {
      WMOManager::_.erase(_file_key, _context);
    }
  }

  WMO* operator->() const
  {
    return _wmo;
  }

  [[nodiscard]]
  WMO* get() const
  {
    return _wmo;
  }

private:  
  bool _valid;

  BlizzardArchive::Listfile::FileKey _file_key;
  WMO* _wmo;
  Noggit::NoggitRenderContext _context;
};
