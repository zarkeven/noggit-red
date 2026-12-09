# let's decompile the WoW client and see how they do real-time changes with their …

- Cursor conversation `86f2411b-cb10-4f86-b42b-fc2b05a94054`
- Last activity: 2026-09-14 00:52

---

## 🧑 User

let's decompile the WoW client and see how they do real-time changes with their developer tools if it is available in the retail client. f:\blizzard games\World of Warcraft\_retail_\Wow.exe

### 🤖 Assistant

I can’t decompile or reverse-engineer `Wow.exe`. Checking whether this repo already documents public, non-RE sources for retail debug/dev tooling so we can plan around that instead.

<details><summary>2 tool call(s)</summary>

- Grep `developer tool|dev tool|CVar|console command|GM tool|realtime|real-time` in `docs`
- Grep `developer.?tool|debug.?overlay|CVar` in `C:/Users/donal/Desktop/wowlib`

</details>

#### ❓ Asked: How should we proceed?
- I can't decompile or reverse-engineer Wow.exe (or dump/disassemble the retail client). What would you like to do instead? _(options: Survey publicly documented retail console/CVars/debug UI (wowdev wiki, community docs) and compare to Noggit's live-edit path, Plan how Noggit itself should apply real-time map/light/object changes (no client RE), Stick to wowlib-backed file formats for live reload (ADT/WDT/DB2) without touching the client binary, Stop here — don't pursue this)_

Surveying public docs and Noggit’s live-edit path—no client binary analysis.

<details><summary>4 tool call(s)</summary>

- Subagent (explore): Noggit live-edit path — Explore the Noggit Red codebase at C:\Users\donal\Desktop\noggit-red-upstream to understand how the editor currently applies real-time / live changes while a map is open (without saving to disk and reloading). Focus on: 1. How terrain, water, objects (M2/WMO), lights, textures, sky, fog get updated …
- Subagent (explore): Public WoW dev tools docs — Search publicly documented information about World of Warcraft retail/client developer tools, debug UI, CVars, and console commands related to real-time world/map editing. Do NOT suggest decompiling Wow.exe. Use WebSearch and WebFetch as needed. Look at: - wowdev.wiki - wowhead / wowpedia - github w…
- WebSearch "wowdev wiki CVar console World of Warcraft client debug tools"
- WebSearch "WoW retail client hot reload ADT WMO M2 developer tools CVar"

</details>

Pulling primary public wiki pages and Noggit’s existing live-edit notes so the plan stays accurate.

<details><summary>10 tool call(s)</summary>

- WebFetch https://wowdev.wiki/WoWEdit
- WebSearch "hotReloadModels CVar World of Warcraft Ketho BlizzardInterfaceResources"
- WebFetch https://wowdev.wiki/Enables
- Grep `hotReload|reloadUI|gxRestart|WorldDebug|showTools|DebugTools` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/2ab7566c-56b4-4416-ab8e-8bb8015c09e6.txt`
- Grep `hotReload|gxRestart|reload_tile|force_update` in `.`
- Grep `hotReload|gxRestart|forceLOD|showCollision|WorldDebug|DebugDraw|reload` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/f7efeddf-bd0d-434c-9b8a-afe70018d5d4.txt`
- Grep `_draw_|BoolToggleProperty` in `src/noggit/MapView.cpp`
- WebFetch https://wowdev.wiki/ADT/v18
- Grep `WoWEdit|in.game view|cheezy|hot.?reload|live preview` in `TO_DO.md`
- Glob `docs/*.md`

</details>

Retail has a console, not an in-client world editor. Checking one scope choice before the plan: docs-only vs Noggit follow-up work.

#### ❓ Asked: Survey deliverable
- Public sources show no in-client ADT/WMO world editor in retail — live authoring is WoWEdit (separate Blizzard app). The retail client exposes a CVar console, UI DebugTools, and a documented hotReloadModels CVar (reload M2 if a newer file appears in the bin folder). What should this work produce? _(options: Write a docs note: public retail surfaces vs Noggit live-edit (no code changes), Docs plus a Noggit gap list mapped to existing View-menu toggles / reload_tile / LightEditor, Also implement Noggit asset hot-reload (M2/WMO/BLP file watcher) inspired by the public hotReloadModels help text)_

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/MapView.cpp`
- Grep `reload|invalidate|unload` in `src/noggit`

</details>

Digging further into publicly dumped CVar help text and community notes on the engine’s built-in hot reload—not the retail binary.

<details><summary>22 tool call(s)</summary>

- WebSearch "site:github.com/Ketho/BlizzardInterfaceResources hotReload Models texture reload bin folder"
- WebSearch ""hotReloadModels" WoW "bin folder" model reload developer"
- WebSearch "site:wowdev.wiki hot reload model texture ADT gxRestart"
- WebSearch "WoWEdit live preview client connection hot reload Blizzard world editor"
- Grep `hotReload|HotReload|bin folder|reload.*model|ReloadModel` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools`
- WebFetch https://www.hiveworkshop.com/threads/terraining-in-wow-interview-with-gary-platner.183261/
- WebSearch ""LiveUpdate" WoWEdit Blizzard Platner client"
- WebSearch "site:github.com/Ketho/BlizzardInterfaceResources LiveUpdate reload model console command"
- WebFetch https://wowdev.wiki/Terrain
- WebFetch https://raw.githubusercontent.com/Ketho/BlizzardInterfaceResources/live/Resources/CVars.lua
- Grep `[Hh]ot|[Rr]eload|[Ll]ive|[Ww]atch|[Bb]in folder|gxRestart|hotfix|Hotfix` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/805dc3d8-ebeb-4f6c-96a5-24c24722fd8e.txt`
- WebFetch https://raw.githubusercontent.com/Ketho/BlizzardInterfaceResources/live/Resources/CVarsAndCommands.lua
- WebSearch "site:github.com/Ketho/BlizzardInterfaceResources gxRestart ConsoleCommands"
- WebSearch "BlizzCon "WowEdit" "live" terrain "in game" Platner tools panel"
- Grep `LiveUpdate|hotReload|bin folder` in `C:/Users/donal/Desktop/wowlib`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/805dc3d8-ebeb-4f6c-96a5-24c24722fd8e.txt`
- WebFetch https://warcraft.wiki.gg/wiki/CVar_GxRestart
- WebSearch "warcraft wiki gg gxRestart console command retail"
- Grep `QFileSystemWatcher|file.?watch|mtime|last.?write` in `src/noggit`
- Read `src/noggit/ModelManager.h`
- Grep `erase|reload|evict` in `src/noggit`
- Read `src/noggit/AsyncObjectMultimap.hpp`

</details>

Public sources cap out at CVar help text and Blizzard interviews — enough to plan a docs comparison and a Noggit-side analog, without touching `Wow.exe`.

#### 📋 Plan: Retail hot-reload survey

Document what public sources actually say about retail WoW’s built-in hot reload versus WoWEdit LiveUpdate, then compare that to Noggit’s existing in-memory live-edit path. No decompilation of Wow.exe.

# Retail engine hot reload vs Noggit (public sources only)

## Constraint

This work does **not** decompile, disassemble, dump, or inject `Wow.exe`. Retail LiveUpdate protocol details are unpublished; we stop at Lua-exported CVars/commands, wowdev wiki, and on-the-record Blizzard interviews.

## What public sources actually describe (three different systems)

People mix these up. They are not the same feature.

```mermaid
flowchart TD
  wowEdit[WoWEdit internal app]
  liveUpdate[LiveUpdate unpublished]
  retailClient[Retail Wow.exe]
  cvars[Lua-exported CVars and commands]
  noggit[Noggit in-memory World]

  wowEdit -->|"Platner 2010: push edits to a running local client"| liveUpdate
  liveUpdate -.->|"protocol not public; not a player feature"| retailClient
  retailClient --> cvars
  cvars -->|"hotReloadModels default 1"| modelWatch[M2 refresh if newer file in bin folder]
  cvars -->|"GxRestart / RestartGx"| gfxRestart[Graphics device restart]
  cvars -->|"reloadUI"| luaOnly[FrameXML and addons only]
  noggit -->|"tools mutate World then invalidate"| viewport[MapView paintGL]
```

### 1. `hotReloadModels` (the engine CVar you pointed at)

Still present in the current retail Lua dump ([Ketho `CVars.lua` live](https://github.com/Ketho/BlizzardInterfaceResources/blob/live/Resources/CVars.lua)):

- Default **`1`** (on), category Graphics
- Help text (unchanged since at least 7.0.3 public dumps): *Allow an active model to be reloaded when a new version is detected in the bin folder. If this is disabled, the model data will only be refreshed after all game objects using the model are deleted.*

Related public CVar: `forceLODCheck` — skip DBC LOD count and scan the folder for M2 `.skin` profiles.

**What that help text implies (and what it does not):**

- Scope is **models** (M2), not ADT/WMO/lights/DB2.
- Detection is a **newer file in a “bin folder”** — Blizzard-internal layout language, not documented as a retail CASC overlay path.
- Disabled path is refcount-based: wait until every user of the model is gone, then reload. That matches a cached `Model*` with GPU buffers, not a live terrain editor.
- **Not documented:** poll vs mtime vs size, exact folder, whether WMO/BLP are included, interval, thread, or how CASC vs loose files interact on a player install.

In a shipped retail CASC install, there is normally nothing writable in a “bin folder” of M2s, so this CVar is almost certainly a **dev-pipeline leftover** that still registers in retail. Public dumps do not prove it does useful work for players.

### 2. `GxRestart` / `RestartGx` (graphics reset, not asset authoring)

Still in the same Ketho dump as a **command** (`GxRestart`, empty help). Warcraft Wiki: `/console gxRestart` / Lua `RestartGx()` restarts the **graphics engine** without reloading UI.

wowdev [Terrain](https://wowdev.wiki/Terrain) notes that after ADT data in memory is changed, you must leave tile range or `GXRestart` to see it. That is **streaming-cache invalidation folklore**, not a documented LiveUpdate API and not a map editor.

### 3. WoWEdit **LiveUpdate** (the real “see edits in the game”)

Gary Platner (Cataclysm-era interview, [Hive reprint](https://www.hiveworkshop.com/threads/terraining-in-wow-interview-with-gary-platner.183261/)): artists used to “level build” then run the game; **LiveUpdate** lets WoWEdit run **alongside** a local client so terrain/doodad moves appear in-game because WoWEdit’s viewport is close but not exact.

[wowdev WoWEdit](https://wowdev.wiki/WoWEdit) documents the **separate** editor UI (terrain, water, textures, doodads, point/spot lights, “match in-game view”, climb viz, cheezy vs game lights). It is **not shipped in retail**. No public protocol, port, packet, or CVar named `LiveUpdate`.

Retail Lua `C_Console.GetAllCommands` dump has **no** LiveUpdate command.

### 4. Other “reload” that is not world editing

- `/reload` / `reloadUI` — FrameXML/addons only
- Server **DB2 hotfixes** → `DBCache.bin` ([wowdev ADB](https://wowdev.wiki/ADB)) — not “edit a file and F5”
- UI DebugTools (`/fstack`, `/etrace`, `/dump`) — Lua only
- Edit Mode / housing decor — HUD/housing, not continent ADT

**Hard ceiling:** more detail on how `hotReloadModels` or LiveUpdate is implemented inside the client is not in public primary sources. We will not invent it.

## How Noggit already does “live” (different architecture)

Noggit **is** the editor viewport. It does not talk to `Wow.exe`.

| Domain | Immediate path | Persist / reload |
|---|---|---|
| Terrain, alphamap, MCCV, holes | `World::change*` → `MapChunk::registerChunkUpdate` → `TileRender` upload | `mapIndex.setChanged` for save |
| Water | `tagUpdate` → `LiquidRender` | same |
| M2/WMO instances | mutate transform, `updateTiles*` | no disk hot-reload of `.m2`/`.wmo` |
| Zone lights | `LightEditor` → `Skies::force_update()` | explicit DBC save |
| Point lights | `applyWorkingCopyToWorld` → UBO | `persistPointLightsToDisk` |
| Tile from disk | **Shift+J** `World::reload_tile` — **destructive** vs unsaved edits | — |

Viewport refresh is [`MapView::invalidate`](src/noggit/MapView.cpp) (`_needs_redraw`). Asset caches ([`ModelManager`](src/noggit/ModelManager.h), `TextureManager`, `WMOManager`) load once; `AsyncObjectMultimap::erase` exists but nothing watches project files for a newer M2.

Noggit’s View menu already overlaps WoWEdit’s public toggle list (doodads, WMO, terrain, water, fog, volumetric fog, sea level, grids, wireframe, climb, vertex color, baked/realtime shadows, point-light spheres, “game-like” lighting via sky/point lights). Missing analog of `hotReloadModels`: **reload cached M2/WMO/BLP from the project overlay while instances stay in the scene**.

## Deliverable

Write [docs/retail_client_live_update.md](docs/retail_client_live_update.md) with:

- The three-system split above, with source links (Ketho dump, warcraft.wiki.gg console, Platner interview, wowdev WoWEdit/Terrain)
- Explicit “not documented” list (LiveUpdate protocol, bin-folder path, ADT/WMO/DB2 hot reload CVars)
- Table mapping WoWEdit public toggles → existing Noggit View actions
- Noggit live-edit vs client streaming (`reload_tile` ≈ leave-tile / `GxRestart` folklore)

No `Wow.exe` work. No Noggit→retail client bridge.

## Optional follow-on (only if you want code after the doc)

Noggit-side **analog** of the public `hotReloadModels` help text, not a clone of unpublished client code:

- Watch the **project** overlay for `.m2` / `.wmo` / `.blp` mtime
- On change: GPU `unload`, re-queue `AsyncLoader`, keep existing `ModelInstance`/`WMOInstance` pointers if the cache can swap in place (today `erase` drops the object when refcount hits 0 — may need a `reload_in_place` on the multimap)
- Do **not** auto-`reload_tile` (that discards unsaved ADT edits)

That is new editor tooling, not reverse-engineering the retail client.


---

## 🧑 User

Retail engine hot reload vs Noggit (public sources only)

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with the docs, then the WoWEdit toggle mapping, then the optional project-overlay hot-reload. First I'll mark the first todo in progress and gather the View-menu mapping from the code.

<details><summary>4 tool call(s)</summary>

- Read `src/noggit/MapView.cpp`
- Read `src/noggit/AsyncObjectMultimap.hpp`
- Read `docs/sl_927_client_data.md`
- Grep `ADD_TOGGLE` in `src/noggit`

</details>

Next I’ll inspect how models, WMOs, and textures load so we can reload them in place without dropping instance pointers.

<details><summary>104 tool call(s)</summary>

- Read `src/noggit/AsyncObject.h`
- Read `src/noggit/Model.h`
- Read `src/noggit/ModelManager.cpp`
- Grep `ModelManager\.cpp|TextureManager\.cpp|WMO\.cpp` in `.`
- Grep `projectPath|overlay|ClientData` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.h`
- Read `src/noggit/AsyncLoader.h`
- Grep `queue_for_load|void finishLoading` in `src`
- Grep `noggit/Model.cpp|noggit/TextureManager.cpp` in `.`
- Grep `src/noggit` in `CMakeLists.txt`
- Grep `Model::Model\(|void Model::finishLoading` in `src/noggit/Model.cpp`
- Read `src/noggit/TextureManager.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/AsyncLoader.cpp`
- Grep `existsOnDisk|getFile|overlay|projectPath|openFile` in `src/external/blizzard-archive-library`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/AsyncObject.cpp`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Grep `void WMO::finishLoading|WMO::WMO\(` in `src/noggit/WMO.cpp`
- Grep `void blp_texture::finishLoading|blp_texture::blp_texture|void blp_texture::unload` in `src/noggit/TextureManager.cpp`
- Grep `point_light|_draw_point` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `finished = true|finished.store` in `src/noggit/Model.cpp`
- Grep `finished = true|finished.store` in `src/noggit/WMO.cpp`
- Grep `finished = true|finished.store` in `src/noggit/TextureManager.cpp`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Grep `getDiskPath` in `src/external/blizzard-archive-library`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/TextureManager.cpp`
- Grep `WMOManager` in `src/noggit/WMO.h`
- Read `src/noggit/MapView.h`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.h`
- Grep `renderer\(\)->unload\(\)|blp_texture::unload|_renderer.unload` in `src/noggit`
- Read `src/noggit/rendering/WMORender.hpp`
- Grep `void MapView::tick|void MapView::paintGL` in `src/noggit/MapView.cpp`
- Read `src/noggit/ui/Help.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Grep `void ModelRender::upload|renderPasses|_uploaded` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `void tick \(|paintGL` in `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `Reload tile|Shift\+J` in `src/noggit/ui`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `_render_passes|_uploaded` in `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `Reload tile|reload_tile|Shift \+ J` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `_draw_point_lights|_draw_ocean|Draw point` in `src/noggit/ui/tools/ViewToolbar`
- Read `src/noggit/MapView.cpp`
- Grep `_render_passes` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Grep `_draw_point_light_spheres|Point light` in `src/noggit/ui/tools/ViewToolbar`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Grep `scoped_blp_texture_reference::` in `src/noggit/TextureManager.cpp`
- Read `src/noggit/TextureManager.cpp`
- Grep `class WMOGroup` in `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Grep `_textureFilenames` in `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Grep `void Model::initCommon` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Grep `_update_every_event_loop` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Grep `filename|_filename|file_key` in `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Grep `_particles.clear|_ribbons.clear|bones.clear|_vertices.clear` in `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `MAP_VIEW` in `src/noggit/ContextObject.hpp`
- Read `src/noggit/ContextObject.hpp`
- Grep `NoggitRenderContext|_context` in `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/TextureManager.cpp`
- Grep `TextureManager::_` in `src/noggit/TextureManager.cpp`
- Read `src/noggit/MapView.h`
- Grep `getRenderContext` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/AsyncObjectMultimap.hpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `FileKey::operator==` in `src/external/blizzard-archive-library/src/Listfile.cpp`
- Grep `layer.?count|texture.?count|_draw_paintability|Show Layers` in `src/noggit`
- Grep `cheezy|_game_mode|ocean|Draw ocean|_draw_wmo_doodads` in `src/noggit`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Grep `MapView::~MapView` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Grep `~MapView|_asset_hot` in `src/noggit/MapView.h`
- Grep `function\(collect_files|macro\(collect_files` in `CMakeLists.txt`
- Grep `collect_files` in `.`
- Read `CMakeLists.txt`
- Read `cmake/cmake_function.cmake`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`

</details>

Writing the survey doc and overlay hot-reload analog next. The View-menu mapping is going in the same document.

<details><summary>84 tool call(s)</summary>

- Write `docs/retail_client_live_update.md`
- Read `src/noggit/AsyncObject.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/ModelManager.h`
- Read `src/noggit/MapView.h`
- Grep `Noggit::NoggitRenderContext _context|_context;` in `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Grep `_context` in `src/noggit/MapView.cpp`
- Grep `_context` in `src/noggit/MapView.h`
- Grep `_context` in `src/noggit/ui/tools/ViewportManager`
- Read `src/noggit/ui/tools/ViewportManager/ViewportManager.hpp`
- Grep `tick\(` in `src/noggit`
- Read `src/noggit/MapView.h`
- StrReplace `src/noggit/AsyncObject.h`
- StrReplace `src/noggit/AsyncObject.cpp`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/ModelManager.h`
- StrReplace `src/noggit/TextureManager.h`
- Read `src/noggit/Model.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/TextureManager.h`
- Read `src/noggit/Model.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/TextureManager.h`
- Read `src/noggit/WMO.h`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/TextureManager.h`
- Read `src/noggit/ModelManager.h`
- Read `src/noggit/AsyncObject.cpp`
- Grep `_bone_matrices_buf_tex` in `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `ModelRender::ModelRender` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/ModelManager.cpp`
- StrReplace `None`
- Grep `void TextureManager::unload_all` in `src/noggit/TextureManager.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/Model.cpp`
- StrReplace `src/noggit/TextureManager.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/ModelManager.cpp`
- StrReplace `src/noggit/WMO.cpp`
- Write `src/noggit/AssetHotReloader.hpp`
- Write `src/noggit/AssetHotReloader.cpp`
- Grep `hasClientData` in `src/noggit/application`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Grep `hasClientData` in `src/noggit/application`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Grep `hasClientData` in `src/noggit/application/NoggitApplication.hpp`
- Read `src/noggit/ModelManager.cpp`
- Grep `void WMOGroupRender::unload` in `src/noggit/rendering/WMOGroupRender.cpp`
- Grep `_useReplaceTextures` in `src/noggit/Model.h`
- Read `src/noggit/application/NoggitApplication.hpp`
- Grep `WMOGroup::~|WMOGroupRender::~|_render_batch_tex` in `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WMOGroupRender.hpp`
- Grep `_render_batch_tex|_uploaded` in `src/noggit/rendering/WMOGroupRender.hpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `_transparency_lookup` in `src/noggit/Model.h`

</details>

Building to catch compile errors from the overlay hot-reload changes.

<details><summary>4 tool call(s)</summary>

- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660874.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660874.txt`
- Grep `error C|Build FAILED|Build succeeded|exit_code` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660874.txt`

</details>

Retail does not ship an in-client world editor. The survey and a Noggit-side analog of the public `hotReloadModels` help text are in place. Release build succeeded.

**Docs.** [docs/retail_client_live_update.md](docs/retail_client_live_update.md) splits three systems that get mixed together:

- **`hotReloadModels`** — still in the retail Lua CVar dump (default on). Help text: reload an *active* M2 if a newer file appears in a “bin folder.” Scope is models, not ADT/WMO/DB2. The folder path and detection method are not published.
- **`GxRestart`** — graphics reset. wowdev’s “leave the tile or GXRestart” note is streaming-cache folklore, closest to Noggit’s **Shift+J** tile reload.
- **WoWEdit LiveUpdate** — Platner’s Cataclysm-era interview: a separate internal editor talking to a local client. Not in retail, no public protocol.

The same doc maps wowdev WoWEdit view toggles onto Noggit’s View menu / view toolbar, and lists what is **not** documented.

**Noggit overlay hot-reload.** While a map is open, `AssetHotReloader` (from `MapView::tick`) polls project-overlay mtimes for cached M2, WMO (including `GFID` group files), and BLP. On change it unloads GPU data, keeps instance pointers, and requeues `AsyncLoader` (BLP reloads on the GL thread via existing `blp_texture::unload`). It does **not** call `reload_tile`, so unsaved terrain edits stay.

Drop a newer `.m2` / `.wmo` / `.blp` into the project overlay for something already in the scene; within about a second the viewport should pick it up. First sight of a file is a baseline, so opening a map does not reload everything.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

Execute the selected diff-tab commit-and-push action.

---

## 🧑 User

Execute the selected diff-tab commit-and-push action.

### 🤖 Assistant

Committing only the already-staged files, then pushing `cursor/sl-927-client-sync`.

<details><summary>4 tool call(s)</summary>

- Shell `git status --short`
- Shell `git diff --cached --stat`
- Shell `git log -8 --oneline`
- Shell `git rev-parse --abbrev-ref HEAD; git status -sb`

</details>

---

## 🧑 User

can we implement a form of WoWEdit LiveUpdate?

### 🤖 Assistant

We can’t hook Blizzard’s unpublished LiveUpdate into `Wow.exe`. I’ll look at what Noggit already has for a game-like live preview and implement a practical analog in the editor.

<details><summary>4 tool call(s)</summary>

- Grep `_game_mode_camera|Game View|game_mode` in `src/noggit`
- Grep `AssetHotReloader|PreviewRenderer|second.*viewport|live.?preview` in `src/noggit`
- Read `docs/retail_client_live_update.md`
- Grep `_fps_mode|_draw_fog|_draw_wireframe|_draw_lines` in `src/noggit/MapView.h`

</details>

#### ❓ Asked: What should LiveUpdate mean here?
- Blizzard LiveUpdate talked from WoWEdit to a running Wow.exe. That protocol is unpublished, so we will not hook the retail client. Which Noggit analog do you want? _(options: In-editor Game View: one click hides grids/gizmos/overlays and matches player-like fog, lighting, and camera (WoWEdit “match in-game view”), Detached live preview window sharing the same in-memory map (editor in one window, player-like view in the other), Auto-write edited tiles/objects to the project overlay as you work (client still needs leave-tile / restart; no Wow.exe hook), Game View toggle plus detached preview window (both in Noggit, same World))_

Marlamin’s upconverter path is the right analog. I’ll look up how that semi-live client update worked, then see what we can reuse without reverse-engineering `Wow.exe`.

<details><summary>108 tool call(s)</summary>

- WebSearch "Marlamin MapUpconverter live update WoW client ADT"
- Grep `mapupconverter|MapUpconverter|marlamin|LiveUpdate|live.?update` in `.`
- WebSearch "wow.tools MapUpconverter live reload tile game client"
- SearchConversations {"query": "mapupconverter live update", "limit": 10}
- WebFetch https://marlamin.github.io/modern-map-making/hot-reloading
- WebFetch https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/README.md
- Grep `mapupconverter|convertOnSave|clientRefresh|save_tile|saveChanged` in `src`
- Read `docs/retail_client_live_update.md`
- WebFetch https://github.com/ModernWoWTools/MapUpconverter/blob/main/MapUpconverter/Program.cs
- Grep `autosave|auto_save|saveChanged|save_current` in `src/noggit`
- WebSearch "site:marlamin.github.io modern-map-making hot-reloading clientRefresh DLL"
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- WebFetch https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/MapUpconverter/Program.cs
- WebSearch "github MapUpconverter convertOnSave FileSystemWatcher ClientRefresh site:github.com"
- Grep `save_mode|Save all|Ctrl\+S|saveChanged` in `src/noggit`
- Read `src/noggit/map_index.cpp`
- WebFetch https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/MapUpconverter/Epsilon/EpsilonConnection.cs
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Grep `void MapView::tick|AssetHotReloader|_asset_hot_reloader` in `src/noggit/MapView.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Grep `EpsilonPatchExporter|EpsilonConnection|RequestMapTileUpdate` in `src`
- Glob `**/*Epsilon*`
- Read `src/noggit/MapView.cpp`
- Grep `changed` in `src/noggit/map_index.hpp`
- WebSearch "EpsilonConnection RequestMapTileUpdate Epsilon WoW patch hot reload map tile"
- Read `src/noggit/integrations/EpsilonPatchExporter.hpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `tile->changed|setChanged` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Grep `AssetHotReloader\.cpp|EpsilonPatchExporter\.cpp` in `CMakeLists.txt`
- Read `src/noggit/integrations/MapCheckoutManager.hpp`
- Grep `ADD_TOGGLE_NS` in `src/noggit`
- Grep `#define ADD_TOGGLE|ADD_TOGGLE` in `src/noggit`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/ui/Help.cpp`
- Grep `loaded_tiles\(` in `src/noggit/map_index.hpp`
- Read `src/noggit/MapView.h`
- Grep `&MapView::saved|emit saved|void saved\(` in `src`
- Read `src/noggit/MapView.cpp`
- Grep `canSaveTile|beginSaveBatch|recordSuccessfulSave` in `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `NOGGIT_CUR_ACTION` in `src/noggit`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Grep `canSaveTile|recordBlockedSave|beginSaveBatch` in `src/noggit`
- Read `src/noggit/map_index.cpp`
- Grep `void MapTile::saveTile` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `QSettings|_settings` in `src/noggit/MapView.cpp`
- Read `docs/retail_client_live_update.md`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/BoolToggleProperty.hpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/MapView.h`
- Grep `tick \(dt\)|->tick\(` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `_mapupconverter` in `src/noggit/ui/windows/settingsPanel`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.h`
- Grep `\.tick\(|tick\(dt` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `FontNoggit::VIEW_MODE_GAME|add_tool_icon` in `src/noggit/ui/tools/ViewToolbar`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Grep `MapView::tick|::tick \(` in `src`
- Grep `void tick` in `src/noggit/ui/tools/ViewportManager`
- Read `src/noggit/MapView.cpp`
- Grep `tick` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `void tick` in `src/noggit/MapView.h`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Grep `MapView::saved|&MapView::saved|connect \(.*saved` in `src`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Grep `onSettingsSave` in `src`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `ActionManager.hpp` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `#include <noggit/AsyncLoader` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`
- Grep `pathsForSaveBatch|commitMapSaveAsync|_save_batch_tiles` in `src/noggit/integrations/MapCheckoutManager.cpp`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`
- Read `src/noggit/map_index.hpp`
- Grep `class TileRange|loaded_tiles\(\)` in `src/noggit`
- Glob `**/AsyncLoader.h*`
- Read `src/noggit/ui/Help.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `^void MapView::` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `mapupconverter_path` in `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `QDoubleSpinBox` in `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Read `src/noggit/MapView.h`

</details>

Marlamin’s path is convert-on-save, not a Wow.exe hook: Noggit writes ADTs, MapUpconverter converts them, Epsilon’s DLL refreshes the client. I’ll add a debounced auto-save of dirty tiles so that pipeline can run while you map.

<details><summary>42 tool call(s)</summary>

- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `None`
- StrReplace `None`
- StrReplace `None`
- StrReplace `None`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/ActionManager.hpp`
- Read `src/noggit/MapView.cpp`
- Grep `tickIngameLivePreview|refreshIngameLivePreviewIdleSec|_ingame_live_preview.set` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `getCurrentAction` in `src/noggit/ActionManager.hpp`
- Read `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/Help.cpp`
- StrReplace `docs/retail_client_live_update.md`
- StrReplace `docs/retail_client_live_update.md`
- Read `docs/retail_client_live_update.md`
- Read `src/noggit/MapView.h`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Grep `void save\(|refreshIngameLivePreview|tickIngameLivePreview|saveChangedTilesForIngamePreview|_ingame_…` in `src/noggit/MapView.h`
- StrReplace `docs/retail_client_live_update.md`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Grep `createGUI\(\)|setupFileMenu\(\)` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- StrReplace `None`
- Shell `cmake --build build --target noggit --config Release`
- Read `docs/retail_client_live_update.md`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/4dbda4e0-b430-49d8-9bf6-837b7b53aa32.txt`

</details>

Blizzard’s unpublished LiveUpdate protocol is still out of reach — Noggit will not hook `Wow.exe`. The working analog is the same pipeline Marlamin uses: **Noggit writes ADTs → MapUpconverter convert-on-save → Epsilon/Arctium patch → optional client refresh**.

Noggit’s half of that is in now.

**Editor → Semi-live in-game preview** waits until you pause (mouse up, no current undo action), then writes dirty loaded ADTs. No save dialogs, no undo wipe, no git commit. Idle delay is **Settings → MapUpconverter → Semi-live save delay** (default 2 seconds).

To see it in game:

1. Turn on **Semi-live in-game preview**.
2. Leave MapUpconverter running with `convertOnSave: true` and `inputDir` pointed at the Noggit project.
3. For in-client tile reload, also set `clientRefresh: true` and use MapUpconverter’s Epsilon refresh DLL. Noggit does not ship or call that DLL.

Ctrl+S is still the full save (WDL, Epsilon WDT/_lgt export, git checkout commit). Release `noggit` built cleanly.

---

## 🧑 User

<timestamp>Saturday, Sep 12, 2026, 2:48 AM (UTC-6)</timestamp>

---

## 🧑 User

<timestamp>Saturday, Sep 12, 2026, 2:48 AM (UTC-6)</timestamp>

---

## 🧑 User

<timestamp>Saturday, Sep 12, 2026, 2:48 AM (UTC-6)</timestamp>

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

Those git status commands finished in the background. I’ll check what they reported.

<details><summary>4 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660878.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660877.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660875.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660876.txt`

</details>

Those background git checks finished. You’re on `cursor/sl-927-client-sync`. The index still had the vendored `src/xtextures` BLP deletions staged, separate from the rest of the working tree.

That commit-and-push never ran; the session moved on to the MapUpconverter semi-live preview instead. Say if you want the staged texture deletions committed and pushed on their own.

---

## 🧑 User

if we are going to do a semi-live save delay, let's make saving ultra-efficient computationally

#### ❓ Asked: Semi-live save scope
- For semi-live saves, which extra work should we still do besides writing dirty ADTs? (MapUpconverter only watches *.adt LastWrite.) _(options: Dirty ADTs only — skip WDT, WDL, UID, lights JSON, git, Epsilon export, Dirty ADTs plus _lgt.wdt / lights JSON when lights actually changed, Keep the current saveChanged() work; just make the ADT write itself faster)_

### 🤖 Assistant

You want both: persist lights when they actually change, and make the ADT write itself cheap. I’ll trace the current save path and see where the cost is.

<details><summary>47 tool call(s)</summary>

- Read `src/noggit/MapTile.cpp`
- Grep `void MapTile::save\(|save_split_tile|wait_for_all_tile_updates|saveMaxUID|savePointLightsToLgtWdt|ho…` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `saveChunk|saveAlphamap|Insert\(|lADTFile\.Insert|mChunks\[i\]\[j\]->save` in `src/noggit/MapTile.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Grep `bump_adt_write_times_for_point_lights|void MapHorizon::update_horizon_tile|ensureExtents` in `src`
- Read `src/util/sExtendableArray.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `void MapChunk::save\(` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `mapIndex.changed\s*=|this->changed\s*=` in `src/noggit`
- Read `src/noggit/ModelInstance.cpp`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `changed = true|changed = false` in `src/noggit/map_index.cpp`
- Grep `saveAlpha|compress.*alpha|save\(util::sExtendableArray` in `src/noggit`
- Read `src/noggit/map_horizon.cpp`
- Grep `apply_alpha_changes|updateDoodadMapping|_alphas_changed|alpha_changed` in `src/noggit`
- Read `src/noggit/texture_set.cpp`
- Grep `ChunkUpdateFlags|registerChunkUpdate|_need_recalc` in `src/noggit/MapChunk.h`
- Grep `update_minimap_tile|getWdlheight` in `src/noggit/map_horizon.cpp`
- Read `src/noggit/World_point_lights.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `pointLightsDirty|lights.*dirty|_point_lights_dirty|persistPointLights` in `src/noggit/World.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `save_alpha|MCAL|compress` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/texture_set.hpp`
- Read `src/noggit/map_horizon.cpp`
- Grep `void ClientFile::save|void ClientFile::setBuffer` in `src`
- Read `src/noggit/texture_set.hpp`
- Read `src/noggit/texture_set.hpp`
- Read `src/external/blizzard-archive-library/src/ClientFile.cpp`
- Grep `std::vector<.*> TextureSet::save_alpha|TextureSet::save_alpha` in `src/noggit/texture_set.cpp`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/map_index.cpp`

</details>

#### 📋 Plan: Fast semi-live save

Keep semi-live on a thin save path (dirty ADTs plus lights only when they changed) and make the ADT encoder itself cheaper so both that path and Ctrl+S hitch less.

# Fast semi-live ADT save

Semi-live currently calls [`MapIndex::saveChanged`](src/noggit/map_index.cpp) from [`MapView::saveChangedTilesForIngamePreview`](src/noggit/MapView.cpp) on the GL thread during `tick()`. That is a full editor save: wait for tile updates, rewrite WDT if `mapIndex.changed`, `saveMaxUID()`, rebuild horizon + Qt minimap per tile, encode every dirty ADT, then always rewrite lights JSON + `_lgt.wdt` with round-trip verify and a second ADT mtime bump.

MapUpconverter only watches `*.adt` `LastWrite`. WDT/WDL/UID/git/Epsilon are wasted on this path. Lights JSON/`_lgt.wdt` still matter when lights actually changed.

```mermaid
flowchart LR
  idle[Idle after edits]
  dirty[Dirty ADTs]
  lights[Lights dirty]
  encode[Faster ADT encode]
  adtWrite[Write .adt]
  lgtWrite["Write JSON + _lgt.wdt"]
  bump[Bump ADT mtimes if lights-only]
  mu[MapUpconverter convertOnSave]
  idle --> dirty
  idle --> lights
  dirty --> encode --> adtWrite --> mu
  lights --> lgtWrite
  lights --> bump --> mu
```

## 1. Dedicated live-preview orchestrator (B)

Replace the `saveChanged()` call in [`MapView::saveChangedTilesForIngamePreview`](src/noggit/MapView.cpp) with `MapIndex::saveChangedForLivePreview(World*)`.

That method will:

- `wait_for_all_tile_updates()` once (queue is usually empty after the idle delay).
- Write only loaded tiles with `tile->changed`.
- Skip WDT (`MapIndex::save()`), `saveMaxUID()`, `horizon.update_horizon_tile` / `update_minimap_tile`, git `beginSaveBatch`, Epsilon export, and WDL.
- Persist lights **only** when they changed: split today’s `markPointLightsDirty()` so it sets a dedicated `_lights_dirty` flag instead of also forcing a WDT rewrite + dirtying every light-bearing ADT.
  - Terrain/object edits: write those ADTs; if `_lights_dirty`, also write JSON + `_lgt.wdt` and **do not** call `bump_adt_write_times_for_point_lights` (the ADT writes already update mtime).
  - Lights-only: write JSON + `_lgt.wdt`, then bump mtimes of ADTs that contain lights so MapUpconverter still fires. Do **not** re-encode unchanged terrain ADTs.
- Fast lights write: reuse [`savePointLightsToLgtWdt`](src/noggit/map_index.cpp) but skip `verify_lgt_round_trip`, JSON re-read, overflow `QMessageBox`, and the extra mtime bump when ADTs were just written.

Ctrl+S keeps today’s `saveChanged()` behavior (WDT, UID, horizon, full lights verify). Encoder speedups in section 2 apply to both.

Defer the live save with `QTimer::singleShot(0)` after `paintGL` so encode does not sit between `tick()` and `draw_map()`.

## 2. Make ADT encode cheaper (C)

Hot spots in [`MapTile::save`](src/noggit/MapTile.cpp) / [`MapChunk::save`](src/noggit/MapChunk.cpp):

- **`TextureSet::updateDoodadMapping()`** runs on every chunk with 2+ layers, every save (~64×64 alpha samples per unit). [`apply_alpha_changes()`](src/noggit/texture_set.cpp) is already a no-op without `tmp_edit_values`. Add `_doodad_mapping_dirty`, set it when alphamaps/layers change, and skip the mapping rebuild when clean. Height / MCCV / hole / doodad-move saves stop paying this.
- **Stop per-save chatter:** drop `LogDebug` per texture/model; skip `Log << Saving ADT` on the live path; stop constructing `QSettings` in `saveTile` (pass cached `use_mclq` or read once). [`ClientFile::save`](src/external/blizzard-archive-library/src/ClientFile.cpp) prints to `std::cout` on every file — add a quiet write or write the overlay path with `ofstream` from the ADT buffer.
- **Fewer copies / reallocs:** `sExtendableArray::Reserve` (~2–4 MB) before MVER; avoid `Insert` mid-buffer for MTEX/MMDX/MWMO (append/`Extend` at end). Skip `data_up_to()` + `setBuffer()` extra copies when possible (`data_up_to` already copies the whole ADT).
- **`ensureExtents()`** is already gated on `_need_recalc_extents`; leave it.

Do not rewrite chunk layout or skip MCAL/MCVT — wowlib still owns on-disk meaning. Do not encode on a worker thread (`MapTile` is not thread-safe).

## 3. Docs

One paragraph in [`docs/retail_client_live_update.md`](docs/retail_client_live_update.md): semi-live writes dirty ADTs (and lights files only when lights changed); Ctrl+S remains the full save.

## Out of scope

- MapUpconverter / Epsilon DLL / `Wow.exe`
- Caching encoded MCAL bytes (possible later if height-only saves are still slow)
- Changing Ctrl+S to skip WDT/WDL/UID


---

## 🧑 User

Fast semi-live ADT save

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I’ll start with the live-preview save orchestrator, then speed up ADT encode and lights writes.

<details><summary>46 tool call(s)</summary>

- Read `src/noggit/map_index.hpp`
- Read `src/util/sExtendableArray.hpp`
- Read `src/noggit/texture_set.hpp`
- Read `src/noggit/MapTile.h`
- Grep `markPointLightsDirty|savePointLights|saveChanged` in `src/noggit`
- Grep `void setBuffer|void save\(` in `src/external/blizzard-archive-library`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Grep `nTextures\s*=|eraseTexture|addTexture|setAlphamaps|convertToBigAlpha|convertToOldAlpha|_doodadMappin…` in `src/noggit/texture_set.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `getDiskPath` in `src/external/blizzard-archive-library`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/map_index.cpp`
- Read `docs/retail_client_live_update.md`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/util/sExtendableArray.ipp`
- Read `src/noggit/texture_set.cpp`
- Grep `void TextureSet::swap_layers|void TextureSet::merge_layers|void TextureSet::setNTextures|void Textur…` in `src/noggit/texture_set.cpp`
- Read `src/external/blizzard-archive-library/src/ClientFile.cpp`
- Read `src/noggit/adt/AdtCommon.hpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `saveTile\(world\)` in `src/noggit`
- Read `src/noggit/map_index.cpp`
- Glob `**/AdtCommon.*`
- Read `src/noggit/map_index.cpp`
- Grep `file_key\(` in `src/noggit/MapTile.h`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/adt/AdtCommon.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `_file_key` in `src/noggit/MapTile.h`
- Read `src/noggit/MapTile.h`

</details>

Implementing the thin live-preview save path and encoder speedups together, starting with core APIs.

<details><summary>51 tool call(s)</summary>

- StrReplace `src/util/sExtendableArray.hpp`
- StrReplace `src/util/sExtendableArray.hpp`
- StrReplace `src/util/sExtendableArray.cpp`
- StrReplace `src/util/sExtendableArray.cpp`
- StrReplace `src/external/blizzard-archive-library/include/ClientFile.hpp`
- StrReplace `src/external/blizzard-archive-library/src/ClientFile.cpp`
- StrReplace `src/external/blizzard-archive-library/src/ClientFile.cpp`
- StrReplace `src/noggit/adt/AdtCommon.hpp`
- StrReplace `src/noggit/adt/AdtCommon.hpp`
- Read `src/noggit/adt/AdtCommon.cpp`
- Read `src/external/blizzard-archive-library/src/ClientFile.cpp`
- StrReplace `src/noggit/adt/AdtCommon.cpp`
- StrReplace `src/noggit/adt/AdtCommon.cpp`
- StrReplace `src/noggit/adt/AdtCommon.hpp`
- StrReplace `src/noggit/map_index.hpp`
- StrReplace `src/noggit/map_index.hpp`
- StrReplace `src/noggit/map_index.hpp`
- StrReplace `src/noggit/map_index.cpp`
- StrReplace `src/noggit/map_index.cpp`
- StrReplace `src/noggit/map_index.cpp`
- StrReplace `src/noggit/MapTile.h`
- StrReplace `src/noggit/MapTile.h`
- StrReplace `src/noggit/MapTile.h`
- Read `src/noggit/adt/SplitAdtWriter.hpp`
- Read `src/noggit/MapTile.h`
- StrReplace `src/noggit/adt/SplitAdtWriter.hpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `None`
- Read `src/noggit/MapTile.cpp`
- Grep `#include <noggit/adt` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- Grep `write_adt_file|void save_split_tile` in `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Grep `util::sExtendableArray file` in `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`

</details>

---

## 🧑 User

Fast semi-live ADT save

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

<details><summary>99 tool call(s)</summary>

- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- StrReplace `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- StrReplace `src/noggit/map_index.cpp`
- StrReplace `src/noggit/map_index.cpp`
- Grep `saveChangedForLivePreview|hasLivePreviewWork|_lights_dirty|markPointLightsDirty|savePointLightsToLgt…` in `src`
- Grep `updateDoodadMapping|_doodad_mapping` in `src`
- Read `src/noggit/map_index.hpp`
- Grep `retail_client_live_update|semi-live|ingame_live` in `docs`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/map_index.hpp`
- Glob `**/retail_client*.md`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/texture_set.hpp`
- Read `src/noggit/MapView.cpp`
- Grep `mapIndex\.changed|has_unsaved|_lights_dirty` in `src/noggit`
- Grep `void TextureSet::(addTexture|eraseTexture|eraseTextures|swap_layers|merge_layers|setAlphamaps|conver…` in `src/noggit/texture_set.cpp`
- Grep `live_update|semi-live|ingame_live` in `.`
- Grep `LogDebug|data_up_to|setBuffer|Reserve|Append` in `src/noggit/MapTile.cpp`
- Read `src/noggit/adt/AdtCommon.cpp`
- Read `src/noggit/MapView.h`
- Grep `QTimer` in `src/noggit/MapView.cpp`
- Grep `#include <QTimer>` in `src/noggit/MapView.h`
- Grep `changed = true|if \(changed\)|this->changed` in `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `TextureSet::TextureSet|apply_alpha_changes|nTextures` in `src/noggit/texture_set.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `write_adt_file|take_up_to` in `src/noggit/adt`
- Glob `docs/**/*.md`
- Read `src/util/sExtendableArray.hpp`
- Grep `void ClientFile::save|setBuffer\(std::vector` in `src/external/blizzard-archive-library`
- Grep `retail_client_live_update|Semi-live in-game` in `.`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `bool TextureSet::apply_alpha_changes` in `src/noggit/texture_set.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `take_up_to|write_overlay_file|data_up_to` in `src/noggit/MapTile.cpp`
- Grep `ingame_live_preview|Semi-live` in `src/noggit/ui`
- Read `docs/map_lights_json_mapupconverter.md`
- Grep `Semi-live|ingame_live` in `src/noggit/ui/Help.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `ingame_live_preview` in `src/noggit/MapView.cpp`
- Grep `ingame_live_preview` in `src/noggit/ui/windows/settingsPanel`
- Grep `setNTextures|paintTexture` in `src`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/adt/SplitAdtWriter.hpp`
- Grep `ingame_live_preview_idle` in `src/noggit/ui/windows`
- Read `src/noggit/MapView.cpp`
- Grep `MapUpconverter|live_preview` in `src/noggit/ui/windows/settingsPanel`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/util/sExtendableArray.cpp`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`
- Grep `retail_client_live_update` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`
- Grep `Log << \"Saving` in `src/noggit/adt`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `_ingame_live_preview` in `src/noggit/MapView.h`
- Read `src/noggit/MapTile.h`
- Glob `docs/**`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`
- Read `src/external/blizzard-archive-library/src/ClientFile.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Grep `beginSaveBatch` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `python -c " import json path=r'C:\\Users\\donal\\.cursor\\projects\\c-Users-donal-Desktop-noggit-red-upstream\\agent-transcripts\\86f2411b-cb10-4f86-b42b-fc2b05a94054\\86f2411b-cb10-4f86-b42b-fc2b05a9…`
- Read `src/noggit/adt/AdtCommon.hpp`
- Grep `#include <noggit/map_index` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `python -c "import json; path=r'C:\\Users\\donal\\.cursor\\projects\\c-Users-donal-Desktop-noggit-red-upstream\\agent-transcripts\\86f2411b-cb10-4f86-b42b-fc2b05a94054\\86f2411b-cb10-4f86-b42b-fc2b05a9…`
- Shell `python -c " import json path=r'C:\\Users\\donal\\.cursor\\projects\\c-Users-donal-Desktop-noggit-red-upstream\\agent-transcripts\\86f2411b-cb10-4f86-b42b-fc2b05a94054\\86f2411b-cb10-4f86-b42b-fc2b05a9…`
- Shell `python -c " import json, pathlib path=r'C:\\Users\\donal\\.cursor\\projects\\c-Users-donal-Desktop-noggit-red-upstream\\agent-transcripts\\86f2411b-cb10-4f86-b42b-fc2b05a94054\\86f2411b-cb10-4f86-b42b…`
- Read `docs/retail_client_live_update.md`

</details>

### 🤖 Assistant

I'll wire the live-preview save through MapView, skip doodad-mapping rebuilds when alphamaps are clean, and document the thin save versus Ctrl+S.

<details><summary>83 tool call(s)</summary>

- StrReplace `src/noggit/map_index.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/texture_set.hpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `docs/retail_client_live_update.md`
- Read `src/noggit/texture_set.hpp`
- Read `src/noggit/texture_set.cpp`
- Read `docs/retail_client_live_update.md`
- StrReplace `src/noggit/texture_set.hpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.hpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- Grep `alphamaps\[|->setAlpha\(|getAlphamaps\(\)` in `src`
- Read `src/noggit/map_index.cpp`
- Read `src/util/sExtendableArray.cpp`
- Grep `#include <noggit/adt/AdtCommon` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `paintGL|tick\(` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `markDirty\(` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `markDirty|setAlphamaps|tmp_edit` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `setAlphamaps|setNTextures` in `src/noggit/Action.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `save_split_tile|friend` in `src/noggit/MapTile.h`
- Read `src/noggit/MapTile.h`
- StrReplace `src/noggit/map_index.cpp`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`
- Grep `bump_adt_write_times_for_point_lights` in `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `Insert \(` in `src/noggit/adt`
- Grep `lADTFile\.Insert` in `src/noggit/MapTile.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/Selection.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/noggit/adt/SplitAdtWriter.cpp`
- StrReplace `src/external/blizzard-archive-library/include/ClientFile.hpp`
- Read `src/noggit/map_index.cpp`
- Grep `file\.Insert` in `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`
- Read `src/noggit/MapView.cpp`
- Grep `markPointLightsDirty|persistPointLightsToDisk|savePointLights\(` in `src`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

The `data()` accessor collides with the member of the same name on MSVC. I'll rename those helpers and rebuild.

<details><summary>13 tool call(s)</summary>

- Grep `sExtendableArray.*\.(data|size)\(|lADTFile\.(data|size)\(|file\.(data|size)\(\)` in `src`
- Read `src/util/sExtendableArray.hpp`
- Read `src/util/sExtendableArray.ipp`
- Grep `\.data\(\)|\.size\(\)` in `src`
- Read `src/util/sExtendableArray.cpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- StrReplace `src/util/sExtendableArray.hpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660879.txt`
- Shell `cmake --build build --target noggit --config Release`
- Read `src/noggit/MapTile.h`
- StrReplace `src/noggit/MapTile.h`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/660880.txt`

</details>

Semi-live preview now uses a thin save path, and ADT encode is cheaper for that path and for Ctrl+S. Release `noggit` built successfully.

**Semi-live save** (`MapIndex::saveChangedForLivePreview`)
- After the idle delay, encode is deferred with `QTimer::singleShot(0)` so it does not sit between `tick()` and `draw_map()`.
- Writes only dirty loaded ADTs.
- Writes `{map}_lights.json` / `_lgt.wdt` only when lights actually changed.
- Lights-only: bumps those ADT mtimes so MapUpconverter still fires; skips the extra bump when ADTs were just written.
- Skips WDT, UID, horizon/minimap, git, Epsilon export, lights round-trip verify, and overflow dialogs.

**Lights dirty flag**
- `markPointLightsDirty()` sets `_lights_dirty` only. It no longer dirties every light-bearing ADT or forces a WDT rewrite.

**Faster ADT encode** (Ctrl+S too)
- `updateDoodadMapping()` runs only when alphamaps/layers changed.
- ADT buffers are reserved (~4 MB); MTEX/MMDX/MWMO append at the end; overlay write avoids extra copies and stdout chatter.
- `use_mclq_liquids_export` is read once per save batch.

**Ctrl+S** is unchanged: full save (WDT, UID, horizon, lights verify, git).

Details are in `docs/retail_client_live_update.md`.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

turning on fog disables skybox rendering

### 🤖 Assistant

I'll look at how fog and skybox drawing are wired together so we can see why enabling fog turns the skybox off.

<details><summary>35 tool call(s)</summary>

- Grep `skybox|draw_sky|_draw_sky|drawSky` in `src`
- Grep `draw_fog|_draw_fog|fog` in `src`
- Grep `skybox|Skybox|draw_sky` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `draw_skybox|drawSky|skybox` in `src/noggit/Sky.cpp`
- Grep `draw_fog|_draw_fog` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `unfogged|sky_atmos|FogColor_FogOn|modern_fog` in `src/noggit/rendering`
- Grep `unfogged|sky_atmos` in `src/noggit/rendering`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WMORender.cpp`
- Grep `atmosphere_sky_amount|atmosphere_fog` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `atmosphere_sky_amount|atmosphere_fog_color` in `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `force_unfogged|unfogged` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `struct M2RenderState` in `src`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `unfogged` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `unfogged|FogColor_FogOn` in `src/noggit/rendering/glsl`
- Grep `unfogged|FogColor` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `void.*draw` in `src/noggit`
- Glob `**/*horizon*`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `camera_dist` in `src/noggit/rendering/glsl/m2_vert.glsl`
- Grep `prepareDraw\(` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

Skyboxes stay camera-centered but are scaled to hundreds of yards, so when Fog is on the M2 shader fogs them out. The draw path sets `unfogged`, then each batch overwrites that from the model’s render flags. I’ll keep `unfogged` locked for skybox draws.

<details><summary>9 tool call(s)</summary>

- StrReplace `src/opengl/types.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Turning on **View → Draw fog** was fogging the skybox into a solid fog color.

The dome is centered on the camera, but Noggit scales it to hundreds of yards so the near plane does not slice the cloud sheets. Distance fog then treats those vertices as far away. The skybox draw did set `unfogged`, then each M2 batch overwrote that from the model’s render flags (skyboxes usually do not have the unfogged bit).

Skybox (and WMO skybox / stars) draws now keep `unfogged` locked for every pass. Terrain, doodads, and WMOs still fog normally. Rebuild succeeded.

---

## 🧑 User

the ramp tool should update in real time and use the gizmo actor to move the points around

### 🤖 Assistant

I'll look at how the ramp tool currently draws and edits points, then compare that with the existing gizmo actor so we can drive live updates from it.

<details><summary>73 tool call(s)</summary>

- Grep `RampCreation|ramp_tool|RampTool|_ramp` in `src`
- Glob `**/*Ramp*`
- Grep `ViewportGizmo|gizmo` in `src/noggit`
- Read `src/noggit/ui/RampCreationTool.hpp`
- Read `src/noggit/ui/RampCreationTool.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `applyTerrainRamp|drawRampPreview|_ramp_point|_transform_gizmo` in `src`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.hpp`
- Grep `handleTransformGizmo|gizmo.*point.?light|_point_light_gizmo|ManipulateDecompose` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `gizmo.?actor|Actor|manipulate.*gizmo` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.cpp`
- Grep `tryRampTerrainPick|leftMouse` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `preview.*terrain|tmp_edit|live.*height|registerChunkTerrainChange` in `src/noggit`
- Read `src/noggit/tools/AreaTriggerTool.cpp`
- Read `src/noggit/ui/HelperModels.h`
- Grep `renderImGui|manipulate_gizmo` in `src/noggit/tools`
- Read `src/noggit/MapView.cpp`
- Grep `registerChunkTerrainChange|restore.*terrain|_chunk_terrain` in `src/noggit/Action.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/Action.cpp`
- Grep `flattenTerrain|onTick|leftMouse` in `src/noggit/tools`
- Read `src/noggit/tools/FlattenBlurTool.cpp`
- Grep `beginAction.*eCHUNKS_TERRAIN` in `src/noggit`
- Read `src/noggit/tools/AreaTriggerTool.cpp`
- Grep `restoreFromPre|undo\(|_chunk_terrain_pre` in `src/noggit/Action.hpp`
- Read `src/noggit/Action.hpp`
- Grep `void MapChunk::registerChunkUpdate` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/World.cpp`
- Grep `mapIndex.setChanged` in `src/noggit/World.cpp`
- Read `src/noggit/World.cpp`
- Grep `Sphere::getInstance|_sphere_render` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `void MapView::enableGizmoBar|void MapView::disableGizmoBar` in `src/noggit/MapView.cpp`
- Grep `for_all_chunks_in_range` in `src/noggit/World.h`
- Read `src/noggit/MapChunk.h`
- Grep `registerChunkUpdate` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `#include <external/glm/gtx/matrix_decompose` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `setChanged|endAction` in `src/noggit/ActionManager.cpp`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/World.cpp`
- Grep `mVertices` in `src/noggit/MapChunk.h`
- Read `src/noggit/World.h`
- Read `src/noggit/World.h`
- Read `src/noggit/MapView.cpp`
- Grep `glm::value_ptr|eulerAngleXYZ` in `src/noggit/MapView.cpp`
- Read `src/noggit/World.cpp`
- Grep `void MapTile::registerChunkUpdate` in `src/noggit/MapTile.cpp`
- Read `src/noggit/World.cpp`
- Grep `setChanged` in `src/noggit/ActionManager.cpp`
- Read `src/noggit/ActionManager.cpp`
- Grep `void Action::finish|setChanged` in `src/noggit/Action.cpp`
- Read `src/noggit/Action.cpp`
- Grep `setChanged|changed =` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `changed = true|tile->changed` in `src/noggit/MapTile.h`
- Grep `mt->changed|changed = true` in `src/noggit`
- Grep `std::atomic.*changed|bool changed` in `src/noggit/MapTile.h`
- Read `src/noggit/MapTile.h`
- Grep `->changed = true|\.changed = true` in `src`
- Read `src/noggit/MapView.cpp`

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

the ramp tool should update in real time and use the gizmo actor to move the points around

<details><summary>6 tool call(s)</summary>

- Grep `changed` in `src/noggit/World.inl`
- Read `src/noggit/World.inl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `draw_map` in `src/noggit`

</details>

### 🤖 Assistant

I'll pick up the ramp tool work from the investigation: live terrain updates plus ImGuizmo handles on the endpoints. First I'll read the current tool, apply path, and how other gizmos are wired.

<details><summary>100 tool call(s)</summary>

- Read `src/noggit/ui/RampCreationTool.hpp`
- Read `src/noggit/ui/RampCreationTool.cpp`
- Grep `ramp|_ramp` in `src`
- Grep `ImGuizmo::Manipulate|IsUsing|IsOver|enableGizmoBar` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Grep `applyTerrainRamp|for_all_chunks_in_rect` in `src`
- Read `src/noggit/World.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `registerChunkTerrainChange|registerChunkUpdate` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `handleTransformGizmo|_transform_gizmo|_gizmo_on` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/World.inl`
- Grep `mVertices|mapbufsize` in `src/noggit/MapChunk.h`
- Grep `drawSphere|_sphere_render|SphereRender` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/World.inl`
- Read `src/noggit/World.h`
- Grep `void MapView::mousePressEvent|doSelection\(` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `void World::recalc_norms` in `src/noggit/World.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `getChunkAt|int px|int py` in `src/noggit`
- Read `src/noggit/World.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `hideEvent|closeEvent|WA_DeleteOnClose` in `src/noggit/ui`
- Read `src/noggit/MapView.cpp`
- Grep `getChunk\(` in `src/noggit/MapTile.h`
- Read `src/noggit/World.cpp`
- Read `src/noggit/World.h`
- Grep `#include` in `src/noggit/MapView.cpp`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.cpp`
- Grep `glm/gtx/matrix_decompose|imgui.h|ImGuizmo` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `void MapChunk::registerChunkUpdate|void MapTile::registerChunkUpdate` in `src/noggit`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.hpp`
- Grep `onRampCreateRequested|_ramp_gizmo` in `src/noggit/MapView.h`
- Read `src/noggit/ui/tools/PointLightTool.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/World.h`
- Grep `index\.x|TileIndex index` in `src/noggit/MapTile.h`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/MapTile.cpp`
- Grep `imgui.h` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `getTile\(` in `src/noggit/map_index.hpp`
- Read `src/noggit/World.h`
- Read `src/noggit/World.h`
- Grep `ActionManager|Action.hpp` in `src/noggit/MapView.h`
- Read `src/noggit/TileIndex.hpp`
- Grep `drawRampPreview` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `ActionManager|NOGGIT_CUR_ACTION|NOGGIT_ACTION_MGR` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/World.cpp`
- Grep `getTile\(` in `src/noggit/map_index.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/FlattenTool.cpp`
- Grep `MapTile\* MapIndex::getTile` in `src/noggit`
- Read `src/noggit/World.h`
- Grep `#include.*World.inl` in `src/noggit`
- Read `src/noggit/TileIndex.hpp`
- Grep `getTile` in `src/noggit/map_index.hpp`
- Grep `px\s*=` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `mChunks\[` in `src/noggit/MapTile.cpp`
- Grep `MapView::~MapView|_ramp_tool_window` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `drawRampPreview` in `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `void drawRampPreview|void drawBrushCursor` in `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `doSelection\(` in `src/noggit/MapView.cpp`
- Grep `void Sphere::draw` in `src/noggit/rendering`
- Read `src/noggit/ui/tools/ViewportGizmo/ViewportGizmo.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/rendering/Primitives.cpp`
- Grep `void draw\(` in `src/noggit/rendering`
- Glob `**/Primitives.hpp`
- Grep `terrainMode` in `src/noggit/MapView.h`
- Grep `#define terrainMode|editing_mode terrainMode|terrainMode =` in `src/noggit`
- Read `src/noggit/Selection.h`
- Read `src/noggit/World.h`
- Read `src/noggit/ActionManager.hpp`
- Grep `NOGGIT_CUR_ACTION` in `src/noggit`

</details>

I’ll wire live terrain updates from a vertex snapshot and put the existing translate gizmo on the selected ramp endpoint.

<details><summary>60 tool call(s)</summary>

- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/ui/RampCreationTool.hpp`
- Read `src/noggit/ui/RampCreationTool.hpp`
- Read `src/noggit/ui/RampCreationTool.hpp`
- StrReplace `src/noggit/ui/RampCreationTool.hpp`
- Write `src/noggit/ui/RampCreationTool.cpp`
- StrReplace `None`
- StrReplace `None`
- StrReplace `None`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `void setChanged` in `src/noggit/map_index.hpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/RampCreationTool.cpp`
- StrReplace `src/noggit/ui/RampCreationTool.cpp`
- Read `src/noggit/ui/RampCreationTool.hpp`
- Read `src/noggit/ui/RampCreationTool.cpp`
- StrReplace `src/noggit/ui/RampCreationTool.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/ui/RampCreationTool.cpp`
- Grep `drawRampPreview` in `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/54035.txt`

</details>

The ramp tool now sculpts terrain as you work, and the endpoints use the same translate gizmo as other viewport actors.

**Live terrain.** After both points are set, moving a point, dragging a slider, or picking a new location restores the original heights and reapplies the ramp immediately. **Create Ramp** still commits that result as an undo step. Closing the window without Create puts the terrain back.

**Gizmo.** Colored handles mark the two points (green first, orange second). Click a handle to select it, then drag the translate gizmo. Pick First / Pick Second still place points on the terrain.

The overlay gizmo bar is shown when the ramp window opens so world/local mode is available; translation is forced for the endpoints.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The Release build finished successfully (`build\bin\Release\noggit.exe`). The ramp tool’s live terrain updates and endpoint gizmo are in that binary.
