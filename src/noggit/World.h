// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <math/trig.hpp>
#include <noggit/Selection.h>
#include <noggit/map_horizon.h>
#include <noggit/map_index.hpp>
#include <noggit/TileIndex.hpp>
#include <noggit/world_tile_update_queue.hpp>
#include <noggit/world_model_instances_storage.hpp>
#include <noggit/ContextObject.hpp>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <unordered_set>
#include <vector>
#include <array>
#include <noggit/SunOccluderInstance.hpp>
#include <noggit/rendering/WorldRender.hpp>
#include <noggit/VolumetricFog.hpp>
#include <noggit/MapHeaders.h>

#include <external/tsl/robin_map.h>

namespace Noggit
{
  struct object_paste_params;
  struct VertexSelectionCache;
  class BrushFalloffCurve;
}

namespace Noggit::Ui::Tools::ChunkManipulator
{
  class ChunkClipboard;
}

namespace BlizzardDatabaseLib::Structures
{
  struct BlizzardDatabaseRow;
}

struct flatten_mode;

class Model;
class WMOInstance;

class Brush;
class MapChunk;
class MapTile;
class QPixmap;
class QProgressDialog;
class QSettings;

static const float detail_size = 8.0f;

using StripType = uint16_t;

struct SoundEmitterRef
{
  MapChunk* chunk = nullptr;
  std::size_t index = 0;

  friend bool operator==(SoundEmitterRef const& lhs, SoundEmitterRef const& rhs) noexcept
  {
    return lhs.chunk == rhs.chunk && lhs.index == rhs.index;
  }
};

class World
{
  friend class Noggit::Rendering::WorldRender;

public:
  enum class MapLightType : std::uint8_t
  {
    Point = 0,
    Spot = 1,
  };

  struct PointLight
  {
    std::uint32_t id = 0;
    glm::vec3 position;
    glm::vec3 color;
    float attenuation_start = 0.f;
    float attenuation_end = 10.f;
    float intensity = 1.f;
    std::uint16_t tile_x = 0;
    std::uint16_t tile_y = 0;

    MapLightType light_type = MapLightType::Point;
    //! Euler radians (MSLT / MPL rotation); used for spot axis and point cookie viz.
    glm::vec3 rotation_radians { 0.f };
    //! MSLT `spotlightRadius` (world units along cone axis).
    float spotlight_radius = 15.f;
    //! Editor-only: ImGuizmo scale for spots (defaults to 1). Effective cone radius uses `spotlight_radius * max(scale)`.
    glm::vec3 spot_gizmo_scale { 1.f, 1.f, 1.f };
    float inner_angle = 0.5235987755982989f;  // ~30°
    float outer_angle = 0.7853981633974483f;  // ~45°

    std::int16_t mlta_index = -1;
    //! Legacy / unused at runtime; cookie is @ref cookie_file_data_id. Kept for clipboard compat.
    std::int16_t texture_index = -1;
    //! Light cookie texture FileDataID for MPL3/MSLT `MTEX`; 0 = none.
    std::uint32_t cookie_file_data_id = 0;
    //! When true, flicker comes from MLTA row fields below (loaded from `_lgt` MLTA chunk).
    bool mlta_active = false;
    float mlta_amplitude = 0.f;
    float mlta_frequency = 0.f;
    int mlta_function = 0;

    std::uint16_t mpl3_flags = 0;
    float mpl3_scale = 0.5f;

    // Matches MapUpconverter LightInfo.json "FlickerMode": 0 off, 1 sine, 2 noise, 3 harsh step.
    // Intensity/speed follow the same 0..100 / arbitrary speed semantics as the converter docs.
    std::uint8_t flicker_mode = 0;
    float flicker_intensity = 25.f;
    float flicker_speed = 15.f;
    std::uint32_t flicker_seed = 1u;
  };

protected:
  std::unordered_set<unsigned int> selected_uids; // fast lookup
  std::vector<selection_type> _current_selection;
  // std::unordered_map<std::string, std::vector<ModelInstance*>> _models_by_filename;
  Noggit::world_model_instances_storage _model_instance_storage;
  Noggit::world_tile_update_queue _tile_update_queue;
  bool _is_being_destroyed = false;

  std::vector<PointLight> _point_lights;
  std::vector<VolumetricFogEntry> _volumetric_fogs;
  std::optional<std::size_t> _selected_point_light_index;
  std::optional<SoundEmitterRef> _selected_sound_emitter;
public:
  std::vector<selection_group> _selection_groups;

  MapIndex mapIndex;
  Noggit::map_horizon horizon;

  // Temporary variables for loading a WMO, if we have a global WMO.
  std::string mWmoFilename;
  ENTRY_MODF mWmoEntry;

  unsigned int getMapID() const;

  // Time of the day.
  float animtime;
  float time;

  //! \brief Name of this map.
  std::string basename;

  explicit World(const std::string& name, int map_id, Noggit::NoggitRenderContext context, bool create_empty = false);
  ~World();

  void LoadSavedSelectionGroups();

  void saveSelectionGroups();

  void setBasename(const std::string& name);

  SceneObject* getObjectInstance(std::uint32_t uid);

  void update_models_emitters(float dt);

  unsigned int getAreaID (glm::vec3 const&);
  void setAreaID(glm::vec3 const& pos, int id, bool adt,  float radius = -1.0f);

  Noggit::NoggitRenderContext getRenderContext() const;;

  selection_result intersect (glm::mat4x4 const& model_view
                             , math::ray const&
                             , bool only_map
                             , bool do_objects
                             , bool draw_terrain
                             , bool draw_wmo
                             , bool draw_models
                             , bool draw_hidden_models
                             , bool draw_wmo_exterior
                             , bool animate
                             );

  //! When occluders is non-empty, only those instances are tested (per-ray filtered shadow bake).
  bool isSunOccluded ( glm::vec3 const& from
                     , glm::vec3 const& sun_dir
                     , float max_dist
                     , glm::mat4x4 const& model_view
                     , bool animate_models
                     , bool draw_models
                     , bool draw_wmo
                     , bool draw_hidden_models
                     , bool draw_wmo_exterior
                     , tsl::robin_map<Model*, std::vector<glm::mat4x4>> const* culled_models = nullptr
                     , std::vector<WMOInstance*> const* culled_wmos = nullptr
                     , std::span<SunOccluderInstance const> occluders = {}
                     );

  MapChunk* getChunkAt(glm::vec3 const& pos);

  bool isInIndoorWmoGroup(std::array<glm::vec3, 2> obj_bounds, glm::mat4x4 obj_transform);

protected:
  // Information about the currently selected model / WMO / triangle.
  int _selected_model_count = 0;
  std::optional<glm::vec3> _multi_select_pivot;
public:

  Noggit::Rendering::WorldRender* renderer();
  [[nodiscard]] Noggit::NoggitRenderContext renderContext() const { return _context; }

  [[nodiscard]] Noggit::Ui::Tools::ChunkManipulator::ChunkClipboard* chunkClipboard() const noexcept
  {
    return _chunk_clipboard.get();
  }

  std::vector<PointLight> const& pointLights() const { return _point_lights; }
  std::vector<PointLight>& pointLights() { return _point_lights; }

  std::vector<VolumetricFogEntry> const& volumetricFogs() const { return _volumetric_fogs; }
  void setVolumetricFogs(std::vector<VolumetricFogEntry> fogs) { _volumetric_fogs = std::move(fogs); }

  std::optional<std::size_t> selectedPointLightIndex() const { return _selected_point_light_index; }
  void selectedPointLightIndex(std::optional<std::size_t> index) { _selected_point_light_index = index; }

  [[nodiscard]] std::optional<SoundEmitterRef> selectedSoundEmitter() const { return _selected_sound_emitter; }
  void setSelectedSoundEmitter(std::optional<SoundEmitterRef> ref) { _selected_sound_emitter = std::move(ref); }
  void clearSelectedSoundEmitter() { _selected_sound_emitter.reset(); }
  [[nodiscard]] ENTRY_MCSE* getSelectedSoundEmitterEntry();
  [[nodiscard]] ENTRY_MCSE const* getSelectedSoundEmitterEntry() const;
  void markSoundEmitterChunkDirty(MapChunk* chunk);
  //! Moves the selected emitter into \a new_chunk when translate crosses a chunk boundary.
  void relocateSelectedSoundEmitter(MapChunk* new_chunk);

  //! ADT tile indices (0..63) and MCNK indices (0..15) for a world position.
  static void worldPosToAdtMcnk(glm::vec3 const& pos, std::uint16_t& out_adt_x, std::uint16_t& out_adt_z, int& out_mcnk_x, int& out_mcnk_z);

  //! MPL2/MPL3/MSLT on-disk position is absolute server/GPS on modern clients; legacy
  //! projects may still use absolute client or ADT-local. Save always writes server/GPS.
  static glm::vec3 pointLightDiskToWorld(glm::vec3 const& disk, std::uint16_t tile_x, std::uint16_t tile_y);
  static glm::vec3 pointLightWorldToDisk(glm::vec3 const& world, std::uint16_t tile_x, std::uint16_t tile_y);
  static void syncPointLightTileFromPosition(PointLight& light);
  //! Fill sane cone angles, reach, and downward aim when converting a point light to spot.
  static void ensureSpotLightDefaults(PointLight& light);

  [[nodiscard]] std::size_t pointLightsInAdtCount(std::uint16_t adt_x, std::uint16_t adt_z, std::optional<std::size_t> exclude_index = std::nullopt) const;
  [[nodiscard]] std::uint32_t effectivePointLightCapForAdt(std::uint16_t adt_x, std::uint16_t adt_z) const;

  //! Non-empty if any ADT has more MPL2 lights than its NGPL cap (extras may be ignored by the client).
  [[nodiscard]] std::string pointLightMpl2SaveOverflowReport() const;

  void update_selection_pivot();
  std::optional<glm::vec3> const& multi_select_pivot() const;

  // Selection related methods.
  bool is_selected(selection_type selection);
  bool is_selected(std::uint32_t uid) const;
  std::vector<selection_type> const& current_selection() const;
  std::vector<selected_object_type> const get_selected_objects() const;
  std::optional<selection_type> get_last_selected_model() const;
  bool has_selection() const;
  bool has_multiple_model_selected() const;
  int get_selected_model_count() const;
  // Unused in Red, models are now iterated by adt because of the occlusion check
  // std::unordered_map<std::string, std::vector<ModelInstance*>> get_models_by_filename() const& { return _models_by_filename;  } 
  void set_current_selection(selection_type entry);
  bool add_to_selection(selection_type entry, bool skip_group = false, bool update_pivot = true);
  void remove_from_selection(selection_type entry, bool skip_group = false, bool update_pivot = true);
  void remove_from_selection(std::uint32_t uid, bool skip_group = false, bool update_pivot = true);
  void reset_selection();
  void delete_selected_models();
  glm::vec3 get_ground_height(glm::vec3 pos);
  void range_add_to_selection(glm::vec3 const& pos, float radius, bool remove);
  Noggit::world_model_instances_storage& getModelInstanceStorage();;

  enum class object_scaling_type
  {
    set,
    add,
    mult
  };

  void snap_selected_models_to_the_ground();
  void scale_selected_models(float v, object_scaling_type type);
  void move_selected_models(float dx, float dy, float dz);
  void move_model(selection_type entry, float dx, float dy, float dz);
  void move_selected_models(glm::vec3 const& delta);
  void set_selected_models_pos(float x, float y, float z, bool change_height = true);
  void set_selected_models_pos(glm::vec3 const& pos, bool change_height = true);
  void set_model_pos(selection_type entry, glm::vec3 const& pos, bool change_height = true);
  void rotate_selected_models(math::degrees rx, math::degrees ry, math::degrees rz, bool use_pivot);
  //! World-up yaw + camera-right pitch (Ctrl+Alt+RMB), quaternion path; \a view_right from MapView tick \c dirRight.
  void rotate_selected_models_view_screen(glm::vec3 view_right, float yaw, float pitch, bool use_pivot);
  void rotate_selected_models_randomly(float minX, float maxX, float minY, float maxY, float minZ, float maxZ);
  void set_selected_models_rotation(math::degrees rx, math::degrees ry, math::degrees rz);

  void update_selected_model_groups();

  // Checks the normal of the terrain on model origin and rotates to that spot.
  void rotate_selected_models_to_ground_normal(bool smoothNormals);
  void rotate_model_to_ground_normal(SceneObject* obj, bool smoothNormals);

  bool GetVertex(float x, float z, glm::vec3 *V) const;

  // check if the cursor is under map or in an unloaded tile
  bool isUnderMap(glm::vec3 const& pos) const;

  template<typename Fun>
  bool for_all_chunks_in_range ( glm::vec3 const& pos
                               , float radius
                               , Fun&& /* MapChunk* -> bool changed */
                               );
  template<typename Fun, typename Post>
  bool for_all_chunks_in_range ( glm::vec3 const& pos
                               , float radius
                               , Fun&& /* MapChunk* -> bool changed */
                               , Post&& /* MapChunk* -> void; called for all changed chunks */
                               );

  template<typename Fun>
  bool for_all_chunks_in_rect ( glm::vec3 const& pos
    , float radius
    , Fun&& /* MapChunk* -> bool changed */
  );

  template<typename Fun, typename Post>
  bool for_all_chunks_in_rect (glm::vec3 const& pos
    , float radius
    , Fun&& /* MapChunk* -> bool changed */
    , Post&& /* MapChunk* -> void; called for all changed chunks */
  );

  template<typename Fun>
    void for_all_chunks_on_tile (glm::vec3 const& pos, Fun&&);

    template<typename Fun>
    void for_all_chunks_on_tile(MapTile* tile, Fun&& fun);

  template<typename Fun>
    void for_chunk_at(glm::vec3 const& pos, Fun&& fun);
  template<typename Fun>
    auto for_maybe_chunk_at (glm::vec3 const& pos, Fun&& fun) -> std::optional<decltype (fun (nullptr))>;

  template<typename Fun>
    void for_tile_at(const TileIndex& pos, Fun&&);

  template<typename Fun>
    void for_tile_at_force(const TileIndex& pos, Fun&&);

  void changeObjectsWithTerrain(glm::vec3 const& pos, float change, float radius, int BrushType, float inner_radius, bool iter_wmos_ = true, bool iter_m2s = true,
                                Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  void changeTerrain(glm::vec3 const& pos, float change, float radius, int BrushType, float inner_radius,
                     Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  std::vector<selected_object_type> getObjectsInRange(glm::vec3 const& pos, float radius, bool ignore_height = true, bool iter_wmos_ = true, bool iter_m2s = true);
  void changeShader(glm::vec3 const& pos, glm::vec4 const& color, float change, float radius, bool editMode);
  void stampShader(glm::vec3 const& pos, glm::vec4 const& color, float change, float radius, bool editMode, QImage* img, bool paint, bool use_image_colors);
  void replaceShader(glm::vec3 const& pos, glm::vec4 const& color, float radius, QImage* img, bool use_image_mask, bool use_image_colors);
  glm::vec3 pickShaderColor(glm::vec3 const& pos);
  //! Nearest terrain vertex inside \a radius (XZ), matching MCCV Alt visualization balls.
  glm::vec3 pickNearestShaderColor(glm::vec3 const& pos, float radius);
  void flattenTerrain(glm::vec3 const& pos, float remain, float radius, int BrushType, flatten_mode const& mode, const glm::vec3& origin, math::degrees angle, math::degrees orientation,
                        Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  void flattenTerrainFast(glm::vec3 const& pos, float remain, float radius, int BrushType, flatten_mode const& mode, const glm::vec3& origin, math::degrees angle, math::degrees orientation,
                          Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  //! \a record_undo registers vertex undo when an action is open. Live ramp preview passes false.
  void applyTerrainRamp(glm::vec3 const& A, glm::vec3 const& B, float radius, float cap_len, float blend_strength,
                        bool record_undo = true);
  std::vector<std::pair<SceneObject*, float>> getObjectsGroundDistance(glm::vec3 const& pos, float radius, bool iter_wmos_, bool iter_m2s);
  void blurTerrain(glm::vec3 const& pos, float remain, float radius, int BrushType, flatten_mode const& mode,
                   Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  void blurTerrainFast(glm::vec3 const& pos, float remain, float radius, int BrushType, flatten_mode const& mode,
                        Noggit::BrushFalloffCurve const* radial_falloff = nullptr);
  bool paintTexture(glm::vec3 const& pos, Brush *brush, float strength, float pressure, scoped_blp_texture_reference texture);
  bool stampTexture(glm::vec3 const& pos, Brush *brush, float strength, float pressure, scoped_blp_texture_reference texture, QImage* img, bool paint);
  bool sprayTexture(glm::vec3 const& pos, Brush *brush, float strength, float pressure, float spraySize, float sprayPressure, scoped_blp_texture_reference texture);
  bool replaceTexture(glm::vec3 const& pos, float radius, scoped_blp_texture_reference const& old_texture, scoped_blp_texture_reference new_texture, bool entire_chunk = false, bool entire_tile = false);

  void eraseTextures(glm::vec3 const& pos);
  void overwriteTextureAtCurrentChunk(glm::vec3 const& pos, scoped_blp_texture_reference const& oldTexture, scoped_blp_texture_reference newTexture);
  void paintGroundEffectExclusion(glm::vec3 const& pos, float radius, bool exclusion);
  void setBaseTexture(glm::vec3 const& pos);
  void clear_shadows(glm::vec3 const& pos);
  void clearTextures(glm::vec3 const& pos);
  void swapTexture(glm::vec3 const& pos, scoped_blp_texture_reference tex);
  void swapTextureGlobal(scoped_blp_texture_reference tex);
  void removeTexture(glm::vec3 const& pos, scoped_blp_texture_reference tex);
  void removeTexDuplicateOnADT(glm::vec3 const& pos);
  void change_texture_flag(glm::vec3 const& pos, scoped_blp_texture_reference const& tex, std::size_t flag, bool add);

  void setHole(glm::vec3 const& pos, float radius, bool big, bool hole);
  void setHoleADT(glm::vec3 const& pos, bool hole);

  void exportADTAlphamap(glm::vec3 const& pos);
  void exportADTNormalmap(glm::vec3 const& pos);
  void exportADTAlphamap(glm::vec3 const& pos, std::string const& filename);
  void exportADTHeightmap(glm::vec3 const& pos, float min_height, float max_height);
  void exportADTVertexColorMap(glm::vec3 const& pos);
  void exportAllADTsAlphamap();
  void exportAllADTsAlphamap(std::string const& filename);
  void exportAllADTsHeightmap();
  void exportAllADTsVertexColorMap();

  void importADTAlphamap(glm::vec3 const& pos, QImage const& image, unsigned layer, bool cleanup);
  void importADTAlphamap(glm::vec3 const& pos, bool cleanup);
  void importADTHeightmap(glm::vec3 const& pos, QImage const& image, float min_height, float max_height, unsigned mode, bool tiledEdges);
  void importADTHeightmap(glm::vec3 const& pos, float min_height, float max_height, unsigned mode, bool tiledEdges);
  void importADTWatermap(glm::vec3 const& pos, QImage const& image, float min_height, float max_height, unsigned mode, bool tiledEdges);
  void importADTVertexColorMap(glm::vec3 const& pos, int mode, bool tiledEdges);
  void importADTVertexColorMap(glm::vec3 const& pos, QImage const& image, int mode, bool tiledEdges);

  enum class ImportMapKind : std::uint8_t
  {
    Height = 0,
    VertexColor = 1,
    Alphamap = 2,
  };

  struct ImportMapPasteResult
  {
    int applied_tiles = 0;
    int skipped_tiles = 0;
  };

  //! Paste a 128-px-per-ADT image onto a tile rectangle. Image should be tiles_x*128 by tiles_z*128.
  ImportMapPasteResult pasteImportImageOnTiles ( TileIndex origin
                                               , int tiles_x
                                               , int tiles_z
                                               , QImage const& image
                                               , ImportMapKind kind
                                               , float min_height
                                               , float max_height
                                               , int mode
                                               , unsigned alpha_layer
                                               , bool alpha_cleanup
                                               );

  void importAllADTsAlphamaps(QProgressDialog* progress_dialog);
  void importAllADTsHeightmaps(QProgressDialog* progress_dialog, float min_height, float max_height, unsigned mode, bool tiledEdges);
  void importAllADTVertexColorMaps(unsigned mode, bool tiledEdges);

  void ensureAllTilesetsADT(glm::vec3 const& pos);
  void ensureAllTilesetsAllADTs();

  void notifyTileRendererOnSelectedTextureChange();

  void addM2 ( BlizzardArchive::Listfile::FileKey const& file_key
             , glm::vec3 newPos
             , float scale, math::degrees::vec3 rotation
             , Noggit::object_paste_params*
             , bool action
             );
  void addWMO ( BlizzardArchive::Listfile::FileKey const& file_key
              , glm::vec3 newPos
              , float scale, math::degrees::vec3 rotation
              , Noggit::object_paste_params*
              , bool action
              );

  ModelInstance* addM2AndGetInstance ( BlizzardArchive::Listfile::FileKey const& file_key
      , glm::vec3 newPos
      , float scale, math::degrees::vec3 rotation
      , Noggit::object_paste_params*
      , bool ignore_params
      , bool action
  );

  WMOInstance* addWMOAndGetInstance ( BlizzardArchive::Listfile::FileKey const& file_key
      , glm::vec3 newPos
      , math::degrees::vec3 rotation
      , float scale
      , bool action
  );

  auto stamp(glm::vec3 const& pos, float dt, QImage const* img, float radiusOuter
  , float radiusInner, int BrushType, bool sculpt) -> void;

  // add a m2 instance to the world (needs to be positioned already), return the uid
  //! Called with the uid of every M2/WMO placed through addM2/addWMO(AndGetInstance), whether
  //! or not it goes into undo history (paste, scripts, node editor, detail doodads, ...).
  //! Not called for instances loaded from ADTs. Used by Live Session to send new objects.
  void setObjectAddedListener(std::function<void(std::uint32_t)> listener) { _object_added_listener = std::move(listener); }
  void notifyObjectAdded(std::uint32_t uid);

  std::uint32_t add_model_instance(ModelInstance model_instance, bool from_reloading, bool action);
  // add a wmo instance to the world (needs to be positioned already), return the uid
  std::uint32_t add_wmo_instance(WMOInstance wmo_instance, bool from_reloading, bool action);

  std::optional<selection_type> get_model(std::uint32_t uid);
  void remove_models_if_needed(std::vector<uint32_t> const& uids);

  void reload_tile(TileIndex const& tile);

  void updateTilesEntry(selection_type const& entry, model_update type);
  void updateTilesEntry(SceneObject* entry, model_update type);
  void updateTilesWMO(WMOInstance* wmo, model_update type);
  void updateTilesModel(ModelInstance* m2, model_update type);
  void wait_for_all_tile_updates();

  void deleteModelInstance(int uid, bool action);
  void deleteWMOInstance(int uid, bool action);
  void deleteInstance(int uid, bool action);

  bool uid_duplicates_found() const;
  void delete_duplicate_model_and_wmo_instances();
  // used after the uid fix all
  void unload_every_model_and_wmo_instance();

	static bool IsEditableWorld(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow& record);

  static bool IsWMOWorld(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow& record);

  void clearHeight(glm::vec3 const& pos);
  void clearAllModelsOnADT(TileIndex const& tile, bool action);

  // liquids
  void paintLiquid( glm::vec3 const& pos
                  , float radius
                  , int liquid_id
                  , bool add
                  , math::radians const& angle
                  , math::radians const& orientation
                  , bool lock
                  , glm::vec3 const& origin
                  , bool override_height
                  , bool override_liquid_id
                  , float opacity_factor
                  );
  void CropWaterADT(const TileIndex& pos);
  void setWaterType(const TileIndex& pos, int type, int layer);
  int getWaterType(const TileIndex& tile, int layer) const;
  void autoGenWaterTrans(const TileIndex&, float factor);

  void setAutoWaterOpacityOnTerrainEdit(bool enabled);
  bool autoWaterOpacityOnTerrainEdit() const;

  void fixAllGaps();

  void CleanupEmptyTexturesChunks();
  void convert_alphamap(QProgressDialog* progress_dialog, bool to_big_alpha);

  bool deselectVertices(glm::vec3 const& pos, float radius);
  void selectVertices(glm::vec3 const& pos, float radius);
  void moveVertices(float h);
  void orientVertices ( glm::vec3 const& ref_pos
                      , math::degrees vertex_angle
                      , math::degrees vertex_orientation
                      );
  void flattenVertices (float height);

  void updateSelectedVertices();
  void updateVertexCenter();
  void clearVertexSelection();

  void deleteObjects(std::vector<selected_object_type> const& types, bool action);

  float getMaxTileHeight(const TileIndex& tile);

  glm::vec3 const& vertexCenter();

  void recalc_norms (MapChunk*) const;

  Noggit::VertexSelectionCache getVertexSelectionCache();
  void setVertexSelectionCache(Noggit::VertexSelectionCache& cache);

  bool need_model_updates = false;
  std::function<void(std::uint32_t)> _object_added_listener;

  void loadAllTiles(glm::vec3& camera_pos);
  unsigned getNumLoadedTiles() const;;
  unsigned getNumRenderedTiles() const;;
  unsigned getNumRenderedObjects() const;;

  void select_objects_in_area(
      const std::array<glm::vec2, 2>& selection_box, 
      bool reset_selection,
      const glm::mat4x4& view,
      const glm::mat4x4& projection,
      int viewport_width,
      int viewport_height,
      float user_depth,
      const glm::vec3& camera_position
  );


  void add_object_group_from_selection();
  // void remove_selection_group(selection_group* group);

  void clear_selection_groups();

private:
  bool is_point_occluded_by_terrain(const glm::vec3& point
    , const glm::mat4x4& view
    , const glm::mat4& VPmatrix
    , float viewport_width
    , float viewport_height
    , const glm::vec3& camera_position
    , float distance_override = 0.0f);

public:
  bool paste_model_random_rotation = false;
  bool paste_model_random_tilt = false;
  bool paste_model_random_size = false;

protected:
  // void update_models_by_filename();

  std::unordered_set<MapChunk*>& vertexBorderChunks();

  std::unordered_set<MapTile*> _vertex_tiles;
  std::unordered_set<MapChunk*> _vertex_chunks;
  std::unordered_set<MapChunk*> _vertex_border_chunks;
  std::unordered_set<glm::vec3*> _vertices_selected;
  glm::vec3 _vertex_center;
  bool _vertex_center_updated = false;
  bool _vertex_border_updated = false;

  QSettings* _settings;

  Noggit::NoggitRenderContext _context;

  std::array<std::pair<std::pair<int, int>, MapTile*>, 64 * 64 > _loaded_tiles_buffer;

  Noggit::Rendering::WorldRender _renderer;

  std::unique_ptr<Noggit::Ui::Tools::ChunkManipulator::ChunkClipboard> _chunk_clipboard;

  // Debug metrics
  unsigned _n_loaded_tiles = 0;
  unsigned _n_rendered_tiles = 0;;

  // unsigned _n_loaded_objects; // done from instance storage size currently
  unsigned _n_rendered_objects = 0;

  bool _auto_water_opacity_on_terrain_edit = true;
  void updateWaterOpacityInRange(glm::vec3 const& pos, float radius);
  void updateWaterOpacityForChunk(MapChunk* chunk);

};
