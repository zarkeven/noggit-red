# Let's get this ready for release. Let's review all of the code changes and put a…

- Cursor conversation `0638d6c7-c156-4fa7-b907-c66742c20623`
- Last activity: 2026-09-16 15:20

---

## 🧑 User

Let's get this ready for release. Let's review all of the code changes and put all the potential issues in a list.

### 🤖 Assistant

I'll review the full change set against the branch history and flag release risks. First I’m gathering the scope of diffs and how this work is organized.

<details><summary>3 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/skills-cursor/review-bugbot/SKILL.md`
- Shell `git status --short | Measure-Object -Line; git status --short; Write-Host "==== BRANCH ===="; git branch -vv; Write-Host "==== LOG ===="; git log --oneline -30; Write-Host "==== STAT ===="; git diff -…`
- Read `TO_DO.md`

</details>

The working tree is large and uncommitted. Next I’ll categorize the diff and inspect high-risk save/load, format, and crash paths.

<details><summary>3 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/b7403bb6-1927-411d-bf71-4f119804628d.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/02f3f8c7-df99-4388-9c45-0afb0cf55efa.txt`
- Shell `Write-Host "==== BRANCH ===="; git branch -vv; Write-Host "==== REMOTES ===="; git remote -v; Write-Host "==== LOG ===="; git log --oneline -20; Write-Host "==== STATUS COUNTS ===="; git status --shor…`

</details>

---

## 🧑 User

do it however you see fit. when adding something to the list, state why it may be an issue.

### 🤖 Assistant

I’ll continue the review in parallel: catalog the change set, inspect high-risk save/load and format paths, and collect issues with a short “why it matters” for each.

<details><summary>3 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/729326.txt`
- Glob `**/Changelog*`
- Glob `docs/**/*.md`

</details>

The branch is `cursor/sl-927-client-sync` with two commits plus a large dirty tree. I’ll review that full delta against `main` and start with the highest-risk save/load paths.

<details><summary>4 tool call(s)</summary>

- Subagent (bugbot): Bugbot — Full Repository Path: C:\Users\donal\Desktop\noggit-red-upstream Diff: branch changes Custom Instructions: This is a release-readiness review of the SL/Midnight Noggit editor fork. Prioritize: data corruption on save, crashes, binary format mismatches vs wowlib, thread-safety, resource leaks, and us…
- Subagent (explore): Review ADT save/load — You are reviewing Noggit Red (WoW map editor) at C:\Users\donal\Desktop\noggit-red-upstream for release-readiness. Branch: cursor/sl-927-client-sync vs main (c1c6aefa). There are also LARGE uncommitted working-tree changes. Focus ONLY on ADT/WDT/WDL/liquid save and load: - src/noggit/adt/ (AdtTileRe…
- Subagent (explore): Review WMO/M2/render — You are reviewing Noggit Red (WoW map editor) at C:\Users\donal\Desktop\noggit-red-upstream for release-readiness. Branch: cursor/sl-927-client-sync vs main. Large uncommitted changes. Focus ONLY on WMO/M2/rendering/particles/shaders: - src/noggit/WMO.cpp, WMOInstance, m2/M2Loader, Model.cpp, Partic…
- Subagent (explore): Review lights/UI/project — You are reviewing Noggit Red (WoW map editor) at C:\Users\donal\Desktop\noggit-red-upstream for release-readiness. Branch: cursor/sl-927-client-sync vs main. Large uncommitted changes. Focus on: - Point/spot lights: World_point_lights.cpp, ModernLight*, map_lights/*, PointLightEditor, PointLightTool…

</details>

Bugbot reported no findings on this huge diff, so I’m verifying the high-severity claims in the actual save, reload, and branding code before I lock the issue list.

<details><summary>70 tool call(s)</summary>

- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/Branding.hpp`
- Read `src/noggit/ui/windows/changelog/Changelog.cpp`
- Read `src/noggit/liquid_layer.cpp`
- Read `src/noggit/AssetHotReloader.cpp`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/AssetHotReloader.cpp`
- Read `src/noggit/liquid_layer.cpp`
- Read `src/noggit/ChunkWater.cpp`
- Grep `Noggit Slop|product_name` in `.`
- Read `.gitignore`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Grep `canSaveTile|recordSuccessfulSave|recordBlockedSave` in `src/noggit`
- Grep `CChangelog|changelog` in `src`
- Grep `STRPRODUCTVER|PRODUCTVER|version` in `.`
- Read `src/noggit/AsyncObject.cpp`
- Grep `FIND_PACKAGE.*Svg|Qt5::Svg|NOGGIT_DO_NOT_CHECK` in `.`
- Read `src/noggit/ui/windows/about/About.cpp`
- Grep `write_adt_file` in `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `include/revision.h`
- Grep `STRPRODUCTVER` in `.`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/World_point_lights.cpp`
- Read `src/noggit/map_index.cpp`
- Read `CMakeLists.txt`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`
- Grep `ensureHighResHoles|high_res_holes` in `src/noggit`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/DBC.cpp`
- Read `README.md`
- Grep `Port to light|Not implemented` in `src/noggit/ui`
- Grep `ofsAttributes|fishable` in `C:/Users/donal/Desktop/wowlib/src`
- Read `src/noggit/ui/Help.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `getLiquidType|blocked_saves|beginSaveBatch` in `src/noggit`
- Read `src/noggit/rendering/LiquidRender.cpp`
- Read `src/noggit/ui/ImportMapWindow.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/liquid.hpp`
- Grep `saveChanged|Save failed|blocked` in `src/noggit/ui/windows`
- Read `docs/sl_927_client_data.md`
- Read `src/noggit/DBC.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/integrations/MapCheckoutManager.cpp`
- Grep `chunk->save \(` in `src/noggit/MapTile.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/liquid.hpp`
- Read `src/noggit/rendering/LiquidRender.hpp`
- Read `src/noggit/m2/M2Loader.cpp`
- Grep `FastTransformation|pasteImportImageOnTiles` in `src/noggit/World.cpp`
- Read `src/noggit/rendering/LiquidRender.hpp`
- Grep `->save\(` in `src/noggit/MapTile.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/b7403bb6-1927-411d-bf71-4f119804628d.txt`
- Read `src/noggit/map_light_target.hpp`
- Grep `catch \(\.\.\.\)` in `src/noggit/project`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Grep `save_using_mclq_liquids|AdtFileKind` in `src/noggit`
- Read `src/noggit/map_index.cpp`
- Glob `**/.github/workflows/*`
- Glob `test/**/*.{cpp,txt}`
- Read `src/noggit/WMO.cpp`
- Grep `write_overlay_file` in `src/noggit`
- Read `src/noggit/World.cpp`
- Read `docs/retail_client_live_update.md`

</details>

I verified the high-severity claims in source. Next I’ll write the release issue list, with a short “why it matters” for each item.

#### 📋 Plan: Release issue list

The SL/Midnight working tree is not release-ready. The list below is every issue found in the `cursor/sl-927-client-sync` branch plus the large uncommitted tree, with why each one can hurt a public build. Highest-risk items are silent save/data-loss bugs, uncommitted sources, and joke branding.

# Release-readiness issue list

Review scope: branch [`cursor/sl-927-client-sync`](src/noggit/Branding.hpp) (2 commits on `main`) **plus** the dirty working tree (~1k changed files). Automated Bugbot reported no findings on this size of diff; the items below were checked in source.

Verdict: **do not ship this snapshot.** A clean clone of HEAD is missing required sources; the dirty tree has real save/load and product issues.

```mermaid
flowchart TD
  saveCall[saveChanged or live preview]
  checkout{canSaveTile?}
  recordOK[recordSuccessfulSave before write]
  writeRoot["write root .adt"]
  writeTex["write _tex0"]
  mddf{"MDDF/MODF name lookup"}
  writeObj["write _obj0"]
  clearDirty["changed = false anyway"]
  saveCall --> checkout
  checkout -->|blocked| clearDirty
  checkout -->|ok| recordOK
  recordOK --> writeRoot
  writeRoot --> writeTex
  writeTex --> mddf
  mddf -->|error return| clearDirty
  mddf -->|ok| writeObj
  writeObj --> clearDirty
```

---

## Blockers — do not ship until resolved

### 1. Almost everything is uncommitted
Working tree vs HEAD is hundreds of modified files and ~24 untracked sources (`SplitAdtWriter.cpp`, `AssetHotReloader.*`, `ImportMapWindow.*`, `ClientDb2Table.*`, `LightCookieAtlas.*`, projected-decal GLSL, etc.). Submodules `blizzard-archive-library`, `blizzard-database-library`, and `cmake` are also dirty.

**Why it may be an issue:** A release binary built from git HEAD will not match what you tested, or will fail to link. A release built from the dirty tree cannot be reproduced or patched later. SL Light DB2 loading and split-ADT save both depend on files that are not in HEAD.

### 2. Dirty flag cleared even when the tile was not written
[`MapTile::save`](src/noggit/MapTile.cpp) returns early when Git checkout blocks the tile. [`MapIndex::saveChanged`](src/noggit/map_index.cpp) and `saveChangedForLivePreview` still set `tile->changed = false`. Ctrl+S does show a blocked-save dialog; live preview does not.

**Why it may be an issue:** Edits look saved, the unsaved indicator disappears, and a later Save writes nothing. That is silent data loss, especially for the semi-live ADT preview path.

### 3. Successful-save is recorded before the write, and split save can abort mid-file
[`MapTile::save`](src/noggit/MapTile.cpp) calls `recordSuccessfulSave` *before* `save_split_tile`. [`SplitAdtWriter.cpp`](src/noggit/adt/SplitAdtWriter.cpp) writes root `.adt` and `_tex0` first, then `return`s if an M2/WMO name is missing while writing MDDF/MODF — leaving `_obj0` stale or missing.

**Why it may be an issue:** The client can load a tile whose terrain/textures updated but doodads/WMOs did not (or fail to load the split set). Checkout/Git commit logic can also treat a failed write as success.

### 4. Product name is still “Noggit Slop”
[`Branding.hpp`](src/noggit/Branding.hpp) and several `.ui` files (About, Settings, Updater, project selection/creation, changelog title).

**Why it may be an issue:** Window titles, About, Discord defaults, and logs would ship a joke name. Users and collaborators will treat the build as unofficial or broken.

### 5. No changelog for users
[`Changelog.cpp`](src/noggit/ui/windows/changelog/Changelog.cpp) constructor is commented out; the project-selection changelog button is hidden; there is no `changelog/` content packaged.

**Why it may be an issue:** A public drop with this much new behavior (split ADT, lights, import map, hot-reload, SL liquids) has no in-app or shipped notes. Users cannot tell what changed or what is experimental.

### 6. No Noggit tests / CI for this tree
No project GitHub workflows; no in-tree tests for ADT/MH2O/`_lgt.wdt` round-trips. [`TO_DO.md`](TO_DO.md) still has “Full Release build” and “Smoke test: map 3014” unchecked.

**Why it may be an issue:** Format bugs only show up after someone saves a map and the client/Noggit reload disagrees. That is the worst class of editor bug to discover after release.

---

## High — data corruption, client mismatch, or crashes

### 7. LiquidObject IDs are dropped on MH2O save
Load resolves LiquidObject (`>= 42`) into `_liquid_vertex_format` 0–3; save writes the resolved LVF. wowlib keeps `liquid_object_or_lvf` separately.

**Why it may be an issue:** Saving an untouched retail tile can change liquid materials/behavior in the client. That is a silent map corruption on “open and save.”

### 8. LVF is only remapped when stored value `> 3`
[`liquid_layer` ctor](src/noggit/liquid_layer.cpp) skips bytes-per-vertex resolve when the stored field is already 0–3. wowlib always prefers exact `1/5/8/9` bytes per vertex when a vertex block exists.

**Why it may be an issue:** A mismatched header vs payload will decode the wrong height/UV/depth layout and rewrite garbage.

### 9. Missing MH2O attributes become all-fishable / all-fatigue
[`ChunkWater.cpp`](src/noggit/ChunkWater.cpp) sets `0xFFFFFFFFFFFFFFFF` when `ofsAttributes == 0`. wowlib documents omitted attributes as **0**, and fatigue oceans omit the block on write.

**Why it may be an issue:** Reload + save can invent fishable/fatigue bits the client never had, or flip fatigue oceans to “everything is fishable and deep.”

### 10. Split save falls back to MTEX if any texture lacks a FileDataID
[`SplitAdtWriter.cpp`](src/noggit/adt/SplitAdtWriter.cpp) disables MDID/MHID for the whole tile.

**Why it may be an issue:** Retail/SL clients typically resolve textures via MDID. Custom or unlisted BLPs may vanish in-game after save even though they look fine in Noggit.

### 11. Custom maps can save `_lgt.wdt` with `MPHD.lgtFileDataID == 0`
[`map_index.cpp`](src/noggit/map_index.cpp) logs an error but still writes the WDT.

**Why it may be an issue:** Retail resolves lights only by that FDID. Point/spot lights work in the editor and are invisible in the client.

### 12. New SL maps still get no `Light.db2` seed
[`MapCreationWizard.cpp`](src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.cpp) only writes WotLK `Light.dbc`. Documented as deferred in `TO_DO.md`.

**Why it may be an issue:** A map created in this release can have black/empty continent lighting in both Noggit and the client.

### 13. WDL writer can leave MAOF pointing at a missing MARE
[`map_horizon.cpp`](src/noggit/map_horizon.cpp) writes the MAOF offset, extends a MARE header, then `continue`s if horizon generation fails.

**Why it may be an issue:** Distant terrain for that tile is corrupt or empty. Full-map save is the path that writes WDL.

### 14. Asset hot-reload clears M2/WMO CPU state before `finished` is false
[`Model::begin_overlay_reload`](src/noggit/Model.cpp) / [`WMO::begin_overlay_reload`](src/noggit/WMO.cpp) unload and `clear()` first; [`wait_until_loaded`](src/noggit/AsyncObject.cpp) returns immediately if it already saw `finished == true`. [`AssetHotReloader`](src/noggit/AssetHotReloader.cpp) is polled every MapView tick with no setting.

**Why it may be an issue:** Overlay artists saving an M2/WMO can crash the editor (empty vertex/group use). Antivirus touching overlay files can trigger the same path.

### 15. BLP hot-reload holds the texture manager lock during disk decode and leaks array layers
[`blp_texture::unload`](src/noggit/TextureManager.cpp) runs `finishLoading()` under `TextureManager::visit`, and does not free the old array slot (`n_used` only increases).

**Why it may be an issue:** Editor stalls or soft-deadlock under load, and long overlay sessions grow VRAM until layers run out.

### 16. Every MCNK save forces `high_res_holes` (including WotLK monolithic ADT)
[`MapChunk::save`](src/noggit/MapChunk.cpp) always `ensureHighResHoles()` and stamps the 64-bit mask into `ofsHeight`/`ofsNormal`.

**Why it may be an issue:** Correct for SL/MoP+. A WotLK project save can make classic clients misread height/normal offsets. Dual-client support is still in this binary.

### 17. Qt Svg is now required; sample import image is untracked
[`CMakeLists.txt`](CMakeLists.txt) `FIND_PACKAGE(... Svg REQUIRED)`; [`ImportImageFile.cpp`](src/noggit/ui/ImportImageFile.cpp) references `media/image1-1.png` (`??`).

**Why it may be an issue:** CI/dev machines without Qt Svg fail to configure. Packaging must ship `Qt5Svg.dll`. Missing sample image breaks the default import browse path.

### 18. Vendored `src/xtextures` BLPs are deleted
Docs say liquids now come from CASC/`LiquidTypeXTexture`. Hundreds of `.blp` files are deleted in git.

**Why it may be an issue:** WotLK/MPQ projects, or SL projects with a bad listfile, lose the old baked liquid fallbacks and can render missing/wrong water.

---

## Medium — wrong results, incomplete publish, or trust issues

### 19. Live preview / thin save skips WDT, UID, and WDL
Documented in [`docs/retail_client_live_update.md`](docs/retail_client_live_update.md); implemented in `saveChangedForLivePreview`.

**Why it may be an issue:** Users who only use auto-save can ship updated ADTs with stale horizon, UIDs, and lights metadata. Easy to misunderstand as “the map is saved.”

### 20. `_obj1` / `_lod` are copied through, never rebuilt
[`SplitAdtWriter.cpp`](src/noggit/adt/SplitAdtWriter.cpp) `preserve_split_sibling`.

**Why it may be an issue:** Doodad-set / LOD files can disagree with the new `_obj0`. Some client LODs will show old objects.

### 21. Exists-mask is always 8 bytes on MH2O write
wowlib writes `(width*height+7)/8`.

**Why it may be an issue:** Not usually fatal, but it is not a clean round-trip and can shift following packed blocks.

### 22. `sizeShadow` stamped as `0x200` instead of `0x208`
[`MapChunk.cpp`](src/noggit/MapChunk.cpp) vs wowlib header+payload size.

**Why it may be an issue:** Noggit’s merge path may tolerate it; a strict client or other tool may not.

### 23. Split save ignores `use_mclq_liquids_export`
Parameter is commented unused.

**Why it may be an issue:** The setting still exists in UI. Users who think they exported WotLK MCLQ on a modern project did not.

### 24. MCLQ ocean foam is not a first-class MH2O field
Foam is stored as MCLQ flow; MH2O rewrite synthesizes `1 - depth`.

**Why it may be an issue:** WotLK ocean foam will not survive an SL save/load cycle.

### 25. UID file can advance even when the ADT write is blocked or aborted
[`MapIndex::saveTile`](src/noggit/map_index.cpp) calls `saveMaxUID()` before `saveTile`.

**Why it may be an issue:** UID/ADT skew: new UIDs reserved, tile still dirty or half-written.

### 26. Point-light disk→world is a heuristic
[`World::pointLightDiskToWorld`](src/noggit/World_point_lights.cpp) tries server/GPS, then client, then ADT-local based on tile match.

**Why it may be an issue:** Ambiguous or corrupt light files can place lights on the wrong tile. Save always writes server/GPS (good going forward; old files are the risk).

### 27. Import Map can stamp many existing ADTs with nearest-neighbor scaling
[`World::pasteImportImageOnTiles`](src/noggit/World.cpp) ignores UI `tiles_x/tiles_z`, uses image size, `Qt::FastTransformation`. Undo exists; no extra confirm.

**Why it may be an issue:** One click can wreck height/vertex color/alphamaps across a region. Easy to save before noticing.

### 28. Missing WMO group file does not fail the root
[`WMOGroup::load`](src/noggit/WMO.cpp) logs and returns; root still `finished = true`.

**Why it may be an issue:** Buildings render as holes with no failed-load state. Easy to save a map that looks “loaded.”

### 29. Legion+ particle companion chunks are skipped
`PABC` / `PADC` / `PSBC` / `PEDC` in [`M2Loader.cpp`](src/noggit/m2/M2Loader.cpp).

**Why it may be an issue:** SL/Legion emitters can have wrong color/alpha/blacklist. Visual only, but visible on retail assets.

### 30. Particle ctor only catches `std::logic_error`; bad bone index → bone 0
[`Model.cpp`](src/noggit/Model.cpp), [`Particle.cpp`](src/noggit/Particle.cpp).

**Why it may be an issue:** One bad emitter can fail the whole M2, or FX attach to the origin with no log.

### 31. Modern Light DB2 incomplete → silent CSV/DBC fallback
[`ModernLightDb2Loader.cpp`](src/noggit/ModernLightDb2Loader.cpp). Depends on dirty `blizzard-database-library` WDC3 array-column support.

**Why it may be an issue:** Sky/fog will not match the client, and it may look like “lights are broken” rather than “DB2 failed.” If the submodule patch is not released, this is the default.

### 32. `LiquidTypeDB::getLiquidType` missing IDs now return water
Was closer to 0 / error on classic DBC miss; SL path uses DB2 SoundBank with `catch (...)`.

**Why it may be an issue:** Unknown liquid IDs render/save as water instead of failing closed.

### 33. OpenGL error checks off in Release
[`CMakeLists.txt`](CMakeLists.txt) `NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS` for non-Debug.

**Why it may be an issue:** Good for perf; the Release build users get will hide GL mistakes that Debug would have caught. Release QA must actually play, not rely on asserts.

### 34. Unfinished UI still visible
“Port to light (IN DEV)” in Point Light editor; Chunk Groups rotate/flip “Not implemented yet.”

**Why it may be an issue:** Looks unready. Users will click it and assume the editor is broken.

### 35. `TO_DO.md` and Help are stale
Checklist still lists files that exist; Help is old hotkeys. README still describes ancient Qt 5.6 / Boost setup.

**Why it may be an issue:** Contributors and users follow the wrong instructions. Release communication will be inconsistent.

### 36. `.gitignore` starts with `/**` then allowlists `src/`, `docs/`, etc.

**Why it may be an issue:** New top-level files (changelogs, scripts, extra media) are easy to omit from the release commit again.

### 37. Docs contain machine-local paths
[`docs/sl_927_client_data.md`](docs/sl_927_client_data.md) (`C:\Users\donal\...`, `D:\WoWBuildArchive\...`).

**Why it may be an issue:** Fine as private notes; confusing if shipped. Not a functional bug.

### 38. Projected decals / light cookies have fragile fallbacks
Decal shader failure is cached as permanent `nullptr`. `LightCookieAtlas::bind` can bind texture 0. `PointLightSphereBatch::setup` throws if qrc/link fails.

**Why it may be an issue:** Missing packaging of new GLSL aliases takes down lighting gizmos or silently drops decals for the rest of the session.

---

## Lower / known incomplete (call out in notes if you still ship)

- **WmoTerrainCut** is preview-only; it does not write MCNK holes. Users who expect client terrain cuts from Noggit will not get them.
- **SL Light.db2 authoring** is explicitly out of scope (`TO_DO.md`).
- GLSL files `texture_layer_sphere_*` / unused `shadow_depth_*` are not in [`resources.qrc`](resources/resources.qrc) (currently unused; future footgun).
- Particle list cap 10k / erase churn: hitch risk on heavy FX maps.
- `#version` mix 330 vs 410: OK because the app requests GL 4.1.

---

## Suggested pre-release order (if you want a fix pass next)

1. Pick a real product name; restore changelog (or a short shipped notes file); hide or finish IN DEV buttons.
2. Commit **all** required sources + submodule patches as one reproducible snapshot; drop `.gitignore` traps for new files.
3. Fix save honesty: do not clear `changed` or record success unless the write finished; make split-ADT abort skip the bad instance instead of returning after root/`_tex0` are on disk; write files to temp then replace.
4. Preserve LiquidObject IDs; align omitted MH2O attributes with wowlib; do not force `high_res_holes` on WotLK saves.
5. Gate asset hot-reload behind a setting (default off); fix reload order and BLP layer leak.
6. Require `lgtFileDataID` when lights exist (block save or auto-assign); do not pretend custom-map lights will appear in-client otherwise.
7. Smoke test on a **clean clone** Release build: WotLK tile save/load, SL split ADT save/load, map 3014 WMOs/lights/water, overlay hot-reload off, import-map undo, checkout-blocked save still dirty.


---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

<details><summary>1 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/729326.txt`

</details>

### 🤖 Assistant

Git inventory finished: **164 modified**, **810 deleted** (mostly `xtextures` BLPs), **24 untracked** sources on `cursor/sl-927-client-sync`. That matches the release list already in the plan — the tree is not a shippable snapshot yet.
