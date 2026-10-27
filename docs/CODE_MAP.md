# Code map (for agents)

Where things live, so you can jump straight to the right file instead of exploring.
All paths are under `src/noggit/` unless noted. Format questions: wowlib wins (see CLAUDE.md).

## Huge files: Grep for the symbol, then Read only that range

| Lines | File |
|---|---|
| 7.5k | `MapView.cpp` (main editor window: menus, actions, save, input, tool switching) |
| 5.4k | `rendering/WorldRender.cpp` (frame draw, minimap render, culling) |
| 5.1k | `World.cpp` (world state + edit operations: terrain, objects, liquids, selection) |
| 3.1k | `MapChunk.cpp` (MCNK: heights, normals, holes, alpha, MCNK save) |
| 2.9k | `Sky.cpp` (Light/LightParams sky, fog, colours) |
| 2.7k | `rendering/ModelRender.cpp` (M2 draw, particles/ribbons batches) |
| 2.5k | `MapTile.cpp` (ADT tile load + monolithic/split save) |
| 2.5k | `map_index.cpp` (WDT, tile grid, load/unload, save loops, UIDs, point lights) |

## Map data: load and save

- **WDT / tile grid / save loops:** `map_index.*`.
  - Single tile: `saveTile`.
  - Dirty tiles: `saveChanged`.
  - Everything: `saveall`.
  - Point lights: `savePointLights`.
- **ADT tile:** `MapTile.*` → `MapTile::save` (WotLK monolithic) and `save_split_tile` (SL `.adt`/`_tex0`/`_obj0`).
- **Split / LOD ADT:** `adt/SplitAdtLoader.*`, `adt/SplitAdtWriter.*`, `adt/LodAdt.*`. Shared helpers are in `adt/AdtCommon.*` and `adt/AdtTileReader.*`.
- **MCNK chunk:** `MapChunk.*` (`save`, `save_tex0_mcnk`, `save_obj0_mcnk`). Textures and alpha are in `texture_set.*` and `Alphamap.*`.
- **Liquids:**
  - MH2O: `TileWater.*`, then `ChunkWater.*`, then `liquid_layer.*`.
  - MCLQ: `ChunkWater::save_mclq`.
  - WMO liquids: `wmo_liquid.*`.
  - Liquid textures: `rendering/LiquidTextureManager.*`.
- **WDL horizon:** `map_horizon.*` (`save_wdl`, `reload_from_disk`). LOD terrain is `adt/LodAdt.*` + `rendering/LodAdtRender.*`.
- **Raw chunk parsing:** `format/ChunkReader.*`.

## Models and textures

- **M2:**
  - Model: `Model.*`, file parsing in `m2/M2Loader.*`.
  - Placed instances: `ModelInstance.*`.
  - Cache: `ModelManager.*`.
  - Particles: `Particle.*`.
  - Drawing: `rendering/ModelRender.*`.
- **WMO:** `WMO.*`, `wmo/WmoRootLoader.*`, `wmo/WmoGroupLoader.*`, `WMOInstance.*`. Drawing is in `rendering/WMORender.*` and `rendering/WMOGroupRender.*`.
- **Missing-model magenta box:** `setup_missing_placeholder` in `Model.*` / `WMO.*`.
- **BLP textures / texture arrays:** `TextureManager.*`.
- **Async loading:** `AsyncLoader.*`, `AsyncObject.*`.
- **Asset hot-reload:** `AssetHotReloader.*`.

## Client databases

- **DB2 (WDC3) reading:** `db2/ClientDb2Table.*`. It uses WoWDBDefs `.dbd` files from `dist/definitions/` (outside `src/noggit/`).
- **DB2 writing:** `src/external/blizzard-database-library` (`BlizzardDatabase::SaveTable`).
- **Old DBC:** `DBC.*`, `DBCFile.*`.
- **Fallback CSVs for Light/Liquid tables:** `src/db2/*.csv` (several MB; never Read them whole).
- **Modern lights (SL):**
  - `ModernLightDb2Loader.*`, `ModernLightTables.*`.
  - Point and spot lights in the world: `World_point_lights.cpp`.
  - `map_lights/*` (`_lights.json` manifest, light catalog).
- **Listfile (FileDataID ↔ path):** `project/WowExportListfileDownload.*`. The 23 MB data file is `dist/listfile/` (never Read it).

## Editor UI and tools

- **Tool logic:** `tools/*Tool.*` (one per editor mode).
- **Tool panels:** `ui/` and `ui/tools/*` (LightEditor, MapCreationWizard, PointLightEditor, AssetBrowser, ChunkManipulator, …).
- **Windows:** `ui/windows/*`.
  - Main shell: `noggitWindow/NoggitWindow.cpp`.
  - Settings: `settingsPanel/SettingsPanel.cpp`.
  - Project selection/creation.
- **Undo/redo:** `Action.*`, `ActionManager.*`.
- **Selection:** `Selection.*`.
- **Camera:** `Camera.*`.
- **Brushes:** `Brush.*`, `BrushFalloffCurve.*`.
- **Scripting (Lua brushes):** `scripting/*`.

## Project, Git, export

- **Project files:** `project/ApplicationProject*.{h,cpp}`. Settings come from `application/Configuration/*`.
- **Git checkout / Force Pull:** `integrations/MapCheckoutManager.*`, `integrations/GitCommandRunner.*`.
- **Backups:** `integrations/MapBackupManager.*` (+ `ui/MapBackupWindow.*`).
- **Live client preview:**
  - Epsilon patch export: `integrations/EpsilonPatchExporter.*`.
  - Lights JSON: `integrations/MapLightsJsonInjector.*`.
  - Tile refresh: `integrations/ClientTileRefresh.*`.
- **Build number / window title:** `BuildInfo.*`, `Branding.hpp`.

## Not ours: skipped by Grep (see `.ignore`); search them only by giving the path

- `src/external/` (vendored libs + submodules).
- `dist/` (definitions, listfile, themes).
- `src/db2/*.csv`.
- `docs/cursor-history/` (past Cursor chats; index in its `README.md`).
