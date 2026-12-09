// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once
#include <noggit/adt/AdtCommon.hpp>
#include <noggit/ContextObject.hpp>
#include <noggit/map_enums.hpp>
#include <noggit/MapHeaders.h>
#include <noggit/Misc.h>
#include <noggit/Selection.h>
#include <noggit/TextureManager.h>
#include <noggit/tool_enums.hpp>

#include <QImage>

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <unordered_set>

namespace BlizzardArchive
{
  class ClientFile;
}

namespace math
{
  class frustum;
  struct ray;
  struct vector_4d;
}

namespace Noggit
{
  class BrushFalloffCurve;
}

namespace util
{
  class sExtendableArray;
}

class Brush;
class ChunkWater;
class MapTile;
class ModelInstance;
class TextureSet;
class WMOInstance;

class QPixmap;

using StripType = uint16_t;
static const int mapbufsize = 9 * 9 + 8 * 8; // chunk size

enum ChunkUpdateFlags
{
  VERTEX        = 0x1,
  SHADOW        = 0x2,
  MCCV          = 0x4,
  ALPHAMAP      = 0x8,
  NORMALS       = 0x10,
  HOLES         = 0x20,
  AREA_ID       = 0x40,
  FLAGS         = 0x80, // both chunk and texture layers flags
  GROUND_EFFECT = 0x100,
  DETAILDOODADS_EXCLUSION = 0x200
};

class MapChunk
{
private:
  tile_mode _mode;

  bool hasMCCV;

  std::vector<uint8_t> compressed_shadow_map() const;
  bool has_shadows() const;

  void update_intersect_points();

  bool smooth_inner_vertices(glm::vec3 const& pos, float remain, float radius);

public:
  MapChunk(MapTile* mt, BlizzardArchive::ClientFile* f, bool bigAlpha, tile_mode mode, Noggit::NoggitRenderContext context
           , bool init_empty = false, int chunk_idx = 0, bool load_textures = true);

  auto getHoleMask(void) const -> unsigned;
  MapTile *mt;
  glm::vec3 vmin, vmax, vcenter;
  int px, py;

  // MapChunkHeader header;
  // uint32_t nLayers = 0;

  float xbase, ybase, zbase; // global coords

  mcnk_flags header_flags;
  bool use_big_alphamap;

  std::unique_ptr<TextureSet> texture_set;

  int holes;
  // MoP+: 8×8 unit hole mask; stored in ofsHeight/ofsNormal when high_res_holes is set.
  std::uint64_t _holes_high_res = 0;
  bool currently_paintable = true;

  unsigned int areaID;

  std::vector<ENTRY_MCSE> sound_emitters;

  glm::vec3 mVertices[mapbufsize];
  glm::vec3 mNormals[mapbufsize];
  glm::vec3 mccv[mapbufsize]; // blizzard stores alpha, but deosn't seem to be used

  uint8_t _shadow_map[64 * 64];

  void update_shadows();

  void unload();

  static int indexNoLoD(int x, int y);
  static int indexLoD(int x, int y);

private:

  unsigned _chunk_update_flags;
  uint32_t _height_serial = 1;

  Noggit::NoggitRenderContext _context;

public:

    TextureSet* getTextureSet() const;

  void draw ( math::frustum const& frustum
            , OpenGL::Scoped::use_program& mcnk_shader
            , const float& cull_distance
            , const glm::vec3& camera
            , bool need_visibility_update
            , bool show_unpaintable_chunks
            , bool draw_paintability_overlay
            , bool draw_chunk_flag_overlay
            , bool draw_areaid_overlay
            , std::map<int, misc::random_color>& area_id_colors
            , int animtime
            , display_mode display
            , std::array<int, 4>& textures_bound
            );
  //! \todo only this function should be public, all others should be called from it

  bool intersect (math::ray const&, selection_result*, bool first_result = false);
  bool ChangeMCCV(glm::vec3 const& pos, glm::vec4 const& color, float change, float radius, bool editMode);
  bool stampMCCV(glm::vec3 const& pos, glm::vec4 const& color, float change, float radius, bool editMode, QImage* img, bool paint, bool use_image_colors);
  bool replaceMCCV(glm::vec3 const& pos, glm::vec4 const& color, float radius, QImage* img, bool use_image_mask, bool use_image_colors);
  glm::vec3 pickMCCV(glm::vec3 const& pos);

  ChunkWater const* liquid_chunk() const;
  ChunkWater* liquid_chunk();

  bool hasColors() const;;

  void updateVerticesData();
  void recalcExtents();
  void recalcNorms();
  void updateNormalsData();
  glm::vec3 getNeighborVertex(int i, unsigned dir);

  glm::uvec2 getUnitIndextAt(glm::vec3 pos);

  //! \todo implement Action stack for these
  bool changeTerrain(glm::vec3 const& pos, float change, float radius, int BrushType, float inner_radius,
                     Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  bool flattenTerrain(glm::vec3 const& pos, float remain, float radius, int BrushType, flatten_mode const& mode, const glm::vec3& origin, math::degrees angle, math::degrees orientation,
                        Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  //! Stronger per-tick blend and cheaper distance tests; pairs with UI "fast flatten / blur".
  bool flattenTerrainFast(glm::vec3 const& pos, float remain, float radius, int BrushType, flatten_mode const& mode, const glm::vec3& origin, math::degrees angle, math::degrees orientation,
                          Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  //! Linear ramp between \a A and \a B in XZ; half-width \a radius; end caps \a cap_len; \a blend_strength 0..1 preserves more terrain when higher.
  bool applyTerrainRamp(glm::vec3 const& A, glm::vec3 const& B, float radius, float cap_len, float blend_strength);
  bool blurTerrain ( glm::vec3 const& pos, float remain, float radius, int BrushType, flatten_mode const& mode
                   /*, std::function<std::optional<float>(float, float)> height*/
                   , Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  bool blurTerrainFast (glm::vec3 const& pos, float remain, float radius, int BrushType, flatten_mode const& mode,
                        Noggit::BrushFalloffCurve const* radial_falloff = nullptr);

  bool changeTerrainProcessVertex(glm::vec3 const& pos, glm::vec3 const& vertex, float& dt, float radiusOuter, float radiusInner, int brushType,
                                  Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  auto stamp(glm::vec3 const& pos, float dt, QImage const* img, float radiusOuter
  , float radiusInner, int brushType, bool sculpt) -> void;
  void selectVertex(glm::vec3 const& pos, float radius, std::unordered_set<glm::vec3*>& vertices);
  void fixVertices(std::unordered_set<glm::vec3*>& selected);
  // for the vertex tool
  bool isBorderChunk(std::unordered_set<glm::vec3*>& selected);

  //! \todo implement Action stack for these
  bool paintTexture(glm::vec3 const& pos, Brush *brush, float strength, float pressure, scoped_blp_texture_reference texture);
  bool stampTexture(glm::vec3 const& pos, Brush *brush, float strength, float pressure, scoped_blp_texture_reference texture, QImage* img, bool paint);
  bool replaceTexture(glm::vec3 const& pos, float radius, scoped_blp_texture_reference const& old_texture, scoped_blp_texture_reference new_texture, bool entire_chunk = false);
  bool canPaintTexture(scoped_blp_texture_reference texture);
  int addTexture(scoped_blp_texture_reference texture);
  bool switchTexture(scoped_blp_texture_reference const& oldTexture, scoped_blp_texture_reference newTexture);
  void eraseTextures();
  void eraseTexture(scoped_blp_texture_reference const& tex);
  void change_texture_flag(scoped_blp_texture_reference const& tex, std::size_t flag, bool add);

  void clear_shadows();

  void paintDetailDoodadsExclusion(glm::vec3 const& pos, float radius, bool exclusion);

  bool isHole(int i, int j);
  void setHole(glm::vec3 const& pos, float radius, bool big, bool add);
  // Convert classic 4×4 holes to the MoP+ 8×8 mask (no-op if already high-res).
  void ensureHighResHoles();

  void setFlag(bool value, uint32_t);

  int getAreaID();
  void setAreaID(int ID);

  bool GetVertex(float x, float z, glm::vec3 *V);
  void getVertexInternal(float x, float z, glm::vec3 * v);
  //! Terrain mesh height at world XZ (same 4-triangle cell as the drawn MCNK).
  bool sampleTerrainHeightAt(float world_x, float world_z, float& out_y) const;
  //! Bumps when VERTEX updates so draped decals can reuse cached meshes.
  [[nodiscard]] uint32_t heightSerial() const { return _height_serial; }
  float getHeight(int x, int z);
  float getMinHeight() const;;
  float getMaxHeight() const;;
  glm::vec3 getCenter() const;;

  void clearHeight();

  //! \todo this is ugly create a build struct or sth
  void save(util::sExtendableArray &lADTFile
            , int &lCurrentPosition
            , int &lMCIN_Position
            , std::map<std::string, int> &lTextures
            , std::vector<WMOInstance*> &lObjectInstances
            , std::vector<ModelInstance*>& lModelInstances
            , bool use_mclq_liquids
            , Noggit::Adt::AdtFileKind kind = Noggit::Adt::AdtFileKind::monolithic
            );

private:
  void save_tex0_mcnk(util::sExtendableArray& lADTFile
                    , int& lCurrentPosition
                    , std::map<std::string, int>& lTextures);
  void save_obj0_mcnk(util::sExtendableArray& lADTFile
                    , int& lCurrentPosition
                    , std::vector<WMOInstance*>& lObjectInstances
                    , std::vector<ModelInstance*>& lModelInstances);
public:

  // fix the gaps with the chunk to the left
  bool fixGapLeft(const MapChunk* chunk);
  // fix the gaps with the chunk above
  bool fixGapAbove(const MapChunk* chunk);

  glm::vec3* getHeightmap();;
  glm::vec3 const* getNormals() const;
  glm::vec3* getVertexColors();;

  void update_vertex_colors();

  QImage getHeightmapImage(float min_height, float max_height);
  QImage getAlphamapImage(unsigned layer);
  QImage getVertexColorImage();
  void setHeightmapImage(QImage const& image, float multiplier, int mode);
  void setAlphamapImage(QImage const& image, unsigned int layer);
  void setVertexColorImage(QImage const& image);
  void initMCCV();

  void registerChunkUpdate(unsigned flags);
  void endChunkUpdates();
  unsigned getUpdateFlags() const;
};
