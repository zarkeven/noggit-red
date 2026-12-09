# let's implement LOD. I think that will massively improve FPS

- Cursor conversation `24c4ae60-4bd9-41ed-961d-c56efb22cc70`
- Last activity: 2026-08-19 17:31

---

## 🧑 User

let's implement LOD. I think that will massively improve FPS

### 🤖 Assistant

I'll look through the project notes and rendering path first so we can define what LOD would actually cover and where it would help FPS.

<details><summary>3 tool call(s)</summary>

- Read `TO_DO.md`
- Grep `LOD|lod` in `.`
- Glob `**/*lod*`

</details>

There's already some LOD scaffolding. I'll inspect how terrain, models, and WMOs actually use it so we can plan a real FPS win rather than a duplicate system.

<details><summary>35 tool call(s)</summary>

- Read `src/noggit/rendering/TileRender.cpp`
- Grep `_lod_level|lod_level|is_lod|nViews|00\.skin|01\.skin` in `src`
- Grep `LOD|level of detail|impostor|distance cull` in `docs`
- Read `src/noggit/liquid_layer.cpp`
- Grep `draw_models|draw_wmo|cull|distance` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Grep `nViews|skin|LOD` in `src/noggit`
- Grep `lod` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/MapChunk.cpp`
- Grep `_lod_level_indice_count|lod_indices|indices` in `src/noggit`
- Grep `size_cull|model_size|doodad.*dist|skip.*model|too_small|pixel.*size|bounding.*radius` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/satellites.hpp`
- Grep `view_distance|model_draw_distance|doodad_draw` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- SearchConversations {"query": "LOD", "limit": 10}
- Read `src/noggit/m2/M2Loader.hpp`
- Read `src/noggit/m2/M2Loader.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `models_to_draw|isInRenderDist|collectModels` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/m2.hpp`
- Grep `num_lod|lod_index|LOD0|_lod` in `src/noggit`
- Read `src/noggit/ModelInstance.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/m2.hpp`
- Grep `nGroups|lod|GFID|group` in `src/noggit/WMO.cpp`
- Grep `get_lod_level|_indices_by_lod|lod` in `src/noggit/rendering`
- Read `src/noggit/Model.h`
- Grep `quality|lod|draw_models|FPS|performance` in `src/noggit/ui`
- Read `src/noggit/rendering/LiquidRender.cpp`
- Grep `draw\(|lod|cull` in `src/noggit/rendering`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/WMO.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/header.hpp`

</details>

Terrain already has a coarse LOD path; models still always draw `00.skin`. I’ll confirm which LOD you want, because that choice changes the plan a lot.

#### ❓ Asked: Which LOD should we implement?
- Terrain already drops to a coarser mesh past ~3 tiles. Models and WMOs still draw full detail (M2s always use 00.skin). Distant doodads are the usual FPS hog. What should this pass cover? _(options: M2 doodad LOD (recommended): load extra .skin / SFID LOD skins and pick by distance. Biggest FPS win; biggest code change., Stronger M2 size/distance skip only (no extra skins). Faster to ship, more pop-in, less visual fidelity., WMO LOD groups (Legion+ GFID extra groups). Helps huge buildings from far away; less impact than doodads., Richer terrain LOD (per-chunk levels, extra distance bands). Terrain is already cheaper than objects., Liquid mesh LOD (get_lod_level exists but is unused). Small FPS win.)_

<details><summary>33 tool call(s)</summary>

- Grep `num_lod|gfid|GFID|lod_index|lod group` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo`
- Glob `**/*gfid*`
- Grep `GFID|num_lod|lod_group` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/rendering/WMOGroupRender.hpp`
- Read `src/noggit/WMO.h`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/root.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/structure.hpp`
- Read `src/noggit/WMO.h`
- Grep `groups\[|group\.draw|renderer\(\)->draw` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_indices_buffer|_render_passes|_indices` in `src/noggit/rendering/ModelRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/header.hpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `is_visible|MGI2|num_lod|mohd` in `src/noggit`
- Read `src/noggit/WMO.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `MGI2|num_lod|flags\.lod` in `.`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `group_file_data_ids|nGroups` in `src/noggit/WMO.h`
- Grep `skin_file_data_ids|finishLoading|initCommon` in `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Glob `**/SettingsPanel.ui`
- Read `src/noggit/rendering/WorldRender.hpp`

</details>

#### 📋 Plan: M2 and WMO LOD

Add distance-based M2 skin LOD and WMO LOD-group swapping for the 3D viewport. Terrain already has a coarse LOD path; picking, saving, and selected objects stay on full-detail meshes.

# Viewport LOD for M2 doodads and WMOs

Terrain already switches to a 192-triangle chunk mesh past ~3 tiles ([`TileRender.cpp`](src/noggit/rendering/TileRender.cpp)). Models always draw `00.skin`, and WMO draw uses only the first GFID slice (LOD0). Distant doodads are the usual FPS cost.

This pass is **draw-only**. Ray picking, collision, save, and selected objects keep LOD0.

```mermaid
flowchart LR
  collect[collectVisibleObjects] --> m2draw[ModelRender.draw]
  m2draw --> bucket[Bucket instances by dist/radius]
  bucket --> lod0[LOD0 IBO + passes]
  bucket --> lodN[Lower-skin IBO + passes]
  collect --> wmodraw[WMOInstance.draw]
  wmodraw --> wmolod{WMO dist/radius}
  wmolod -->|near| g0[LOD0 groups + doodads]
  wmolod -->|far| gN[LOD GFID groups, no doodads]
```

## M2: load extra skins, bucket instances

**Today:** [`Model.cpp`](src/noggit/Model.cpp) loads only `{stem}00.skin` (path-only). One `_indices` buffer and one `_render_passes` list. Instanced draw in [`ModelRender.cpp`](src/noggit/rendering/ModelRender.cpp) uploads every instance matrix and draws that single skin.

**wowlib:** SFID is `num_skin_profiles` view skins (`00.skin`, `01.skin`, …) then optional LOD-band skins (`_lod01.skin`, …). Vertices stay in the M2; skins are index/submesh/texunit tables. See `_read_chunked_skins` in wowlib `m2.hpp` and `SatellitePaths::skin` / `lod_skin`.

**Load (in `Model::initCommon`):**
- Pass `LoadedData::skin_file_data_ids` into skin loading (today only textures are forwarded).
- Resolve skin `i` by SFID FileDataID first, then `{stem}{i:02}.skin`.
- Always keep skin 0 as the current `_indices` / passes (preview, picking, selected).
- Load remaining views (`1 .. nViews-1`, skip missing) plus non-zero SFID tail as extra LOD bands. Cap at a small number (e.g. 4 skins total) so memory stays bounded.
- Extract the existing `try_load_m2_skin_profile` / legacy `ModelView` parse into a helper that returns `{indices, geosets, view, tex_units}`.

**GPU / draw ([`ModelRender`](src/noggit/rendering/ModelRender.hpp)):**
- Shared vertex VBO (unchanged). Per extra LOD: its own IBO + `std::vector<ModelRenderPass>`.
- In instanced `draw(...)`, split `instances` into buckets using camera vs instance translation and `bounding_box_radius` (from the matrix translation; cheap). Bind that LOD’s IBO and draw its passes. LOD0-only models skip the split.
- Shadow depth pass uses the same buckets (fewer caster triangles).
- Particles/ribbons stay on the full instance list (already distance-culled). Projected/draped decals stay LOD0 only.
- Non-instanced `draw(ModelInstance&)` (skybox, preview) stays LOD0.

**LOD pick (shared helper, e.g. in `Misc` or a small `object_lod.hpp`):**

- `level = 0` if `dist / max(radius, 1) < 8`
- `1` if `< 20`
- else last available skin

Selected UIDs (when `WorldRender` can pass them, or when `editing_mode == object` and the instance is near) force level 0. A QSettings flag `object_lod` (default on) disables the split.

Keep existing `ModelInstance::isInRenderDist` size_cat skips; LOD only changes **how** surviving instances draw.

## WMO: parse num_lod, swap GFID slices

**Today:** [`WMO.cpp`](src/noggit/WMO.cpp) MOHD reads flags then `seekRelative(2)` — that skipped field is wowlib `num_lod`. GFID is stored in full, but groups load `group_file_data_ids[i]` (LOD0 only). [`WMORender::draw`](src/noggit/rendering/WMORender.cpp) iterates every group; `group.is_visible` is commented out.

**wowlib:** `HeaderFlags::lod` (0x10), `default_max_lod` (0x20, treat `num_lod` as 3 when 0), GFID is “group order, repeated per LOD level”. 9.0+ `MGI2.lod_index` tags groups; parse if present, do not require it for Legion GFID swapping.

**Load:**
- Store `num_lod` (apply 0x20 default). Extend [`mohd_flags`](src/noggit/WMO.h) with the two LOD bits (currently stuffed into `unused : 12`).
- Keep `groups` as LOD0 (editing, intersect, bounds).
- If `num_lod > 1` and GFID length `>= nGroups * num_lod`, load extra slices as `std::vector<std::vector<WMOGroup>> _lod_groups` (index 0 unused / or lod-1). Skip `fdid == 0` (group dropped at that band). Share root materials/textures. Intersect stays on LOD0 `groups`.

**Draw:**
- Per `WMOInstance`, pick lod from camera distance to instance center vs `bounding_radius` (slightly looser than M2 so buildings stay detailed nearby).
- Draw `_lod_groups[lod]` when loaded, else LOD0.
- **Skip WMO doodads when lod > 0** in [`WorldRender::collectVisibleObjects`](src/noggit/rendering/WorldRender.cpp) / [`WMOInstance::get_doodads`](src/noggit/WMOInstance.cpp) — far cities currently still instance thousands of interior M2s. LOD group meshes often absorb that detail.
- Re-enable per-group frustum/distance cull, but fix `WMOGroup::is_visible`: transform the group AABB corners (or extents) into world space. Current `pos + BoundingBoxMin` is why culling was disabled.
- Selected WMO, global WMO with `no_cull`, and `render_select_wmo_groups_bounds` stay on LOD0.

## Settings / params

- [`SettingsPanel.ui`](src/noggit/ui/windows/settingsPanel/SettingsPanel.ui) + [`SettingsPanel.cpp`](src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp): checkbox `object_lod` (default true). Optional float `object_lod_scale` (default 1) multiplied into the distance ratios.
- Thread through [`WorldRenderParams`](src/noggit/rendering/WorldRender.hpp) so draw/collect do not hit QSettings in the frame loop.

## Out of scope

- Terrain extra bands / liquid `get_lod_level` (already stubbed, small gain).
- WDL far-horizon impostors / `_lod.adt`.
- Changing saved ADT/WMO/M2 bytes.

## Verify

- Release build.
- Map with dense doodads (trees/grass): far instances use lower skins, FPS up, nearby still `00.skin`.
- Legion+ WMO with GFID extras: far instance drops doodads and swaps groups; select it and it returns to LOD0; click-pick still hits the full mesh.
- Classic WotLK M2/WMO with only one skin / no LOD GFID: behavior unchanged.


---

## 🧑 User

Viewport LOD for M2 doodads and WMOs

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with M2 multi-skin loading, then wire draw bucketing, WMO LOD, group culling, and the settings flag.

<details><summary>54 tool call(s)</summary>

- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.h`
- Read `src/noggit/Misc.h`
- Glob `**/Misc.*`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/m2/M2Loader.cpp`
- Grep `resolve_file_data_id_path|FileKey\(` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.h`
- Grep `WorldRenderParams|object_lod|_draw_models` in `src/noggit`
- Grep `_view_distance|_vsync_cb|_modern_features` in `src/noggit/ui/windows/settingsPanel`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMOInstance.h`
- Grep `get_doodads` in `src/noggit`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Read `src/noggit/MapView.cpp`
- Grep `showGeosets` in `src/noggit`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `deferred_upload_buffers` in `src/opengl`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `WorldRenderParams renderParams|draw_models =` in `src/noggit/ui/tools`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `Model.cpp|WMO.cpp|Misc.cpp` in `src/noggit/CMakeLists.txt`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `selected_uids` in `src/noggit`
- Read `src/noggit/rendering/WMORender.hpp`
- Read `src/noggit/ui/tools/PresetEditor/ModelView.cpp`
- Glob `**/CMakeLists.txt`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `bool intersects` in `src/math`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `renderer\(\)->draw\(` in `src/noggit`
- Read `CMakeLists.txt`
- Read `src/math/frustum.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/tools/PreviewRenderer/PreviewRenderer.cpp`
- Grep `GLOB.*noggit|src/noggit` in `CMakeLists.txt`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMO.cpp`

</details>

I have a clear picture of the load and draw paths. Next I’ll add the shared LOD helper and start wiring M2 multi-skin loading.

<details><summary>131 tool call(s)</summary>

- Write `src/noggit/object_lod.hpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Read `src/noggit/ModelHeaders.h`
- Grep `struct ModelView|struct ModelGeoset|struct ModelTexUnit` in `src/noggit/ModelHeaders.h`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Grep `M2PassFilter pass_filter` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `void ModelRender::computePixelShaderIDs` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Grep `gl.genBuffers` in `src`
- Grep `fixShaderIdBlendOverride\(\)|fixShaderIDLayer\(\)|computePixelShaderIDs\(\)` in `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/rendering/WMORender.hpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/WMOInstance.h`
- Read `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- Grep `instance->draw\(|wmo_instance->draw\(|WMOInstance::draw` in `src`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `M2PassFilter::Opaque|enable_object_lod|object_lod_scale` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `, pass_filter` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `minimap_render = true|WorldRenderParams` in `src/noggit`
- Read `src/noggit/ui/tools/PresetEditor/ModelView.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Read `src/noggit/rendering/WMORender.cpp`
- Grep `_settings->` in `src/noggit/MapView.cpp`
- Read `src/noggit/WMO.cpp`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/WMO.cpp`
- Grep `QSettings\* _settings|_settings` in `src/noggit/MapView.h`
- Grep `view_distance|_settings->value` in `src/noggit/MapView.cpp`
- Grep `save_changes|settingsPanel|NoggitSettings` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Grep `onSettings|reload.*settings|update_settings|loadSettings` in `src/noggit/MapView.cpp`
- Grep `_view_distance|_draw_realtime_shadows|_fps_limit` in `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `groups_for_lod|num_lod|lod_groups|set_gfid_index` in `src/noggit/WMO.h`
- Grep `lod_level_count` in `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `lod_level_count` in `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Grep `unordered_map` in `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/ModelHeaders.h`
- Shell `cmake --build build --target noggit --config Release`
- Read `src/noggit/SceneObject.hpp`
- Read `src/noggit/SceneObject.hpp`
- Grep `bounding_radius|getRadius|ensureExtents` in `src/noggit/SceneObject.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/320776.txt`
- Grep `error C|FAILED|Build failed|: error` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/320776.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/320776.txt`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit.vcxproj ->|error C|Build succeeded|FAILED` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/1bb60156-8871-4529-ba95-a715b140ec51.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/1bb60156-8871-4529-ba95-a715b140ec51.txt`

</details>

Viewport LOD is in and the Release build succeeded.

**M2 doodads** load extra skins (`01.skin`, `02.skin`, and SFID `_lod0N.skin` bands, capped at 4). Instanced draw splits matrices by camera distance vs bounding radius and uses the matching index buffer. Nearby instances stay on `00.skin`. Picking, preview, and skyboxes stay full detail.

**WMOs** now read `num_lod` from MOHD (including the 0x20 default of 3). Extra GFID slices load as replacement groups. Far instances swap to those meshes and skip WMO doodads. Selected WMOs stay on LOD0. Per-group frustum culling is back, using a world-space AABB instead of the old broken `pos + local min` test.

**Settings:** *Object LOD* (on by default) and *Object LOD distance scale* in the settings panel. Higher scale keeps high-detail meshes farther out.

Minimap baking still draws full detail. Classic models/WMOs with only one skin or no LOD GFID behave as before.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

WMOs do not render. However, when turning off WMO rendering, water and m2s start to render

### 🤖 Assistant

WMO draw is likely aborting the rest of the frame or leaving GL in a bad state. I’ll trace the WMO path we added and what runs after it.

<details><summary>5 tool call(s)</summary>

- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMOInstance.cpp`

</details>

---

## 🧑 User

WMOs do not render. However, when turning off WMO rendering, water and m2s start to render

<details><summary>5 tool call(s)</summary>

- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/math/frustum.hpp`
- Grep `case 'MGI2'|MGI2|fourcc` in `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`

</details>

### 🤖 Assistant

I'll inspect the WMO draw path and group-cull/LOD logic — the symptom (WMOs invisible, and disabling them unblocks M2s/water) points at a stall, exception, or leftover GL state in that pass.

<details><summary>14 tool call(s)</summary>

- Read `src/noggit/object_lod.hpp`
- Grep `is_visible|groups_for_lod|lod_level|skip_group_cull|draw_wmo` in `src/noggit`
- Read `src/noggit/rendering/WMORender.cpp`
- Grep `draw_wmo|_draw_wmo|instance->draw|WMOInstance` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `MGI2|num_lod|group_lod` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/WMO.h`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/structure.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/root.hpp`
- Grep `WMOGroup::WMOGroup|WMOGroupRender` in `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMO.cpp`

</details>

The WMO pass sits before M2s and water, so a shader bind, GL-state leak, or exception there would hide everything after it. Checking the WMO shaders and draw-state next.

<details><summary>86 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_vert.glsl`
- Grep `void use_program::uniform|throw` in `src/opengl/shader.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WMOGroupRender.hpp`
- Grep `bind_gpu_sun_shadow` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/opengl/shader.cpp`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `num_lod|flags\.lod|MOHD` in `src/noggit/WMO.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/header.hpp`
- Read `src/noggit/WMO.h`
- Grep `union wmo_flag|num_lod|default_max_lod` in `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `initRenderBatches` in `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMO.h`
- Grep `initRenderBatches\(` in `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `wait_until_loaded` in `src/noggit/rendering`
- Grep `is_visible` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/24c4ae60-4bd9-41ed-961d-c56efb22cc70`
- Grep `initRenderBatches` in `.`
- Grep `BoundingBoxMin|BoundingBoxMax` in `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `intersects\(wmax|intersects\(` in `src/math`
- Read `src/math/frustum.hpp`
- Grep `class deferred_upload|~deferred_upload|unload\(\)|~WMOGroupRender` in `src/opengl`
- Read `src/noggit/WMO.cpp`
- Grep `AsyncObject|finishLoading` in `src/noggit`
- Read `src/noggit/rendering/BaseRender.hpp`
- Read `src/opengl/scoped.hpp`
- Read `src/opengl/scoped.ipp`
- Read `src/noggit/WMO.cpp`
- Grep `void WMO::finishLoading|WMO::WMO` in `src/noggit/WMO.cpp`
- Read `src/math/frustum.cpp`
- Read `src/math/frustum.cpp`
- Grep `drawLiquid|liquid|draw_water|_draw_water` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `attrib\(|in vec` in `src/noggit/rendering/glsl/wmo_vert.glsl`
- Read `src/noggit/rendering/glsl/wmo_vert.glsl`
- Grep `lod_index|num_lod|GFID` in `C:/Users/donal/Desktop/wowlib`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/header.hpp`
- Glob `**/*gfid*`
- Grep `lod` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/root.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/group/chunks/header.hpp`
- Grep `error_on_loading|loading_failed` in `src/noggit`
- Read `src/noggit/AsyncObject.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `git diff -- src/noggit/rendering/WMORender.cpp src/noggit/WMOInstance.cpp src/noggit/WMO.h src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `attribi` in `src/opengl`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/968f93b2-10df-429f-848a-a611a112895b.txt`
- Grep `^diff |is_visible|filter_mgi2|lod_level|skip_group|object_lod|groups_for_lod|QSettings` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/968f93b2-10df-429f-848a-a611a112895b.txt`
- Grep `void WMOInstance::draw|instance->draw \(|wmo->renderer\(\)->draw|WMORender::draw` in `src`
- Read `src/noggit/WMOInstance.h`
- Read `src/noggit/rendering/WMORender.hpp`
- Grep `_wmo_program` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/opengl/shader.cpp`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `WMOGroup\(` in `src/noggit`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Grep `bone_matrices|TEXTURE_BUFFER|activeTexture\(GL_TEXTURE0\)` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/math/aabb.hpp`
- Glob `**/aabb*`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMOInstance.h`
- Grep `WMOInstance::draw\(` in `src`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `animBones|bone_matrices` in `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `vertex_data|TEXTURE_BUFFER|activeTexture` in `src/noggit/rendering/LiquidRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `struct aabb|class aabb` in `src`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/math/bounding_box.hpp`
- Read `src/math/bounding_box.cpp`

</details>

The WMO pass runs before M2s and water, so a bad group draw can abort the rest of the frame. The likely causes are LOD-group copies dropping renderer state (out-of-bounds upload), the re-enabled group cull hiding every mesh, and MGI2 filtering skipping all groups. Fixing those and isolating the WMO pass so it cannot take down later draws.

<details><summary>36 tool call(s)</summary>

- Read `src/noggit/WMO.h`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/rendering/WMOGroupRender.hpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.cpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.cpp`
- StrReplace `None`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMO.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/320777.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/320777.txt`
- Grep `error C|error LNK|Build FAILED|noggit\.vcxproj ->` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/320777.txt`

</details>

WMOs were drawing in a pass that sits **before** M2s and water. A failure or leftover GL state there made the rest of the frame look empty — which is why turning WMOs off brought doodads and liquid back.

Three things in the new LOD path were doing that:

1. **LOD groups were copied from LOD0.** `std::vector` reallocations built a fresh renderer and dropped `initRenderBatches()`. The next GPU upload then wrote off the end of `_render_batches`, which can abort or corrupt the rest of the frame.
2. **Per-group frustum cull was turned back on.** That check was previously disabled because group AABBs still misclassify modern WMOs, so every group was skipped.
3. **MGI2 filtering** could skip every group when `lod_index` did not match LOD0.

Fixes in this build:

- Load extra GFID LOD groups as new objects (no copy), with a reserved vector
- Rebuild render batches on upload if they were lost
- Skip per-group cull again (instance AABB still culls)
- Apply MGI2 only when at least one group actually belongs to that LOD
- Catch WMO-pass failures and restore texture/VAO/cull/depth state so M2s and water still draw

Release `noggit.exe` built successfully. After a reload, WMOs should show again, and M2s/water should keep rendering with WMO drawing enabled.

---

## 🧑 User

some WMOs turn black when not selected/seemingly not in a LOD

### 🤖 Assistant

Black when deselected usually means the lower LOD path is drawing, while selection forces LOD0. I’ll trace how extra GFID/MGI2 groups are loaded and shaded versus the selected LOD0 mesh.

<details><summary>17 tool call(s)</summary>

- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/root.hpp`
- Grep `lod|GFID|MGI2` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `HasMOCV|vertex_color|f_vertex_color|Unlit|ambient` in `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Grep `flags\.lod|header.flags.lod|0x400` in `src/noggit`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `num_lod|group_fdids|lod_index` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`

</details>

Deselected WMOs pick a lower LOD; selection forces LOD0. Lower LODs are either a sparse MGI2 subset or GFID replacements that drop atlas UVs / missing groups, which shades as black. I’ll fall back to LOD0 meshes when a LOD slice is incomplete and keep shader 23 from sampling an empty second UV set.

<details><summary>19 tool call(s)</summary>

- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.cpp`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `wmo_fs|wmo_frag` in `.`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `has_drawable_mesh|mogi_index|is_lod_only` in `src/noggit/WMO.h`
- Shell `cmake --build build --target noggit --config Release`
- Grep `error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/320778.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/320778.txt`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Selected WMOs always stay on LOD0, which is why they looked fine. Unselected ones switched to a lower LOD, and that path was shading black for two reasons:

1. **Incomplete replacements.** Extra GFID slices often omit groups (`fdid == 0`). We drew only the remaining slots, so the building looked like a dark hollow shell. Missing slots now keep the LOD0 group.
2. **Shader 23 / atlas UVs.** Lower-LOD groups often have a single UV set, but shaders 21/23 sample the second layer. That fetch was (0,0) on the atlas → black. Those groups now copy mesh UVs, and the shader falls back to layer 0 if the atlas sample is empty.

MGI2 no longer treats a couple of `lod_index == 1` helper groups as a full LOD, which was another way to hide the real mesh.

Reload and deselect a WMO that was going black — it should keep its textures at distance, just at coarser geometry when a real replacement set exists.

---

## 🧑 User

proudmoore keep does not render unless you are very far away

### 🤖 Assistant

Proudmoore Keep showing up only at long range is the inverse of a typical LOD miss: LOD0 is probably skipping its groups. I’ll check the near-range filter (MGI2 / 0x400) and how huge WMOs get collected.

<details><summary>5 tool call(s)</summary>

- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/object_lod.hpp`
- Grep `objectsFrustumCullTest|wmos_to_draw|getBoundingRadius` in `src/noggit`

</details>

Nearby the keep is on LOD0, which currently filters to a small MGI2/`0x400` subset and can drop the real mesh; the far view uses a larger band, so it shows up. I’ll treat the largest MGI2 band as high detail, skip antiportals (those black sky boxes), and never let LOD0 filter the WMO down to nothing.

<details><summary>12 tool call(s)</summary>

- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/575206.txt`

</details>

Proudmoore Keep was vanishing up close because nearby drawing used **MGI2 band 0**, which on that WMO is a small helper set. The real keep mesh lives in a **larger higher `lod_index` band**, which only got used once you were far enough for viewport LOD 1.

Close range now draws the **largest MGI2 group set** (the actual keep). Distance LOD can still switch to a smaller band. Antiportal groups are skipped so they don’t show up as black boxes in the sky.

Reload Boralus and stand in the harbor — the keep should stay visible without zooming way out.

---

## 🧑 User

let's revert all these changes from this agent. instead, let's optimize all the code and make it scalable

### 🤖 Assistant

I'll revert the LOD work from this thread, then look at the draw path for real scalability wins instead of swapping meshes.

<details><summary>27 tool call(s)</summary>

- Grep `object_lod|pick_object_lod|lod_groups|lod_level_count|groups_for_lod|mgi2_|enable_object_lod|_object…` in `src`
- Glob `**/object_lod.hpp`
- Shell `git log --oneline -15; git status --short`
- Grep `_lod_skins|LodGpuLevel|addLodSkin|num_lod|group_lod_index|set_gfid_index|_gfid_index|force_lod0|n_lo…` in `src`
- Read `src/noggit/rendering/WMORender.hpp`
- Read `src/noggit/WMOInstance.h`
- Read `src/noggit/rendering/ModelRender.hpp`
- Shell `git show HEAD:src/noggit/rendering/WMORender.cpp | Select-Object -First 160`
- Grep `_lod_skins|parse_m2_skin|try_open_m2_skin|m2_lod_skin` in `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.h`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Shell `git show HEAD:src/noggit/rendering/ModelRender.hpp | Select-String -Pattern "void draw|enable_object|addLodSkin|LodGpu" -Context 0,2`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.h`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Grep `nViews|00.skin|skinfile` in `.`
- Shell `git show HEAD:src/noggit/Model.cpp | Select-String -Pattern "nViews|00.skin|skinfile|initRenderPasses" -Context 2,8`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `uploadLodIbos|drawInstancePasses|_lod_gpu|_lod_instance` in `src/noggit/rendering`
- Read `src/noggit/WMO.cpp`
- Shell `git show HEAD:src/noggit/WMO.h | Select-String -Pattern "mohd_flags|num_lod|group_lod|lod_groups|seekRelative" -Context 0,12`
- Shell `git show HEAD:src/noggit/WMO.cpp | Select-String -Pattern "f.read\(&flags|seekRelative|case 'MGI2'|case 'GFID'|for \(auto& group : groups\)" -Context 1,8`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`

</details>

---

## 🧑 User

let's revert all these changes from this agent. instead, let's optimize all the code and make it scalable

<details><summary>6 tool call(s)</summary>

- Shell `git show HEAD:src/noggit/WMO.cpp | Select-String -Pattern "WMOGroup::is_visible" -Context 0,50`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`

</details>

### 🤖 Assistant

Reverting mesh-LOD swapping, then making collection/draw cheaper with distance doodad skip and fewer per-frame settings reads.

<details><summary>9 tool call(s)</summary>

- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `object_lod|_lod_skins|addLodSkin|_lod_gpu|lod_groups|num_lod|mgi2_|groups_for_lod|enable_object_lod|…` in `src`
- Read `src/noggit/Model.cpp`
- Grep `object_lod|_lod_skins|addLodSkin|lod_level` in `src/noggit`

</details>

I'll read the remaining LOD touchpoints, then strip mesh-LOD and replace it with cheaper collect/draw.

<details><summary>69 tool call(s)</summary>

- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `has_drawable_mesh|is_antiportal|is_lod_only_group|set_gfid_index|_gfid_index|group_lod_index|MGI2|ha…` in `src/noggit`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WMORender.hpp`
- Read `src/noggit/WMOInstance.h`
- Grep `QSettings` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `atlas|texcoord_2|layer 0` in `src/noggit/rendering/glsl/wmo_frag.glsl`
- Shell `git show HEAD:src/noggit/rendering/WMORender.cpp | Select-Object -First 120; Write-Host "==== HEAD ModelRender draw sig ===="; git show HEAD:src/noggit/rendering/ModelRender.hpp | Select-String -Patte…`
- Grep `QSettings|initRenderBatches` in `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMO.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Grep `doodad_ref\(` in `src`
- Grep `texcoords_2` in `src/noggit`
- Read `src/noggit/MapView.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `object_lod.hpp` in `src`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `wmo_terrain_blend|_object_lod|_view_distance` in `src/noggit`
- Grep `doodad_ref|get_visible_doodads` in `src/noggit/WMOInstance.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `models_to_draw|collectVisible|wmos_to_draw` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Grep `wmo_terrain_blend` in `src/noggit/rendering/WorldRender.hpp`
- Grep `onSettingsSave|save_changes|_object_lod|_view_distance` in `src/noggit/MapView.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `_lod_gpu` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMO.h`
- Grep `_transform_mat|transformMatrix` in `src/noggit`
- Read `src/noggit/WMOInstance.h`
- Grep `_render_batch_tex = 0` in `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Grep `transformMatrix|_transform_mat` in `src/noggit`

</details>

Reverting mesh-LOD swapping first, then applying cheaper collect/draw (distance doodad skip, no per-frame settings reads).

<details><summary>94 tool call(s)</summary>

- Delete `src/noggit/object_lod.hpp`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- StrReplace `src/noggit/rendering/WMORender.hpp`
- StrReplace `src/noggit/WMOInstance.h`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `object_lod|_lod_skins|addLodSkin|_lod_gpu|lod_groups|num_lod|mgi2_|groups_for_lod|enable_object_lod|…` in `src`
- Grep `QSettings` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `enable_object_lod|object_lod_scale|lod_level` in `src`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- StrReplace `src/noggit/rendering/WMOGroupRender.cpp`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `object_lod|_object_lod|lod_groups|addLodSkin|_lod_gpu|enable_object_lod|object_lod.hpp` in `src`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Grep `lod_level|force_lod0|uploadLodIbos` in `src/noggit`
- Grep `object_lod.hpp` in `.`
- Grep `wmo_terrain_blend|_object_lod` in `src/noggit/MapView.cpp`
- Grep `wmo_terrain_blend|_object_lod` in `src/noggit/MapView.h`
- Grep `lod_groups|num_lod|group_lod_index|has_drawable_mesh|is_antiportal` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `_lod_gpu|addLodSkin|uploadLodIbos|object_lod` in `.`
- Grep `force_lod0|enable_object_lod` in `src`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Grep `mogi_index` in `src`
- Grep `WMOGroup\(this|WMOGroup\(wmo` in `src`
- StrReplace `src/noggit/WMO.h`
- Grep `WMOGroup\(` in `src/noggit`
- Shell `git show HEAD:src/noggit/WMO.h | Select-String -Pattern "WMOGroup\("`
- Grep `emplace_back\(this` in `src/noggit`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`
- Grep `_object_lod` in `src/noggit/ui/windows/settingsPanel`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Shell `cmake --build build --target noggit --config Release`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/326573.txt`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit.vcxproj ->|error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/520649ef-5b3e-49eb-af77-1c0f597858cb.txt`

</details>

Viewport mesh LOD is gone. WMOs and M2s always draw their full (LOD0) meshes again, which is what broke Proudmoore Keep, black buildings, and the “turn off WMOs to see water” bug.

Instead of swapping skins/groups, collect/draw is cheaper in ways that scale with distance:

- **Far WMO doodads are skipped** once a building is beyond 40% of cull distance (selected WMOs still show props for editing).
- **Nearby doodads are culled per WMO group** with a world-space AABB test, so occluded rooms do not submit hundreds of models.
- **No extra skins or GFID LOD groups are loaded**, so memory stays one mesh set per asset.
- **Settings are not read every frame** for terrain blend; that flag is cached like view distance.
- Empty meshes and antiportals are skipped; a bad WMO still cannot blank the rest of the frame.

Release `noggit.exe` built successfully. Load Proudmoore Keep at close range — the keep, water, and doodads should all show together again.

---

## 🧑 User

when rotating models, it does not rotate in real time

### 🤖 Assistant

I'll trace the object-rotation path and see why the viewport isn't updating while the model is being rotated.

<details><summary>33 tool call(s)</summary>

- Grep `recalcExtents|need_matrix_update|rotationChanged|setRotation` in `src/noggit`
- Grep `rotate` in `src/noggit`
- SearchConversations {"query": "rotate models real time", "limit": 5}
- Read `src/noggit/World.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/SceneObject.cpp`
- Read `src/noggit/tools/ObjectTool.cpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/SceneObject.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Grep `extentsDirty|_need_recalc|updateTransformMatrix` in `src/noggit`
- Grep `void World::rotate_selected_models` in `src/noggit/World.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.cpp`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Grep `camera_moved|_gizmo|handleTransformGizmo|isUsing` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `_update_every_event_loop|invalidate\(|update\(` in `src/noggit/MapView.cpp`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_m2_through_water|_m2_above_water|split_m2s_by_liquid` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Opaque M2s were drawn from a water-split cache that only rebuilt when the camera moved, so rotating a model without panning left the mesh frozen. I'll rebuild that split every frame.

<details><summary>3 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit.vcxproj ->` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/277a05e9-2c38-48bd-a2bf-731cd8bf049d.txt`

</details>

Opaque models were drawn from a **cached water-split** of instance matrices. That cache only rebuilt when the camera moved, so rotating or translating an M2 with a still camera left the mesh in last frame’s pose until you panned.

The split now runs every frame when water is drawn, using this frame’s transforms. Release `noggit.exe` is rebuilt — gizmo and modifier+RMB rotation should follow the mesh in real time.

---

## 🧑 User

fog is not rendering

### 🤖 Assistant

I'll trace how fog is enabled and applied in the shaders to find why distant terrain isn't fading into the sky.

<details><summary>32 tool call(s)</summary>

- Grep `draw_fog|fog_end|fog_start|unfogged|SKY_FOG` in `src`
- Grep `fog` in `src/noggit/rendering/glsl`
- Grep `_draw_fog|draw_fog` in `src/noggit`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `has_distance_fog|fog_distance_start|fog_distance_end|fog_density|light_fog_scaler|end_fog_color_dist…` in `src/noggit`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `modern_fog|FogColor_FogOn|layout \(std140\) uniform lighting` in `src/opengl`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `FogEnd|fog_end|FogScaler|has_distance` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats`
- Read `src/opengl/types.hpp`
- Glob `**/*LightData*`
- Grep `FogDensity|FogEnd|fog_density|main_fog_coeff` in `docs`
- Grep `FogDensity|FogEnd` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `MODERN_FOG|modern_fog|_lighting_ubo|bindBufferBase.*LIGHTING` in `src`
- Read `docs/sl_927_client_data.md`
- Grep `fog` in `TO_DO.md`
- Grep `modern_fog|lighting` in `src/opengl/shader.cpp`
- Shell `git show HEAD:src/noggit/rendering/glsl/terrain_frag.glsl | Select-String -Pattern "FogColor_FogOn" -Context 0,35`
- Grep `noggit_use_modern_sky_lights|noggit_modern_features_enabled` in `src`
- Read `src/opengl/types.hpp`
- Grep `use_distance_fog|near_fade` in `src`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`

</details>

Fog is skipped when LightData has `FogEnd == 0` (typical on modern maps), and the density fallback is delayed until past view distance. I'll restore horizon fade from the view range and apply it in the terrain/M2/WMO/liquid shaders.

<details><summary>13 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `FogColor_FogOn` in `src/noggit/rendering/glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit.vcxproj ->` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/fcd832e6-46d4-4b5b-8252-df624f7bfac5.txt`

</details>

Distance fog was being skipped on modern LightData. Those lights often store **FogEnd = 0** and expect density/height haze instead. The shaders then ignored FogStart/FogEnd entirely, and the density fallback only kicked in past typical view distance — so hills stayed razor-sharp against a hard sky line.

Fog now always uses a FogStart/FogEnd range. When LightData has no FogEnd, that range is the current view distance (clear nearby, fade toward sky fog color at the horizon). Terrain, M2s, WMOs, and water all share that path.

Toggle with **F12** or the fog toolbar icon, then look at the far hills — they should blend into the sky again.

---

## 🧑 User

the day/night cycle starts on going into the map

### 🤖 Assistant

I'll find where map load starts the day/night clock and why lighting can disagree with the Time: 12:00 readout.

<details><summary>23 tool call(s)</summary>

- Grep `animtime|_world->time|day.?night|time_speed|pause.*time|advance.*time` in `src/noggit`
- Grep `Time:|Pres:|_time_paused|timePaused|animate_time` in `src`
- Grep `2880|world->time` in `src/noggit`
- Grep `mTimespeed|timespeed|_pause_time|time_paused|DAY_DURATION` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/World.cpp`
- Grep `Timespeed|time speed|pause time|start time|day cycle` in `src/noggit`
- Grep `mTimespeed\s*=` in `src`
- Read `src/noggit/Sky.cpp`
- Grep `OutdoorLighting|getLightStats|_atmos_blending|_atmos_initialized` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Grep `->time\s*=|_world->time\s*=|world->time\s*=` in `src`
- Read `src/noggit/Sky.cpp`
- Grep `void OutdoorLightStats::interpolate|dayDir|nightIntensity` in `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.h`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `LIGHT_SKYBOX_FULL_DAY|full_day` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Grep `get_anim_lenght` in `src/noggit`
- Read `src/noggit/Model.cpp`

</details>

---

## 🧑 User

the day/night cycle starts on going into the map

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/Model.cpp`
- Grep `LIGHT_SKYBOX_FULL_DAY|0x1.*skybox|skyboxFlags` in `.`

</details>

### 🤖 Assistant

Skyboxes were sampling `animtime` (real time since map load) unless the FULL_DAY flag was set, so the day/night animation ran even with time paused at 12:00. I'll lock skybox pose to the editor clock.

<details><summary>49 tool call(s)</summary>

- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- Grep `mTimespeed|animtime` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `LIGHT_SKYBOX_FULL_DAY` in `.`
- Grep `progressDayAndNight|OutdoorLightStats|nightIntensity|colorFor` in `src/noggit`
- Grep `_animation_length` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Grep `DAY_DURATION|world->time` in `src/noggit`
- Grep `mTimespeed|timespeed|time_speed` in `.`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/Model.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `anim_calculated` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `drawSkybox` in `src`
- Grep `drawSkybox|skybox` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/WMORender.hpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/Sky.h`
- Grep `drawSkybox\(` in `.`
- StrReplace `src/noggit/Sky.h`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/WMORender.hpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `#include <noggit/Sky.h>` in `src/noggit/WMO.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/WMORender.hpp`
- Grep `#include <noggit/Sky.h>` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `drawSkybox` in `.`
- Glob `build`
- Grep `skies->draw|draw_sky` in `src/noggit/ui/tools/PreviewRenderer`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/326574.txt`

</details>

The status bar was already paused at **12:00**; the skybox was not. Sky meshes were advancing on wall-clock time from the moment the map loaded, so the scene drifted into night while `Time:` stayed noon.

Skyboxes now sample the editor clock (`Time: HH:MM`), including WMO interiors. With time paused, noon stays noon. **N** / **B** / **J** still speed up, slow, or pause the cycle.

Reload the map to pick up the new `noggit.exe`. If a gothic zone still looks dark at 12:00 after that, that is the zone’s LightData, not the clock running.

---

## 🧑 User

the first screenshot is what noggit currently looks like and the second is what it should actually look like. let's rework the lighting and fog so it looks as close to the original as possible.

### 🤖 Assistant

The Noggit shot looks like a daylight Icecrown scene (cyan sky, hard white shafts); the client look is thick warm volumetric haze. I’ll compare both images with the current lighting/fog path and wowlib’s LightData rules, then rework the atmosphere so distant geometry and god rays match the original.

<details><summary>86 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/skills-cursor/canvas/SKILL.md`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-46087466-ab20-4894-876c-bf4bc33c5bb0.png`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-67c681a4-f73d-4de4-9dd8-9cad00db068f.png`
- Glob `**/*fog*`
- Glob `**/*light*`
- Grep `FogEnd|FogStart|fog_density|volumetric` in `C:/Users/donal/Desktop/wowlib/src/wowlib`
- Grep `has_distance_fog|FogEnd|fog_density|sun_fog|updateLightingUniformBlock` in `src`
- Glob `**/*light*`
- Glob `**/*.{md,txt}`
- Grep `fog|LightData|volumetric|god.?ray|sun.?shaft` in `TO_DO.md`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdt/fogs/chunks/records.hpp`
- Grep `FogDensity|FogEnd|volumetric|god.?ray|sun.?shaft|LightData` in `docs/sl_927_client_data.md`
- Grep `sun.?shaft|god.?ray|volumetric|light.?shaft|crepuscular` in `src`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ModernLightData.hpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/VolumetricFog.cpp`
- Grep `FogColor|FogDensity|FogHeight|SunFog|MainFog` in `C:/Users/donal/Desktop/wowlib`
- Grep `fog_density|/8000|near_fade|FogStart` in `docs`
- Grep `height_coeff|main_fog|fog_height_density|FogHeight` in `src`
- Grep `draw_sky|skybox|color_set\[SKY` in `src/noggit/rendering`
- Read `src/opengl/types.hpp`
- Grep `colorFor|lightDataFor|kf.colors` in `src/noggit/Sky.cpp`
- Grep `FogDensity|/8000|density fog|god ray|sun shaft` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/24c4ae60-4bd9-41ed-961d-c56efb22cc70`
- Grep `draw_sky|sky_vao|skies_program|_sky_program|upload\(\)|update_color_buffer` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Grep `glow_pad|mf_meta.z` in `src`
- Read `src/noggit/Sky.cpp`
- Glob `**/*sky*`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `unfogged` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `FogHeightCoefficients|MainFogCoefficients|fog height` in `C:/Users/donal/Desktop/wowlib`
- Read `docs/sl_927_client_data.md`
- Grep `blend_mode|prepareDraw` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `blend_mode|blendFunc|additive` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `FogDensity` in `.`
- Glob `**/LightData.dbd`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- WebSearch "WoW LightData.db2 FogDensity FogHeightDensity MainFogCoefficients client shader"
- Glob `**/LightData.csv`
- Grep `FogHeightCoefficients|MainFog|HeightDensity|FogStartOffset|SunFogAngle` in `src/noggit/ModernLightDb2Loader.cpp`
- WebFetch https://wowdev.wiki/DB/LightData
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Grep `LAYOUT_HASH|9.2.7|LightData` in `src/db2`
- Read `src/db2/LightData.csv`
- Read `src/db2/Light.csv`
- Glob `**/*`
- Grep `color_from_bgr_int` in `src/noggit`
- Grep `,2222,` in `src/db2/Light.csv`
- Grep `,2222,` in `src/db2/ZoneLight.csv`
- Read `src/noggit/ModernLightTables.cpp`
- Grep `0xff0000|BBGGRR|from_bgr|colorFromInt|SkyColor` in `src`
- Read `src/noggit/Sky.cpp`
- Grep `color_set|0x0000ff|DirectColor|m_directColor` in `src/noggit/DBC.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/common/types.hpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `,4310,` in `src/db2/LightData.csv`
- Grep `^4310,` in `src/db2/LightParams.csv`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `CImVector|0xBBGGRR|bbggrr` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Grep `#include|load_shader|glsl/` in `src/opengl`
- Read `src/db2/LightSkybox.csv`
- Grep `^589,` in `src/db2/LightSkybox.csv`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/common/types.hpp`
- Grep `include|#line` in `src/opengl/shader.cpp`
- Read `src/opengl/shader.cpp`
- Grep `terrain_frag|load_shader|QFile` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.h`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `m2_frag|m2_vert` in `src/noggit/rendering`
- Grep `uniform lighting|LightingUniformBlock|DiffuseColor_FogStart` in `src`
- Read `src/noggit/rendering/glsl/particle_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`

</details>

The Maw’s LightData is stored as BGR, so Noggit was painting blue sky/fog and white shafts. Density-only fog (`FogEnd == 0`) was also being replaced with a fake distance fade. I’ll decode colors correctly and drive atmosphere from density/height fog the way the client does.

<details><summary>48 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/Sky.h`
- Grep `_m2_program|_m2_instanced_program` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightDb2Loader.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.h`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `uniform vec3 camera` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `color_set\[SKY_FOG_COLOR\]` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `noggit_use_modern_sky_lights|noggit_modern_features` in `src/noggit`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `ModernLightTables` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `m2_frag|sky_atmos` in `src/noggit/ui/tools/PreviewRenderer`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- Grep `void uniform\(.*vec3` in `src/opengl/shader.hpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/opengl/shader.hpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

The cyan Icecrown look was Noggit decoding **LightData colors as RGB** and then faking classic distance fog on zones that don’t use it. The Maw’s packed colors are **0xBBGGRR**; that swap turned orange atmosphere into blue, and the skybox sun shafts stayed unfogged white.

What changed:

- **LightData colors** now decode as BGR, so sun, fog, and sky match the client (warm gold light, ochre haze).
- **FogEnd == 0** (The Maw) no longer invents a FogStart/FogEnd fade. Atmosphere comes from **FogDensity / FogHeightDensity** like the client.
- **Height fog** adds optical depth, not just a color tint, so distant geometry silhouettes into the haze.
- **Sky dome and skybox shafts** take the atmosphere color, so you don’t get a cyan sky with opaque white rays.

Reload the map with the new `noggit.exe`. Fog toggle is still **F12**. If a zone still feels a bit off after that, the next gap is LightData hemisphere ambients and color-grading LUTs, which the client uses on some maps and Noggit does not yet.

---

## 🧑 User

we are a lot closer, but the fog is not rendering

### 🤖 Assistant

Colors are in the right range now; distant ruins staying sharp means world-geometry fog isn’t applying. I’ll trace the fog flag, LightData density/height path, and the terrain/WMO shaders to see where the mix is skipped.

<details><summary>12 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-3d5f7265-b0c6-4f6e-97bf-72d85ce7af2f.png`
- Grep `draw_fog|_draw_fog|FogColor_FogOn` in `src/noggit`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- Grep `dist_from_camera` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `bind_uniform_block\(\"modern_fog\"|bind_uniform_block\(\"lighting\"` in `src/noggit/rendering`
- Read `src/noggit/rendering/TileRender.cpp`
- Grep `BoolToggleProperty|_draw_fog` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Sky is picking up atmosphere color, but world geometry is not — likely density-only lights (`FogEnd == 0`) never get a FogStart/FogEnd range, so the classic path is a no-op. I’ll map LightData density onto a real fog range and apply it to terrain, WMOs, and the sky together.

<details><summary>46 tool call(s)</summary>

- Read `src/noggit/Sky.h`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_skies->draw\(|skies->draw\(` in `.`
- Read `src/noggit/Sky.h`
- StrReplace `src/noggit/Sky.h`
- StrReplace `src/noggit/Sky.h`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `sky_atmos_amount` in `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/Sky.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Shell `cmake --build build --target noggit --config Release`

</details>

The sky was taking atmosphere color, but terrain and buildings were not. This zone stores **FogEnd = 0** and uses density/height fog; Noggit had stopped writing a FogStart/FogEnd range, so the world mix was a no-op and distant ruins stayed sharp.

Density is now mapped onto a real fog range (about 800 yards for The Maw) and applied to terrain, WMOs, and M2s in the same ochre color as the sky. **F12** still toggles it.

Reload the map. Distant towers should fade into the haze instead of cutting a hard edge against the sky.

---

## 🧑 User

when moving with shadows on, this flickers

### 🤖 Assistant

Flicker while moving with shadows on is usually an unstable shadow map (bias, cascade splits, or updates tied to camera motion). I’ll inspect the realtime shadow path and how it refreshes during movement.

<details><summary>8 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-f6ac99f8-36f4-4705-aab0-997d7bc699d8.png`
- Grep `shadow.*flicker|shadow_bias|cascade|gpu_sun_shadow|RealtimeGpuShadow|shadow_acne|camera_moved` in `src/noggit`
- Glob `**/*Shadow*`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

---

## 🧑 User

when moving with shadows on, this flickers

<details><summary>4 tool call(s)</summary>

- Grep `restore_main_render_gl_state|defaultFramebufferObject|bindFramebuffer` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Grep `paintGL|makeCurrent|defaultFramebufferObject|_gpu_sun_shadow|draw_realtime_shadows` in `src/noggit/MapView.cpp`

</details>

### 🤖 Assistant

The flicker is likely stale shadow matrices vs. the depth map, or binding FBO 0 after the shadow pass instead of Qt’s widget framebuffer. I’ll inspect both paths and fix them.

<details><summary>29 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Grep `defaultFramebufferObject|bindFramebuffer|QOpenGLWidget` in `src`
- Grep `sample_gpu_sun_shadow|bind_gpu_sun_shadow|rebake_shadows|prepare_frame` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `defaultFramebufferObject|QOpenGLContext::currentContext|glGetIntegerv.*FRAMEBUFFER` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `viewport|save_viewport|gl.viewport` in `src/noggit/rendering`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `gl\.viewport|resizeGL|paintGL` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `clearColor|gl\.clearColor` in `src`
- Grep `draw_map\(` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `bindFramebuffer|GL_FRAMEBUFFER` in `src/noggit/rendering`
- Grep `getIntegerv` in `src/opengl`
- Grep `sun_shadow_depth|realtime_shadows_enabled` in `src`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/opengl/context.hpp`
- Grep `defaultFramebufferObject|framebufferObject` in `src/noggit/MapView.h`
- Grep `src_from_qrc|#include` in `src/opengl`
- Glob `**/*.{glsl,qrc}`
- Read `src/opengl/shader.cpp`

</details>

The shadow pass leaves the viewport at 1024² and rebinds framebuffer 0, so each rebake while moving draws the scene to the wrong target. I’ll pin the shadow matrices to the baked depth map and restore Qt’s framebuffer and viewport after the pass.

<details><summary>34 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `sun_shadow_texel|shadow_darkness` in `src/noggit/rendering`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `void program::uniform` in `src/opengl/shader.cpp`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `#include <algorithm>` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/opengl/shader.cpp`
- Grep `uniform_location` in `src/opengl/shader.cpp`
- Grep `terrain_frag|m2_fs|shaders.qrc` in `.`
- Glob `**/*Shadow*`
- Shell `cmake --build build --target noggit --config Release`

</details>

The flicker came from the sun-shadow pass fighting the main viewport while you move.

Each time the shadow map rebaked, it set the viewport to 1024×1024 and rebound **framebuffer 0** instead of Qt’s widget framebuffer. While moving, that rebake happened often, so frames alternated between a correct view and a cropped/wrong-target frame. Sampling matrices were also updated on frames that did **not** rebake, so the depth map and the matrix used to sample it went out of sync.

What changed:

- Restore the previous framebuffer and viewport after the shadow depth pass.
- Keep the sampling matrix frozen until the depth map is actually redrawn.
- Snap the light camera on light-space XY only (not the moving camera UV).
- Softer PCF plus a small normal offset so the speckling in shadowed ground is less likely to crawl.

Release `noggit.exe` is rebuilt. Turn realtime shadows on and fly through that valley — the strobing should be gone. If any crawling acne is still visible on the ground, we can tighten bias further.

---

## 🧑 User

the fog is still not showing

### 🤖 Assistant

Fog is still missing in that Maw-style view, so I’ll trace how LightData fog params reach the lighting UBO and the terrain/WMO/sky shaders.

<details><summary>72 tool call(s)</summary>

- Grep `shading_fog_range|atmosphere_fog_color|draw_fog|_draw_fog|FogEnd|fog_end` in `src/noggit`
- Grep `fog` in `src/noggit/rendering/glsl`
- Grep `FogEnd|FogDensity|FogHeight|shading_fog` in `docs`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `_draw_fog|noggit_modern_features_enabled|noggit_use_modern_sky_lights` in `src`
- Grep `ModernFogUniformBlock|LightingUniformBlock|fog_density_end_height` in `src/opengl`
- Read `src/noggit/Sky.h`
- Grep `FogDensity|FogHeight|height fog` in `C:/Users/donal/Desktop/wowlib`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/ModernLightTables.cpp`
- Grep `apply_light_data_fog|fog_density|_fog_density` in `src`
- Glob `**/*Light*`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `FogEnd|FogDensity|FogHeight` in `C:/Users/donal/Desktop/wowlib`
- Grep `LightData|FogEnd|FogDensity` in `.`
- Grep `FogDensity|8000|/ 36|height fog` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/24c4ae60-4bd9-41ed-961d-c56efb22cc70`
- Read `docs/sl_927_client_data.md`
- Grep `bindBufferBase|MODERN_FOG|modern_fog` in `src`
- Glob `**/*LightData*`
- Grep `lightDataFor|FogEnd|fog_end` in `src/noggit/Sky.cpp`
- WebSearch "wowdev LightData FogDensity FogHeight MainFogCoefficients"
- Read `src/noggit/ModernLightData.hpp`
- Read `src/noggit/Sky.cpp`
- Grep `atmos_fog|sky_hemisphere|horizon_frag` in `src`
- Read `src/noggit/Sky.cpp`
- Grep `ADD_TOGGLE|#define ADD_TOGGLE` in `src`
- Glob `**/*BoolToggle*`
- Grep `horizon_fs|sky_fs|atmos_fog` in `src/noggit`
- Read `src/noggit/rendering/glsl/horizon_frag.glsl`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/BoolToggleProperty.hpp`
- Glob `**/*sky*`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Grep `restoreState|QSettings|_draw_fog|Draw fog` in `src/noggit/ui`
- Grep `atmos_fog` in `.`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_program|sky_vs|skies_fs|upload\(\)` in `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `atmos_fog|sky_vs|skies` in `resources`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/LightData.dbd`
- Grep `FogDensity|FogEnd` in `.`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Grep `\.Value\s*=|Columns\[` in `src`
- Glob `**/*TableReader*`
- Grep `row.Columns|column.Value` in `.`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/external/blizzard-database-library/src/readers/wdc3/WDC3RecordReader.cpp`
- Grep `Light\.csv|try_load|load_from_csv|ModernLightTables` in `src/noggit`
- WebSearch "The Maw LightData FogDensity 10 FogEnd 0 FogHeight 3960 LightParam"
- Glob `**/LightData.dbd`
- Grep `LightData` in `.`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/*.dbd`
- Grep `BUILD 9\.2\.7` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/7a05a8d2-eb64-4ab4-89ed-c98748884f60.txt`
- Grep `dbd|WoWDBDefs|LightData` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.h`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `fog_height_coeff|main_fog_coeff|sun_fog_enabled` in `src/noggit`

</details>

Height fog was thicker *above* FogHeight, so The Maw’s valley (below ~3960) got none. Density was also scaled too weakly, and atmosphere fog was tied to F12. I’ll invert the height fog, strengthen density, and apply LightData fog even when the classic distance toggle is off.

<details><summary>48 tool call(s)</summary>

- Read `src/noggit/Sky.h`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/ModernLightData.hpp`
- StrReplace `src/noggit/ModernLightDb2Loader.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.h`
- StrReplace `src/noggit/Sky.h`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- StrReplace `src/noggit/ModernLightDb2Loader.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/Sky.cpp`
- Grep `draw_fog \? atmosphere_sky_amount|sky_atmos_amount.*draw_fog` in `src`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Grep `/ 8000\.0` in `src`
- Grep `draw_fog \? atmosphere_sky_amount` in `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Grep `draw_fog` in `src/noggit/Sky.cpp`
- Grep `/ 8000` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `f_position.y - fogH|vary_position.y - fogH|world_pos.y - fogH|/ 8000` in `src/noggit/rendering/glsl`
- Shell `cmake --build build --target noggit --config Release`

</details>

The Maw’s fog was being evaluated on the wrong side of the height plane. LightData puts **FogHeight around 3960**, with the valley **below** that. The shader treated fog as thicker *above* that plane, so the whole scene got almost none. Density was also scaled too weakly (`/8000`), and that atmosphere path only ran when F12 classic fog was on.

What changed:

- Height fog is thicker **below** FogHeight, matching the client default.
- Density uses `/1000`, so FogDensity 10 actually fills the mid-ground.
- LightData density/height fog now applies on modern maps even if F12 is off. F12 still controls classic FogEnd distance fog.
- Sky and opaque skyboxes pick up the ochre atmosphere; additive god rays stay additive so they don’t turn into a solid fog quad.

Release `noggit.exe` is rebuilt. Distant ruins should wash into the tan haze, with only nearby ground staying readable. If a zone is now *too* soupy, we can ease the density scale.

---

## 🧑 User

the fog goes from the correct color to black then disables itself

### 🤖 Assistant

Fog fading to black then vanishing is likely the atmosphere blend interpolating toward a zeroed keyframe. I’ll trace that mix and the fog-color path.

<details><summary>17 tool call(s)</summary>

- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `_atmos_blending|mix_atmos|apply_atmos|_fog_density = 0|_end_fog_color|_fog_height_color` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `weight` in `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `animtime` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Grep `SKY_FOG_COLOR` in `src/noggit/Sky.h`
- Read `src/noggit/Sky.h`

</details>

---

## 🧑 User

<mcp_meta_tools>
You have access to MCP (Model Context Protocol) tools through `GetMcpTools` and `CallMcpTool`.

## MCP Tool Discovery and Invocation

Use `GetMcpTools` to discover tool schemas, then `CallMcpTool` to invoke them. Aim to minimize round-trips: ideally one `GetMcpTools` call followed by one `CallMcpTool` call.

If the user mentions, references, or links to a product or service that corresponds to an available MCP server, and the request likely depends on information from that service, proactively inspect that MCP server before answering. Do not wait for the user to explicitly ask you to use MCP. If you are unsure which server matches, use `GetMcpTools` with a pattern based on the service name.

`GetMcpTools` supports four modes:

1. `{"server":"<id>"}`: returns full input schemas and full descriptions for every tool on that server. Preferred when you know which server to use.
2. `{"server":"<id>","toolName":"<name>"}`: returns the full schema and full description for one tool.
3. `{"pattern":"<regex>"}`: searches tool and server names across all servers using RE2 syntax (no backreferences, lookahead, or lookbehind). Use when you're unsure which server has the tool you need.
4. No arguments: returns a catalog of all servers with tool names and short descriptions. Only use this if you have no idea which server or tool to look for — in most cases, prefer fetching by server or pattern instead.

Pattern-search and catalog results shorten long descriptions, marked by a trailing "... [truncated]"; server and single-tool lookups always return the complete description.

MANDATORY - Always call `GetMcpTools` to discover a tool's schema before invoking it with `CallMcpTool`. If you already know the server, go directly to it rather than listing the full catalog first.

If the available MCP tools do not fully support what the user asked you to do, complete the work you can with the current tool set. In your work summary, include what you were unable to do with MCP and why. Do not use browser automation to work around missing or unavailable MCP tools unless the user explicitly asks you to use the browser.

Available MCP servers:

<mcp_meta_tool_servers>
<mcp_meta_tool_server name="cursor-app-control" tools="move_agent_to_root, move_agent_to_cloned_root, create_project, rename_chat, cursor_dialog, open_resource, open_automation" serverUseInstructions="Controls the Cursor application itself (workspace root, projects, opening resources, automations, and local task drafts, user rules, chat title). See each tool description for usage." />
<mcp_meta_tool_server name="cursor-ide-browser" tools="browser_navigate, browser_snapshot, browser_click, browser_mouse_click_xy, browser_type, browser_fill, browser_select_option, browser_press_key, browser_scroll, browser_drag, browser_get_bounding_box, browser_highlight, browser_tabs, browser_cdp, browser_take_screenshot, browser_lock" serverUseInstructions="The cursor-ide-browser MCP server provides a Cursor-owned browser tab plus a raw Chrome DevTools Protocol command tool.

CORE WORKFLOW:
1. Start by understanding the user's goal and what success looks like on the page.
2. Use browser_tabs with action "list" to inspect open tabs and URLs before acting.
3. Use browser_navigate to create or navigate the target tab. Omit the position parameter for background automation so focus is preserved.
4. Use browser_lock before longer automation on an existing tab, then browser_lock with action "unlock" when finished.
5. Use browser_snapshot for accessibility context and browser_take_screenshot for visual verification.
6. Use browser_click, browser_type, browser_fill, browser_select_option, browser_press_key, browser_scroll, and browser_drag for page interactions.
7. Use browser_highlight and browser_get_bounding_box for visual grounding and coordinate diagnostics.
8. Use browser_cdp for page inspection, profiling, runtime evaluation, DOM/CSS queries, and performance data.

AVOID RABBIT HOLES:
1. Do not repeat the same failing action more than once without new evidence such as a fresh snapshot, a different ref, a changed page state, or a clear new hypothesis.
2. IMPORTANT: If four attempts fail or progress stalls, stop acting and report what you observed, what blocked progress, and the most likely next step.
3. Prefer gathering evidence over brute force. If the page is confusing, use browser_snapshot, browser_take_screenshot, or CDP inspection before trying more actions.
4. If you encounter a blocker such as login, passkey/manual user interaction, permissions, captchas, destructive confirmations, missing data, or an unexpected state, stop and report it instead of improvising repeated actions.
5. Do not get stuck in wait-action-wait loops. Every retry should be justified by something newly observed.

CRITICAL - Lock/unlock workflow:
1. browser_lock requires an existing browser tab - you CANNOT call browser_lock with action: "lock" before browser_navigate
2. Correct order: browser_navigate -> browser_lock({ action: "lock" }) -> (interactions) -> browser_lock({ action: "unlock" })
3. If a browser tab already exists (check with browser_tabs list), call browser_lock with action: "lock" FIRST before any interactions
4. Only call browser_lock with action: "unlock" when completely done with ALL browser operations for this turn

IMPORTANT - Waiting strategy:
When waiting for page changes, prefer short CDP polling loops with Runtime.evaluate, DOM queries, Page lifecycle signals, or browser_snapshot checks rather than a single long wait.

CDP USAGE:
- Use browser_cdp with a DevTools Protocol method and params object, for example Runtime.evaluate, DOM.getDocument, CSS.getComputedStyleForNode, Profiler.start/stop, Performance.getMetrics, Log.enable, and Network.enable.
- Do not use browser_cdp with CDP Input.* methods. They are denied because they are focus-sensitive in Electron webviews and can route input to Cursor UI instead of the browser page.
- Use browser_click, browser_type, browser_fill, browser_select_option, browser_press_key, browser_scroll, and browser_drag for clicks, typing, filling inputs, selecting options, keyboard actions, scrolling, and drag-and-drop.
- Use Runtime.evaluate for advanced DOM-scoped interactions that the dedicated browser tools do not cover.
- For profiling, call Profiler.enable, Profiler.start, reproduce the behavior, then Profiler.stop. The profile is saved to a file and returned as a log_file; read that file only when you need to inspect details.
- For JavaScript evaluation, prefer Runtime.evaluate with returnByValue when possible.
- Some browser-wide or sensitive CDP methods are denied, especially cookie, storage, permission, download, target-management, filesystem-backed file-input commands, system-level commands, and CDP navigation/history navigation commands.
- Large CDP responses are saved to files instead of being inlined. Prefer using the returned file path over immediately stuffing large payloads into context; read focused sections only when needed.

VISION:
- browser_take_screenshot attaches an image result that the model can inspect. CDP Page.captureScreenshot returns data inside JSON and should not replace browser_take_screenshot when visual verification is needed.

NOTES:
- browser_snapshot returns snapshot YAML and is the main source of truth for page structure.
- Refs are opaque handles tied to the latest browser_snapshot for that tab.
- Iframe content is not accessible - only elements outside iframes can be interacted with.
- When you stop to report a blocker, include the current page, the target you were trying to reach, the blocker you observed, and the best next action. If the blocker requires manual user interaction, ask the user to take over at that point rather than assuming it in advance." />
</mcp_meta_tool_servers>

## MCP Resource Access

You also have access to MCP resources via `FetchMcpResource`.
If a relevant server is marked as needing authentication, or if an MCP tool call fails with an authentication/authorization error, call `mcp_auth` for that server, then inspect that server again and retry the original request if appropriate. Do not call `mcp_auth` just because it is listed, and do not repeatedly call it if authentication did not fix the failure. Do not call `mcp_auth` in parallel; authenticate only one server at a time.
</mcp_meta_tools>

---

## 🧑 User

the fog goes from the correct color to black then disables itself

### 🤖 Assistant

Fog is easing toward overlapping lights that have unset (black) fog colors and zero density, so it darkens and then disappears. I’ll keep real fog colors and stop interpolating toward those empty values.

<details><summary>27 tool call(s)</summary>

- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.h`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- Grep `blend_light_data_fog|fog_density|_fog_height_density|atmos_state_near|mix_atmos_state` in `src/noggit/Sky.cpp`
- Grep `fogCol = mix|hCoeffSum|end_fog_color|fog_height` in `src/noggit/rendering/glsl`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/Sky.cpp`
- Grep `findSkyWeights|weight` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `AtmosState|_atmos_blending|k_atmos_tau` in `src/noggit/Sky.h`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `update_sky_colors|need_recalc|_force_update` in `src/noggit`
- Grep `mf_meta|fog_density_end_height|FogColor_FogOn` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`

</details>

Keeping the temporal ease from pulling density and height toward empty lights, and stopping the shaders from replacing height fog with a near-zero polynomial or mixing toward black.

<details><summary>13 tool call(s)</summary>

- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/Sky.cpp`
- Grep `length\(end_fog_color|dot\(hCol` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

The fog was blending toward overlapping lights that have **no fog data** (black color, density 0). Over about 1.6 seconds that looked like: correct ochre → black → gone.

That ease still ran after the first good frame whenever the camera moved a couple of yards, because the spatial mix treated “unset” as a real target.

**What changed**
- Lights with black / zero fog no longer pull color, density, or height fog toward nothing.
- The 1.6s crossfade keeps the current fog color instead of interpolating through black.
- Shaders no longer tint toward near-black end/height colors, and they keep the height-fog curve when the polynomial would evaluate to ~0.

Release build succeeded. Reload the map: the ochre haze should stay up instead of collapsing.
