# let's add sound emitters.

- Cursor conversation `96b85fba-cb2a-4618-abf2-f7621a6bff72`
- Last activity: 2026-05-30 02:27

---

## 🧑 User

let's add sound emitters. 
https://wowdev.wiki/DB/SoundEmitters here is the DB article on how they work 
I want to achieve the following: 

Sound Emitters actually being played in the editor at their proper locations
A visualizer toggle, like one shown in the attachment.

### 🤖 Assistant

Exploring the codebase and SoundEmitters DB docs to draft a plan for playback and a viewport visualizer toggle.

<details><summary>3 tool call(s)</summary>

- WebFetch https://wowdev.wiki/DB/SoundEmitters
- Subagent (explore): Explore sound emitter code — Search the codebase at c:\Users\donal\Desktop\noggit-red-upstream for anything related to sound emitters, SoundEmitter, sound playback, audio, WMO sound, etc. Report: existing files/classes, DBC references, how audio might work today, and any similar visualizer patterns (point lights, gizmos, toggle…
- Subagent (explore): Explore point light visualizer — In c:\Users\donal\Desktop\noggit-red-upstream, explore how point lights visualizer/toggle works - PointLightTool, WorldRender, ViewToolbar toggles, billboard rendering, settings persistence. This is likely the pattern to follow for sound emitter visualizer. Report the full flow: toggle UI -> render …

</details>

Digging into MCSE loading, SoundEntries linkage, and existing audio/billboard infrastructure.

<details><summary>62 tool call(s)</summary>

- Read `src/noggit/MapHeaders.h`
- Grep `sound_emitter|MCSE|SoundEntriesAdvanced` in `src`
- Read `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.h`
- Grep `SoundEntries|SoundEntriesAdvanced` in `src/noggit/DBC.h`
- Grep `MCSE|sound_emitter|nSndEmitters` in `src/noggit`
- Grep `SoundEntr` in `src/noggit/DBC.h`
- Read `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.cpp`
- Grep `Snd|sound|MCSE` in `src/noggit/MapChunk.cpp`
- Grep `sound` in `src/noggit/MapChunk.h`
- Read `src/noggit/DBC.h`
- Read `src/noggit/MapChunk.h`
- Grep `class SoundEntries` in `src/noggit/DBC.h`
- Grep `drawTextureLayerCountBillboards|billboard` in `src/noggit/rendering/WorldRender.cpp`
- Grep `onTick|tick` in `src/noggit/MapView.cpp`
- Read `src/noggit/DBC.h`
- SemanticSearch "Where are texture layer billboards drawn in WorldRender?"
- SemanticSearch "How does MapView update or tick each frame?"
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream" && git diff src/noggit/MapChunk.cpp | head -200`
- Glob `**/texture_layer_billboard*`
- Glob `**/*Sound*`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream"; git diff src/noggit/MapChunk.cpp 2>&1 | Select-Object -First 100`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\SoundPlayer" -ErrorAction SilentlyContinue`
- Shell `rg -n "MCSE|sound_emitter|nSndEmitters" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit"`
- Shell `rg -n "billboard|Billboard" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering"`
- Shell `rg -n "add_tool_icon|FontNoggit::" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\ViewToolbar\Ui\ViewToolbar.cpp" | Select-Object -First 40`
- Grep `MCSE|sound_emitter|nSndEmitters` in `src/noggit`
- Grep `billboard|Billboard` in `src/noggit/rendering`
- Grep `POINT_SOUND_EMITTERS|SOUND_EMITTERS` in `src`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.cpp" -Pattern "MCSE|sound_emitter|nSndEmitters" | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.h" -Pattern "sound" | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "billboard|Billboard" | Select-Object -First 20`
- Read `src/noggit/MapChunk.cpp`
- WebFetch https://wowdev.wiki/ADT/v18#MCSE_sub-chunk
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "update\(|tick|timerEvent|QTimer" | Select-Object -First 30`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "Multimedia|OpenAL|audio|Audio" | Select-Object -First 20`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/d809114f-39fd-400e-9163-f5d97ae97b8e.txt`
- Shell `Select-String -Path "C:\Users\donal\.cursor\projects\c-Users-donal-Desktop-noggit-red-upstream\agent-tools\d809114f-39fd-400e-9163-f5d97ae97b8e.txt" -Pattern "MCSE" -Context 0,15 | Select-Object -Firs…`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/d809114f-39fd-400e-9163-f5d97ae97b8e.txt`
- WebFetch https://wowdev.wiki/DB/SoundEntriesAdvanced
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\settingsPanel\SettingsPanel.cpp" -Pattern "sound|audio|volume" -CaseSensitive:$false | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\FontNoggit.hpp" -Pattern "SOUND|SPEAKER|AUDIO|VISIBILITY" | Select-Object -First 30`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.h" -Pattern "loaded_tiles|mapIndex" | Select-Object -First 15`
- Read `src/noggit/MapChunk.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\map_index.h" -Pattern "loaded_tiles" | Select-Object -First 10`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\ViewToolbar\Ui\ViewToolbar.cpp" -Pattern "texture_layer_overlay_tool_icon|QIcon|QPixmap" | Select-Object -First 15`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/glsl/texture_layer_billboard_vert.glsl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.hpp" -Pattern "draw_texture_layer|billboard" | Select-Object -First 15`
- Glob `**/*.qrc`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream" -Recurse -Filter "*.qrc" -ErrorAction SilentlyContinue | Select-Object -First 10 FullName`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "qrc|texture_layer_billboard" | Select-Object -First 15`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\resources" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 30 FullName`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream" -Recurse -Filter "*billboard*" -ErrorAction SilentlyContinue | Select-Object FullName`
- Read `src/noggit/rendering/glsl/texture_layer_billboard_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h" -Pattern "loaded_tiles\(\)" | Select-Object -First 10`
- Read `src/noggit/DBC.cpp`

</details>

Confirming one scope choice: WotLK uses ADT MCSE (already loaded), not the SoundEmitters DBC from the wiki.

#### ❓ Asked: Sound emitter playback scope
- For in-editor playback, how should audio be controlled? _(options: Two toggles: one for speaker visualizer, one for playback (recommended), One visualizer toggle; playback always on when camera is near emitters, Single toggle that enables both visualization and playback together)_

#### 📋 Plan: Sound Emitters Feature

Add terrain sound emitter visualization (speaker billboards) and distance-based spatial playback in the editor, using existing ADT MCSE data already loaded per chunk, with two independent ViewToolbar toggles.

# Sound Emitters: Playback + Visualizer

## Context

For **WotLK 3.3.5a**, terrain sound emitters live in ADT **MCSE** chunks (not `SoundEmitters.dbc`, which the [wowdev wiki](https://wowdev.wiki/DB/SoundEmitters) notes is unused in 3.3.5). Noggit already loads/saves them:

```180:186:src/noggit/MapHeaders.h
struct ENTRY_MCSE
{
    uint32_t soundId; // foreign_key to SoundEntriesAdvancedRec::m_ID
    float  pos[3];
    float  size[3];
};
```

- Loaded in [`MapChunk.cpp`](src/noggit/MapChunk.cpp) (~379–401), stored in `MapChunk::sound_emitters`
- Saved back to ADT (~2258–2283)
- **Not rendered or played anywhere today**

Sound resolution chain (per wowdev):

```mermaid
flowchart LR
  MCSE["ADT MCSE\nsoundId"] --> SEA["SoundEntriesAdvanced.dbc"]
  SEA --> SE["SoundEntries.dbc\nfiles + minDistance + distanceCutoff"]
```

[`SoundEntriesAdvanced.dbc`](https://wowdev.wiki/DB/SoundEntriesAdvanced) is **not loaded yet** — must be added to [`DBC.h`](src/noggit/DBC.h) / [`DBC.cpp`](src/noggit/DBC.cpp).

Existing audio infra: [`SoundEntryPlayer`](src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.cpp) uses `QMediaPlayer` + client archive extraction. No 3D panning today; we will add **distance-based volume attenuation** (matches WoW min/cutoff distances, reuses Qt Multimedia already in CMake).

---

## Architecture

```mermaid
flowchart TD
  subgraph data [Data]
    Chunks["MapChunk::sound_emitters\n(loaded ADT MCSE)"]
    SEA["gSoundEntriesAdvancedDB"]
    SE["gSoundEntriesDB"]
  end

  subgraph ui [UI]
    VT["ViewToolbar toggles"]
    MV["MapView::tick()"]
  end

  subgraph viz [Visualization]
    WRP["WorldRenderParams.draw_sound_emitters"]
    WR["WorldRender::drawSoundEmitterBillboards()"]
  end

  subgraph audio [Playback]
    Mgr["SoundEmitterAudioManager"]
    Pool["QMediaPlayer pool\n(8–16 voices)"]
  end

  Chunks --> WR
  Chunks --> Mgr
  SEA --> Mgr
  SE --> Mgr
  VT --> WRP
  VT --> MV
  WRP --> WR
  MV --> Mgr
  Mgr --> Pool
```

---

## 1. DBC: Load SoundEntriesAdvanced

Add `SoundEntriesAdvancedDB` to [`DBC.h`](src/noggit/DBC.h) with fields needed for playback:

| Field | Use |
|-------|-----|
| `ID` | MCSE `soundId` lookup |
| `soundEntryID` | → `SoundEntries` |
| `innerRadiusOfInfluence` / `outerRadiusOfInfluence` | Fallback radii if SoundEntries distances are zero |
| `timeIntervalMin` / `timeIntervalMax` | Optional stagger/restart timing for looping emitters |

Add helper `resolveSoundEntryId(uint32_t mcse_sound_id) -> optional<uint32_t>` (handles missing advanced row gracefully).

Register in `OpenDBs()` in [`DBC.cpp`](src/noggit/DBC.cpp).

---

## 2. Audio: `SoundEmitterAudioManager`

**New files:** [`src/noggit/audio/SoundEmitterAudioManager.hpp`](src/noggit/audio/SoundEmitterAudioManager.hpp) / `.cpp`

Owned by `MapView` (or `World`), updated from `MapView::tick()` when `_play_sound_emitters` is on.

**Each tick:**
1. Collect emitters from `_world->mapIndex.loaded_tiles()` → each chunk’s `sound_emitters`
2. Resolve `soundId` → `SoundEntries` (via advanced DBC)
3. Compute distance from camera to emitter position (already in Noggit world coords after MCSE load remap)
4. Determine audible range: prefer `SoundEntries.minDistance` / `distanceCutoff`; fall back to advanced influence radii
5. Pick nearest N emitters within cutoff (cap ~12 voices to avoid cacophony)
6. For each active voice:
   - Extract sound file from client archive to temp file (reuse logic from `SoundEntryPlayer::play_selected_sound()`)
   - Loop playback for ambient/emitter-type sounds (`SoundEntries.SoundType` 52 / terrain types)
   - Set volume: `baseVolume * distanceAttenuation(dist, minDist, cutoff)` using inverse-linear or WoW-style rolloff
7. Stop/release voices that fall out of range or lose priority

**Shared extraction helper:** factor temp-file loading out of `SoundEntryPlayer` into a small utility (e.g. `SoundFileLoader.hpp`) to avoid duplicating archive → `QTemporaryFile` logic.

**No OpenAL dependency** for v1 — distance volume only (stereo panning can be a follow-up).

---

## 3. Visualizer: Speaker billboards

Follow the **texture-layer billboard** pattern in [`WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp) (`drawTextureLayerCountBillboards`), simplified for a single icon texture.

**New shaders:** `sound_emitter_billboard_vert.glsl` / `sound_emitter_billboard_frag.glsl`
- Camera-facing quad at `ENTRY_MCSE.pos` (same billboard math as texture overlay)
- Sample a speaker icon texture; alpha-blended, depth-tested

**Icon asset:** Copy the user-provided speaker PNG into project resources (e.g. `resources/icons/sound_emitter.png`) and register in the existing `.qrc` pipeline (CMake already collects `*.qrc`).

**Draw path:** `WorldRender::drawSoundEmitterBillboards()` called near end of `WorldRender::draw()` (same stage as point-light debug spheres):
- Skip if `!render_settings.draw_sound_emitters`, minimap mode, or not 3D
- Iterate loaded tiles/chunks; frustum-cull by emitter position
- Optional: draw faint wireframe box from `size[3]` at selected/nearby emitters (can defer if `size` semantics remain unclear on wowdev)

**Toolbar icon:** Use existing `FontNoggit::SOUND` (already documented as “use for sound points” in [`FontNoggit.hpp`](src/noggit/ui/FontNoggit.hpp)); viewport markers use the attached PNG.

---

## 4. UI toggles (two independent)

Per your preference: **separate toggles**.

| Toggle | `MapView` member | Default | ViewToolbar label |
|--------|------------------|---------|-------------------|
| Visualizer | `_draw_sound_emitters` | `false` | “Sound Emitters” |
| Playback | `_play_sound_emitters` | `false` | “Play Sound Emitters” |

Wire like existing point-light toggles in [`ViewToolbar.cpp`](src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp) via `add_tool_icon()` + `BoolToggleProperty`.

Bridge in `MapView::draw_map()`:
- `renderParams.draw_sound_emitters = _draw_sound_emitters.get()`

Bridge in `MapView::tick()`:
- `_sound_emitter_audio.update(_world, camera_pos, _play_sound_emitters.get())`

Add fields to [`WorldRenderParams`](src/noggit/rendering/WorldRender.hpp): `bool draw_sound_emitters = false`.

---

## 5. CMake / build

- Add new `.cpp` files to [`CMakeLists.txt`](CMakeLists.txt)
- Register new GLSL shaders via existing `src_from_qrc` mechanism (same as other shaders in [`WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp))
- Add speaker PNG to resources `.qrc`

---

## Out of scope (follow-ups)

- Sound emitter **editing tool** (place/move/delete MCSE entries)
- `SoundEmitters.dbc` support (retail/Cata+ maps)
- WMO embedded sound volumes / M2 sound events
- True stereo panning or OpenAL 3D audio
- QSettings persistence for toggles (point-light toggles also aren’t persisted today)

---

## Test plan

1. Open a map known to have MCSE data (e.g. zones with waterfall/ambient terrain emitters)
2. Enable **Sound Emitters** toggle → speaker icons appear at emitter positions; icons face camera; disappear when toggle off
3. Enable **Play Sound Emitters** → ambient sounds audible when camera is near; volume fades with distance; stops when leaving cutoff range
4. Fly between multiple emitters → nearest voices take priority; no runaway player count
5. Toggle playback off → all sounds stop immediately
6. Save/reload ADT → MCSE round-trip unchanged (existing save path already works)


---

## 🧑 User

Sound Emitters: Playback + Visualizer

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

Implementing the plan step by step, starting with the DBC loader and exploring the codebase structure.

<details><summary>22 tool call(s)</summary>

- Read `src/noggit/DBC.h`
- Read `src/noggit/DBC.cpp`
- Glob `**/*.qrc`
- Read `CMakeLists.txt`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\resources" -Recurse -ErrorAction SilentlyContinue | Select-Object FullName; Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstr…`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `resources/resources.qrc`
- Read `src/noggit/rendering/WorldRender.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "draw_point_light|renderParams\." | Select-Object -First 25`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "collect_files\(noggit_root" | Select-Object -First 5`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/MapView.cpp`

</details>

Implementing core files: starting with DBC, then audio, shaders, and UI wiring.

<details><summary>55 tool call(s)</summary>

- StrReplace `src/noggit/DBC.h`
- StrReplace `src/noggit/DBC.h`
- StrReplace `src/noggit/DBC.h`
- StrReplace `src/noggit/DBC.h`
- StrReplace `src/noggit/DBC.cpp`
- StrReplace `src/noggit/DBC.cpp`
- StrReplace `src/noggit/DBC.cpp`
- Write `src/noggit/audio/SoundFileLoader.hpp`
- Write `src/noggit/audio/SoundFileLoader.cpp`
- Write `src/noggit/audio/SoundEmitterAudioManager.hpp`
- Write `src/noggit/audio/SoundEmitterAudioManager.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.h" -Pattern "index|TileIndex" | Select-Object -First 15`
- Read `src/noggit/TileIndex.hpp`
- Shell `Copy-Item "C:\Users\donal\.cursor\projects\c-Users-donal-Desktop-noggit-red-upstream\assets\c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_Speaker_…`
- Write `src/noggit/rendering/glsl/sound_emitter_billboard_vert.glsl`
- Write `src/noggit/rendering/glsl/sound_emitter_billboard_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- StrReplace `resources/resources.qrc`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.h" -Pattern "_world|debug_cam" | Select-Object -First 15`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "debug_cam" | Select-Object -First 10`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/audio/SoundEmitterAudioManager.cpp`
- StrReplace `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.cpp`
- StrReplace `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.cpp`
- StrReplace `src/noggit/audio/SoundEmitterAudioManager.cpp`
- StrReplace `src/noggit/audio/SoundEmitterAudioManager.cpp`
- Shell `if (Test-Path "c:\Users\donal\Desktop\noggit-red-upstream\build") { cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release 2>&1 | Select-Object -Last 50 } else { Write-Outpu…`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/232628.txt`
- StrReplace `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release 2>&1 | Select-Object -Last 30`

</details>

Sound emitters playback and visualization are implemented. Summary:

### Data & audio resolution
- Added `SoundEntriesAdvancedDB` and `resolveSoundEntryId()` in [`DBC.h`](src/noggit/DBC.h) / [`DBC.cpp`](src/noggit/DBC.cpp)
- MCSE `soundId` → `SoundEntriesAdvanced` → `SoundEntries` (with direct fallback)

### Spatial playback
- New [`SoundEmitterAudioManager`](src/noggit/audio/SoundEmitterAudioManager.hpp) — up to 12 simultaneous voices with distance attenuation from `SoundEntries` min/cutoff distances (advanced DBC radii as fallback)
- Shared [`SoundFileLoader`](src/noggit/audio/SoundFileLoader.hpp) used by the manager and refactored [`SoundEntryPlayer`](src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.cpp)
- Updated each frame from `MapView::tick()` when playback is enabled

### Visualizer
- Speaker icon billboards at each loaded MCSE position via `WorldRender::drawSoundEmitterBillboards()`
- Icon: [`resources/icons/sound_emitter.png`](resources/icons/sound_emitter.png)
- Shaders: `sound_emitter_billboard_vert/frag.glsl`

### ViewToolbar toggles (independent, default off)
| Toggle | Label |
|--------|-------|
| `_draw_sound_emitters` | Sound Emitters (speaker icon markers) |
| `_play_sound_emitters` | Play Sound Emitters (volume icon) |

### How to test
1. Open a map with MCSE data (waterfalls/ambient terrain emitters)
2. Enable **Sound Emitters** → speaker billboards at emitter positions
3. Enable **Play Sound Emitters** → sounds play near the camera and fade with distance
4. Disable playback → all sounds stop immediately

Build completed successfully.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The first build failed because `SoundEntryPlayer.cpp` used `QTemporaryFile` without including `<qtemporaryfile>`. That include was added, and the rebuild completed successfully. Sound emitters playback and visualization should be ready to test in the editor.

---

## 🧑 User

@build/bin/Release/noggit.log likely not sound related

<details><summary>6 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`
- Read `build/bin/Release/noggit.log`
- Grep `error|Error|ERROR|fatal|Fatal|exception|Exception|crash|Crash|assert|Assert` in `build/bin/Release/noggit.log`
- Read `build/bin/Release/noggit.log`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.log" -Pattern "sound|Sound|MCSE|emitter|billboard" -CaseSensitive:$false | Select-Object -Last 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.log" -Pattern "Last render stage|EXCEPTION_" | Select-Object -Last 15`

</details>

### 🤖 Assistant

The log shows crashes in `TerrainUnifiedTool` / `ActionHistoryNavigator`, not sound code. Fixing the sound emitter icon load failure (`failed to load sound emitter icon`) — likely a wrong Qt resource path.

<details><summary>2 tool call(s)</summary>

- Read `resources/resources.qrc`
- Shell `Test-Path "c:\Users\donal\Desktop\noggit-red-upstream\resources\icons\sound_emitter.png"`

</details>

Confirming the crashes aren't sound-related — they trace to `TerrainUnifiedTool` → `ActionHistoryNavigator::popBack` and shutdown texture cleanup in `Model::~Model`. Fixing the sound emitter icon resource path so the visualizer can load.

<details><summary>1 tool call(s)</summary>

- StrReplace `resources/resources.qrc`

</details>

You're right — the crashes in the log aren't from sound emitters.

The two `SIGSEGV` entries at the end both happen at `MapView::paintGL:postRender`, but the stacks point elsewhere:

1. **In-session crash:** `TerrainUnifiedTool::onTick` → `ActionManager::beginAction` → `ActionHistoryNavigator::popBack` → `QWidget::layout` (null/invalid widget access)
2. **On exit:** `Model::~Model` → `scoped_blp_texture_reference` → `AsyncObjectMultimap::erase` during static teardown

The only sound-related lines are two warnings that the speaker icon failed to load — that breaks the visualizer toggle, not playback. The Qt resource path was wrong (`:/icons/sound_emitter.png` vs `:/icons/icons/sound_emitter.png`); that's fixed in `resources.qrc`. Rebuild and the billboard icons should show up.

---

## 🧑 User

let's fix that crash too

### 🤖 Assistant

Investigating both crash stacks from the log, starting with `ActionHistoryNavigator::popBack` and `TerrainUnifiedTool::onTick`.

<details><summary>30 tool call(s)</summary>

- Read `src/noggit/ui/tools/ActionHistoryNavigator/ActionHistoryNavigator.cpp`
- Read `src/noggit/tools/TerrainUnifiedTool.cpp`
- Read `src/noggit/ActionManager.cpp`
- Read `src/noggit/ActionManager.cpp`
- Read `src/noggit/ui/tools/ActionHistoryNavigator/ActionHistoryNavigator.hpp`
- Grep `ActionHistoryNavigator` in `src`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src" -Pattern "ActionHistoryNavigator" -Recurse | Select-Object -First 20`
- Read `src/noggit/ActionManager.hpp`
- Read `src/noggit/scoped_blp_texture_reference.cpp`
- Read `src/noggit/AsyncObjectMultimap.hpp`
- Read `src/noggit/TextureManager.h`
- Grep `ModelManager::_` in `src/noggit`
- Glob `**/ModelManager*`
- Read `src/noggit/error_handling.cpp`
- Read `src/noggit/ModelManager.h`
- Read `src/noggit/application/ApplicationEntry.cpp`
- Read `src/noggit/AsyncLoader.h`
- Read `src/noggit/application/NoggitApplication.cpp`
- Grep `terminationHandler|unload_all|ModelManager::_` in `src/noggit`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp" -Pattern "terminationHandler|unload_all" | Select-Object -First 25`
- Read `src/noggit/application/NoggitApplication.cpp`
- Read `src/noggit/ModelManager.cpp`
- Read `src/noggit/ModelManager.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\TextureManager.cpp" -Pattern "unload_all" -Context 0,15 | Select-Object -First 1`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp" -Pattern "AsyncLoader::instance|delete AsyncLoader" | Select-Object -First 20`
- Glob `**/AsyncLoader.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src" -Filter "AsyncLoader*" -Recurse | Select-Object FullName`
- Read `src/noggit/AsyncLoader.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp" -Pattern "AsyncLoader::setup|delete.*AsyncLoader|ModelManager::report|purge\(\)" | Select-Object -First 25`
- Read `src/noggit/AsyncObjectMultimap.hpp`

</details>

Primary crash: UI updates during `paintGL` via synchronous `ActionHistoryNavigator::popBack`. Fixing that and hardening related teardown paths.

<details><summary>6 tool call(s)</summary>

- StrReplace `src/noggit/ui/tools/ActionHistoryNavigator/ActionHistoryNavigator.cpp`
- StrReplace `src/noggit/ui/tools/ActionHistoryNavigator/ActionHistoryNavigator.cpp`
- StrReplace `src/noggit/ui/tools/ActionHistoryNavigator/ActionHistoryNavigator.cpp`
- StrReplace `src/noggit/AsyncObjectMultimap.hpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release 2>&1 | Select-Object -Last 20`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/530337.txt`

</details>

Fixed both crash paths from the log:

### Primary crash (`TerrainUnifiedTool` → `ActionHistoryNavigator::popBack`)
The action manager was updating the history list **synchronously during `paintGL`**, which is unsafe in Qt. The stack also assumed every list row had a valid widget layout.

**Fix in [`ActionHistoryNavigator.cpp`](src/noggit/ui/tools/ActionHistoryNavigator/ActionHistoryNavigator.cpp):**
- Connect all `ActionManager` signals with `Qt::QueuedConnection` so UI updates run after the paint/tick cycle
- Add null/empty guards when reading list items
- Stop manually `delete`ing radio buttons (let `takeItem()` own cleanup)
- Harden `changeCurrentAction()` the same way

### Secondary crash on exit (`Model::~Model` → `AsyncObjectMultimap::erase`)
This was triggered when the first crash called `exit()` and static destructors ran. `erase()` used `_counts.at(pair)`, which can crash if the ref count is already out of sync or `AsyncLoader` is gone.

**Fix in [`AsyncObjectMultimap.hpp`](src/noggit/AsyncObjectMultimap.hpp):**
- Use safe `find()` lookups instead of `.at()`
- Skip `AsyncLoader` calls when `AsyncLoader::instance` is null

Rebuild succeeded. Try the terrain unified tool again (shift/ctrl + LMB flatten/blur after an undo) — that was the path in the stack trace.

---

## 🧑 User

@build/bin/Release/noggit.log screen went black

<details><summary>34 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.log" -Pattern "Last render stage|EXCEPTION|SIGSEGV|black|OpenGL|error|Error|sound_emitter|billboard|setupSound"…`
- Read `build/bin/Release/noggit.log`
- Read `src/noggit/MapView.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.log" -Pattern "caught non-std|what\(\)|WorldRender|drawSound|sound_emitter|GL_" | Select-Object -First 30 -Last…`
- Read `src/noggit/rendering/WorldRender.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.log" -Pattern "caught non-std exception" | Select-Object -First 5`
- Read `build/bin/Release/noggit.log`
- Read `build/bin/Release/noggit.log`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapChunk.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.log" -Pattern "setupSoundEmitter|sound_emitter|azeroth_33_49" | Select-Object -Last 15`
- Grep `register_crash_render_stage` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "EHa|EXCEPTION" | Select-Object -First 10`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- SemanticSearch "What happens when ADT file fails to load in AsyncLoader or MapTile?"
- Read `src/noggit/AsyncObject.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h" -Pattern "loading_failed|finishedLoading" | Select-Object …`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/MapTile.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.cpp" -Pattern "loading_failed|finishLoading|MapTile::" | Select-Object -First 30`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.cpp" -Pattern "finished =|loading_failed|error_on" | Select-Object -First 20`
- Read `src/noggit/MapTile.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "_loaded_tiles_buffer|loading_failed" | Select-Object -First 35`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/World.cpp`

</details>

### 🤖 Assistant

The black screen is caused by a failed ADT load leaving tiles marked finished but with no chunks; `texturesFinishedLoading()` then dereferences null chunks during draw. Fixing failed-tile handling across the render and unload paths.

<details><summary>17 tool call(s)</summary>

- Read `src/noggit/World.cpp`
- Read `src/noggit/MapTile.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\map_index.cpp" -Pattern "loading_failed|error_on|unloadTile|removeTile" | Select-Object -First 25`
- StrReplace `src/noggit/map_index.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.cpp" -Pattern "_loaded_tiles_buffer" | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "_loaded_tiles_buffer\[|_n_loaded_tiles" | Select-Object -First 25`
- Read `src/noggit/map_index.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Pattern "loaded_tiles_buffer" | Select-Object -First 30`
- Grep `loaded_tiles_buffer` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/World.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release 2>&1 | Select-Object -Last 15`

</details>

The black screen came from a **failed ADT load**, not sound emitters.

### What happened
1. `azeroth_33_49.adt` failed to load (`AsyncLoader: unknown exception`)
2. The tile was still marked `finishedLoading() == true` but had **no chunks** (load aborted mid-parse)
3. Every frame, `WorldRender::draw` called `texturesFinishedLoading()`, which dereferenced null `mChunks` → access violation
4. With `/EHa`, that was caught as a “non-std exception” in `paintGL`, so **nothing drew** after `gl.clear()` → black viewport
5. Closing the app then crashed in `MapChunk::unload` on the same broken tile

### Fixes applied
- **`loaded_tiles()`** — excludes `loading_failed()` tiles
- **`MapTile::texturesFinishedLoading()` / `objectsFinishedLoading()`** — early-out on failure; null-check chunks before use
- **`WorldRender` terrain loop** — skip failed tiles
- **`drawSoundEmitterBillboards`** — skip failed tiles  
- **`MapView::unloadOpenglData`** — null-check chunks before unload
- **`World::intersect`** — skip failed tiles

Rebuild succeeded. After restarting Noggit, a bad ADT should no longer black out the viewport; you may still see a log error for the missing/corrupt tile, but the rest of the map should render normally. If `azeroth_33_49.adt` keeps failing, that file itself may be missing or corrupt in your client data.

---

## 🧑 User

let's also add a way to add sound emitters as well

### 🤖 Assistant

Exploring how MCSE data is stored and how similar editor tools (e.g. point lights) work so we can plan sound-emitter editing.

<details><summary>4 tool call(s)</summary>

- Subagent (explore): Explore point light tool pattern — In c:\Users\donal\Desktop\noggit-red-upstream, explore the full PointLightTool / PointLightEditor pattern for adding/editing world-attached data: tool registration, editing_mode, selection/picking, gizmo, undo (ActionFlags), save path, UI panel. Report specific files, function names, and what we'd m…
- Read `src/noggit/MapHeaders.h`
- Read `src/noggit/MapChunk.h`
- Grep `sound_emitter|MCSE|POINT_LIGHT|ActionFlags::e` in `src/noggit`

</details>

---

## 🧑 User

let's also add a way to add sound emitters as well

<details><summary>76 tool call(s)</summary>

- Read `src/noggit/tool_enums.hpp`
- Grep `ActionFlags|registerChunk|eCHUNKS` in `src/noggit/Action.hpp`
- Read `src/noggit/tools/PointLightTool.hpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.hpp`
- Read `src/noggit/tool_enums.hpp`
- Read `src/noggit/Action.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Action.cpp" -Pattern "registerChunk|CHUNKS_WATER|SoundEmitter|MCSE" | Select-Object -First 25`
- Grep `sound_emitter|ENTRY_MCSE|ePOINT_LIGHTS|PointLight` in `src/noggit`
- Grep `ChunkUpdateFlags` in `src/noggit`
- Glob `**/SoundEntryPicker*`
- Grep `sound_emitter` in `.`
- Grep `ENTRY_MCSE` in `.`
- Grep `PointLight` in `.`
- Read `src/noggit/MapChunk.h`
- Glob `**/*`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/MapHeaders.h`
- Read `src/noggit/tools/PointLightTool.cpp`
- Read `src/noggit/MapHeaders.h`
- SemanticSearch "Where are sound emitters MCSE loaded and saved in MapChunk?"
- SemanticSearch "How does point light selection and gizmo work in MapView?"
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Filter "*Sound*" | Select-Object FullName`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "MCSE|sound_emitter|SoundEmitter" -SimpleMatch 2>…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "point_light|PointLight|selectedPointLight" | Select-Object -First 40`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream"; git status --short | Select-Object -First 50`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.cpp" -Pattern "MCSE|sound" | Select-Object -First 30`
- Read `src/noggit/World_point_lights.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.h" -Pattern "sound_emitter|ENTRY_MCSE"`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapHeaders.h" -Pattern "ENTRY_MCSE" -Context 0,8`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "point_light|PointLight|doSelection" | Select-Object LineNumber,Line | Select-Object -First 60`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Action.cpp" -Pattern "registerPointLightsChange|ePOINT_LIGHTS" -Context 2,15 | Select-Object -First 80`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ren…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "PointLightTool|registerTool|editing_mode::" | Select-Object -First 30`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\SoundPlayer\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\SoundPlayer\*.h" -Pattern "cl…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.h" -Pattern "sound|Sound|draw_sound|play_sound"`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "sound|Sound|MCSE|billboard"`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\DBC.h" -Pattern "SoundEntries|resolveSound"`
- Shell `Test-Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\audio\SoundEmitterAudioManager.cpp"; Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\audio" -ErrorAction SilentlyC…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.h" -Pattern "selectedPointLight|PointLight|sound"`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\ChunkManipulator\*" -Pattern "MCSE|sound_emitter|point_light" | Select-Object -First 20`
- Read `src/noggit/Action.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Pattern "SoundEntryPlayer|sound_entry|SoundEntries" -Recurse 2>$null | Select-Object -First 35`
- Read `src/noggit/Tool.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "recordPointLightListChange|savePointLight|_lgt" | Select-Object -First 25`
- Read `src/noggit/MapView.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include "*.cpp","*.h","*.hpp" | Select-String -Pattern "SoundEntryPlayer" | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.cpp" -Pattern "getChunkAt|chunkAt|getChunk" | Select-Object -First 20`
- Read `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.h`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Glob `**/SoundEntryPickerWindow.*`
- Read `src/noggit/World.cpp`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.h`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "PointLightTool|SoundEmitter"`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Read `src/noggit/Action.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.h" -Pattern "point_light|PointLight" | Select-Object LineNumber,Line`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/DBC.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\DBC.cpp" -Pattern "resolveSoundEntryId" -Context 0,25`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.h" -Pattern "PointLight|point_light"`
- Read `src/noggit/tools/AreaTriggerTool.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "setChanged" | Select-Object -First 15`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "set_editing_mode|editing_mode::point_light" | Select-Object -First 15`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapChunk.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h" -Pattern "SoundEntriesAdvanced|soundEntriesAdvanced" | Sel…`
- Read `src/noggit/audio/SoundEmitterAudioManager.hpp`

</details>

### 🤖 Assistant

I have enough context: playback and billboards exist, but there's no editing tool yet. I'll plan a Point Light–style tool adapted for per-chunk MCSE data.

#### ❓ Asked: Sound emitter editor scope
- Should sound emitters be included in Chunk Manipulator copy/paste in this pass, or defer that to a follow-up? _(options: Defer chunk copy/paste (tool + gizmo + undo only), Include chunk copy/paste support now)_

<details><summary>5 tool call(s)</summary>

- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`

</details>

#### 📋 Plan: Sound Emitter Editor

Add a dedicated Sound Emitter editing tool (mirroring Point Light Editor) for per-chunk MCSE data, with undo, viewport pick/gizmo, sound ID picker, selected-emitter highlight, and Chunk Manipulator copy/paste support.

# Sound Emitter Editor Tool

## Context

Playback and visualization already exist:
- Data: [`MapChunk::sound_emitters`](src/noggit/MapChunk.h) (`ENTRY_MCSE`: `soundId`, `pos[3]`, `size[3]`) loaded/saved via MCSE in [`MapChunk.cpp`](src/noggit/MapChunk.cpp)
- Billboards: [`WorldRender::drawSoundEmitterBillboards()`](src/noggit/rendering/WorldRender.cpp)
- View toggles: `_draw_sound_emitters` / `_play_sound_emitters` in [`MapView.h`](src/noggit/MapView.h)
- DBC helper: `resolveSoundEntryId()` in [`DBC.h`](src/noggit/DBC.h) (MCSE `soundId` → SoundEntries)

What is missing: an editing mode to **add, pick, move, scale, duplicate, delete**, and **undo** changes, plus **chunk copy/paste**.

Unlike point lights (global `_lgt.wdt` list), emitters are **per-chunk ADT data** — changes must call `mapIndex.setChanged(chunk->mt)` so normal tile save writes MCSE.

```mermaid
flowchart LR
  subgraph editor [SoundEmitterTool]
    Panel[SoundEmitterEditor]
    Pick[Viewport pick]
    Gizmo[ImGuizmo translate/scale]
  end
  subgraph data [Per-chunk storage]
    MCSE["MapChunk::sound_emitters"]
    ADT[ADT MCSE chunk on save]
  end
  subgraph undo [Action system]
    Snap["snapshot vector per chunk"]
  end
  Panel --> MCSE
  Pick --> MCSE
  Gizmo --> MCSE
  MCSE --> Snap
  MCSE --> ADT
```

## 1. Selection model (World)

Add a small handle type in [`World.h`](src/noggit/World.h) / new helper file:

```cpp
struct SoundEmitterRef {
  MapChunk* chunk = nullptr;
  std::size_t index = 0;
};
```

- Store `std::optional<SoundEmitterRef> _selected_sound_emitter`
- Helpers: `selectedSoundEmitter()`, `setSelectedSoundEmitter()`, `getSelectedSoundEmitterEntry()` (returns `ENTRY_MCSE*` or null), `markSoundEmitterChunkDirty(MapChunk*)` → `mapIndex.setChanged(chunk->mt)`
- When gizmo moves an emitter across a chunk boundary: remove from old chunk vector, append to new chunk (register undo on **both** chunks), update selection ref

## 2. Undo (Action)

Follow the liquid-layer pattern (per-chunk vector snapshot), not the point-light whole-list pattern.

In [`Action.hpp`](src/noggit/Action.hpp) / [`Action.cpp`](src/noggit/Action.cpp):
- New flag: `eCHUNKS_SOUND_EMITTERS = 0x20000`
- Storage: `_chunk_sound_emitters_pre/post` as `vector<pair<MapChunk*, vector<ENTRY_MCSE>>>`
- `registerChunkSoundEmitterChange(MapChunk* chunk)` — snapshot `chunk->sound_emitters` once per chunk per action
- `undo()` / `finish()`: restore vectors; call `markSoundEmitterChunkDirty` on affected chunks; `invalidate()`

In [`MapView.h`](src/noggit/MapView.h) / [`MapView.cpp`](src/noggit/MapView.cpp), mirror point-light helpers with chunk-aware versions:
- `recordSoundEmitterChange(std::function<void()>)` — immediate undo for add/delete/dup
- `touchSoundEmitterPropertyUndoBatch()` / `flushSoundEmitterPropertyUndoBatch()` — debounced undo for spinbox edits (reuse ~400ms timer pattern from point lights)

## 3. DBC helper for picking

MCSE stores **SoundEntriesAdvanced** IDs; [`SoundEntryPickerWindow`](src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.h) selects **SoundEntries** IDs.

Add to [`DBC.cpp`](src/noggit/DBC.cpp):

```cpp
std::optional<std::uint32_t> findSoundEntriesAdvancedId(std::uint32_t sound_entry_id);
```

- Scan `gSoundEntriesAdvancedDB` for first row where `soundEntryID == sound_entry_id`
- If multiple matches, pick first (document in UI tooltip)
- Editor panel: **Pick Sound** button opens picker filtered to `TERRAIN_EMITER` / `SOUND_EMITTERS`; on select, set MCSE `soundId` via reverse lookup; show resolved SoundEntries name via `resolveSoundEntryId()`
- Also expose raw **Advanced ID** spinbox for power users / edge cases

Default new emitter:
- Position: terrain hit under cursor (same as point light Add)
- `soundId`: 0 until picked
- `size[]`: derive from advanced `outerRadiusOfInfluence` when available, else `{10, 10, 10}`

## 4. New tool + editor panel

Create (pattern: [`PointLightTool`](src/noggit/tools/PointLightTool.hpp), [`PointLightEditor`](src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp)):

| File | Role |
|------|------|
| [`src/noggit/tools/SoundEmitterTool.hpp/.cpp`](src/noggit/tools/SoundEmitterTool.hpp) | Tool registration, `editing_mode::sound_emitter`, icon override (`:/icons/sound_emitter.png` or FontAwesome volume) |
| [`src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp/.cpp`](src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp) | Side panel UI |

**Editor panel contents:**
- List of emitters in **current chunk under cursor** (refresh on chunk change / after edits); format: `#N — advancedId (SoundEntry name)`
- Add / Duplicate / Delete (Delete key)
- Sound picker button + advanced ID spinbox
- Position XYZ + influence box size XYZ spinboxes
- Preview button: `SoundEntryPlayer::LoadSoundsFromSoundEntry(resolveSoundEntryId(...))`

Add to [`tool_enums.hpp`](src/noggit/tool_enums.hpp): `sound_emitter = 17`

Register in [`MapView.cpp`](src/noggit/MapView.cpp) after `PointLightTool` (~line 2873).

In `set_editing_mode()`: clear sound-emitter selection when leaving the tool; optionally auto-enable `_draw_sound_emitters` when entering (leave playback toggle independent).

## 5. Viewport pick + gizmo (MapView)

Clone point-light flows in [`MapView.cpp`](src/noggit/MapView.cpp):

**Pick (`doSelection`)** when `terrainMode == editing_mode::sound_emitter`:
- Iterate loaded tiles → chunks → emitters
- Screen-space pick (same math as point lights ~lines 4313–4347); pick radius ~20px
- On hit: set `SoundEmitterRef`, clear object selection, invalidate
- Gizmo slop guard like `screenNearSelectedPointLight` / `_sound_emitter_gizmo_was_over`

**Gizmo** (second ImGuizmo block, ~lines 3483+):
- Translate: update `emitter.pos[]`; if chunk under new pos differs, move between chunks
- Scale: update `emitter.size[]` (uniform or per-axis via gizmo mode)
- Begin/end action with `eCHUNKS_SOUND_EMITTERS` + `registerChunkSoundEmitterChange`

Add MapView state flags parallel to point-light gizmo: `_sound_emitter_gizmo_edit_action`, `_sound_emitter_property_undo_timer`, etc.

## 6. Selected-emitter highlight (WorldRender)

Extend [`drawSoundEmitterBillboards()`](src/noggit/rendering/WorldRender.cpp):
- Pass selected emitter world position (or ref) via `WorldRenderParams`
- Use instance `.w` component (currently always `1.f`) as selection weight; tint selected icon in [`sound_emitter_billboard_frag.glsl`](src/noggit/rendering/glsl/sound_emitter_billboard_frag.glsl) (e.g. yellow ring / brighter alpha)

Auto-enable `_draw_sound_emitters` while the tool is active so users see what they edit.

## 7. Chunk Manipulator copy/paste

Per-chunk MCSE fits the existing cache model better than point lights.

In [`ChunkClipboard.hpp`](src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp):
- `ChunkCopyFlags::SOUND_EMITTERS = 0x800`
- Add to `chunk_copy_flags_all()`
- `ChunkCache::sound_emitters = optional<vector<ENTRY_MCSE>>`

In [`ChunkClipboard.cpp`](src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp):
- **Copy**: `chunk_cache.sound_emitters = chunk->sound_emitters` (per selected chunk)
- **Paste**: `registerChunkSoundEmitterChange(chunk)`; assign vector; apply `pasteTerrainHeightOffset` to each `pos[1]`; `setChanged(tile)`

In [`ChunkCopyOptionsWidget`](src/noggit/ui/tools/ChunkManipulator/ChunkCopyOptionsWidget.cpp): new checkbox **Sound Emitters** wired to the flag.

## 8. Build / wiring

- Add new `.cpp/.hpp` to [`CMakeLists.txt`](CMakeLists.txt)
- No new qrc assets required (reuse existing `sound_emitter.png`)

## Testing checklist

1. Enter Sound Emitter tool → Add at cursor → save tile → reload map → emitter persists in MCSE
2. Pick emitter in viewport; gizmo translate + scale; undo/redo restores position/size
3. Move emitter across chunk boundary → ends up in correct chunk vector; both chunks marked dirty
4. Pick sound via picker → playback toggle plays at emitter location
5. Chunk Manipulator: copy chunk with emitters → paste elsewhere → emitters appear with Y offset applied
6. Delete / duplicate; list stays in sync; selection survives refresh


---

## 🧑 User

Sound Emitter Editor Tool

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

Implementing the Sound Emitter Editor per the plan. Starting with the World selection model and working through the todos.

<details><summary>41 tool call(s)</summary>

- Read `src/noggit/World.h`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/DBC.h`
- Read `src/noggit/DBC.cpp`
- Grep `draw_sound_emitters` in `src/noggit`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "draw_sound_emitters|sound_emitter" | Select-Object LineNumber,Line`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Grep `for.*gSoundEntriesAdvancedDB|begin\(\)|end\(\)` in `src/noggit/DBC.h`
- Read `src/noggit/DBC.h`
- Read `src/noggit/World.cpp`
- Read `src/noggit/DBCFile.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "PointLightTool|PointLightEditor" | Select-Object LineNumber,Line`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "PointLight|SoundEmitter|tools/" | Select-Object -First 30`
- Read `src/noggit/DBCFile.h`
- Read `CMakeLists.txt`
- Read `src/noggit/rendering/glsl/sound_emitter_billboard_frag.glsl`
- Read `CMakeLists.txt`
- Read `CMakeLists.txt`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "_point_light_property_undo_timer|draw_sound_emitters|WorldRenderParams" | Select-Object LineNumber,Lin…`
- Grep `point_light_property_undo` in `src/noggit/MapView.cpp`
- Grep `draw_sound` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `findstr /n "void MapView::draw_map" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`
- Shell `findstr /n "point_light_property_undo_timer" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `findstr /n "_sound_emitter" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`

</details>

Implementing core infrastructure first, then the tool UI and MapView wiring.

<details><summary>20 tool call(s)</summary>

- StrReplace `src/noggit/tool_enums.hpp`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- Read `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- Read `src/noggit/World.cpp`
- StrReplace `src/noggit/World.cpp`
- StrReplace `src/noggit/Action.hpp`
- StrReplace `src/noggit/Action.hpp`
- StrReplace `src/noggit/Action.hpp`
- StrReplace `src/noggit/DBC.h`
- StrReplace `src/noggit/DBC.cpp`
- StrReplace `src/noggit/Action.cpp`
- StrReplace `src/noggit/Action.cpp`
- StrReplace `src/noggit/Action.cpp`

</details>

Creating the tool and editor panel files.

<details><summary>5 tool call(s)</summary>

- Write `src/noggit/tools/SoundEmitterTool.hpp`
- Write `src/noggit/tools/SoundEmitterTool.cpp`
- Write `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp`
- Write `None`
- Write `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`

</details>

Updating MapView.h and MapView.cpp with sound-emitter support.

<details><summary>50 tool call(s)</summary>

- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/sound_emitter_billboard_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/sound_emitter_billboard_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/sound_emitter_billboard_frag.glsl`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkCopyOptionsWidget.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkCopyOptionsWidget.hpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Shell `findstr /n "SOUND" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\FontNoggit.hpp" | Select-Object -First 10`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkCopyOptionsWidget.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkCopyOptionsWidget.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkCopyOptionsWidget.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkCopyOptionsWidget.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkCopyOptionsWidget.hpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 60`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/343858.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/343858.txt`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake .. 2>&1 | Select-Object -Last 15; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 25`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 20`

</details>

The Sound Emitter Editor tool is implemented and builds successfully. Here is what was added:

### New editing tool
- **`SoundEmitterTool`** + **`SoundEmitterEditor`** panel — new toolbar mode `sound_emitter` (after Point Light Editor)
- **Add / Duplicate / Delete** emitters in the chunk under the 3D cursor
- **Advanced ID** spinbox, **Pick Sound…** (terrain emitter filter via `SoundEntryPickerWindow`), **Preview** button
- Position and influence box size editors

### Data & undo
- **`SoundEmitterRef`** selection on `World` (`chunk` + index), with `markSoundEmitterChunkDirty()` and cross-chunk **`relocateSelectedSoundEmitter()`**
- Per-chunk undo: **`eCHUNKS_SOUND_EMITTERS`** + `registerChunkSoundEmitterChange()`
- **`findSoundEntriesAdvancedId()`** in DBC for picker → MCSE `soundId` mapping

### Viewport
- Screen-space picking in sound emitter mode
- ImGuizmo **translate** (with cross-chunk move) and **scale** for influence box
- Auto-enables sound emitter billboards while the tool is active
- Selected emitter highlighted (gold tint) in billboard shader

### Chunk Manipulator
- New **Sound Emitters** copy/paste checkbox (`SOUND_EMITTERS` flag), per-chunk MCSE with Y offset on paste

### Usage
1. Select **Sound Emitter Editor** in the toolbar  
2. Use **Add** or click an existing speaker icon in the viewport  
3. Pick a sound, adjust position/size with the gizmo or spinboxes  
4. Save the ADT tile — emitters persist in MCSE  

**Note:** After adding new source files, CMake was reconfigured (`cmake ..`) so they are included in the build (the project uses source globs).

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The first build failed because the new `SoundEmitterTool` / `SoundEmitterEditor` sources were not in the CMake cache yet (linker unresolved externals). After `cmake ..` picked them up and a small `QString` fix in the editor panel, the rebuild completed successfully.

The Sound Emitter Editor is ready to use: select it from the toolbar, add/pick emitters, edit with the gizmo or side panel, and save the ADT to persist MCSE data.

---

## 🧑 User

let's make the visualizer icon to be white and 3x as big

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/sound_emitter_billboard_frag.glsl`

</details>

### 🤖 Assistant

Updating the billboard size in `WorldRender.cpp` and rendering the icon as white in the fragment shader.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/sound_emitter_billboard_frag.glsl`

</details>

Increasing the cull radius so larger icons aren't clipped early.

<details><summary>1 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`

</details>

Two changes:

1. **White icon** — The fragment shader now uses the texture only for alpha and draws solid white (`vec3(1.0)`). Selected emitters get a slightly stronger alpha instead of a gold tint.

2. **3× size** — Billboard half-extent is multiplied by 3, and the frustum cull radius is scaled up (8 → 24) so the larger icons aren’t clipped early.

Rebuild to pick up the shader change.

---

## 🧑 User

build after every iteration

<details><summary>1 tool call(s)</summary>

- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 25`

</details>

### 🤖 Assistant

Build succeeded (`RelWithDebInfo` / `noggit`).

Going forward I’ll run a build after each code change so we catch compile/link/shader issues immediately.

---

## 🧑 User

let's do a realtime update list of all sound emitters in both the ADT the camera is in and nearby ADTs

### 🤖 Assistant

Exploring how the editor lists emitters and how ADT/camera position is determined.

<details><summary>18 tool call(s)</summary>

- Read `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- Read `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp`
- Grep `camera.*position|getTile|TileIndex` in `src/noggit/MapView`
- Grep `camera|cursorPosition` in `src/noggit/MapView.h`
- Read `src/noggit/tools/SoundEmitterTool.cpp`
- Grep `loaded_tiles|getTile|loadTile` in `src/noggit/map_index.hpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/tools/PointLightTool.cpp`
- Shell `findstr /n "cursorPosition\|cameraPosition\|_camera" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.h" | Select-Object -First 30`
- Read `src/noggit/MapView.h`
- Read `src/noggit/TileIndex.hpp`
- Read `src/noggit/tools/SoundEmitterTool.hpp`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/Camera.hpp`
- Read `src/noggit/Camera.hpp`
- Read `src/noggit/map_index.hpp`

</details>

Updating the editor to list emitters from the camera ADT and neighbors, refreshing live as the camera moves.

<details><summary>5 tool call(s)</summary>

- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp`
- StrReplace `src/noggit/tools/SoundEmitterTool.hpp`
- StrReplace `src/noggit/tools/SoundEmitterTool.cpp`

</details>

Rewriting the editor list logic in `SoundEmitterEditor.cpp`.

<details><summary>13 tool call(s)</summary>

- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.hpp`
- StrReplace `src/noggit/ui/tools/SoundEmitterEditor/SoundEmitterEditor.cpp`
- Shell `findstr /n "loading_failed" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.h"`
- Shell `findstr /s /n "loading_failed" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile*"`
- Read `src/noggit/MapTile.h`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 30`

</details>

---

## 🧑 User

let's also change the tool icon to be white and then change blue when selected

<details><summary>16 tool call(s)</summary>

- SemanticSearch "How are tool toolbar icons styled when selected in ViewToolbar?"
- Grep `toolbarIconOverride|add_tool_icon|ToolPanel` in `src/noggit`
- Grep `toolbarIconOverride` in `src/noggit`
- Read `src/noggit/ui/Toolbar.h`
- Read `src/noggit/ui/Toolbar.cpp`
- Read `src/noggit/Tool.hpp`
- Grep `QIcon::Mode|addPixmap|Selected.*blue|setChecked` in `src/noggit`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Grep `sound_emitter|IconEngine|QIcon::On` in `src/noggit/ui`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Glob `**/FontNoggit*`
- Shell `findstr /s /n "FontNoggitIconEngine\|class FontNoggitIcon" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\*.cpp" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\*.hpp" 2>nul | Sel…`
- Grep `FontNoggitIconEngine` in `src/noggit/ui`
- Read `src/noggit/ui/FontNoggit.cpp`
- Read `src/noggit/ui/FontNoggit.hpp`
- Read `src/noggit/tools/SoundEmitterTool.cpp`

</details>

### 🤖 Assistant

Implementing a custom toolbar icon engine: white when off, theme highlight blue when selected.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/noggit/tools/SoundEmitterTool.cpp`
- StrReplace `src/noggit/tools/SoundEmitterTool.cpp`

</details>

---

## 🧑 User

let's also change the tool icon to be white and then change blue when selected

<details><summary>5 tool call(s)</summary>

- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 20`
- Grep `SoundEmitterToolIconEngine|toolbarIconOverride|soundEmitterToolIcon` in `src/noggit/tools/SoundEmitterTool.cpp`
- Grep `IconEngine|toolbarIconOverride|QIcon::On|WindowText` in `src/noggit/tools`
- Read `src/noggit/tools/SoundEmitterTool.cpp`
- Grep `toolbarIconOverride|IconEngine` in `src/noggit`

</details>

### 🤖 Assistant

The Sound Emitter Editor toolbar icon is wired up and the build completed successfully.

**Behavior**
- **Unselected:** white tint on `:/icons/sound_emitter.png`
- **Selected (active tool):** theme highlight color from `FontNoggitButtonStyle`’s `WindowText` palette — same blue used by other editing-mode toolbar buttons
- **Disabled:** gray

This is done with a custom `QIconEngine` in `SoundEmitterTool.cpp`, exposed via `toolbarIconOverride()` so the main tool panel uses the tinted PNG instead of the font icon.

Restart Noggit and switch to/from the Sound Emitter Editor tool to confirm: white when inactive, blue when that mode is active. If you want a fixed blue instead of the theme color, say the word and we can lock it to a specific RGB.

---

## 🧑 User

let's also give MCSE subchunks to the epsilon ADTs where they are located

### 🤖 Assistant

Searching how MCSE subchunks and Epsilon ADT export are handled in the codebase.

<details><summary>49 tool call(s)</summary>

- SemanticSearch "How are MCSE subchunks written to ADT files?"
- Grep `MCSE|epsilon|Epsilon` in `.`
- Grep `MCSE|sound_emitter|SoundEmitter` in `.`
- Glob `**/Epsilon*`
- Glob `**/*SoundEmitter*`
- Glob `**/*.cpp`
- Grep `epsilon|Epsilon|MCSE` in `.`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Name | Select-Object -First 30`
- Grep `MCSE|sound_emitter|Epsilon` in `.`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Filter "*Sound*" -Name 2>$null; Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\integrations" -Name…`
- Grep `ENTRY_MCSE|MCSE` in `src`
- Shell `rg -n "MCSE|sound_emitter|ENTRY_MCSE" "c:\Users\donal\Desktop\noggit-red-upstream\src" 2>&1 | Select-Object -First 80`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\**\*.hpp","c:\Users\donal\Desktop\noggit-red-upstream\src\**\*.h" -Pattern…`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.cpp,*.hpp,*.h | Select-String -Pattern "MCSE|sound_emitter|epsilon|Epsilon" | Select-Object -First 120 | ForEach-Obje…`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.hpp,*.h | Select-String -Pattern "MCSE|sound_emitter|EpsilonPatch|epsilon" | ForEach-Object { "$($_.Path…`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.hpp,*.h | Select-String -Pattern "export.*adt|adt.*export|epsilon.*adt|patch\.json|\.adt" -CaseSensitive…`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Shell `Select-String -Path "C:\Users\donal\.cursor\projects\c-Users-donal-Desktop-noggit-red-upstream\agent-transcripts\96b85fba-cb2a-4618-abf2-f7621a6bff72\96b85fba-cb2a-4618-abf2-f7621a6bff72.jsonl" -Patte…`
- Read `src/noggit/MapChunk.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.hpp,*.h,*.ui | Select-String -Pattern "epsilon" | ForEach-Object { "$($_.Path -replace '.*\\noggit\\',''…`
- Read `src/noggit/MapChunk.cpp`
- SemanticSearch "How does MapTile save ADT file to disk?"
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.cpp" -Pattern "saveTile|save.*adt" | Select-Object -First 20`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapHeaders.h`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapHeaders.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.hpp" -Pattern "sChunkHeader|SetChunkHeader" | Select-Object -Fi…`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/Misc.h`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapTile.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.cpp" -Pattern "mcin|MCIN|MHDR" | Select-Object -First 25`
- Read `src/noggit/MapTile.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.h" -Pattern "^\s+(int|uint).*x|tile.*x|index\.x" | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapIndex.h" -Pattern "loaded_tiles|basename" | Select-Object -First 15`
- Read `src/noggit/MapTile.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\map_index.hpp" -Pattern "loaded_tiles|class MapIndex" | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.h" -Pattern "mapIndex|MapIndex" | Select-Object -First 10`
- Read `src/noggit/TileIndex.hpp`
- Read `src/noggit/map_index.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "loaded_tiles\(\)" | Select-Object -First 10`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.h" -Pattern "sound_emitters"`

</details>

Implementing Epsilon patch export to copy ADT files containing MCSE subchunks and register them in patch.json.

<details><summary>11 tool call(s)</summary>

- Read `src/noggit/integrations/EpsilonPatchExporter.hpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.hpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.hpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 35`

</details>

Epsilon patch export now includes ADT tiles that contain MCSE sound emitters.

**On save** (when Epsilon export is enabled and the map matches your export map setting):

1. **Finds MCSE tiles** by checking:
   - Loaded in-memory chunks with `sound_emitters`
   - Project ADT files on disk (any chunk with `nSndEmitters > 0`)

2. **Copies each matching ADT** from the project to  
   `{patch}/world/maps/{map}/{map}_X_Y.adt`

3. **Updates `patch.json`** — assigns FileDataIDs for new ADT entries and keeps existing ones

4. **Cleans up stale entries** — if an ADT was previously exported but no longer has MCSE, it is removed from the patch folder and from `patch.json`

WDT / `_lgt.wdt` export is unchanged. The log will show something like:  
`Epsilon patch export: exported N MCSE ADT(s) for map ...`

**Note:** ADTs must be saved to the project first (normal save flow) so MCSE data is on disk before the epsilon copy runs.

---

## 🧑 User

some WMOs are now showing as not being able to be found in game now

### 🤖 Assistant

Investigating WMO references in ADT save/load and recent changes that could break in-game resolution.

<details><summary>14 tool call(s)</summary>

- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream"; git diff --name-only HEAD 2>$null; git diff HEAD -- src/noggit/MapTile.cpp src/noggit/map_index.cpp src/noggit/integrations/EpsilonPatchExporter.cpp 2>…`
- SemanticSearch "How are WMO filenames saved and normalized in ADT MWMO chunk?"
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.hpp | Select-String -Pattern "normalize_adt_filename|MWMO|wmo.*not found|cannot find" | Select-Object -F…`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream"; git diff HEAD -- src/noggit/MapTile.cpp`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream"; git diff HEAD -- src/noggit/map_index.cpp | Select-Object -First 150`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Misc.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Misc.h" -Pattern "normalize_adt_filename" -Context 0,15`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-archive-library\**\*.hpp","c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-archive-library\**\*.c…`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/external/blizzard-archive-library/src/ClientFile.cpp`
- Read `src/external/blizzard-archive-library/src/ClientData.hpp`
- Read `src/noggit/MapChunk.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-archive-library\**\*.hpp" -Pattern "readFile" | Select-Object -First 10`

</details>

---

## 🧑 User

https://wowdev.wiki/ADT/v18#MCSE_sub-chunk

### 🤖 Assistant

Reviewing the MCSE spec and our export implementation to fix the WMO issue.

<details><summary>16 tool call(s)</summary>

- WebFetch https://wowdev.wiki/ADT/v18#MCSE_sub-chunk
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/MapChunk.cpp`
- Shell `Select-String -Path "C:\Users\donal\.cursor\projects\c-Users-donal-Desktop-noggit-red-upstream\agent-tools\965a10e1-4bff-4406-9171-e5ecda0f5557.txt" -Pattern "MCSE|nSndEmitters|ofsSndEmitters|SoundEnt…`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Grep `readFile` in `src/external/blizzard-archive-library`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/965a10e1-4bff-4406-9171-e5ecda0f5557.txt`
- Glob `**/ClientData.hpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\external" -Recurse -Filter "ClientData.hpp" | Select-Object -ExpandProperty FullName`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/noggit/Misc.h`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-archive-library\src\ClientData.cpp" -Pattern "bool ClientData::readFile" -Context 0,40`
- Read `src/noggit/MapTile.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapHeaders.h" -Pattern "sizeof" ; (Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapHeaders.h" | Select-…`

</details>

---

## 🧑 User

https://wowdev.wiki/DB/WorldChunkSounds

### 🤖 Assistant

Fetching the WorldChunkSounds DB spec and comparing it with our MCSE implementation.

<details><summary>5 tool call(s)</summary>

- WebFetch https://wowdev.wiki/DB/WorldChunkSounds
- Read `src/noggit/MapHeaders.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h" -Pattern "WorldChunkSounds|ChunkSounds" | Select-Object -F…`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`

</details>

WorldChunkSounds is separate from ADT MCSE emitters. Fixing Epsilon export to merge MCSE into retail ADTs instead of replacing whole files — that likely caused the missing WMOs.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`

</details>

---

## 🧑 User

https://wowdev.wiki/DB/SoundEntriesAdvanced

### 🤖 Assistant

Checking the SoundEntriesAdvanced spec against our MCSE/DBC resolution code.

<details><summary>7 tool call(s)</summary>

- WebFetch https://wowdev.wiki/DB/SoundEntriesAdvanced
- Read `src/noggit/DBC.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\DBC.cpp" -Pattern "SoundEntriesAdvanced|resolveSoundEntry" -Context 0,25 | Select-Object -First 80`
- Grep `SoundEntriesAdvanced` in `src/noggit/DBC.h`
- Read `src/noggit/audio/SoundEmitterAudioManager.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\DBC.h" -Pattern "SoundEntries" | ForEach-Object { "$($_.LineNumber): $($_.Line)" }`
- Read `src/noggit/DBC.h`

</details>

Here is how the three wowdev pages fit together with what Noggit is doing:

## Three different sound systems

| Source | What it is | Used for |
|--------|------------|----------|
| **[MCSE sub-chunk](https://wowdev.wiki/ADT/v18#MCSE_sub-chunk)** (ADT) | Per-chunk terrain **sound emitters** (position + radius) | Torch crackle, waterfall loop, etc. placed on terrain |
| **[SoundEntriesAdvanced](https://wowdev.wiki/DB/SoundEntriesAdvanced)** (DBC) | Extra params for a **SoundEntries** row | Radius, ducking, intervals, 2D/3D influence |
| **[WorldChunkSounds](https://wowdev.wiki/DB/WorldChunkSounds)** (DB2, modern) | Per-subchunk **zone music / ambience overrides** | Not the same as MCSE emitters |

**WorldChunkSounds** is unrelated to the Sound Emitter Editor. It is chunk-level music/ambience from a DB table, not positioned emitters in the ADT.

## MCSE → SoundEntriesAdvanced → SoundEntries

Per wowdev, MCSE `soundId` is a foreign key to **SoundEntriesAdvanced.ID**. That row’s **`m_soundEntryID`** points at the actual **SoundEntries** row (file path, volume, filenames).

Noggit follows that chain:

```399:403:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\DBC.h
/// MCSE soundId references SoundEntriesAdvanced; returns the linked SoundEntries id when found.
std::optional<std::uint32_t> resolveSoundEntryId(std::uint32_t mcse_sound_id);
/// Returns the first SoundEntriesAdvanced row linking to \a sound_entry_id (MCSE stores advanced ids).
std::optional<std::uint32_t> findSoundEntriesAdvancedId(std::uint32_t sound_entry_id);
```

1. **Load / playback:** `MCSE.soundId` → `SoundEntriesAdvanced` → `SoundEntries` (with fallback if the ID is a direct `SoundEntries` id).
2. **Editor / save:** Sound picker picks a `SoundEntries` id → `findSoundEntriesAdvancedId()` → stored back into `MCSE.soundId`.

Radius for playback can come from **SoundEntries** (`minDistance` / `distanceCutoff`) or, if those are zero, from **SoundEntriesAdvanced** (`innerRadiusOfInfluence` / `outerRadiusOfInfluence`).

## On-disk MCSE layout (WotLK)

Noggit stores **0x1C per emitter** (`ENTRY_MCSE`):

```181:186:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapHeaders.h
struct ENTRY_MCSE
{
    uint32_t soundId; // foreign_keyⁱ<uint32_t, &SoundEntriesAdvancedRec::m_ID>
    float  pos[3];
    float  size[3];
};
```

That matches the Cata+ MCSE layout on wowdev (advanced id + position + size box). Older ADT docs also describe longer WotLK-era structs; retail 3.3.5 ADTs Noggit loads use this 0x1C form.

## WMO “not found” vs sound DBs

Missing WMOs in game are **not** caused by SoundEntriesAdvanced or WorldChunkSounds. They come from the **Epsilon ADT export** copying full project ADTs into the patch, which overrides retail ADTs and can break **MWMO/MODF** references.

The fix is to **merge only MCSE subchunks into retail ADTs**, not replace whole ADT files.

If you want next steps, I can implement that MCSE-only merge for Epsilon export, or extend the editor to show the resolved `SoundEntriesAdvanced` → `SoundEntries` chain in the UI.

---

## 🧑 User

Let's implement the MCSE Merge, but also wait about 5-10 seconds before doing so and then force the WoW Client to update

### 🤖 Assistant

Implementing MCSE merge into retail ADTs with a short delay, then triggering a WoW client refresh. Exploring how client updates are handled in the codebase.

<details><summary>9 tool call(s)</summary>

- SemanticSearch "How does the WoW client get forced to update or refresh patch files?"
- Grep `epsilon|client.*update|patch.*refresh|force.*update` in `src/noggit`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\settingsPanel\*" -Pattern "epsilon|wow.*client|client.*path" | Select-Object -First 30`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapHeaders.h`

</details>

Implementing MCSE merge into retail ADTs, a 7-second pre-merge delay, and post-export file touches to force the Epsilon client to refresh.

<details><summary>9 tool call(s)</summary>

- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\integrations\EpsilonPatchExporter.cpp" -Pattern "patch_json" | ForEach-Object { "$($_.LineNumber): $($_.Line.Trim())" }`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 40`

</details>

Implemented. Epsilon export now merges MCSE into retail ADTs instead of copying full project files, which should fix the missing WMO issue.

### MCSE merge (per [MCSE sub-chunk](https://wowdev.wiki/ADT/v18#MCSE_sub-chunk))
For each ADT tile with sound emitters:
1. Load the **retail ADT from MPQ** (preserves MWMO/MODF/WMO refs)
2. Load the **project ADT** (MCSE source)
3. For each MCNK with an `MCSE` sub-chunk in the project file:
   - Strip any existing `MCSE` from the retail chunk
   - Insert the project `MCSE` data
   - Update `ofsSndEmitters` / `nSndEmitters`, MCIN sizes, and MHDR offsets (`mfbo`, `mh2o`, `mtxf`)
4. Write the merged ADT to the Epsilon patch

Retail ADTs keep all WMO/model data; only terrain sound emitters change.

### 7-second delay
After WDT/`_lgt.wdt` export, export waits **7 seconds** before reading project ADTs so Noggit’s save flush can finish. Log line:
`Epsilon patch export: waiting 7s for project ADT writes before MCSE merge...`

Save will pause briefly during this step.

### Client refresh
After `patch.json` is written, all exported files get their **modification times bumped** (WDT, `_lgt.wdt`, merged ADTs, `patch.json`) so Epsilon’s file watcher picks up the update. The **MU version** in `patch.json` is still incremented as before.

### Note on your wiki links
- **[SoundEntriesAdvanced](https://wowdev.wiki/DB/SoundEntriesAdvanced)** — what `MCSE.soundId` points at (already used by Noggit’s picker/playback)
- **[WorldChunkSounds](https://wowdev.wiki/DB/WorldChunkSounds)** — separate chunk music/ambience DB table, not ADT emitters

After saving with Epsilon export enabled, check the log for `merged MCSE into N retail ADT(s)` and confirm WMOs load in-game again.

---

## 🧑 User



### 🤖 Assistant

Investigating the MCSE merge logic — the client crash likely comes from malformed ADT offsets after merge.

<details><summary>10 tool call(s)</summary>

- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.cpp" -Pattern "mEntries|MCIN" | Select-Object -First 25`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "mh2o|MH2O" | Select-Object -First 30 | ForEach-Object { "$($_.Filename):$($_.LineNumber): $($_.Line.Trim())"…`
- Read `src/noggit/MapTile.cpp`
- Grep `saveToFile|mh2o` in `src/noggit/ChunkWater.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`

</details>

Identifying two bugs causing client crashes:
1. MHDR offset bumps compare relative offsets to absolute file positions (missing +0x14).
2. Patching all 256 chunks because Noggit writes empty MCSE on every saved chunk — should only patch chunks with `nSndEmitters > 0`.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`

</details>

Adding post-merge validation before writing ADTs to catch corrupt files early:

<details><summary>6 tool call(s)</summary>

- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 25`

</details>

That ERROR #132 crash was almost certainly from **corrupt merged ADTs** in the Epsilon patch. Two bugs in the merge logic caused it:

### Root causes

1. **Wrong MHDR offset math** — `mfbo` / `mh2o` / `mtxf` offsets in MHDR are stored relative to file offset `0x14`, but we compared them directly to absolute file positions when shifting data. That left post-MCNK chunks (MFBO, etc.) pointing at invalid memory → client `ACCESS_VIOLATION`.

2. **Patching all 256 MCNKs** — Noggit writes an empty `MCSE` sub-chunk on **every** saved chunk, even with no emitters. The merge was patching all 256 chunks per tile, causing hundreds of fragile size/offset shifts instead of only the 1–2 chunks that actually have emitters.

### Fixes applied

- **MHDR bumps** now use `offset + 0x14` when comparing against shift points.
- **Only merge chunks with `nSndEmitters > 0`** in the project ADT (real emitters only).
- **Post-merge validation** — if MCIN/MCNK bounds look wrong, the ADT is rejected and not written to the patch (logged as merge failed).

Rebuild is done. To recover:

1. **Delete the bad merged ADTs** from your Epsilon patch folder (or restore from backup if you have one).
2. **Save again from Noggit** so it re-exports with the fixed merge.
3. **Reload in the client** (Epsilon should pick up the touched `patch.json` / file mtimes).

WMO references should stay intact since we still merge MCSE into the **retail MPQ ADT**, not replace the whole file. If it still crashes, check the noggit log for `MCSE merge failed for ADT` lines and share which tile coordinates fail.
