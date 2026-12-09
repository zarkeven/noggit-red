# let's implement WoW's LOD system into noggit. we can see if wowlib has any data …

- Cursor conversation `30f058ca-badb-43b0-ae04-8d95926b00c6`
- Last activity: 2026-09-22 01:03

---

## 🧑 User

let's implement WoW's LOD system into noggit. we can see if wowlib has any data on that and if not let's learn how it does elsewhere

### 🤖 Assistant

I'll research wowlib and Noggit's current terrain/object handling first so we can plan a real WoW LOD implementation rather than guess at the format.

<details><summary>5 tool call(s)</summary>

- Subagent (explore): Explore wowlib LOD formats — Explore the wowlib repository at C:\Users\donal\Desktop\wowlib thoroughly for ANYTHING related to WoW LOD (Level of Detail) systems. Search for: - LOD, lod, WDL, horizon, distant, low-detail, MLDB, MLMX, MLDX, MLMD, MWMO, MMDX, MODF, MHDR flags related to LOD - _lod.adt, lod ADT files, split ADT lod…
- Subagent (explore): Explore Noggit LOD handling — Explore the Noggit repository at C:\Users\donal\Desktop\noggit-red-upstream thoroughly for existing LOD / distant terrain / WDL / horizon / low-detail rendering. Search for: - LOD, lod, WDL, map_horizon, horizon, distant, _lod - WDL loading/saving - MARE, MAHO, MAOI, MAOH chunks - Split ADT writer, …
- Glob `**/*wdl*`
- Glob `**/*lod*`
- Grep `LOD|lod\.adt|WDL|MARE|MAHO` in `C:/Users/donal/Desktop/wowlib`

</details>

wowlib covers WDL and flags well, but `_lod.adt` is still a raw blob. I’ll pull those format notes and Noggit’s current horizon/split-ADT paths so we can pick a realistic first slice.

<details><summary>33 tool call(s)</summary>

- Read `C:/Users/donal/Desktop/wowlib/.claude/context/adt-architecture.md`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/adt.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdl/chunks/objects.hpp`
- Grep `lod\.adt|_lod|obj1|MLHD|MLVH|load_lod` in `.`
- Glob `**/*lod*`
- Grep `_lod\.adt|MLHD|MLVH|MLLL|MLND` in `C:/Users/donal/Desktop/wowlib`
- WebSearch "wowdev wiki ADT _lod.adt MLHD MLVH MLND MLLL Legion LOD"
- WebSearch "wowdev wiki WDL MLDD MLMD LOD objects Legion"
- Read `src/noggit/map_horizon.h`
- Read `src/noggit/adt/SplitAdtWriter.hpp`
- Grep `WDL|_lod|horizon|LOD` in `docs`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdl/wdl.hpp`
- WebFetch https://wowdev.wiki/ADTLodImplementation
- Grep `MLHD|MLVH|MLND|MLLL|MLVI|MLSI|MLLD|MLLN|MLLI|MLLV` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/6a16a84a-e7c1-48b8-9c1a-1f0df677e2be.txt`
- Grep `LodAdt|MLHD|struct.*MLND|mapAreaLow` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_horizon.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/6a16a84a-e7c1-48b8-9c1a-1f0df677e2be.txt`
- Grep `FLAG_UNK_0X0100|0x100|load_lod|mphd` in `src`
- WebSearch "github wow _lod.adt MLHD MLVH MLND parser rust wow-adt LodAdt"
- Grep `LOD_MAPTEXTURES|maptexture|_lod` in `src/noggit`
- Read `src/noggit/adt/AdtCommon.hpp`
- Grep `hasAGlobalWMO|draw_fog` in `src/noggit`
- Read `src/noggit/map_horizon.cpp`
- Grep `FLAG_UNK_0X0100|0x0100|mphd_flags|MPHD` in `src/noggit`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Grep `map_texture|lod_adt|FileDataID` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats`
- Read `src/noggit/rendering/glsl/horizon_frag.glsl`
- Read `src/noggit/MapHeaders.h`
- Read `src/noggit/MapHeaders.h`
- Grep `MAID|lod_adt|obj1FileDataID|maptextures` in `src`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdt/root/chunks/header.hpp`

</details>

#### ❓ Asked: LOD system scope
- WoW’s LOD stack is several systems (WDL heightfield, Legion `_lod.adt` quadtree terrain, `_obj1`/WDL distant objects, maptextures, WMO/M2 mesh LOD). wowlib fully models WDL + WDT flags, but `_lod.adt` is still a raw blob. Noggit already has a broken/limited WDL horizon and preserve-only `_lod`/`_obj1` files.

What should v1 deliver first? _(options: Editor viewport: load and draw existing client `_lod.adt` + WDL so distant terrain looks like the game (no generator yet), Client files: generate `_lod.adt` (and WDL) on save so custom maps work in-game (viewport can stay simple), Both, in that order: render existing LOD first, then add generation on save, Both, in that order: generate `_lod.adt`/WDL on save first, then improve the editor viewport)_

You want render-existing first, then generate on save. I’ll pin down the load/render and write hooks so the plan can slot `_lod.adt` into those paths.

<details><summary>23 tool call(s)</summary>

- Read `src/noggit/map_horizon.cpp`
- Grep `void map_horizon::update_horizon_tile|getWdlheight` in `src/noggit`
- Grep `enterTile|_loading_radius|loadTile` in `src/noggit`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Grep `struct MAID|MapFileDataIDs|maid` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/map_horizon.cpp`
- Grep `SplitAdtWriter|map_horizon|AdtTileReader` in `.`
- Read `src/noggit/adt/AdtTileReader.hpp`
- Grep `save_split_tile|save_wdl` in `src/noggit`
- Read `src/noggit/rendering/TileRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdl/chunks/tiles.hpp`
- Read `src/noggit/map_index.cpp`
- Grep `map_horizon.cpp|SplitAdtWriter.cpp` in `.`
- Grep `draw_horizon|draw_terrain|NoggitRenderSettings` in `src/noggit`
- Read `src/noggit/ui/Help.cpp`
- Grep `draw_fog|horizon` in `src/noggit/ui`
- Grep `noggit.*\.cpp|GLOB.*src` in `CMakeLists.txt`
- Read `src/noggit/map_index.hpp`
- Read `C:/Users/donal/Desktop/wowlib/docs/content/guide/maps.md`
- Read `src/noggit/map_horizon.cpp`
- Grep `horizon_vert|horizon_frag` in `src/noggit`
- Read `src/noggit/rendering/glsl/horizon_vert.glsl`

</details>

#### 📋 Plan: WoW LOD System

Add the client’s Legion+ terrain LOD stack to Noggit: first load and draw existing `_lod.adt` (with WDL as the far fallback), then generate those files on save so custom maps work in-game. Distant objects (`_obj1` / WDL MLDD) come after terrain.

# WoW LOD system in Noggit

WoW does not have one LOD format. The client stacks several, and wowlib only models some of them.

```mermaid
flowchart TB
  cam[Camera]
  adt["Full ADTs in loading_radius"]
  lod["Legion _lod.adt quadtree mesh"]
  wdl["WDL 17x17 heightfield"]
  obj["Later: _obj1 and WDL MLDD/MLMD"]
  cam --> adt
  cam --> lod
  cam --> wdl
  cam --> obj
```

**wowlib (oracle):** WDL is complete (MARE/MAHO/MAOE + Legion object chunks). WDT has `load_lod_adt = 0x100` and MAID `lod_adt`. `_lod.adt` is still a **raw blob** — planned `lod.hpp` was never written. Runtime distances are not in wowlib.

**Noggit today:** WDL heights load/save; horizon draw is gated on fog, limited to ±2 tiles, and skips any cell inside `view_distance` (default 10000 yards), so it almost never appears. `_lod.adt` / `_obj1` are **preserve-only**. TileRender’s `lod_level` is just a coarser index buffer on **loaded** ADTs, not client LOD.

**Out of this work:** WMO group LOD / M2 `.skin` switching, `_occ.wdt` (MAOI/MAOH), undocumented MLDB/MLDF/MLMB, liquid LOD inside `_lod.adt` (MLLD/MLLN/…).

## Distance bands (editor)

- **0 … `loading_radius`:** existing full ADTs (unchanged).
- **Beyond loaded ADTs, within far clip:** `_lod.adt` if present.
- **Beyond that / no `_lod.adt`:** WDL mesh (fixed so it actually draws).

Do not draw WDL or `_lod.adt` on top of a loaded full ADT.

## Phase 1 — Read and draw existing LOD

### 1. Port `_lod.adt` structs and a reader

wowdev ([ADT/v18](https://wowdev.wiki/ADT/v18), [ADTLodImplementation](https://wowdev.wiki/ADTLodImplementation)) is the source; wowlib has no structs. Add `[src/noggit/adt/LodAdt.hpp](src/noggit/adt/LodAdt.hpp)` / `.cpp` next to `[SplitAdtWriter](src/noggit/adt/SplitAdtWriter.cpp)`:

- File order (wowlib survey): `MVER MLHD MLVH MLLL MLND MLVI MLSI MLLD MLLN MLLI MLLV`
- **Must parse for mesh:** `MLHD` (bounds), `MLVH` (float heights: 129×129 corners + 128×128 centers + extra skirt verts), `MLVI` (uint16 triangle indices), `MLLL` (lod bands 32/16/8/4/2 → MLVI ranges), `MLND` (quadtree nodes: MLVI range + 4 child indices), `MLSI` (skirt vertex indices)
- **Preserve opaque** on round-trip: liquid chunks (MLLD/MLLN/MLLI/MLLV)

**First implementation step:** dump one real client `_lod.adt` (from the open project/CASC) and assert sizes: `MLVH` length vs `129*129+128*128+MLSI`, `MLND` child topology, `MLLL` band count. Match vertex construction from wowdev (`step = TILESIZE/128`) into Noggit world space the same way WDL already does (`xbase + i * step`, height as Y, `zbase + j * step`) in `[map_horizon.cpp](src/noggit/map_horizon.cpp)`.

### 2. Stream and render LOD tiles

Lightweight cache on `MapIndex` (not `MapTile`): load `World\Maps\{map}\{map}_{x}_{y}_lod.adt` for tiles that exist, are not fully loaded, and are inside a LOD radius derived from view distance.

New `[src/noggit/rendering/LodAdtRender.cpp](src/noggit/rendering/LodAdtRender.cpp)`:

- VBO from `MLVH` (plus skirt copies dropped 32 yards, per wowdev)
- Each frame (or when the camera tile changes): walk `MLND` by camera distance, copy `MLVI` ranges into an IBO; add `MLLL.mapAreaLow_*` skirt/thickness indices
- Albedo: bind existing baked maptextures (`textures/maptextures/…`, already produced by MinimapTool `LOD_MAPTEXTURES`) when present; otherwise a simple lit/height-tinted terrain shader
- Draw from `[WorldRender.cpp](src/noggit/rendering/WorldRender.cpp)` with terrain, **not** behind the fog toggle

Add a View menu toggle (default on) so LOD can be hidden while editing.

### 3. Fix WDL as the far fallback

In `[map_horizon.cpp](src/noggit/map_horizon.cpp)` `render::draw`:

- Drop the ±2-tile window and the `view_distance` skip that hides everything
- Frustum-cull tiles; skip tiles that already have a loaded ADT or a drawn `_lod.adt`
- Draw when `draw_terrain` is on (fog optional for coloring, not a hard gate)

Keep WDL as low-res silhouettes past `_lod.adt`, matching the client’s MapAreaLow role.

## Phase 2 — Generate on save

### 4. Build `_lod.adt` from a loaded `MapTile`

Replace `preserve_split_sibling(..., "_lod")` in `[SplitAdtWriter.cpp](src/noggit/adt/SplitAdtWriter.cpp)` with a writer:

- **Heights:** stitch the tile’s 16×16 MCNK 9×9 (+ inner 8×8) into the 129×129 + 128×128 `MLVH` grid (shared edges). Heights are **absolute** (wowdev: do not add MCNK z-offset).
- **Holes:** omit triangles that fall in hole masks (same 8×8 / 4×4 rules as terrain).
- **Quadtree + indices:** emit `MLND`/`MLVI`/`MLLL` for bands 32, 16, 8, 4, 2 (coarser = larger node). Validate against the Phase 1 dump so node layout matches what the client walks — do not invent a different tree shape.
- **Skirts:** `MLSI` copies of the 129×129 edge verts.
- Liquids: omit on first generator pass (empty/absent chunks); client still shows terrain LOD.

Also set WDT `MPHD` bits wowlib documents: `load_lod_adt (0x100)` and `unk_0x8000` (required for `_lod.adt` / distant textures). Rename `FLAG_UNK_0X0100` in `[MapHeaders.h](src/noggit/MapHeaders.h)`.

### 5. Modern WDL write (still height-first)

`[map_horizon::save_wdl](src/noggit/map_horizon.cpp)` currently writes empty `MWMO`/`MWID`/`MODF` (wrong for Legion+). For modern projects:

- Keep `MVER` + `MAOF` + per-tile `MARE`/`MAHO`
- Do not emit empty pre-Legion object chunks
- Optionally emit `MAOE` ocean masks later from MH2O ocean coverage

Object lists (`MLDD`/`MLMD`) wait for Phase 3.

Dirty-tile save should still `update_horizon_tile` (already does) and regenerate that tile’s `_lod.adt`. Full Ctrl+S regenerates WDL as today.

## Phase 3 — Distant objects (after terrain)

Not in the first implementation slice, but this is the rest of “WoW LOD”:

- `_obj1.adt`: `MLDD`/`MLDX`/`MLMD`/`MLMX` (wowlib already has `LodMapObjDef` / `LodExtent` / `SMDoodadDef` in WDL headers — port those layouts)
- Same placements into the map WDL
- Filter by size/radius (client sorts MLMD largest-first)
- Viewport: draw those M2/WMO instances beyond loaded ADTs

## Key files

| Area | Files |
|------|--------|
| Format | new `src/noggit/adt/LodAdt.hpp/.cpp`; wowdev structs; wowlib WDL as height/object reference only |
| Viewport | new `LodAdtRender` + glsl; `[WorldRender.cpp](src/noggit/rendering/WorldRender.cpp)`; `[map_horizon.cpp](src/noggit/map_horizon.cpp)` |
| Save | `[SplitAdtWriter.cpp](src/noggit/adt/SplitAdtWriter.cpp)`; `[map_horizon.cpp](src/noggit/map_horizon.cpp)` `save_wdl`; `[map_index.cpp](src/noggit/map_index.cpp)` MPHD flags |
| Docs | short note in `[docs/sl_927_client_data.md](docs/sl_927_client_data.md)` |

CMake already globs `src/noggit/**/*.cpp`, so new files are picked up automatically.


---

## 🧑 User

WoW LOD system in Noggit

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start by inspecting a real `_lod.adt` and porting the reader, then wire viewport streaming, WDL fallback, and save-time generation.

<details><summary>117 tool call(s)</summary>

- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/chunks/object.hpp`
- Grep `client_uses_modern|modern_features` in `src`
- Read `src/noggit/adt/AdtCommon.cpp`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `getHeightmap|mVertices|_heights` in `src/noggit`
- Read `src/noggit/application/Configuration/NoggitApplicationConfiguration.hpp`
- Glob `**/*noggit*.json`
- Grep `ADD_TOGGLE|_draw_fog|_draw_terrain` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Grep `indexNoLoD|indexLoD|getHeightmap` in `src/noggit/MapChunk.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `noggit_shaders|string_view.*glsl|terrain_vert` in `src/noggit`
- Glob `**/*.ini`
- Read `src/noggit/MapView.h`
- Grep `noggit/rendering/glsl|string_view.*vert\.glsl|OpenGL::shader::src_from` in `src`
- Read `src/noggit/MapChunk.cpp`
- Grep `int MapChunk::indexNoLoD|int MapChunk::indexLoD` in `src/noggit/MapChunk.cpp`
- Read `resources/resources.qrc`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `_draw_terrain|_draw_fog` in `src/noggit/MapView.h`
- Read `src/noggit/rendering/PointLightSphereBatch.hpp`
- Grep `src_from_qrc` in `src`
- Read `src/noggit/TextureManager.h`
- Read `docs/sl_927_client_data.md`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `WorldRenderParams renderParams|_draw_terrain.get` in `src/noggit/MapView.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/rendering/PointLightSphereBatch.cpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Grep `tileLoaded|hasFinishedLoading` in `src/noggit`
- Read `src/math/frustum.hpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/World.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `maptextures/` in `src`
- Read `src/noggit/TextureManager.h`
- Read `src/noggit/TileIndex.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `scoped_blp_texture_reference` in `src`
- Read `src/noggit/TextureManager.h`
- Grep `void SetChunkHeader|SetChunkHeader` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `void WorldRender::unload|_horizon_render` in `src/noggit/World.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/World.cpp`
- Grep `void WorldRender::unload` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ModernLightTables.hpp`
- Grep `getHoleMask|_holes_high_res|header_flags` in `src/noggit/MapChunk.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/scoped_blp_texture_reference.hpp`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `struct LightingUniformBlock` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `_draw_lod|_draw_horizon` in `src/noggit/MapView.h`
- Read `src/opengl/scoped.hpp`
- Read `src/noggit/rendering/BaseRender.hpp`
- Grep `NoggitRenderContext _context|_context` in `src/noggit/World.h`
- Read `src/noggit/ContextObject.hpp`
- Read `src/opengl/types.hpp`
- Grep `'MVER'|'MHDR'|fourcc` in `src/noggit/adt`
- Read `src/noggit/Misc.h`
- Grep `renderer\(\)` in `src/noggit/World.h`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/noggit/MapChunk.h`
- Grep `MapChunk::getHoleMask` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/rendering/glsl/sphere_vert.glsl`
- Grep `bool exists\(` in `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/MapView.h`
- Grep `hasTile` in `src/noggit/map_index.hpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/util/sExtendableArray.hpp`
- Read `src/noggit/rendering/glsl/horizon_vert.glsl`
- Grep `FLAG_UNK_0X0100|FLAG_UNK_0x0100` in `.`
- Grep `std::string basename` in `src/noggit/World.h`
- Read `src/noggit/World.h`
- Grep `bool MapIndex::hasTile` in `src/noggit/map_index.cpp`
- Read `src/noggit/adt/AdtTileReader.hpp`
- Grep `read_archive_file` in `src/external/blizzard-archive-library`
- Read `src/noggit/rendering/glsl/sphere_frag.glsl`
- Grep `ADD_TOGGLE_NS \(view_menu, \"Flight Bounds\"` in `src/noggit/MapView.cpp`
- Grep `bool read_archive_file` in `src/noggit/adt`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/TileIndex.hpp`
- Grep `TileIndex::TileIndex|TileIndex::is_valid` in `src/noggit`
- Read `src/noggit/TileIndex.cpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Grep `render_holes_mask|holesHighRes` in `src/noggit/MapChunk.h`
- Read `src/noggit/World.h`
- Read `src/noggit/MapView.cpp`
- Read `src/opengl/shader.hpp`
- Grep `MapChunk\* MapTile::getChunk` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.h`
- Shell `if (Test-Path "D:\WoWBuildArchive\9.x") { Get-ChildItem "D:\WoWBuildArchive\9.x" -Directory | Select-Object -First 5 Name } else { Write-Output "no archive" }; Get-ChildItem "C:\Users\donal\Desktop" -…`
- Grep `update_horizon_tile` in `src/noggit`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `NoggitRenderContext _context` in `src/noggit/World.h`
- Read `src/noggit/World.h`
- Grep `struct deferred_upload_vertex_arrays|class deferred_upload_vertex_arrays` in `src/opengl`
- Read `src/opengl/scoped.hpp`

</details>

I have the format and hook points. Next I’ll add the `_lod.adt` reader/writer, then wire rendering, WDL fallback, and save.

<details><summary>6 tool call(s)</summary>

- Read `src/noggit/adt/AdtCommon.hpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Grep `layout\(std140\).*lighting|uniform lighting` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/adt/AdtCommon.hpp`

</details>

Writing the format layer and renderer next, then wiring them into save and the viewport.

<details><summary>84 tool call(s)</summary>

- Write `src/noggit/adt/LodAdt.hpp`
- Write `src/noggit/rendering/glsl/lod_adt_vert.glsl`
- Write `src/noggit/rendering/glsl/lod_adt_frag.glsl`
- Write `src/noggit/adt/LodAdt.cpp`
- Grep `_file_key|filename\(\)|file_key` in `src/noggit/MapTile.h`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/adt/LodAdt.hpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- Write `src/noggit/rendering/LodAdtRender.hpp`
- Read `src/noggit/World.h`
- Write `src/noggit/rendering/LodAdtRender.cpp`
- Grep `void uniform\(std::string const& name, glm::vec2` in `src/opengl/shader.hpp`
- Read `src/opengl/shader.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/lod_adt_vert.glsl`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/map_index.hpp`
- StrReplace `src/noggit/rendering/LodAdtRender.cpp`
- StrReplace `src/noggit/rendering/LodAdtRender.cpp`
- StrReplace `resources/resources.qrc`
- StrReplace `src/noggit/MapHeaders.h`
- StrReplace `src/noggit/map_horizon.h`
- StrReplace `src/noggit/map_horizon.h`
- StrReplace `src/noggit/map_horizon.h`
- StrReplace `src/noggit/map_horizon.h`
- StrReplace `src/noggit/map_horizon.h`
- StrReplace `src/noggit/map_horizon.h`
- Read `src/noggit/map_horizon.h`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `void WorldRender::invalidateRealtimeShadows` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `math::frustum frustum` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `frustum` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/map_index.cpp`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `FLAG_SHADING` in `src/noggit`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/map_index.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Grep `horizon_render->draw|_horizon_render->draw` in `src`
- Grep `FLAG_UNK_0X0100` in `src`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `docs/sl_927_client_data.md`
- Read `src/noggit/MapView.h`
- Grep `WorldRenderParams` in `src`
- Read `src/noggit/MapView.cpp`
- Grep `alloff_terrain|_draw_terrain.set` in `src/noggit/MapView.cpp`
- Read `src/noggit/Misc.h`

</details>

---

## 🧑 User

WoW LOD system in Noggit

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

<details><summary>13 tool call(s)</summary>

- StrReplace `src/noggit/rendering/LodAdtRender.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/tools/PresetEditor/ModelView.cpp`
- Grep `WorldRender\* World::renderer` in `src/noggit`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/World.h`
- Grep `FLAG_UNK_0X0100|FLAG_LOAD_LOD_ADT|FLAG_LOD_ADT_RENDER` in `.`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/rendering/LodAdtRender.hpp`
- Read `src/noggit/adt/LodAdt.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`

</details>

### 🤖 Assistant

I'll verify the LOD files against the plan and finish any remaining wiring before compiling.

<details><summary>125 tool call(s)</summary>

- Read `src/noggit/adt/LodAdt.cpp`
- Read `src/noggit/rendering/LodAdtRender.cpp`
- Grep `_lod|write_lod_adt|preserve_split_sibling|draw_lod_adt|FLAG_LOAD_LOD|modern_wdl|take_gpu_dirty|draw_…` in `src`
- Grep `save_wdl|MWMO|MARE|modern` in `src/noggit/map_horizon.cpp`
- Grep `_lod\.adt|LOD|load_lod_adt` in `docs/sl_927_client_data.md`
- Grep `case 'MVER'|fourcc == 'MLHD'|MPHD` in `src/noggit`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_horizon.cpp`
- Grep `void map_horizon::render::draw|tileLoaded|_lod_adt|view_distance|fog` in `src/noggit/map_horizon.cpp`
- Grep `loadingRadius` in `src/noggit`
- Grep `lod_adt` in `resources`
- Grep `src_from_qrc` in `src/noggit`
- Grep `lod_adt|liquid_frag|terrain_frag` in `resources/resources.qrc`
- Glob `**/lod_adt*`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_horizon.h`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `src_from_qrc` in `src`
- Grep `bind_uniform_block\(\"lighting\"` in `src/noggit`
- Read `src/noggit/MapHeaders.h`
- Glob `**/lod_adt*.glsl`
- Grep `take_gpu_dirty|invalidateLodTile|_draw_lod_adt|_lod_adt_renderer` in `src/noggit`
- Grep `render_holes_mask|indexNoLoD|indexLoD` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `_draw_lod_adt|draw_lod_adt` in `src/noggit/MapView.h`
- Read `src/opengl/shader.hpp`
- Grep `load_lod_adt|0x8000|lod_adt` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/rendering/glsl/lod_adt_vert.glsl`
- Read `src/noggit/rendering/glsl/lod_adt_frag.glsl`
- Grep `invalidateLodTile` in `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/adt/AdtCommon.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `take_gpu_dirty` in `src/noggit/map_horizon.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdt/root/chunks/header.hpp`
- Grep `getHeightmap` in `src/noggit/MapChunk.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/scoped_blp_texture_reference.hpp`
- Grep `MLHD|MLVH|MLND|MLLL|MLSI` in `C:/Users/donal/Desktop/wowlib`
- WebFetch https://wowdev.wiki/ADTLodImplementation
- Grep `clientPath|wowPath|ClientData` in `src/noggit/application`
- Glob `**/*.json`
- Grep `header_flags|_holes_high_res|\bholes\b` in `src/noggit/MapChunk.h`
- Grep `ubo_targets` in `src`
- WebFetch https://wowdev.wiki/ADT/v18
- Glob `**/lod.hpp`
- Read `C:/Users/donal/Desktop/wowlib/.claude/context/adt-architecture.md`
- Grep `SetChunkHeader` in `src/noggit/map_horizon.cpp`
- Read `src/noggit/Misc.h`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `void SetChunkHeader|SetChunkHeader\(` in `src`
- Grep `MLHD|MLVH|MLLL|MLND|MLVI|MLSI|MLLD` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/c403879b-c4ae-48c9-8bce-cc21a9f757b2.txt`
- Read `src/opengl/types.hpp`
- Grep `#include.*Misc` in `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `SetChunkHeader` in `src/noggit/MapHeaders.h`
- Grep `ADD_TOGGLE_NS` in `src/noggit`
- Read `src/noggit/map_horizon.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/c403879b-c4ae-48c9-8bce-cc21a9f757b2.txt`
- Read `src/noggit/map_index.cpp`
- Grep `save_wdl|write.*wdl|saveWdl` in `src`
- Grep `#define ADD_TOGGLE` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `read_archive_file` in `src/noggit/adt`
- Read `src/noggit/adt/AdtCommon.hpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/c403879b-c4ae-48c9-8bce-cc21a9f757b2.txt`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/adt/AdtCommon.cpp`
- Grep `Terrain LOD|draw_lod|horizon` in `src/noggit/ui/Help.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `_context` in `src/noggit/World.h`
- Grep `noggit/\*\*/\*\.cpp|GLOB_RECURSE` in `CMakeLists.txt`
- Read `docs/sl_927_client_data.md`
- Grep `LOD_MAPTEXTURES|maptextures` in `src`
- Grep `file\(GLOB` in `CMakeLists.txt`
- Grep `void attrib\(` in `src/opengl`
- Read `src/opengl/shader.hpp`
- Grep `create_empty_wdl` in `.`
- Glob `**/*noggit*`
- Grep `wow_path|clientPath|gamePath|ClientPath` in `src/noggit/application`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `GLOB_RECURSE|src/noggit` in `.`
- Read `CMakeLists.txt`
- Grep `noggit.*SOURCES|add_executable\(noggit` in `.`
- Read `src/noggit/application/Configuration/NoggitApplicationConfiguration.hpp`
- Grep `ClientPath|wowPath|game_path|client_path|WoWPath` in `src/noggit/ui/windows/settingsPanel`
- Read `cmake/cmake_function.cmake`
- Read `CMakeLists.txt`
- Grep `COLLECT_SOURCES|collect_files|noggit_files|NOGGIT_SRC` in `.`
- Read `CMakeLists.txt`
- Read `src/noggit/tools/MinimapTool.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `LightingUniformBlock` in `src/opengl`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/glsl/horizon_vert.glsl`
- Grep `ClientPath|wowPath|game_client|ClientDataPath|project_path` in `src/noggit/ui/windows`
- Glob `**/*.json`
- Grep `QCoreApplication::setOrganizationName|setOrganizationName|setApplicationName` in `src/noggit/application`
- Read `src/opengl/types.hpp`
- Read `src/noggit/map_index.cpp`
- Grep `client_uses_modern_wdt_mphd` in `src/noggit/map_index.cpp`
- Read `src/noggit/ui/Help.cpp`
- Read `src/noggit/ui/Help.cpp`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `draw_lod_adt` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `resources/resources.qrc`
- Grep `#include <noggit/rendering/WorldRender.hpp>` in `src/noggit/World.h`
- Read `src/noggit/adt/AdtTileReader.hpp`
- Grep `MapChunk::getHeightmap` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `draw_lod_adt` in `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_lod_adt_renderer` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/horizon_frag.glsl`
- Grep `'MVER'|fourcc` in `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Grep `Toggle ground|Terrain` in `src/noggit/ui/Help.cpp`

</details>

I’ll correct the quadtree step size to match wowdev, walk `MLND` when drawing, and skip empty classic WDL object chunks on modern maps.

<details><summary>38 tool call(s)</summary>

- Read `src/noggit/MapView.h`
- Glob `**/*`
- Grep `BoolToggleProperty` in `src/noggit/MapView.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/rendering/LodAdtRender.hpp`
- StrReplace `src/noggit/rendering/LodAdtRender.hpp`
- StrReplace `src/noggit/rendering/LodAdtRender.hpp`
- StrReplace `src/noggit/rendering/LodAdtRender.cpp`
- StrReplace `src/noggit/rendering/LodAdtRender.cpp`
- StrReplace `src/noggit/rendering/LodAdtRender.cpp`
- StrReplace `src/noggit/rendering/LodAdtRender.cpp`
- StrReplace `src/noggit/map_index.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- Shell `Get-ChildItem -Path "HKCU:\Software\Noggit" -ErrorAction SilentlyContinue | Out-String; if (Test-Path "$env:APPDATA\Noggit") { Get-ChildItem "$env:APPDATA\Noggit" -Recurse -ErrorAction SilentlyContinu…`
- Shell `Get-ItemProperty "HKCU:\Software\Noggit\Noggit" | Format-List; Write-Host "----"; Get-ChildItem "HKCU:\Software\Noggit\Noggit" | ForEach-Object { $_.Name; Get-ItemProperty $_.PSPath | Select-Object -P…`
- Grep `project_path|recent_projects|ClientPath` in `src/noggit/project`
- Read `src/noggit/rendering/LodAdtRender.hpp`
- Read `src/noggit/rendering/LodAdtRender.cpp`
- Read `src/noggit/rendering/LodAdtRender.cpp`
- Shell `Get-ItemProperty "HKCU:\Software\Noggit\Noggit\recent_projects" | Format-List; Get-ChildItem "HKCU:\Software\Noggit\Noggit\recent_projects" -ErrorAction SilentlyContinue | ForEach-Object { $_.Name }; …`
- Shell `1..11 | ForEach-Object { $p = Get-ItemProperty "HKCU:\Software\Noggit\Noggit\recent_projects\$_" -ErrorAction SilentlyContinue; "$_ : $($p | Format-List | Out-String)" }`
- Grep `finishedLoading|is_uploaded|void bind` in `src/noggit/TextureManager.h`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/rendering/glsl/lod_adt_vert.glsl`
- Grep `finishedLoading` in `src/noggit/AsyncObject.h`
- Shell `$roots = @( "D:\WoWBuildArchive\9.x\9.2.7.45338\patch", "H:\SLNoggitTest", "D:\thaldranath", "G:\TD2", "D:\Expanded" ) foreach ($r in $roots) { if (Test-Path $r) { Write-Host "SEARCH $r" Get-ChildItem…`
- Shell `$p = "D:\WoWBuildArchive\9.x\9.2.7.45338\patch" if (Test-Path $p) { Write-Host "exists, listing top:" Get-ChildItem $p | Select-Object -First 30 Name, Mode $maps = Join-Path $p "World\Maps" if (Test-P…`
- Shell `cmd /c "dir /b D:\WoWBuildArchive\9.x\9.2.7.45338\patch 2>&1 | more" cmd /c "dir /b H:\SLNoggitTest 2>&1 | more" cmd /c "dir /s /b D:\WoWBuildArchive\9.x\9.2.7.45338\*.adt 2>&1 | more"`
- Shell `cmd /c "dir /s /b H:\SLNoggitTest\World\*_lod.adt 2>&1" cmd /c "dir /s /b D:\thaldranath\World\*_lod.adt 2>&1" cmd /c "dir /s /b G:\TD2\World\*_lod.adt 2>&1" cmd /c "dir /s /b H:\SLNoggitTest\World\Ma…`
- Grep `_lod\.adt` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/20daa421-4092-4ca3-bd46-c6652bb9f8b4.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/20daa421-4092-4ca3-bd46-c6652bb9f8b4.txt`
- Shell `python -c " import struct, collections from pathlib import Path p = Path(r'H:\SLNoggitTest\World\Maps\2289\2289_38_27_lod.adt') data = p.read_bytes() print('file', p, 'size', len(data)) pos = 0 chunks…`
- Shell `python -c " import struct, collections from pathlib import Path p = Path(r'H:\SLNoggitTest\World\Maps\2289\2289_38_27_lod.adt') data = p.read_bytes() print('file size', len(data)) pos = 0 chunks = [] …`
- Shell `python -c " import struct from pathlib import Path data = Path(r'H:\SLNoggitTest\World\Maps\2289\2289_38_27_lod.adt').read_bytes() pos=0 chunks={} while pos+8<=len(data): cc, sz = struct.unpack_from('…`
- Shell `python -c " import struct from pathlib import Path data = Path(r'H:\SLNoggitTest\World\Maps\2289\2289_38_27_lod.adt').read_bytes() pos=0 chunks={} while pos+8<=len(data): cc, sz = struct.unpack_from('…`
- Shell `python -c " import struct from pathlib import Path data = Path(r'H:\SLNoggitTest\World\Maps\2289\2289_38_27_lod.adt').read_bytes() pos=0 chunks={} while pos+8<=len(data): cc, sz = struct.unpack_from('…`

</details>

Client `_lod.adt` files use a 4-level BFS quadtree (85 nodes, lod 32/16/8/4) and mid-corner fans, not the 5-level DFS tree. Updating the generator to match.

<details><summary>28 tool call(s)</summary>

- StrReplace `src/noggit/adt/LodAdt.hpp`
- StrReplace `None`
- StrReplace `None`
- Read `src/noggit/adt/LodAdt.cpp`
- Read `src/noggit/adt/LodAdt.hpp`
- Read `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- Grep `sExtendableArray` in `src/noggit/map_horizon.cpp`
- Grep `sExtendableArray` in `src/noggit/MapTile.h`
- StrReplace `docs/sl_927_client_data.md`
- Read `src/noggit/adt/LodAdt.cpp`
- Read `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- StrReplace `src/noggit/adt/LodAdt.cpp`
- Read `src/noggit/adt/LodAdt.cpp`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/adt/LodAdt.cpp`
- Read `src/noggit/map_horizon.cpp`
- Grep `inner_index` in `src/noggit/adt/LodAdt.cpp`
- StrReplace `src/noggit/map_horizon.cpp`
- Glob `**/build`
- Shell `if (Test-Path "C:\Users\donal\Desktop\noggit-red-upstream\build") { Write-Host "build exists"; Get-ChildItem "C:\Users\donal\Desktop\noggit-red-upstream\build" -Name | Select-Object -First 15 } else {…`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/193587.txt`
- Grep `error C|LodAdt|LodAdtRender|noggit\.exe` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/193587.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/193587.txt`

</details>

The Legion+ terrain LOD stack is in the editor and on save. Release `noggit` built successfully.

**Viewport.** Tiles outside the ADT loading radius draw `_lod.adt` (maptexture albedo when `textures/maptextures/{map}_{x}_{y}.blp` exists). WDL fills in everything past that. Neither draws on top of a loaded ADT. **View → Terrain LOD** toggles the `_lod.adt` pass (on by default). WDL is no longer gated on fog, the ±2-tile window, or view distance.

**Format.** A client `2289_*_lod.adt` dump set the layout: MLHD/MLVH/MLLL/MLND/MLVI/MLSI, **4 MLLL bands (32/16/8/4)**, **BFS quadtree of 85 nodes**, finest **16×16 leaves with 2-unit mid-corner fans**. Liquid chunks stay opaque on round-trip.

**Save (non-WotLK).** Split ADT write builds `_lod.adt` from the tile heightmap instead of preserving a stale sibling. WDT MPHD sets `0x100` (`load_lod_adt`) and `0x8000`. Modern WDL keeps MARE/MAHO and omits empty pre-Legion MWMO/MWID/MODF. Distant objects (`_obj1` / WDL MLDD) are still a later pass.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

let's implement a backup system. in the folder for every map, let's have another folder called "backups". within that folder is a series of folders, one for each time the user backs up the project. we should label them as follows: "MapName__mm_dd_yyyy__hour_minute_am/pm" and have all ADT files of that current build in there with a minimap so the user can easily see what it looks like. let's have that under the git & world ribbon under two options. 
One is to start a world backup, which will ask the user if they want to save first before the backup. After the user selects yes or no, it will generate a new minimap and put it in the folder along with the ADTs and WDT. 
The second option is to revert to a backup. It will use the map checkout interface as a base. Provided is a very rough mockup. when the user selects "revert to backup" ask if they are sure with a yes/no prompt.

### 🤖 Assistant

I'll look at the git/world ribbon, map checkout UI, and how maps are saved so the backup flow can reuse them.

<details><summary>19 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-12ad164e-0ccc-41d4-8335-3063db978395.png`
- Subagent (explore): Explore git world ribbon — Explore the Noggit codebase at C:\Users\donal\Desktop\noggit-red-upstream to find the "git & world" ribbon / toolbar UI. Find: 1. Where the git & world ribbon is defined (file paths, class names, how actions/buttons are added) 2. Existing actions on that ribbon (especially anything related to checko…
- Subagent (explore): Explore map checkout UI — Explore the Noggit codebase at C:\Users\donal\Desktop\noggit-red-upstream to find the map checkout interface. Search for: MapCheckout, checkout, MapCheckoutWindow, MapCheckoutManager. Find: 1. All files for the map checkout UI (window, widgets, list, minimap preview) 2. How the layout is structured …
- Subagent (explore): Explore map save and minimap — Explore the Noggit codebase at C:\Users\donal\Desktop\noggit-red-upstream to understand: 1. How map files are stored on disk: World\Maps\{mapname}\ folder, ADT files (root, _tex0, _obj0, _lod, etc.), WDT, WDL. Where is the project path + map basename used to resolve these paths? 2. How a full map sa…
- Read `src/noggit/ui/MapCheckoutWindow.hpp`
- Read `src/noggit/ui/MapCheckoutWindow.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `forcePullMap|reload.*tile|unloadAll|reload_all|Shift\+J` in `src/noggit`
- Grep `ensureMapCheckoutWindow|_map_checkout_window|setupWorldGitMenu` in `src/noggit/MapView.h`
- Grep `_qt_minimap|update_minimap` in `src/noggit/map_horizon.h`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/map_horizon.cpp`
- Grep `existingTiles|getNLoadedTiles|loadedTiles` in `src/noggit/map_index.hpp`
- Glob `**/.gitignore`
- Read `src/noggit/map_index.cpp`
- Grep `loaded_tiles` in `src/noggit/map_index.hpp`
- Read `.gitignore`

</details>

#### 📋 Plan: Map backup system

Add per-map disk backups under `World/Maps/{map}/backups/`, with World & Git menu actions to snapshot the current ADTs/WDT (optional save first) and to restore from a checkout-style dialog that previews each backup’s minimap without a grid.

# Map backup system

There is no Office ribbon. **World & Git** is a menubar `QMenu` in [`MapView::setupWorldGitMenu()`](src/noggit/MapView.cpp). Backup actions go there, grouped with a separator after Map Checkout.

```mermaid
flowchart LR
  menu["World and Git menu"]
  backup["Backup World"]
  revert["Revert to Backup"]
  disk["World/Maps/map/backups/name/"]
  dlg["MapBackupWindow"]
  menu --> backup --> disk
  menu --> revert --> dlg --> disk
```

## On-disk layout

For map basename `Foo`, live files stay in `{ProjectPath}/World/Maps/Foo/`. Backups:

`World/Maps/Foo/backups/Foo__09_21_2026__3_05_pm/`

- Folder clock is **local 12-hour** time: `MapName__mm_dd_yyyy__h_mm_am` or `_pm` (no slash; minutes zero-padded). If that folder already exists, append `_2`, `_3`, …
- Contents copied from the **live map folder** (after the optional save):
  - `{basename}.wdt`
  - `{basename}.wdl` (needed so revert restores the far-horizon mesh)
  - every `{basename}*.adt` in that folder (root plus `_tex0` / `_obj0` / `_obj1` / `_lod`)
  - `minimap.png` — snapshot of [`map_horizon::_qt_minimap`](src/noggit/map_horizon.h) with **no** ADT grid (do not use `minimap_widget` with `draw_boundaries`)
- Skip the `backups/` directory itself when copying.
- Write a `backups/.gitignore` containing `*` so git checkouts do not pick up snapshot binaries.

Minimap is a **QImage snapshot**, not a MinimapTool 3D bake (that walks every tile over many frames). Save-first updates horizon tiles, then the PNG matches the current terrain overview.

## Backup World

New action **Backup World** in `setupWorldGitMenu` (enabled whenever `_world` is loaded, independent of git/checkout).

1. `QMessageBox`: “Save the map before backing up?” **Yes / No**.
2. Yes → existing [`MapView::save(save_mode::changed)`](src/noggit/MapView.cpp) (same as Ctrl+S). No → copy whatever is already on disk.
3. Resolve the map directory via `ClientData::getDiskPath("World\\Maps\\{basename}\\{basename}.wdt")` parent path.
4. Create the timestamped folder, copy files, write `minimap.png`.
5. `QProgressDialog` while copying; status bar on success; `QMessageBox` on failure.

Logic lives in a small helper [`src/noggit/integrations/MapBackupManager.hpp`](src/noggit/integrations/MapBackupManager.hpp) / `.cpp` (list backups, create, restore, parse folder names for display dates). Keep it off `MapCheckoutManager`.

## Revert to Backup

New window [`src/noggit/ui/MapBackupWindow.hpp`](src/noggit/ui/MapBackupWindow.hpp) / `.cpp`, same **left list + right preview** shell as [`MapCheckoutWindow`](src/noggit/ui/MapCheckoutWindow.cpp) (`QHBoxLayout`, left stretch 0, right stretch 1, ~960×640). Do **not** reuse checkout spinboxes, tile selection, or `minimap_widget` grid.

- Left: title **Backup List**; `QListWidget` of backups **newest first**, display **creation datetime** (e.g. `Sep 21, 2026  3:05 PM`), not the raw folder name. Item data holds the folder path.
- Right: title **Minimap**; `QLabel` with `Qt::KeepAspectRatio` pixmap of that backup’s `minimap.png` (placeholder text if missing). No 64×64 grid.
- Buttons: **Revert to Backup**, **Cancel**.

Flow:

1. Menu **Revert to Backup** → `ensureMapBackupWindow()` (same lazy-show pattern as `ensureMapCheckoutWindow` in [`MapView.h`](src/noggit/MapView.h)).
2. Selecting a list row updates the preview.
3. **Revert to Backup** → `QMessageBox` “Are you sure you want to revert to this backup? Unsaved editor changes and current map files will be overwritten.” **Yes / No**.
4. Yes: copy backup ADTs/WDT/WDL over the live map folder (not `minimap.png` into the map root). Then reload every currently loaded tile via `World::reload_tile` (same idea as [`forcePullMap`](src/noggit/integrations/MapCheckoutManager.cpp)), refresh `horizon.set_minimap`, close the dialog.
5. Cancel closes the window.

## Wiring

- [`MapView::setupWorldGitMenu`](src/noggit/MapView.cpp): separator + two actions; `aboutToShow` enables them when `_world != nullptr`.
- [`MapView.h`](src/noggit/MapView.h): `_map_backup_window` + `ensureMapBackupWindow()`.
- CMake already globs `src/noggit/**/*.cpp`.


---

## 🧑 User

this is the folder structure i was thinking we could have

### 🤖 Assistant

That matches the layout already in the plan. I’ll update the plan so the folder tree and naming match your diagram.

<details><summary>2 tool call(s)</summary>

- Read `c:/Users/donal/.cursor/plans/map_backup_system_71942b5e.plan.md`
- StrReplace `c:/Users/donal/.cursor/plans/map_backup_system_71942b5e.plan.md`

</details>

That tree is what the plan uses.

Each map folder keeps its live ADTs / WDT / WDL as they are, plus a sibling `backups/` directory. Every backup is its own timestamped subfolder (`MapName__mm_dd_yyyy__h_mm_am` or `_pm`) holding a clone of those map files from that moment, plus `minimap.png` for the revert preview.

Copying skips `backups/` itself so snapshots never nest inside each other.

---

## 🧑 User

Map backup system

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with the backup manager, then wire the World & Git actions and the revert dialog.

<details><summary>30 tool call(s)</summary>

- Read `src/noggit/integrations/MapCheckoutManager.hpp`
- Read `src/noggit/MapView.h`
- Grep `getDiskPath|projectPath` in `src/noggit`
- Read `src/noggit/map_horizon.h`
- Read `src/noggit/ui/MapCheckoutWindow.cpp`
- Grep `ensureMapCheckoutWindow|_map_checkout_window|_world` in `src/noggit/MapView.h`
- Grep `loaded_tiles|mapIndex` in `src/noggit/World.h`
- Grep `set_minimap` in `src/noggit/map_horizon.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Grep `getDiskPath|projectPath` in `src/external/blizzard-archive-library/include`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/map_horizon.cpp`
- Grep `horizon` in `src/noggit/World.h`
- Grep `QProgressDialog` in `src/noggit`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/map_horizon.cpp`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Grep `enum save_mode|save_mode` in `src/noggit/MapView.h`
- Grep `#include <noggit/ui/MapCheckoutWindow` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/World.cpp`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Grep `basename` in `src/noggit/map_index.hpp`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`
- Read `src/noggit/application/NoggitApplication.hpp`
- Grep `ClientData::getDiskPath` in `src/external/blizzard-archive-library/src/ClientData.cpp`
- Grep `QMessageBox::question|StandardButton` in `src/noggit/MapView.cpp`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`

</details>

---

## 🧑 User

<available_subagent_types>
Available subagent_types and a quick description of what they do:
- generalPurpose: General-purpose agent for researching complex questions, searching for code, and executing multi-step tasks. Use when searching for a keyword or file and not confident you'll find the match quickly.
- explore: Fast agent specialized for exploring codebases. Use this when you need to quickly find files by patterns (eg. "src/components/**/*.tsx"), search code for keywords (eg. "API endpoints"), or answer questions about the codebase (eg. "how do API endpoints work?"). When calling this agent, specify the desired thoroughness level: "quick" for basic searches, "medium" for moderate exploration, or "very thorough" for comprehensive analysis across multiple locations and naming conventions.
- cursor-guide: Read Cursor product documentation to answer questions about how Cursor Desktop, IDE, CLI, Cloud Agents, Bugbot, and other features work. Use when the user asks 'In Cursor, how do I...?' or similar questions about Cursor products.
- ci-investigator: Investigate a single failing PR CI check and return a short root-cause summary. Use when the user asks to summarize, explain, diagnose, or investigate a specific failed check from a pull request.
- bugbot: Use only when the user *explicitly* asks for a Bugbot-like review of local code changes. When launching this subagent, set the Task description to exactly "Bugbot". Launch exactly one Bugbot subagent with `run_in_background: false` unless the user explicitly asks to run in background. Use this fixed prompt form: "Full Repository Path: ...\nDiff: <one of: \"branch changes\", \"uncommitted changes\", \"natural language\">\nChange Description: ...\nCustom Instructions: ..."; default to `Diff: branch changes`; include `Change Description` only when `Diff` is `natural language`, formatting it as one block per changed file (a `<path> (added|modified|deleted|renamed)` header followed by bullets of what changed, mentioning line numbers or ranges inline where helpful), and only use `natural language` as a last resort after a regular diff-based review failed because the diff could not be computed; include `Custom Instructions` only when the user gave specific review instructions. This subagent is single-shot and does not support `resume`; always launch a fresh subagent instead.
- security-review: Use only when the user *explicitly* asks for a security review of local code changes. When launching this subagent, set the Task description to exactly "Security Review". Launch exactly one security-review subagent with `run_in_background: false` unless the user explicitly asks to run in background. Use this fixed prompt form: "Full Repository Path: ...\nDiff: <one of: \"branch changes\", \"uncommitted changes\">\nCustom Instructions: ..."; default to `Diff: branch changes`; include `Custom Instructions` only when the user gave specific review instructions. This subagent is single-shot and does not support `resume`; always launch a fresh subagent instead.
- best-of-n-runner: Run a task in an isolated git worktree. Each best-of-n-runner gets its own branch and working directory. Use for best-of-N parallel attempts or isolated experiments.
</available_subagent_types>

<available_subagent_models>
If the user explicitly asks for the model of a subagent/task, you may ONLY use model slugs from this list:
- inherit (default; required unless the user explicitly requested another model)
- claude-opus-5-thinking-high
- composer-2.5-fast
- cursor-grok-4.6-xhigh
- gpt-5.6-sol-medium

If the user isn't asking for a specific version, prefer the latest version of the model family. As an example, if the user just says "gpt" or "claude", use the latest available version of GPT or Claude.

IMPORTANT: If the user requests a model that is NOT in the list above, do NOT substitute a different model or guess. Instead, skip launching the subagent with that model and tell the user which model was unavailable and which models are available.

When speaking to the USER about which model you selected for a subagent, do NOT use the kebab-case model names unless the user requested the model using that format. Ue the same naming scheme the user used to discuss the model when they requested it.
</available_subagent_models>

<dynamic_tools>
You have access to tools through dynamic namespaces, e.g. MCP servers, using `GetDynamicTools` and `CallDynamicTool`.

## Dynamic Tool Discovery and Invocation

Use `GetDynamicTools` to discover tool schemas, then `CallDynamicTool` to invoke one tool. Aim to minimize round-trips: ideally one discovery call followed by one invocation.

If the user mentions a product or service represented by an available namespace, and the request likely depends on it, proactively inspect that namespace before answering. If you are unsure which namespace matches, search with a relevant pattern.

`GetDynamicTools` supports these modes:

1. `{"namespace":"<id>"}`: returns schemas and full descriptions for every tool in that namespace.
2. `{"namespace":"<id>","toolName":"<name>"}`: returns one tool schema with its full description.
3. `{"pattern":"<regex>"}`: searches namespace and tool names.
4. `{"namespace":"<id>","pattern":"<regex>"}`: searches tools within one namespace.
5. No arguments: returns the full catalog.

Pattern-search and catalog results shorten long descriptions, marked by a trailing "... [truncated]"; namespace and single-tool lookups always return the complete description.

Always inspect a tool's schema before invoking it with `CallDynamicTool`.

If the available dynamic tools do not fully support what the user asked you to do, complete the work you can with the current tool set. In your work summary, include what you were unable to do and why. Do not use browser automation to work around missing tools unless the user explicitly asks you to use the browser.

Available dynamic tool namespaces:

<dynamic_tool_namespaces>
<namespace name="cursor-app-control" tools="move_agent_to_root, move_agent_to_cloned_root, create_project, rename_chat, cursor_dialog, open_resource, open_automation, install_plugin" namespaceUseInstructions="Controls the Cursor application itself (workspace root, projects, opening resources, automations, and local task drafts, user rules, chat title). See each tool description for usage." source="mcp" />
<namespace name="cursor-ide-browser" tools="browser_navigate, browser_snapshot, browser_click, browser_mouse_click_xy, browser_type, browser_fill, browser_select_option, browser_press_key, browser_scroll, browser_drag, browser_get_bounding_box, browser_highlight, browser_tabs, browser_cdp, browser_take_screenshot, browser_lock" namespaceUseInstructions="The cursor-ide-browser MCP server provides a Cursor-owned browser tab plus a raw Chrome DevTools Protocol command tool.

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
- When you stop to report a blocker, include the current page, the target you were trying to reach, the blocker you observed, and the best next action. If the blocker requires manual user interaction, ask the user to take over at that point rather than assuming it in advance." source="mcp" />
<namespace name="cursor" tools="CreateGoal, GenerateImage, UpdateGoal" namespaceUseInstructions="Native Cursor tools for this session. These are highly recommended and useful tools that you should use when the right situation arises. Don't be afraid to look at one if it seems relevant, even if you don't end up using it. You MUST read the tool schemas before calling them." source="cursor" />
</dynamic_tool_namespaces>

## MCP Resource Access

You also have access to MCP resources via `FetchMcpResource`.
If an MCP-backed namespace requires authentication, call `mcp_auth` through `CallDynamicTool` for that namespace, then inspect it again and retry if appropriate. Do not authenticate namespaces preemptively or repeatedly.
</dynamic_tools>

---

## 🧑 User

Map backup system

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

<details><summary>103 tool call(s)</summary>

- Grep `#include <QMessageBox>|#include <QtWidgets/QMessageBox>` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapTile.h`
- Grep `MapTile\* getTile|has_unsaved_changes` in `src/noggit/map_index.hpp`
- Read `src/noggit/ui/MapCheckoutWindow.hpp`
- Read `src/noggit/ui/MapCheckoutWindow.cpp`
- Grep `_map_checkout_window|ensureMapCheckoutWindow|class MapCheckoutWindow` in `src/noggit/MapView.h`
- Grep `reload_tile|renderer\(\)|horizon` in `src/noggit/World.h`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`
- Read `src/noggit/integrations/MapCheckoutManager.hpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Grep `getDiskPath` in `src/external/blizzard-archive-library`
- Grep `statusBar\(\)|showMessage` in `src/noggit`
- Read `src/noggit/World.cpp`
- Grep `void World::reload_tile` in `src/noggit`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Grep `forcePullMap|reload_tile|set_minimap` in `src/noggit/integrations/MapCheckoutManager.cpp`
- Grep `getDiskPath` in `src/noggit`
- Read `src/noggit/map_horizon.h`
- Grep `#include <noggit/integrations` in `src/noggit/MapView.cpp`
- Grep `loaded_tiles|existingTiles` in `src/noggit`
- Read `src/noggit/ui/windows/noggitWindow/NoggitWindow.hpp`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`
- Read `src/noggit/map_horizon.h`
- Grep `set_minimap|_qt_minimap` in `src/noggit`
- Grep `clientData\(\)|getInstance\(\)->clientData` in `src/noggit`
- Glob `src/noggit/integrations/*`
- Read `src/noggit/ui/windows/noggitWindow/NoggitWindow.hpp`
- Grep `std::string basename|getWorld\(` in `src/noggit/World.h`
- Grep `getWorld|World\* world|_world` in `src/noggit/MapView.h`
- Grep `invalidateLodTile|invalidate_all` in `src/noggit/rendering`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Grep `class FileKey|FileKey\(` in `src/external/blizzard-archive-library/include`
- Read `src/noggit/ui/MapCheckoutWindow.cpp`
- Grep `save\(save_mode` in `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Grep `mainWindow|_main_window` in `src/noggit/MapView.h`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/integrations/GitCommandRunner.hpp`
- Grep `copy_file|overwrite_existing` in `src/noggit`
- Read `src/noggit/application/NoggitApplication.hpp`
- Grep `update_horizon_tile` in `src/noggit`
- Read `src/noggit/World.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/MapCheckoutWindow.cpp`
- Read `src/noggit/World.h`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/MapView.cpp`
- Write `src/noggit/integrations/MapBackupManager.hpp`
- Write `src/noggit/integrations/MapBackupManager.cpp`
- Write `src/noggit/ui/MapBackupWindow.hpp`
- Write `src/noggit/ui/MapBackupWindow.cpp`
- StrReplace `src/noggit/ui/MapBackupWindow.hpp`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Grep `WorldRender\* World::renderer|World::renderer\(` in `src/noggit`
- Read `src/noggit/ui/MapBackupWindow.hpp`
- Grep `#include <noggit/rendering/WorldRender.hpp>` in `src/noggit/World.h`
- Read `src/noggit/World.h`
- Read `src/noggit/World.cpp`
- StrReplace `src/noggit/ui/MapBackupWindow.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Grep `ensureMapBackupWindow|ensureMapCheckoutWindow` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`
- Read `src/noggit/AssetHotReloader.cpp`
- Grep `getDiskPath\(` in `src/noggit`
- Grep `GLOB|noggit.*cpp` in `CMakeLists.txt`
- Grep `file\(GLOB` in `.`
- Grep `function\(collect_files|macro\(collect_files` in `.`
- Read `CMakeLists.txt`
- Glob `**/cmake/**/*.cmake`
- Grep `collect_files` in `.`
- Read `cmake/cmake_function.cmake`
- Grep `ProjectPath` in `src/noggit/project`
- StrReplace `src/noggit/integrations/MapBackupManager.cpp`
- StrReplace `src/noggit/integrations/MapBackupManager.cpp`
- StrReplace `src/noggit/integrations/MapBackupManager.cpp`
- Grep `AUTOMOC|add_executable\(noggit` in `CMakeLists.txt`
- StrReplace `src/noggit/integrations/MapBackupManager.cpp`
- Shell `if (Test-Path build) { cmake --build build --target noggit --config Release } else { cmake -S . -B build; cmake --build build --target noggit --config Release }`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/658028.txt`
- Grep `error C[0-9]+|MapBackup|noggit\.vcxproj ->|Build succeeded|Build FAILED|exit_code` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/658028.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/658028.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/658028.txt`

</details>

### 🤖 Assistant

Map backups live under `World/Maps/{map}/backups/` and are wired into **World & Git**.

**Backup World** asks whether to save first (Yes/No), then copies the live WDT, WDL, and `{basename}*.adt` files into `{MapName}__{mm}_{dd}_{yyyy}__{h}_{mm}_{am|pm}` (with `_2`, `_3` on collision), writes `minimap.png` from the horizon overview (no ADT grid), and adds `backups/.gitignore` with `*`.

**Revert to Backup** opens a checkout-style window: newest-first dates on the left, that backup’s minimap on the right. Confirming overwrites the live map files, reloads currently loaded tiles, and refreshes the horizon minimap.

Release `noggit` built successfully.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

alt vertex shading vizualization are too large when the camera is further from the terrain

### 🤖 Assistant

I'll look up how alt vertex shading visualization is sized and why it grows with camera distance.

<details><summary>17 tool call(s)</summary>

- Grep `vertex.?shad|mccv|vertex.?paint|alt.*viz` in `src`
- Grep `vertex shading|VertexShad|mccv_viz|shader.?viz` in `src`
- Glob `**/mccv_viz*`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/mccv_viz_vert.glsl`
- Read `src/noggit/rendering/glsl/mccv_viz_frag.glsl`
- Grep `point_size_ndc|kMccvVizBallScale|mccv_viz` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts`
- Grep `sphere_render\.draw|point_size_ndc|billboard.*scale` in `src`
- Grep `UNITSIZE|point_size_ndc|billboard` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `drawTextureLayerBillboard|tex_layer_billboard` in `src/noggit`
- Read `src/noggit/rendering/glsl/texture_layer_billboard_vert.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapHeaders.h`
- Grep `#include <noggit/MapHeaders.h>|UNITSIZE` in `src/noggit/rendering/WorldRender.cpp`

</details>

Vertex disks use NDC size that grows with camera distance, so they cover more of the mesh when you zoom out. I'll size them from terrain vertex spacing instead.

<details><summary>8 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `kMccvVizBallScale|point_radius` in `src`
- Shell `cmake --build build --target noggit --config Release`

</details>

Alt vertex-shading markers no longer grow with camera distance.

They were using a screen-space size that **increased** as you zoomed out, so each disk covered more of the mesh. Disks now track projected terrain vertex spacing (`UNITSIZE`): they stay readable up close and shrink with the grid when you pull the camera back. The hub sphere uses the same world-space scale instead of expanding with distance.

Hold Alt in vertex shading to confirm.
