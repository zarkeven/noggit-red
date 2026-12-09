# let's allow users to actually create new maps with the split ADTs that we can al…

- Cursor conversation `14eb37a6-b512-4d65-a306-8e06cd53566e`
- Last activity: 2026-08-21 23:36

---

## 🧑 User

let's allow users to actually create new maps with the split ADTs that we can already read

### 🤖 Assistant

I'll start by tracing how split ADTs are already read and how new-map creation works today, so we can plan a create path that matches the existing format.

<details><summary>4 tool call(s)</summary>

- Subagent (explore): Explore split ADT reading — Explore the Noggit codebase at C:\Users\donal\Desktop\noggit-red-upstream to understand how "split ADTs" are currently read/loaded. Return a detailed report covering: 1. What "split ADTs" means in this project (file naming, layout, WDT flags, _obj0/_tex0/_lod, etc.) 2. Key files and functions that d…
- Subagent (explore): Explore wowlib split ADT — Explore C:\Users\donal\Desktop\wowlib (skarndev/wowlib) as the format oracle for WoW ADT/WDT split tiles. Find and report: 1. How split ADTs are defined (file layout, WDT flags, ADT variants like root, _obj, _tex, _lod) 2. How NEW maps / empty tiles should be written for split format 3. Any writers …
- Glob `**/*.{md,hpp,h,cpp}`
- Grep `split.?adt|_obj0|_tex0|_lod0|createMap|new map|NewMap` in `.`

</details>

Found the map-creation wizard and split-ADT merge path. Next I’ll read how new maps are written versus how split tiles are loaded.

<details><summary>101 tool call(s)</summary>

- Grep `split.?adt|_tex0|_obj0|mphd|MPHD|use_split|split_files` in `.`
- Read `TO_DO.md`
- Read `docs/sl_927_client_data.md`
- Read `src/noggit/adt/AdtCommon.hpp`
- Read `src/noggit/adt/AdtCommon.cpp`
- Read `src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/adt/SplitAdtLoader.cpp`
- Glob `**/*SplitAdt*`
- Grep `saveTile|saveADT|write.*adt|split.*write|save_split|_tex0` in `src/noggit`
- Grep `split.?adt|_tex0|_obj0|FLAG_.*SPLIT|mHasSplit` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/adt/SplitAdtWriter.hpp`
- Glob `**/*SplitAdtWriter*`
- Read `src/noggit/adt/SplitAdtLoader.hpp`
- Read `src/noggit/MapTile.cpp`
- Grep `save_split_tile|SplitAdtWriter|create_empty|addTile|FLAG_|client_uses_modern` in `src/noggit`
- Read `src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/adt.hpp`
- Read `C:/Users/donal/Desktop/wowlib/.claude/context/adt-architecture.md`
- Read `src/noggit/MapHeaders.h`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `SplitAdt|save_split|MDID|MHID|MAID` in `.`
- Grep `createMapSettingsTab|_is_big_alpha|expansion` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/adt.hpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `SplitAdt|AdtTileReader|MapCreationWizard` in `.`
- Grep `Map\.db2|gMapDB|saveMap|ClientVersion::|project.*version|isWotlk|WOTLK` in `src`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/ui/windows/noggitWindow/NoggitWindow.cpp`
- Read `src/noggit/ui/windows/noggitWindow/NoggitWindow.cpp`
- Read `src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.cpp`
- Grep `Map\.db2|addRecord|BlizzardDatabase.*Map|save.*db2` in `src/noggit`
- Grep `SplitAdtWriter|AdtTileReader|AdtCommon` in `.`
- Read `src/noggit/project/ApplicationProject.h`
- Read `src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.cpp`
- Glob `**/*BuildMapList*`
- Grep `ClientDatabase|clientDatabase|Map\.db2|getTable\(\"Map\"` in `src`
- Read `src/noggit/MapTile.cpp`
- Grep `adt/` in `.`
- Grep `SaveTable|WriteTable|AddRecord|SaveDatabase|WriteRecord` in `src`
- Read `src/noggit/ui/windows/noggitWindow/components/BuildMapListComponent.cpp`
- Read `src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.cpp`
- Grep `noggit/adt|MapTile.cpp|AdtTile` in `.`
- Grep `write_file|write_to` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt`
- Grep `listfile\.csv|addFile|registerFile|FileDataID` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdt/root/chunks/header.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/adt.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/map_chunk.hpp`
- Grep `void MapChunk::save` in `src/noggit/MapChunk.cpp`
- Read `src/external/blizzard-database-library/include/BlizzardDatabase.h`
- Grep `SaveTable` in `.`
- Read `CMakeLists.txt`
- Grep `GLOB|noggit/` in `CMakeLists.txt`
- Read `src/noggit/MapChunk.cpp`
- Grep `MCRD|MCRW|MCRF|ofsRefs` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/adt.hpp`
- Grep `MAMP|MTXP|uses_texture_fdids|FLAG_HEIGHT_TEXTURING` in `src/noggit`
- Read `src/external/blizzard-database-library/src/BlizzardDatabase.cpp`
- Grep `WDC3TableWriter|WDBCTableWriter|class.*Writer` in `src/external/blizzard-database-library`
- Read `src/noggit/integrations/EpsilonPatchExporter.hpp`
- Grep `split|_tex0|new map|Map\.db2|patch\.json` in `src/noggit/integrations`
- Read `src/noggit/MapTile.cpp`
- Grep `MapTile::MapTile|create_empty|_mode` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/map_chunk.hpp`
- Glob `**/Map.dbd`
- Read `src/noggit/db2/ClientDb2Table.hpp`
- Read `src/noggit/db2/ClientDb2Table.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `getFileDataID|pathToFileDataID|addPath` in `src/noggit`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Grep `file_has_header|InFile::` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/map_chunk.hpp`
- Grep `addFile|insertPath|registerPath|setFileDataID` in `src`
- Read `src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.cpp`
- Grep `MapChunk::MapChunk` in `src/noggit`
- Read `src/noggit/MapChunk.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/map_chunk.hpp`
- Grep `sub_chunk_order|MCRD|MCRW` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt`
- Read `src/external/blizzard-archive-library/src/Listfile.cpp`
- Grep `IsEditableWorld|WMOWorld` in `src/noggit`
- SearchConversations {"query": "split ADT writer", "limit": 10}
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/World.cpp`
- Grep `file_has_header` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt`
- Read `src/noggit/map_lights/LightTableSchema.hpp`
- Grep `findMapName|getEmptyRecordID|Directory` in `src/noggit`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/MapTile.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/map_chunk.hpp`
- Grep `Record\(|Records\(|AddRow|WriteRecord` in `src/external/blizzard-database-library`
- Read `src/external/blizzard-database-library/include/BlizzardDatabaseTable.h`
- Glob `**/Map.dbd`
- Grep `MapName_lang|Directory|InstanceType` in `src/noggit/project`
- Read `src/noggit/DBC.h`

</details>

#### ❓ Asked: New-map catalog for Shadowlands
- Split ADT write (root + _tex0 + _obj0) is the core. Saving a new Shadowlands map also needs a Map.db2 row so it shows in the list and in the client — but this repo can read WDC3 Map.db2, not write it. How should new maps be registered? _(options: Noggit overlay: keep extra maps in a project file so they appear in the editor list; write WDT/split ADTs/WDL to disk. Client Map.db2 patch stays a separate (Epsilon) step., Only write WDT + split ADTs + WDL. I already handle Map.db2 myself (or only need the terrain files)., Also try to implement WDC3 Map.db2 row insert/update in this pass (much larger).)_

You want Map.db2 rows written too. I’ll check whether WDC3 insert is realistic in this library, then fold that into the split-ADT create plan.

<details><summary>27 tool call(s)</summary>

- Glob `**/*Writer*`
- Grep `WriteRecord|WDC3|SaveTable|Write\(` in `src/external/blizzard-database-library`
- Grep `WDC3|db2.*write|write.*db2|SaveTable` in `C:/Users/donal/Desktop/wowlib`
- Read `src/external/blizzard-database-library/include/readers/IBlizzardTableReader.h`
- Glob `**/*wdc*`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/db/wdc/wdc.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/db/table.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/db/wdc/write.cpp`
- Read `src/external/blizzard-database-library/include/structures/Types.h`
- Read `src/external/blizzard-database-library/include/readers/wdc3/WDC3TableReader.h`
- Glob `**/Map.dbd`
- Read `C:/Users/donal/Desktop/wowlib/tests/unit/test_db_framework.cpp`
- Glob `**/*.dbd`
- Read `src/external/blizzard-database-library/src/readers/wdc3/WDC3RecordReader.cpp`
- Read `src/external/blizzard-database-library/include/readers/wdbc/WDBCTableReader.h`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/db/wdc/binary.hpp`
- Read `src/noggit/map_light_target.hpp`
- Glob `**/*Map*`
- Grep `struct MapRecord|table_name = \"Map\"` in `C:/Users/donal/Desktop/wowlib`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/db/wdc/write.cpp`
- Grep `FieldMeta|ColumnMetaData` in `src/external/blizzard-database-library/include`
- Read `src/noggit/application/Utils.hpp`
- Grep `existsOnDisk|projectPath|NEW_FILE|save\(` in `src/external/blizzard-archive-library`
- Read `src/external/blizzard-archive-library/include/structures/Types.h`
- Read `src/external/blizzard-database-library/include/structures/Types.h`
- Grep `collect_files|NOGGIT_SRCS|noggit/adt` in `.`
- Read `CMakeLists.txt`

</details>

I have a clear picture: create currently writes WotLK-style single ADTs, and SL map save still goes through `gMapDB` / Light.dbc. Next I’ll pin the split-write and WDC3 Map.db2 work into a concrete plan.

#### 📋 Plan: Split ADT map create

Make the New Map wizard produce Cataclysm+ split ADTs (root + `_tex0` + `_obj0`) on non-WotLK projects, and persist new Map rows by adding a WDC3 writer (ported from wowlib semantics) so Shadowlands projects can actually save Map.db2.

# Create maps with split ADTs and Map.db2

Noggit already **reads** Cata+/SL tiles by merging `{stem}.adt` + `{stem}_tex0.adt` + `{stem}_obj0.adt` in [`MapTile.cpp`](src/noggit/MapTile.cpp). Create/save still emits a **monolithic WotLK ADT**, and the wizard still writes **Map.dbc / Light.dbc** via `gMapDB` — which is never opened for SL projects.

wowlib (format oracle) treats split files as a serializer concern: one tile entity, writer routes chunks. Port that layout; do not link wowlib.

```mermaid
flowchart LR
  Wizard[MapCreationWizard save]
  WDT[WDT plus WDL]
  Split[SplitAdtWriter]
  Root["map_x_y.adt"]
  Tex["map_x_y_tex0.adt"]
  Obj["map_x_y_obj0.adt"]
  DB2[WDC3 Map.db2 overlay]
  Wizard --> WDT
  Wizard --> Split
  Wizard --> DB2
  Split --> Root
  Split --> Tex
  Split --> Obj
```

## 1. Split ADT writer (core)

Implement the stub [`save_split_tile`](src/noggit/adt/SplitAdtWriter.hpp) in new [`src/noggit/adt/SplitAdtWriter.cpp`](src/noggit/adt/SplitAdtWriter.cpp). Hook it from [`MapTile::save`](src/noggit/MapTile.cpp) when `clientData()->version() != WOTLK` so **create and later edits** stay split (a create-only path would be smashed back to monolithic on the next save).

Reuse the existing gather pass in `MapTile::save` (textures, M2/WMO names, MDDF/MODF). Split only the **emit**.

Layout from wowlib `ADT::write_file` / survey (9.2.7):

- **Root** `{stem}.adt`: `MVER` `MHDR` `[MH2O]` 256× `MCNK` `[MFBO]` `[NGPL]`
  - MHDR offsets are ~all zero (no MCIN). Client uses split layout, not MHDR pointers.
  - Each root MCNK **has** the 128-byte header: `MCVT`, optional `MCCV`, `MCNR` (declare **448** bytes = 145×3 + 13 pad), optional `MCSE`. High-res holes already stamped into `ofsHeight`/`ofsNormal` ([`stamp_high_res_holes`](src/noggit/adt/AdtCommon.cpp)).
  - Keep Noggit-only `NGPL` on the root (not a client chunk).
- **`_tex0`**: `MVER` `MAMP`(u32, usually 0) `MTEX` **or** `MDID`/`MHID` 256× **headerless** `MCNK` (`MCLY` / `MCSH` / `MCAL` only when present) `[MTXP]`
  - Always emit 256 MCNKs (size 0 if no layers), matching wowlib.
  - **MDID vs MTEX** (wowlib: per-tile, not version-gated): if every used texture resolves to a listfile FileDataID, write `MDID` (+ `MHID` 0 or `_h` sibling). Otherwise write `MTEX` paths. Empty new tiles: `MAMP` only.
- **`_obj0`**: `MVER` `[MMDX MMID MWMO MWID]` `[MDDF]` `[MODF]` 256× headerless `MCNK` with **`MCRD` / `MCRW`** (not WotLK `MCRF`).
- Do **not** invent empty `_obj1` / `_lod`. If those siblings already exist on disk, copy them through so retail round-trips are not worse.

Factor chunk emit out of [`MapChunk::save`](src/noggit/MapChunk.cpp) (or add a `FileKind` argument) so root/tex/obj do not triplicate alphamap/MCLY logic.

Use [`split_adt_path`](src/noggit/adt/AdtCommon.hpp) and the same `ClientFile::NEW_FILE` + `save()` path as today.

WotLK projects stay on the existing monolithic writer.

## 2. WDT for new modern maps

[`MapIndex::save`](src/noggit/map_index.cpp) already writes 32-byte modern MPHD. For new SL maps:

- Keep `FLAG_BIG_ALPHA` + `FLAG_SHADING` (and doodad-sort if checked). Do **not** set `FLAG_HAS_MAID` unless every tile’s files have listfile FileDataIDs (custom maps load by path; MAID-with-zeros would break the client).
- Do not require `_obj1`/`_lod` flags (`0x100` / `0x8000`).
- Optional later: emit MAID when FDIDs exist (Epsilon patch.json). Out of this pass unless listfile already has the new paths.

Empty-WDT creation in the wizard already touches `World\Maps\<name>\<name>.wdt`; `saveChanged` + `save()` then fill MAIN flags for clicked tiles.

## 3. WDC3 Map.db2 writer (catalog)

[`BlizzardDatabase::SaveTable`](src/external/blizzard-database-library/src/BlizzardDatabase.cpp) only writes **WDBC**. `WDC3TableReader` has no encoder. wowlib already has a semantic WDC3 writer ([`wowlib/src/wowlib/db/wdc/write.cpp`](C:\Users\donal\Desktop\wowlib\src\wowlib\db\wdc\write.cpp), tests in `test_db_framework.cpp` / `test_db2_corpus_927.cpp`).

Port a **WDC3-only canonical encoder** into blizzard-database-library (C++20, row maps not wowlib templates):

- Input: DBD `VersionDefinition` + all `BlizzardDatabaseRow`s + preserved `table_hash` / `layout_hash` / `locale` from the file that was read.
- Output: one unencrypted section; integers bit-packed to needed width; string refs WDC2+ (relative to field position); non-inline id list when the source/DBD uses `$noninline$` id; copy table re-derived; skip encrypted sections (Map.db2 is not encrypted).
- Semantic guarantee: write → existing `WDC3TableReader` re-decode matches values (not byte-identical). Preserve hashes so the client accepts the overlay.

Wire `SaveTable` to pick WDC3 vs WDBC from the loaded magic (or path `.db2`). Write to the **project overlay** `DBFilesClient/Map.db2` via `ClientFile` so [`readFileAsIMemStream`](src/noggit/application/Utils.hpp) prefers it on reload.

Wizard changes in [`MapCreationWizard.cpp`](src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.cpp):

- Stop using `gMapDB` / `gLightDB` when the project is not WotLK (`OpenDBs()` is skipped).
- Allocate the next Map id by scanning `ClientDatabase` Map rows; uniqueness of `Directory` the same way.
- On save: load all Map rows, upsert the new/edited row (`Directory`, locstrings, `InstanceType`, `AreaTableID`, `LoadingScreenID`, `MinimapIconScale`, `CorpseMapID`/`Corpse`, `TimeOfDayOverride`, `ExpansionID`, `RaidOffset`, `MaxPlayers`, flags), `SaveTable` to the project.
- Extend the Expansion combo past WotLK (through Shadowlands) so new maps can set `ExpansionID` 8.
- **Light.db2**: same writer; clone a default `Light` row for the new `ContinentID` (today the DBC path copies Eastern Kingdoms params). Without this, a new map has no sky/light in SL.

`BuildMapListComponent` already lists from Map.db2; after overlay + WDT exist, `IsEditableWorld` will accept the map.

## 4. Wizard UX / WotLK unchanged

WotLK: keep current DBC + monolithic ADT path.

SL/modern: New → paint tiles on the minimap → Save writes WDT, split ADTs, WDL, Map.db2 (+ Light.db2). No extra “split ADT” checkbox; the client version decides.

## Out of scope

- Structured `_obj1` / `_lod` authoring
- Assigning FileDataIDs / writing WDT MAID for brand-new files
- EpsilonPatchExporter copying every `_tex0`/`_obj0` (it currently only patches WDT/`_lgt`)
- Full WDC1/4/5 family; only WDC3 (9.2.7)

## Verification

- Create a 1-tile SL map, save, reload: Noggit merges `_tex0`/`_obj0` and shows terrain.
- Paint a texture, place an M2 and a WMO, save, reload: layers in `_tex0`, placements/refs in `_obj0`.
- Map appears in the list after restart (project `Map.db2` overlay).
- WotLK create/save still writes a single `.adt` and Map.dbc.
- Optional: wowlib python/C++ read of the written split tile + Map.db2 semantic round-trip if the 9.2.7 test client is available.


---

## 🧑 User

Perform any necessary follow-up actions in response to the subagent completion above. If no follow-up work is needed, no further action is required. If you mention an agent or subagent in your response, link it with the `[Name](id)` Don't use generic label such as `[agent]`, `[worker]`, or `[subagent]`. For cloud subagents, when the agent has edited code, link to `[Review](bc-id#changes)`, or, if you know the exact added and deleted line counts, `[Review +A −D](bc-id#changes)`, replacing A and D with those counts. Never write A or D literally. Use `[Try Live](bc-id#desktop)` only when the agent used computer use. Don't repeat the same confirmation every time.

---

## 🧑 User

Perform any necessary follow-up actions in response to the subagent completion above. If no follow-up work is needed, no further action is required. If you mention an agent or subagent in your response, link it with the `[Name](id)` Don't use generic label such as `[agent]`, `[worker]`, or `[subagent]`. For cloud subagents, when the agent has edited code, link to `[Review](bc-id#changes)`, or, if you know the exact added and deleted line counts, `[Review +A −D](bc-id#changes)`, replacing A and D with those counts. Never write A or D literally. Use `[Try Live](bc-id#desktop)` only when the agent used computer use. Don't repeat the same confirmation every time.

### 🤖 Assistant

The two research runs line up with the plan already on the table.

[Explore split ADT reading](aaf445dd-7e99-49a8-a933-3e73c58af694) confirms Noggit only **merges** root + `_tex0` + `_obj0` on load, and that `save_split_tile` is declared with no implementation. [Explore wowlib split ADT](368a3b0b-7f8f-40ba-afe1-fd8c4c2f651b) confirms the write contract: Cataclysm+ always emits those three files, `_obj1`/`_lod` only if they already exist, and WDT `has_maid` stays off unless FileDataIDs are real.

No plan changes from that. Say when to implement.

---

## 🧑 User

let's also allow the user to create new light.db2 points and stuff, however we can add that at a later point. add it to the TODO

### 🤖 Assistant

I'll move Light.db2 authoring out of this pass and add it as a later TODO on the plan.

<details><summary>5 tool call(s)</summary>

- Read `c:/Users/donal/.cursor/plans/split_adt_map_create_5c1059ae.plan.md`
- StrReplace `c:/Users/donal/.cursor/plans/split_adt_map_create_5c1059ae.plan.md`
- StrReplace `c:/Users/donal/.cursor/plans/split_adt_map_create_5c1059ae.plan.md`
- StrReplace `c:/Users/donal/.cursor/plans/split_adt_map_create_5c1059ae.plan.md`
- StrReplace `c:/Users/donal/.cursor/plans/split_adt_map_create_5c1059ae.plan.md`

</details>

Light.db2 authoring is deferred. This pass still ships the WDC3 writer for **Map.db2** only; new SL maps can exist without a continent light until the follow-up.

The later work is now a plan todo: create/edit `Light.db2` points (and `LightParams` / `LightData` as needed), and stop using `gLightDB` on SL. When we implement this plan, that item also goes in `TO_DO.md` so it is not only in the chat.

---

## 🧑 User

Create maps with split ADTs and Map.db2

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with the split ADT writer, then hook save, then Map.db2. First I’m reading the current tile/chunk save path so the split emit matches it.

<details><summary>22 tool call(s)</summary>

- Read `src/noggit/MapChunk.h`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/MapHeaders.h`
- Grep `split_root` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `MaxPlayers|NumberOfPlayers` in `src/noggit/ui/tools/MapCreationWizard`
- Grep `LAYOUT AAA1F94E|COLUMNS` in `.`
- Read `src/noggit/MapChunk.cpp`
- Grep `nLayers|nDoodadRefs|nMapObjRefs` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats`
- Grep `nLayers|nDoodadRefs` in `docs`
- Grep `n_layers|nLayers|doodad_refs|nDoodadRefs` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats`
- Grep `nLayers|header.nLayers` in `src/noggit`
- Grep `nLayers|nDoodadRefs|nMapObjRefs` in `src/noggit/adt`
- Read `src/noggit/MapChunk.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/map_chunk.hpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `error C|noggit.vcxproj ->|Build FAILED` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/e436a06f-8d5a-41ef-9ce9-65c1a9675c83.txt`
- Read `src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.hpp`

</details>

Split ADT save and Map.db2 create are in, and the Release build succeeded (`build\bin\Release\noggit.exe`).

**Split ADTs (non-WotLK)**  
`MapTile::save` writes wowlib-style split files: root `.adt`, `_tex0.adt`, `_obj0.adt`. Existing `_obj1` / `_lod` blobs are copied through if they are only in the archive. Removing a painted tile on a modern client deletes those siblings too. WotLK still writes a single `.adt`.

**Map.db2**  
The WDC3 encoder is in blizzard-database-library. `SaveTable` writes `{ProjectPath}/DBFilesClient/Map.db2` when the loaded table is WDC3. The map wizard on SL uses `ClientDatabase` (next id, unique `Directory`, expansion through Shadowlands, default ExpansionID 8). WotLK still uses `Map.dbc` / `Light.dbc`.

**WDT**  
New modern maps get big alpha and shading. `FLAG_HAS_MAID` is not set without real listfile FileDataIDs.

**Not in this pass**  
Light.db2 authoring is documented under **Later — Light.db2 authoring (Shadowlands)** in `TO_DO.md`. New SL maps will not get a continent light until that exists.

**In-app check**
1. Create a 1-tile SL map, save, reload — terrain should merge `_tex0` / `_obj0`.
2. Paint a texture, place an M2 and a WMO, save, reload.
3. Restart and confirm the map is in the list (project `Map.db2`).
4. Confirm a WotLK project still writes one `.adt` and `Map.dbc`.
