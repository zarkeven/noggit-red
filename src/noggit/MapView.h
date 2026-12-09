// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <math/ray.hpp>
#include <noggit/AssetHotReloader.hpp>
#include <noggit/BoolToggleProperty.hpp>
#include <noggit/Camera.hpp>
#include <noggit/Selection.h>
#include <noggit/StringHash.hpp>
#include <noggit/audio/SoundEmitterAudioManager.hpp>
#include <noggit/tool_enums.hpp>
#include <noggit/TileIndex.hpp>
#include <noggit/ui/tools/ViewportGizmo/ViewportGizmo.hpp>
#include <noggit/ui/tools/ViewportManager/ViewportManager.hpp>
#include <noggit/ui/uid_fix_mode.hpp>
#include <opengl/scoped.hpp>

#include <QtCore/QElapsedTimer>
#include <QtCore/QPoint>
#include <QtCore/QPointer>
#include <QtCore/QTimer>

#include <cstdint>
#include <cstddef>
#include <array>
#include <forward_list>
#include <memory>
#include <functional>
#include <optional>
#include <string>
#include <vector>


class DBCFile;
class World;
struct ImGuiContext;

class QSettings;
class QDockWidget;
class QLabel;
class QTableWidget;
class QWidget;
class QWidgetAction;
class QOpenGLContext;

namespace Noggit::Ui::Windows
{
    class NoggitWindow;
}

namespace Noggit
{
  class Tool;
  class TabletManager;
  class MinimapTool;

  namespace Project
  {
    class NoggitProject;
  }

  namespace Ui::Tools::ViewToolbar::Ui
  {
    class ViewToolbar;
  }

  namespace Ui::Tools
  {
    class ToolPanel;

    namespace AssetBrowser::Ui
    {
      class AssetBrowserWidget;
    }
  }
	
  namespace Ui
  {
    class detail_infos;
    class help;
    class minimap_widget;
    class RampCreationTool;
    class BrushCursorTool;
    class MapCheckoutWindow;
    class MapBackupWindow;
    class ImportMapWindow;
    class toolbar;
  }
}

namespace OpenGL
{
  class texture;
}

namespace Noggit::Collab
{
  class CollabSession;
  class LiveSessionPanel;
}

namespace Ui {
  class MapViewOverlay;
}

enum class save_mode
{
  current,
  changed,
  all
};

class MapView : public Noggit::Ui::Tools::ViewportManager::Viewport
{
  Q_OBJECT
  // Live Session reads the cursor, active tool and view matrices for presence.
  friend class Noggit::Collab::CollabSession;
public:
  bool _mod_alt_down = false;
  bool _mod_ctrl_down = false;
  bool _mod_shift_down = false;
  bool _mod_space_down = false;
  bool _mod_num_down = false;

  bool  leftMouse = false;
  bool  leftClicked = false;
  bool  rightMouse = false;
  bool  middleMouse = false;

  std::unique_ptr<World> _world;
  Noggit::Camera _camera;

private:

  bool _mmb_pan_active = false;
  float _mmb_pan_plane_y = 0.f;

  float _2d_zoom = 1.f;
  float moving, strafing, updown, mousedir, turn, lookat;
  CursorType _cursorType;
  BrushCursorStyle _brush_cursor_style = BrushCursorStyle::TerrainWrap;
  glm::vec4 _inner_cursor_outline_color = { 1.f, 1.f, 1.f, 1.f };
  glm::vec4 _outer_cursor_outline_color = { 1.f, 0.f, 0.f, 1.f };
  glm::vec3 _cursor_pos;
  QPoint _drag_start_pos;
  QPoint _right_click_pos;
  bool _rmb_look_grabbed = false;
  float _cursorRotation;
  bool look, freelook;
  bool ui_hidden = false;

  Noggit::Camera _debug_cam;
  Noggit::BoolToggleProperty _debug_cam_mode = { false };
  Noggit::BoolToggleProperty _fps_mode = { false };
  Noggit::BoolToggleProperty _camera_collision = { false };

  bool _camera_moved_since_last_draw = true;

  std::array<Qt::Key, 6> _inputs = {Qt::Key_W, Qt::Key_S, Qt::Key_D, Qt::Key_A, Qt::Key_Q, Qt::Key_E};
  void checkInputsSettings();

public:
  Noggit::BoolToggleProperty _draw_vertex_color = {true};
  Noggit::BoolToggleProperty _draw_tileset = {true};
  Noggit::BoolToggleProperty _draw_texture_layer_count_overlay = { false };
  Noggit::BoolToggleProperty _draw_baked_shadows = { false };
  Noggit::BoolToggleProperty _draw_realtime_shadows = { false };
  Noggit::BoolToggleProperty _draw_climb = {false};
  Noggit::BoolToggleProperty _draw_contour = {false};
  Noggit::BoolToggleProperty _draw_mfbo = {false};
  Noggit::BoolToggleProperty _draw_wireframe = {false};
  Noggit::BoolToggleProperty _draw_lines = {false};
  Noggit::BoolToggleProperty _draw_terrain = {true};
  Noggit::BoolToggleProperty _draw_lod_adt = {true};
  Noggit::BoolToggleProperty _draw_wmo = {true};
  Noggit::BoolToggleProperty _draw_water = {true};
  Noggit::BoolToggleProperty _draw_ground_effects = {true};
  // Client WaterSpec vs WaterNoSpec (specular cvar); live toggle for A/B.
  Noggit::BoolToggleProperty _water_specular = {true};
  Noggit::BoolToggleProperty _auto_water_opacity_on_terrain_edit = {true};
  Noggit::BoolToggleProperty _draw_sea_level_plane = {false};
  Noggit::BoolToggleProperty _draw_wmo_doodads = {true};
  Noggit::BoolToggleProperty _draw_wmo_exterior = { true };
  Noggit::BoolToggleProperty _draw_models = {true};
  Noggit::BoolToggleProperty _draw_model_animations = {true};
  Noggit::BoolToggleProperty _draw_hole_lines = {false};
  Noggit::BoolToggleProperty _draw_models_with_box = {false};
  Noggit::BoolToggleProperty _draw_fog = {false};
  Noggit::BoolToggleProperty _draw_volumetric_fog = {true};
  Noggit::BoolToggleProperty _draw_sky = { true };
  Noggit::BoolToggleProperty _draw_skybox = { true };
  Noggit::BoolToggleProperty _draw_hidden_models = {false};
  Noggit::BoolToggleProperty _draw_occlusion_boxes = {false};
  Noggit::BoolToggleProperty _wmo_terrain_cut = { true };
  Noggit::BoolToggleProperty _draw_wmo_terrain_cut_planes = { false };
  Noggit::BoolToggleProperty _wmo_terrain_cut_flip = { false };
  Noggit::BoolToggleProperty _draw_point_lights = { false };
  Noggit::BoolToggleProperty _draw_point_light_spheres = { false };
  float _point_light_sphere_opacity = 0.50f;
  bool _draw_point_lights_for_editing = false;
  std::optional<bool> _draw_point_lights_before_editing;
  std::optional<bool> _draw_point_light_spheres_before_editing;
  Noggit::BoolToggleProperty _draw_sound_emitters = { false };
  Noggit::BoolToggleProperty _play_sound_emitters = { false };
  bool _draw_sound_emitters_for_editing = false;
  std::optional<bool> _draw_sound_emitters_before_editing;

  // Numpad movement (mirrors object move hotkeys) for selected point lights.
  float _point_light_keyx = 0.0f;
  float _point_light_keyz = 0.0f;
  bool _point_light_gizmo_edit_action = false;
  bool _point_light_mmb_edit_action = false;
  bool _point_light_numpad_edit_action = false;
  bool _sound_emitter_gizmo_edit_action = false;
  bool _sound_emitter_gizmo_was_over = false;
  QTimer _sound_emitter_property_undo_timer;
  bool _sound_emitter_property_undo_session = false;
  // Noggit::BoolToggleProperty _game_mode_camera = { false };
  Noggit::BoolToggleProperty _draw_lights_zones = { false };
  Noggit::BoolToggleProperty _show_detail_info_window = { false };
  Noggit::BoolToggleProperty _show_minimap_window = { false };
  //! Debounced ADT writes so MapUpconverter convertOnSave can refresh a running client.
  Noggit::BoolToggleProperty _ingame_live_preview = { false };
private:

  void update_cursor_pos();
  [[nodiscard]] bool shouldUpdateCursorPosition() const;

  display_mode _display_mode;

  void draw_map();

  void createGUI();

  QWidgetAction* createTextSeparator(const QString& text);

  float mTimespeed;

  void ResetSelectedObjectRotation();

  QPointF _last_mouse_pos;

  glm::vec3 objMove;

  std::vector<selection_type> lastSelected;

  // Vars for the ground editing toggle mode store the status of some
  // view settings when the ground editing mode is switched on to
  // restore them if switch back again
  std::shared_ptr<Noggit::Project::NoggitProject> _project;
  bool  alloff = true;
  bool  alloff_models = false;
  bool  alloff_doodads = false;
  bool  alloff_contour = false;
  bool  alloff_wmo = false;
  bool  alloff_detailselect = false;
  bool  alloff_fog = false;
  bool  alloff_terrain = false;
  bool  alloff_climb = false;
  bool  alloff_vertex_color = false;
  bool  alloff_tileset = false;
  bool  alloff_baked_shadows = false;

  bool _render_m2_aabb = false;
  bool _render_m2_collission_bbox = false;
  bool _render_wmo_aabb = false;
  bool _render_wmo_groups_bounds = false;

  bool _classic_ui = false;

  editing_mode terrainMode = editing_mode::ground;
  editing_mode saveterrainMode = terrainMode;

  bool _discord_rich_presence_enabled = false;
  std::string _discord_rich_presence_app_id;
  std::string _discord_rich_presence_large_image_key;
  std::string _discord_rich_presence_large_image_text;
  std::optional<std::int64_t> _discord_rich_presence_start_ts;
  std::string _discord_last_map;
  std::string _discord_last_tool;

  bool _uid_duplicate_warning_shown = false;
  bool _force_uid_check = false;
  bool _uid_fix_failed = false;
  void on_uid_fix_fail();

  uid_fix_mode _uid_fix;
  bool _from_bookmark;

  Noggit::Ui::toolbar* _toolbar;
  Noggit::Ui::Tools::ViewToolbar::Ui::ViewToolbar* _view_toolbar;
  Noggit::Ui::Tools::ViewToolbar::Ui::ViewToolbar* _secondary_toolbar;
  Noggit::Ui::Tools::ViewToolbar::Ui::ViewToolbar* _left_sec_toolbar;

  void save(save_mode mode);
  void refreshIngameLivePreviewStrokeSec();
  void tickIngameLivePreview(float dt);
  void saveChangedTilesForIngamePreview();

  QSettings* _settings; // expensive, don't access it on main loop
  bool _wmo_terrain_blend = false;
  Noggit::Audio::SoundEmitterAudioManager _sound_emitter_audio;
  Noggit::Ui::Tools::ViewportGizmo::ViewportGizmo _transform_gizmo;
  ImGuiContext* _imgui_context;

signals:
  void uid_fix_failed();
  void resized();
  void saved();
  void updateProgress(int value);
  void selectionUpdated(std::vector<selection_type>& selection);
  void menuToggleChanged(bool value);
  void rotationChanged();
  void trySetBrushTexture(QImage* image, QWidget* sender);
public slots:
  void on_exit_prompt();
  void ShowContextMenu(QPoint pos);
  void onApplicationStateChanged(Qt::ApplicationState state);
  void onRampCreateRequested();

public:
  glm::vec4 cursor_color;

  MapView ( math::degrees ah0
          , math::degrees av0
          , glm::vec3 camera_pos
          , Noggit::Ui::Windows::NoggitWindow*
          , std::shared_ptr<Noggit::Project::NoggitProject> Project
          , std::unique_ptr<World>
          , uid_fix_mode uid_fix = uid_fix_mode::none
          , bool from_bookmark = false
          );
  ~MapView();

  void tick (float dt);
  void change_selected_wmo_nameset(int set);
  void change_selected_wmo_doodadset(int set);
  void change_selected_wmo_doodad_sets(std::vector<std::uint16_t> const& sets);
  auto setBrushTexture(QImage const* img) -> void;
  Noggit::Camera* getCamera();;
  void onSettingsSave();
  void setCameraDirty();
  //! Rebind the QOpenGLWidget FBO after an offscreen minimap render.
  void restoreAfterOffscreenRender();
  //! Force enterTile on the next tick (minimap gen unloads distant ADTs).
  void invalidateEnterTileCache();

  [[nodiscard]]
  Noggit::Ui::minimap_widget* getMinimapWidget() const;

  void set_editing_mode (editing_mode);
  editing_mode get_editing_mode() const;;

  [[nodiscard]]
  QWidget *getSecondaryToolBar();

  [[nodiscard]]
  QWidget *getLeftSecondaryToolbar();

  [[nodiscard]]
  Noggit::NoggitRenderContext getRenderContext();;

  [[nodiscard]]
  World* getWorld() const;;

  [[nodiscard]]
  QDockWidget* getAssetBrowser();;

  [[nodiscard]]
  Noggit::Ui::Tools::AssetBrowser::Ui::AssetBrowserWidget* getAssetBrowserWidget();;

  glm::vec3 cursorPosition() const;
  void cursorPosition(glm::vec3 position);

  //! Terrain hit under the current cursor (3D, terrain draw on); empty if ray misses ADT terrain.
  [[nodiscard]] std::optional<glm::vec3> pickTerrainWorldPositionUnderCursor() const;

  //! Ramp creation tool (Editor menu): 0 = none, 1 = pick first, 2 = pick second
  void setRampPickTarget(int which);
  [[nodiscard]] int rampPickTarget() const;
  [[nodiscard]] std::optional<glm::vec3> rampPointA() const;
  [[nodiscard]] std::optional<glm::vec3> rampPointB() const;
  void clearRampPoints();
  //! Restore-from-snapshot then apply ramp heights (no undo). Used by sliders and the endpoint gizmo.
  void updateLiveRampPreview();
  void onRampToolWindowHidden();

  //! Opens the ramp creation dialog (Editor menu and terrain tool shortcuts).
  void openRampCreationTool();

  void openBrushCursorTool();
  void cycleBrushCursorStyle();
  void setBrushCursorStyle(BrushCursorStyle style, bool persist = true, bool show_status = true);
  [[nodiscard]] BrushCursorStyle brushCursorStyle() const;
  void setBrushCursorOutlineColors(glm::vec4 inner, glm::vec4 outer, bool persist = true);
  [[nodiscard]] glm::vec4 brushCursorInnerOutlineColor() const;
  [[nodiscard]] glm::vec4 brushCursorOuterOutlineColor() const;
  //! Dotted outer ring: vertex tool color in mccv mode, otherwise settings color.
  [[nodiscard]] glm::vec4 brushCursorOuterOutlineColorForRender();

  void enableGizmoBar();
  void disableGizmoBar();

  void setDbcDirty(DBCFile* dbc);

  //! Unified terrain tool: show flatten raise/lower viewport strip while editing surface family.
  void setTerrainUnifiedSurfaceOverlayVisible(bool surface_family_active);

private:
  enum Modifier
  {
    MOD_shift = 0x01,
    MOD_ctrl = 0x02,
    MOD_alt = 0x04,
    MOD_meta = 0x08,
    MOD_space = 0x10,
    MOD_num = 0x20,
    MOD_none = 0x00
  };
  struct HotKey
  {
    Qt::Key key;
    size_t modifiers;
    std::function<void()> onPress;
    std::function<void()> onRelease;
    std::function<bool()> condition;
    HotKey (Qt::Key k, size_t m, std::function<void()> f, std::function<bool()> c, std::function<void()> r = []{})
      : key (k), modifiers (m), onPress(f), onRelease{r}, condition (c) {}
  };

  std::forward_list<HotKey> hotkeys;

  void addHotkey(Qt::Key key, size_t modifiers, std::function<void()> function, std::function<bool()> condition = [] { return true; });
  void addHotkey(Qt::Key key, size_t modifiers, StringHash hotkeyName);

  QElapsedTimer _startup_time;
  qreal _last_update = 0.f;
  std::list<qreal> _last_frame_durations;

  float _last_fps_update = 0.f;

  QTimer _update_every_event_loop;
  Noggit::AssetHotReloader _asset_hot_reloader;
  //! Seconds since the last live write; set negative to back off after a write that made no progress.
  float _ingame_live_preview_since_save = 0.f;
  //! Live write interval while a stroke/action is in progress. After it ends, writes happen at once.
  float _ingame_live_preview_stroke_sec = 0.5f;
  bool _ingame_live_preview_busy = false;
  bool _ingame_live_preview_warned_models = false;
  QTimer _point_light_property_undo_timer;
  bool _point_light_property_undo_session = false;

  //! Updated each paint after point-light ImGuizmo::Manipulate (hover/drag last frame).
  bool _point_light_gizmo_was_over = false;

  //! True only while a modal QColorDialog from registerPointLightColorPicker() is visible.
  bool _point_light_suppress_gizmo_for_color_pick = false;
  QPointer<QWidget> _point_light_active_color_dialog;
  std::vector<QPointer<QWidget>> _point_light_color_pickers;
  std::optional<std::size_t> _point_light_property_edit_fallback;
  void setPointLightGizmoSuppressedForColorPick(bool suppressed);
  bool pointLightColorDialogOwnedByRegisteredPicker(QWidget* dialog) const;

  QOpenGLContext* _last_opengl_context;

  virtual void tabletEvent(QTabletEvent* event) override;
  virtual void initializeGL() override;
  virtual void paintGL() override;
  virtual void resizeGL (int w, int h) override;
  virtual void mouseMoveEvent (QMouseEvent*) override;
  virtual void mousePressEvent (QMouseEvent*) override;
  virtual void mouseReleaseEvent (QMouseEvent*) override;
  virtual void wheelEvent (QWheelEvent*) override;
  virtual void keyReleaseEvent (QKeyEvent*) override;
  virtual void keyPressEvent (QKeyEvent*) override;
  virtual void focusOutEvent (QFocusEvent*) override;
  virtual void enterEvent(QEvent*) override;
  bool eventFilter(QObject* watched, QEvent* event) override;

  Noggit::Ui::Windows::NoggitWindow* _main_window;

  glm::vec4 normalized_device_coords (int x, int y) const;

  Noggit::TabletManager* _tablet_manager;
  bool _tablet_pressure_strength = true;

  QLabel* _status_position;
  QLabel* _status_selection;
  QLabel* _status_area;
  QLabel* _status_time;
  QLabel* _status_fps;
  QLabel* _status_culling;
  QLabel* _status_database;

  Noggit::BoolToggleProperty _locked_cursor_mode = {false};
  Noggit::BoolToggleProperty _rotate_doodads_along_doodads = { false };
  Noggit::BoolToggleProperty _rotate_doodads_along_wmos = { false };

  Noggit::BoolToggleProperty _show_node_editor = {false};
  Noggit::BoolToggleProperty _show_minimap_borders = {true};
  Noggit::BoolToggleProperty _show_minimap_skies = {false};
  Noggit::BoolToggleProperty _show_keybindings_window = {false};
  Noggit::BoolToggleProperty _showStampPalette{false};

  Noggit::Ui::minimap_widget* _minimap;
  QDockWidget* _minimap_dock;

  void setToolPropertyWidgetVisibility(editing_mode mode);

  void unloadOpenglData() override;

  Noggit::Ui::help* _keybindings;
  Noggit::Ui::detail_infos* guidetailInfos;

  OpenGL::texture* const _texBrush;

  Noggit::Ui::Tools::AssetBrowser::Ui::AssetBrowserWidget* _asset_browser = nullptr;

  QDockWidget* _asset_browser_dock;
  QDockWidget* _node_editor_dock;
  QDockWidget* _detail_infos_dock;

  Noggit::Ui::Tools::ToolPanel* _tool_panel_dock;

  ::Ui::MapViewOverlay* _viewport_overlay_ui;
  ImGuizmo::MODE _gizmo_mode = ImGuizmo::MODE::WORLD;
  ImGuizmo::OPERATION _gizmo_operation = ImGuizmo::OPERATION::TRANSLATE;
  Noggit::BoolToggleProperty _gizmo_on = {true};

  bool _change_operation_mode = false;
  void updateGizmoOverlay(ImGuizmo::OPERATION operation);

  bool _gl_initialized = false;
  bool _destroying = false;
  bool _needs_redraw = false;
  bool _unload_tiles = true;
  bool _do_selection_mouse_pos_valid = false;
  QPointF _last_do_selection_mouse_pos;
  std::optional<TileIndex> _last_enter_tile_index;
  int _cursor_update_throttle_counter = 0;
  QPointF _last_cursor_update_mouse_pos;
  bool _last_cursor_update_mouse_pos_valid = false;
  bool _paint_gl_active = false;
  bool _defer_redraw = false;
  float _status_bar_time_accum = 0.f;

  OpenGL::Scoped::deferred_upload_buffers<2> _buffers;

  glm::mat4x4 _model_view;
  glm::mat4x4 _projection;

  std::vector<DBCFile*> _dirty_dbcs;

public:

private:

  void setupViewportOverlay();
  void setupNodeEditor();
  void setupAssetBrowser();
  void setupDetailInfos();
  void updateDetailInfos();
  void setupToolbars();
  void setupKeybindingsGui();
  void setupMinimap();
  void setupFileMenu();
  void ensureRampToolWindow();
  void ensureBrushCursorToolWindow();
  void tryRampTerrainPick(QPoint const& mouse_px, Qt::MouseButton button);
  bool tryRampHandlePick(QPoint const& mouse_px);
  [[nodiscard]] bool rampGizmoActive() const;
  [[nodiscard]] glm::vec3* selectedRampPointMut();
  void restoreRampTerrainSnapshot();
  void captureMissingRampTerrainSnapshot();
  void setupEditMenu();
  void setupAssistMenu();
  void setupViewMenu();
  void setupToolsMenu();
  void setupHelpMenu();
  void setupHotkeys();
  void setupClientMenu();
  void setupWorldGitMenu();
  void setupLiveSessionMenu();
  void drawLiveSessionOverlay();
  void setupMainToolbar();

  std::unique_ptr<Noggit::Collab::CollabSession> _collab;
  QPointer<Noggit::Collab::LiveSessionPanel> _collab_panel;

  QWidget* _overlay_widget;

  std::vector<std::unique_ptr<Noggit::Tool>> _tools;
  size_t _activeToolIndex = 0;
  Noggit::MinimapTool* _minimap_tool = nullptr;

  struct RampChunkHeightSnapshot
  {
    std::size_t tile_x = 0;
    std::size_t tile_z = 0;
    unsigned chunk_x = 0;
    unsigned chunk_z = 0;
    //! Matches MapChunk::mVertices / mapbufsize (9*9 + 8*8).
    std::array<glm::vec3, 145> vertices{};
  };

  std::optional<glm::vec3> _ramp_point_a;
  std::optional<glm::vec3> _ramp_point_b;
  int _ramp_pick_target = 0;
  int _ramp_gizmo_target = 0;
  bool _ramp_gizmo_was_over = false;
  bool _ramp_live_applied = false;
  bool _ramp_preview_pending = false;
  std::vector<RampChunkHeightSnapshot> _ramp_terrain_snapshot;
  Noggit::Ui::RampCreationTool* _ramp_tool_window = nullptr;
  Noggit::Ui::BrushCursorTool* _brush_cursor_tool_window = nullptr;
  Noggit::Ui::MapCheckoutWindow* _map_checkout_window = nullptr;
  Noggit::Ui::MapBackupWindow* _map_backup_window = nullptr;
  Noggit::Ui::ImportMapWindow* _import_map_window = nullptr;

  std::unique_ptr<Noggit::Tool>& activeTool();
  void activeTool(editing_mode newTool);

  public:
  [[nodiscard]]
  Noggit::Ui::Tools::ViewToolbar::Ui::ViewToolbar* getLeftSecondaryViewToolbar();

  [[nodiscard]]
  QSettings* settings();

  [[nodiscard]]
  Noggit::Ui::Windows::NoggitWindow* mainWindow();

  [[nodiscard]]
  bool isUiHidden() const;

  [[nodiscard]]
  bool drawAdtGrid() const;
  [[nodiscard]]
  bool drawHoleGrid() const;

  [[nodiscard]]
  display_mode displayMode() const { return _display_mode; }

  void invalidate();

  //! Welds terrain height seams between loaded chunks/ADTs (`World::fixAllGaps`). One undo step.
  void runFixAllTerrainGapsUndoable();

  void touchPointLightPropertyUndoBatch();
  bool flushPointLightPropertyUndoBatch(bool persist = true);
  void persistPointLightsToDisk();
  void recordPointLightListChange(std::function<void()> mut);

  void touchSoundEmitterPropertyUndoBatch();
  void flushSoundEmitterPropertyUndoBatch();
  void recordSoundEmitterChange(std::function<void()> mut);
  void setDrawSoundEmittersForEditing(bool editing);
  void setDrawPointLightsForEditing(bool editing);

  //! Register point-light color widgets so we can hide the in-view gizmo only while their QColorDialog is open.
  void registerPointLightColorPicker(QWidget* picker);

  //! Which light the panel edits: table selection (UserRole = world index), else world selection, else last explicit row.
  [[nodiscard]]
  std::optional<std::size_t> resolvePointLightPropertyEditIndex(QTableWidget* panel_point_list) const;
  void setPointLightPropertyEditFallback(std::optional<std::size_t> row_index);
  void clearPointLightPropertyEditFallback();

  //! True while point-light gizmo drag, MMB move, or numpad move holds an undo step — spot RMB+modifier rotation must wait.
  [[nodiscard]] bool pointLightViewportTransformBlocked() const noexcept;

  [[nodiscard]] bool screenNearSelectedSoundEmitter(QPointF mouse_px) const;

  void selectObjects(std::array<glm::vec2, 2> selection_box, float depth);
  void doSelection(bool selectTerrainOnly, bool mouseMove = false);
  void DeleteSelectedObjects();
  void snap_selected_models_to_the_ground();

  [[nodiscard]]
  bool isRotatingCamera() const;

  //! True when MMB may pan the camera (no selected models, point light, or sound emitter).
  [[nodiscard]]
  bool canMmbPanCamera() const;

  [[nodiscard]]
  float aspect_ratio() const;

  [[nodiscard]]
  math::ray intersect_ray() const;

  [[nodiscard]]
  math::ray intersect_ray_from_pixel(QPointF const& mouse_px) const;

  [[nodiscard]]
  selection_result intersect_result(bool terrain_only);

  [[nodiscard]]
  selection_result intersect_result(bool terrain_only, QPoint const& mouse_px) const;

  //! True if \a mouse_px is within a generous screen radius of the selected light (gizmo arrows sit off-center).
  [[nodiscard]]
  bool screenNearSelectedPointLight(QPointF mouse_px) const;

  [[nodiscard]]
  std::shared_ptr<Noggit::Project::NoggitProject>& project();

  [[nodiscard]]
  float timeSpeed() const;

  [[nodiscard]]
  glm::mat4x4 model_view(bool use_debug_cam = false) const;

  [[nodiscard]]
  glm::mat4x4 projection() const;

  void move_camera_with_auto_height(glm::vec3 const&);

  void ensureMapCheckoutWindow();
  void ensureMapBackupWindow();
  void openImportMapWindow();
};
