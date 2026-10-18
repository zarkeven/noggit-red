# WMO terrain wrapping

- Cursor conversation `5e498347-b4df-49ea-aa91-9678ab1e4ec2`
- Last activity: 2026-08-20 19:50

---

## 🧑 User

let's add WMO terrain wrapping. let's look into wowlib and see how it works and then put together a plan to implement it.

### 🤖 Assistant

I'll start by checking wowlib for how WMO terrain wrapping is defined, then map that against Noggit's current WMO/terrain code so the plan matches the real layout.

<details><summary>4 tool call(s)</summary>

- Subagent (explore): Explore wowlib WMO wrapping — Explore C:\Users\donal\Desktop\wowlib thoroughly for WMO terrain wrapping. This is a World of Warcraft client data library. I need to understand: 1. What "WMO terrain wrapping" / "WMO wrapping" means in WoW (likely WMOs wrapping around terrain, or terrain wrapping around WMOs, or WMO groups wrapping…
- Subagent (explore): Explore Noggit WMO terrain — Explore C:\Users\donal\Desktop\noggit-red-upstream thoroughly for anything related to WMO terrain wrapping, WMO rendering vs terrain, WMO groups, terrain holes, WMO flags, and existing WMO/terrain interaction. Search for: - wrap, wrapping, terrain wrap - WMO group flags - holes in terrain related to…
- Glob `**/*.{md,h,hpp,cpp}`
- Grep `wrap` in `C:/Users/donal/Desktop/wowlib`

</details>

wowlib models this as WoD+ terrain cutting (`MOPL` + `can_cut_terrain`), not a named “wrap” feature. I’ll read those structs and Noggit’s WMO/terrain loaders next so the plan can plug into the real pipeline.

<details><summary>17 tool call(s)</summary>

- Grep `MOPL|can_cut_terrain|canCutTerrain|flags2|terrain_cut` in `.`
- Grep `MOPL|can_cut_terrain|terrain_cut|canCutTerrain` in `C:/Users/donal/Desktop/wowlib`
- Grep `wrap|wrapping|cut.?terrain|terrain cut` in `src/noggit`
- Read `TO_DO.md`
- Grep `WMO|wrap|MOPL|terrain` in `docs`
- WebSearch "wowdev WMO MOPL canCutTerrain terrain cutting planes"
- Grep `MOPL|canCutTerrain|cut.?terrain|wrap` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/3706971f-6aab-4037-b68c-8b9be5b6a8cf.txt`
- WebSearch ""WMO" "terrain wrapping" wow noggit"
- WebSearch "wow WMO MOPL terrain cutting planes client render stencil clip"
- Grep `wmo_group_header|unk2|unk3|flags2|MOGP` in `src/noggit/WMO.h`
- Grep `MOGP|MOPL|MOVT|MOVI|fourcc` in `src/noggit/WMO.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/3706971f-6aab-4037-b68c-8b9be5b6a8cf.txt`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/group/group.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/group/chunks/header.hpp`
- Read `src/noggit/WMO.h`
- Grep `MOPB|MDAL|MOLS|terrain_cut|C4Plane|convex` in `C:/Users/donal/Desktop/wowlib`
- SearchConversations {"query": "WMO terrain wrapping"}

</details>

There's an earlier chat about WMO terrain wrapping — I'll pull that so the plan matches the feature you already described.

<details><summary>9 tool call(s)</summary>

- Grep `terrain wrapping|MOPL|can_cut_terrain|wrap` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts`
- Glob `**/*`
- Glob `**/*`
- Grep `user_query|terrain wrapping|MOPL|wrap` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/0ed710d4-d92e-4592-8c6e-16daf12b169e`
- WebSearch "MOPL terrain_cutting_planes WMO github canCutTerrain clip terrain"
- Grep `shader.*16|DiffuseTerrain|SH_DIFFUSE|TwoLayerTerrain|ground_type|blend` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/common/types.hpp`
- Read `src/noggit/WMO.cpp`
- Grep `wmo_terrain_blend|terrain_cut|clip_distance|gl_ClipDistance` in `src`

</details>

#### ❓ Asked: WMO terrain wrapping — which behavior?
- wowlib does not name a “wrap” feature. The closest WMO→terrain systems are below. Noggit already has optional shader-16 albedo blend (`wmo_terrain_blend`). Which do you want this plan to cover? _(options: MOPL terrain cutting (WoD+): hide/clip ADT terrain inside WMO cut planes so ground does not poke through buildings, Improve the existing shader-16 terrain blend (seamless material wrap onto WMO), Both: load/apply MOPL cuts and keep/improve shader-16 blend)_

You want the full WMO terrain-wrap stack, not just one path. I’ll inventory wowlib group/root chunks against Noggit’s loader and how terrain is drawn so the plan covers parse, transform, and clip.

<details><summary>48 tool call(s)</summary>

- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/material.hpp`
- Grep `enum.*shader|SH_|MOMT|wmo_shader|shader ==` in `src/noggit`
- Read `src/noggit/WMO.cpp`
- Grep `transform|placement|euler` in `src/noggit`
- Grep `isHoleVertex|holes` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/group/group.hpp`
- Grep `sea_level|clip_plane|gl_ClipDistance|discard` in `src`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/WMOInstance.h`
- Grep `_transform_mat|recalcExtents|update_transform|euler` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/group/group.hpp`
- Grep `modern_features` in `src/noggit`
- Grep `struct plane|class plane|C4Plane|transform_plane` in `src`
- Read `src/noggit/SceneObject.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `Draw terrain|_mcnk_program|draw_terrain` in `src/noggit/rendering`
- Grep `mWMOInstance|wmos|WMOInstance` in `src/noggit`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `draw_group_bounds|force_box|debug.*wmo|WMO.*debug` in `src/noggit`
- Read `src/math/frustum.hpp`
- Grep `wmos|WMOInstance|_wmo` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `WMO.cpp|WMO.h` in `.`
- Read `src/noggit/wmo/WmoGroupLoader.cpp`
- Grep `terrain_vert|terrain_frag` in `.`
- Read `C:/Users/donal/Desktop/wowlib/docs/content/guide/wmo.md`
- Grep `mWMOInstances|wmos_by_uid|_wmos|std::map.*WMOInstance` in `src/noggit`
- Grep `mWMOInstances|_wmo_instances|wmos` in `src/noggit`
- Read `src/math/frustum.cpp`
- Grep `line_shader|drawLine|debug.*box|opengl::primitives` in `src/noggit`
- Read `src/noggit/wmo_liquid.hpp`
- Grep `std::(map|unordered_map).*WMOInstance|mWMOInstance|_wmo_store|wmos\[` in `src/noggit`
- Grep `WMOInstance` in `src/noggit`
- Read `src/noggit/World.h`
- Grep `split_group|unk3|unk2|flags2` in `src/noggit`
- Read `src/noggit/world_model_instances_storage.hpp`
- Grep `void uniform\(` in `src/opengl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_mcnk_program` in `src`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `WMOInstance.cpp|WMO.cpp` in `.`
- CallMcpTool {"server": "cursor-app-control", "toolName": "rename_chat", "description": "Rename chat to WMO terrain wrapping", "arguments": {"title": "WMO terrain wrapping"}…
- Grep `noggit/WMO` in `.`
- Read `CMakeLists.txt`
- Grep `file\(GLOB|WMO.cpp` in `.`
- Glob `**/CMakeLists.txt`
- Grep `GLOB|src/noggit` in `CMakeLists.txt`
- Read `CMakeLists.txt`

</details>

wowlib stores this as WoD+ **terrain cutting** (`MOPL` + `can_cut_terrain`); Noggit already has shader-16 albedo blend. I’ll plan the missing parse/transform/clip path and keep the existing blend as the visual seam.

#### 📋 Plan: WMO terrain wrapping

Port wowlib’s WoD+ WMO terrain-cut data (group flags2 + MOPL planes), transform those planes with each WMO instance, and clip ADT terrain at draw time so ground no longer pokes through wrapping WMOs. Keep the existing shader-8/16 material wrap; do not punch ADT holes or implement unrelated WMO chunks.

# WMO terrain wrapping

## What wowlib actually defines

wowlib has **no** feature named “terrain wrapping.” The WMO→terrain systems that make the client look seamless are:

1. **Geometric cut (missing in Noggit)** — WoD+ group flag `GroupFlags2::can_cut_terrain` (`0x1`) plus group chunk `MOPL`: up to 32 `C4Plane`s (`normal` + `distance`). wowlib only serializes this; there is **no** clip algorithm in the library.
2. **Material wrap (already in Noggit)** — MOMT shader 8 (`TwoLayerTerrain`, world-XZ UVs) and shader 16 (`DiffuseTerrain`, mix WMO albedo with a top-down terrain bake using MOCV2 alpha). Gated by `wmo_terrain_blend`.

Reference:

- [C:\Users\donal\Desktop\wowlib\src\wowlib\formats\wmo\group\chunks\header.hpp](C:\Users\donal\Desktop\wowlib\src\wowlib\formats\wmo\group\chunks\header.hpp) — `can_cut_terrain`
- [C:\Users\donal\Desktop\wowlib\src\wowlib\formats\wmo\group\group.hpp](C:\Users\donal\Desktop\wowlib\src\wowlib\formats\wmo\group\group.hpp) — `terrain_cut_planes` (`MOPL`)
- [C:\Users\donal\Desktop\wowlib\src\wowlib\formats\common\types.hpp](C:\Users\donal\Desktop\wowlib\src\wowlib\formats\common\types.hpp) — `C4Plane` (16 bytes)
- wowdev: `C4Plane terrain_cutting_planes[<=32]`; requires `MOGP.canCutTerrain`

Noggit today: [src/noggit/WMO.h](src/noggit/WMO.h) stores those header slots as `unk2, unk3`; [src/noggit/WMO.cpp](src/noggit/WMO.cpp) skips `MOPL` in `default:`. Terrain holes are a **separate** ADT/MCNK authoring mask and must stay independent.

```mermaid
flowchart LR
  GroupFile["WMO group file"] --> Flags2["flags2 can_cut_terrain"]
  GroupFile --> MOPL["MOPL C4Planes local Z-up"]
  MOPL --> Axis["Axis convert to Noggit Y-up"]
  Axis --> Inst["Instance transform MODF"]
  Inst --> WorldPlanes["World-space convex volumes"]
  WorldPlanes --> TerrainFS["terrain_frag discard inside volume"]
  Shader16["MOMT shader 16 + bake FBO"] --> WMOFS["wmo_frag albedo mix"]
```

## Scope

**In this work**

- Parse `flags2` / `MOPL` from group files (wowlib layout).
- Transform planes into Noggit world space per `WMOInstance`.
- Clip **drawn** ADT terrain (main pass + shader-16 bake FBO) inside those convex volumes.
- Settings toggle + debug draw of planes.
- Leave shader 8/16 as they are; they are the visual wrap half.

**Out of scope (other WMO substructure)**

- Do **not** implement leftover group chunks (MOLS/MOLP lights, MOPB, MPVR/MAVR volumes, MOQG ground types, etc.).
- Do **not** write ADT/MCNK holes from MOPL (the client cuts at runtime; punching holes would mutate map data).
- Do **not** author/export `MOPL`.
- Picking/height brushes still hit the hidden terrain so the editor can edit under a wrapping WMO.

## 1. Parse MOPL and flags2

In [src/noggit/WMO.h](src/noggit/WMO.h):

- Replace `int32_t unk2, unk3` with wowlib names: `uint32_t flags2` and the existing 9.2 split-group `int16` pair (still 0x44 bytes).
- Add `wmo_group_flags2` with `can_cut_terrain = 0x1` (other bits named, unused).
- Store `std::vector<glm::vec4> _terrain_cut_planes` on `WMOGroup` (xyz = Noggit-space normal, w = distance). Cap at 32.

In [src/noggit/WMO.cpp](src/noggit/WMO.cpp) group-chunk switch (today `default` seeks past unknown chunks):

- Handle `'MOPL'`: `size % 16 == 0`, read `C4Plane`, convert like `MOVT`: `(n.x, n.y, n.z)_blizzard → (n.x, n.z, -n.y)`. Keep `distance`. Equation: `dot(n, p) + d = 0`.
- Only keep planes when `flags2 & can_cut_terrain` (or when MOPL is present; flag is the opt-in).

`WmoGroupLoader.cpp` is a stub (`return false`); real loading stays in `WMO::load` / `WMOGroup::load`.

## 2. World-space volumes per instance

Add a small helper (globbed by CMake), e.g. [src/noggit/WmoTerrainCut.hpp](src/noggit/WmoTerrainCut.hpp) / `.cpp`:

- `transform_plane(local, instance_matrix)` using `world = transpose(inverse(M)) * vec4(n, d)` — `WMOInstance` already has `_transform_mat` / `_transform_mat_inverted` from [src/noggit/SceneObject.cpp](src/noggit/SceneObject.cpp).
- A volume = `{ planes[<=32], aabb }` from the group’s transformed `BoundingBoxMin/Max`.

Collect from `world_model_instances_storage::for_each_wmo_instance` for finished, loaded WMOs. Cap uploaded volumes (e.g. 16 volumes, 32 planes each) nearest the camera so the shader stays cheap.

Inside test (convex): all planes satisfy `dot(n, p) + d <= 0`. **First smoke-test on a retail wrapping WMO; if terrain disappears outside the building, flip the sign once** and keep that convention.

Invalidate/rebuild when a WMO moves (`updateTransformMatrix` / `recalcExtents`).

## 3. Clip terrain in the existing MCNK shaders

Do **not** use `gl_ClipDistance` (GL typically has 8; MOPL allows 32).

In [src/noggit/rendering/glsl/terrain_frag.glsl](src/noggit/rendering/glsl/terrain_frag.glsl), discard fragments whose `vary_position` is inside any uploaded volume. Bind from [src/noggit/rendering/WorldRender.cpp](src/noggit/rendering/WorldRender.cpp) on every `_mcnk_program` use:

- Main terrain draw (~line 1434)
- Shader-16 terrain-blend FBO bake (~line 1662) so wrap sampling matches the cut

Reuse existing `use_program::uniform(name, vector<vec4>)` in [src/opengl/shader.hpp](src/opengl/shader.hpp). Example uniforms:

- `int terrain_cut_enabled`
- `int terrain_cut_volume_count`
- `ivec2 terrain_cut_volume_range[16]` (start, count into the plane array)
- `vec4 terrain_cut_planes[256]`

Do not NaN vertices like MCNK holes: fragment discard keeps a **smooth plane cut** instead of an 8×8 stair-step.

Also bind on the terrain program’s first-use attrib bind (~line 649) so locations stay valid. Liquid/shadow-mask clipping is a follow-up if water still fills cut volumes.

## 4. Editor controls

- Setting `wmo_terrain_cut` (default **on** when `modern_features`, else off).
- Debug: `draw_wmo_terrain_cut_planes` — draw each world plane as a translucent quad/lines using [src/noggit/rendering/Primitives.cpp](src/noggit/rendering/Primitives.cpp) (same spirit as WMO selection AABB).
- Optional: one-line log when a group has MOPL (mirror `log_wmo_terrain_blend`).

Do not change ADT save paths.

## 5. Verify

- Build: `cmake --build build --target noggit --config Release`
- Load a modern map WMO that sets `can_cut_terrain` / has `MOPL` (typical Draenor+ buildings with terrain wrapping into foundations). Confirm:
  - Terrain no longer pokes through the WMO
  - Moving the WMO updates the cut
  - Toggle off restores uncut terrain
  - Shader-16 blend still works when `wmo_terrain_blend` is on
  - Classic maps without MOPL are unchanged


---

## 🧑 User

WMO terrain wrapping

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with parsing `flags2` and `MOPL` on WMO groups, then wire plane transforms, terrain clip, and the editor toggle.

<details><summary>67 tool call(s)</summary>

- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Grep `unk2|unk3|header\.flags` in `src`
- Read `src/opengl/shader.hpp`
- Read `src/noggit/rendering/Primitives.cpp`
- Grep `wmo_terrain_blend|_wmo_terrain_blend` in `src`
- Grep `WMOGroup::WMOGroup|resize_wmo_chunk|_terrain_cut` in `src/noggit/WMO.cpp`
- Read `src/noggit/SceneObject.hpp`
- Read `src/noggit/rendering/Primitives.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `get_model_instance_storage|model_instances_storage|_instance_storage` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `ADD_TOGGLE|_wmo_terrain_blend|debug_menu` in `src/noggit/MapView.cpp`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.h`
- Read `src/noggit/MapView.h`
- Grep `void main\(` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `noggit_modern_features_enabled` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMO.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/WMO.h`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `_line_render|Line::draw|_sphere_render|Primitives::Line` in `src/noggit/rendering/WorldRender.cpp`
- Grep `std::vector<WMOGroup> groups` in `src/noggit/WMO.h`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `uniform \(std::string const& name, std::vector<glm::vec4>` in `src/opengl/shader.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `_draw_occlusion_boxes|_draw_wmo_exterior|_draw_fog` in `src/noggit/MapView.h`
- Grep `uniform\(std::string const& name, std::vector<glm::vec4>` in `src/opengl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/ModernLightTables.hpp`
- Grep `has_drawable_mesh|finishedLoading` in `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/opengl/shader.cpp`
- Grep `finishedLoading|groups\[` in `src/noggit/WMO.cpp`
- Read `src/noggit/MapView.h`
- Grep `bool WMO::finishedLoading|void WMO::finishLoading` in `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `finishedLoading` in `src/noggit/AsyncObject.h`
- Grep `WMOInstance::finishedLoading` in `src/noggit`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/WMO.cpp`
- Grep `drawOcclusion|occlusion_boxes|_draw_occlusion` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/math/bounding_box.hpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/math/bounding_box.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `MapView::MapView|_settings->value` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `use_program mcnk_shader|_mcnk_program` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `mcnk|draw_terrain` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `ModernLightTables|#include` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `ubo_targets|enum.*ubo` in `src/opengl`
- Read `src/opengl/types.hpp`

</details>

I have the load path and draw hooks. Next I’ll add `flags2`/`MOPL` parsing and the world-space cut helper.

<details><summary>85 tool call(s)</summary>

- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- Write `src/noggit/WmoTerrainCut.hpp`
- Write `src/noggit/WmoTerrainCut.cpp`
- Grep `loading_failed` in `src/noggit/AsyncObject.h`
- Grep `is_hidden` in `src/noggit/WMO.h`
- Read `src/noggit/World.h`
- StrReplace `src/noggit/WmoTerrainCut.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `Draw WMOs|draw_wmo &&` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `glm::mat4x4 const mvp|auto mvp|const mvp` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `want_terrain_cut|draw_terrain_cut_debug|bind_terrain_cut` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `bool modern_features` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Grep `void set\(|class BoolToggleProperty` in `src/noggit`
- Glob `**/*BoolToggle*`
- Read `src/noggit/BoolToggleProperty.hpp`
- Grep `_wmo_terrain_cut\.set|\.set\(` in `src/noggit`
- Grep `BoolToggleProperty::` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Grep `on_settings|reload.*settings|loadSettings|readSettings` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `_wmo_terrain_blend = _settings` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `onSettingsSaved|settingsChanged|read_settings|apply_settings` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Grep `onSettingsSave|save_settings|readSettings|on_settings_saved|SettingsSaved` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `LogDebug` in `src/noggit/WMO.cpp`
- Read `src/noggit/Log.h`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `header\.unk2|header\.unk3` in `src/noggit/WMO.cpp`
- Grep `unk2|unk3` in `src`
- Read `src/noggit/WMO.cpp`
- Grep `groups\[.*\]\.load|group.load` in `src/noggit/WMO.cpp`
- Grep `function\(collect_files` in `cmake`
- Read `cmake/cmake_function.cmake`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/opengl/shader.hpp`
- Read `src/noggit/rendering/WMOGroupRender.hpp`
- StrReplace `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Shell `cmake --build build --target noggit --config Release`

</details>

The new source didn’t get linked. I’ll confirm it’s in the project and rebuild.

<details><summary>11 tool call(s)</summary>

- Grep `WmoTerrainCut` in `build`
- Grep `noggit_root_sources` in `CMakeLists.txt`
- Read `CMakeLists.txt`
- Grep `WmoTerrainCut` in `build/noggit.vcxproj`
- Grep `WmoTerrainCut` in `build/noggit.vcxproj.filters`
- Glob `**/noggit.vcxproj`
- Grep `WMO.cpp` in `build`
- Shell `Select-String -Path "build\noggit.vcxproj" -Pattern "WmoTerrainCut|WMO.cpp" | Select-Object -First 20`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/b9a8f093-ca03-492a-b2dd-b94c86f2f986.txt`
- Grep `noggit.vcxproj ->|error LNK|WmoTerrainCut.cpp` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/b9a8f093-ca03-492a-b2dd-b94c86f2f986.txt`

</details>

WMO terrain wrapping is in. wowlib’s WoD+ **MOPL terrain cut** is parsed and applied at draw time so ADT ground no longer pokes through wrapping WMOs. Shader 8/16 material wrap is unchanged.

**Data.** Group `MOGP` now uses wowlib `flags2` (`can_cut_terrain`) instead of `unk2`/`unk3`. `MOPL` planes are loaded (max 32), converted like `MOVT` vertices to Noggit Y-up, and stored on the group.

**Runtime clip.** Instance transforms turn those planes into world-space convex volumes (up to 16 nearby volumes, 128 planes). The terrain fragment shader discards fragments inside any volume. The same uniforms are bound on the main terrain pass and the shader-16 blend FBO. ADT holes are not written; picking still hits the hidden terrain.

**Editor.**
- **View → WMO terrain cut** — on by default when `modern_features` is set (`wmo_terrain_cut` in settings)
- **View → Debug → WMO terrain cut planes** — cyan quads + orange normals
- **View → Debug → Flip WMO terrain cut planes** — invert inside/outside if a wrapping WMO cuts the wrong side
- Optional log: `log_wmo_terrain_cut=true` in settings

Release `noggit` built successfully. On a Draenor+ wrapping WMO, terrain should clip to the foundation; if the cut is inverted, use the flip toggle.
