# Search the codebase at c:\Users\donal\Desktop\noggit-red-upstream for anything r…

- Cursor conversation `30843c4b-aca1-4cab-bfd3-9780a453cc90`
- Last activity: 2026-05-29 12:02

---

## 🧑 User

Search the codebase at c:\Users\donal\Desktop\noggit-red-upstream for anything related to sound emitters, SoundEmitter, sound playback, audio, WMO sound, etc. Report: existing files/classes, DBC references, how audio might work today, and any similar visualizer patterns (point lights, gizmos, toggles in view toolbar). Be thorough but concise. Return file paths and key code snippets/concepts.

### 🤖 Assistant

Searching the codebase for sound/audio-related code and similar visualizer patterns.

<details><summary>5 tool call(s)</summary>

- Grep `SoundEmitter|sound.?emitter|Sound.?Emitter` in `.`
- Grep `sound|audio|Sound|Audio` in `.`
- Grep `WMO.*[Ss]ound|[Ss]ound.*WMO|SoundProvider|SoundEntries` in `.`
- Grep `point.?light|PointLight|gizmo|Gizmo` in `.`
- Grep `ViewToolbar|view.?toolbar` in `.`

</details>

Broadening the search — initial patterns returned no matches.

<details><summary>113 tool call(s)</summary>

- Grep `sound` in `.`
- Grep `audio` in `.`
- Grep `SoundEntries|SoundProvider|SoundAmbience|ZoneMusic` in `.`
- Glob `**/*[Ss]ound*`
- Glob `**/*[Aa]udio*`
- Grep `PointLight|point_light` in `.`
- Glob `**/*`
- Grep `PointLight` in `.`
- Read `src/noggit/DBC.h`
- Read `src/noggit/DBC.h`
- SemanticSearch "Where is sound or audio playback handled?"
- SemanticSearch "WMO sound emitter or ambient sound"
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/noggit/tools/PointLightTool.hpp`
- SemanticSearch "Where are SoundEntries or SoundAmbience DBC used?"
- SemanticSearch "WMO group sound or MOGP flags"
- SemanticSearch "Point light visualization gizmo render toggle"
- Glob `**/DBC.cpp`
- Glob `**/*WMO*`
- Grep `SoundEntries|gSoundEntriesDB|SoundAmbience` in `.`
- Grep `sound|Sound|audio|Audio|emitter|Emitter` in `.`
- Grep `PointLight|point_light|showPointLight` in `.`
- Grep `MOGP|DEVO|WMOGroup|sound` in `.`
- Shell `rg -i -l "sound|audio|emitter" "c:/Users/donal/Desktop/noggit-red-upstream/src" --glob "*.{cpp,h,hpp}" 2>$null; rg -l "PointLight|point_light" "c:/Users/donal/Desktop/noggit-red-upstream/src" --glob "…`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "sound|Sound|audio|Audio|emitter|Emitter" -List | Select-Object -ExpandP…`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "PointLight|point_light|showPointLight" -List | Select-Object -ExpandPro…`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "SoundEntries|gSoundEntriesDB|SoundAmbience|SoundProvider" -List | Select-Ob…`
- Read `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.h`
- Read `src/noggit/ui/windows/SoundPlayer/SoundEntryPlayer.cpp`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.h`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "SoundEntry|SoundPlayer|SoundEmitter|MOGP|SMND|DEVO|ambient.?soun…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\WMO.cpp" -Pattern "sound|Sound|SMND|emitter" -Context 2,2`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.h","c:\Users\donal\Desktop\noggit-red-upstream\…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\ViewToolbar\Ui\ViewToolbar.cpp" -Pattern "point.?light|PointLight|light|toggle|BoolToggle|visibility" -CaseSensitive…`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "SMND|SoundEmitter|sound_emitter|point.?sound" -List | Select-Obj…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\…`
- Read `src/noggit/MapHeaders.h`
- Read `src/noggit/World_point_lights.cpp`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "point_light|PointLight|draw_point" -Context 1,3 | Select-Object -First 40`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\…`
- Read `src/noggit/DBC.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "Sound|Media|Qt5Multimedia|QMedia"`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\WMO.cpp" -Pattern "sound|Sound" | Select-Object LineNumber,Line`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\tool_enums.hpp" -Pattern "point_light|sound|light" -CaseSensitive:$false`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\LightEditor\LightEditor.cpp" -Pattern "draw|gizmo|sphere|visual|toggle" -CaseSensitive:$false | Select-Object -First…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ModelHeaders.h" -Pattern "sound|Sound|SEID|Event" | Select-…`
- Read `src/noggit/ui/ZoneIDBrowser.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.h","c:\Users\donal\Desktop\noggit-red-upstream\src\no…`
- Read `src/noggit/tools/PointLightTool.cpp`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/map_light_target.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\GroundEffectsTool.cpp" -Pattern "sound|Sound|TerrainType" -Context 1,2`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.h" -Pattern "draw_lights_zones|lights_zones" -ErrorActi…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.h" -Pattern "SoundEntryPlayer|LoadSoundsFromSoundEntry"…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp" -Pattern "Events|sound|Sound" | Select-Object -First 20`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/windows/EditorWindows/ZoneMusicPickerWindow.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "draw_lights_zones|lights_zones" | Select-Object Path,LineNumber,…`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "SoundEntryPlayer|LoadSoundsFromSoundEntry|PlaySingleSoundFile" |…`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "struct PointLight|PointLight " | Select-Object -First 20 Path,Li…`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "gSoundEntriesDB|SoundEntriesDB" | Select-Object Path,LineNumber,…`
- Read `src/noggit/World.h`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\EditorWindows\SoundEntryPickerWindow.cpp" -Pattern "SoundEntryPlayer|play|Play" | Select-Object LineNumber,Line`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.cpp" -Pattern "update_models_emitters|emitter" -Context 2,5`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Particle.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Particle.h" -Pattern "sound|Sound" -Context 1,2`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "GameObjectDisplayInfo|MOGP|WMOGroup|SoundAmbience|ZoneMusic" | S…`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ModelManager.cpp" -Pattern "emitter|Emitter|sound|Sound" -Context 1,3`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Filter "*WMO*" -Recurse | Select-Object FullName`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\PreviewRenderer\PreviewRenderer.cpp" -Pattern "sound|Sound" -Context 1,2`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp" -Pattern "updateEmitters|emitter" -Context 1,5`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "draw_point_light|render_settings" | Select-Object -First 25 LineNumber,Line`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\LightEditor\LightEditor.cpp" -Pattern "LightDB|draw|sphere|circle|radius" -CaseSensitive:$false | Select-Object -Fir…`
- Read `src/noggit/ui/windows/EditorWindows/SoundEntryPickerWindow.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "_draw_point_light|draw_point_light" | Select-Object LineNumber,Line`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp" -Pattern "ImGuizmo|gizmo" -ErrorAction SilentlyContinue | Select-Object -First 25 Path,LineNumber,Line`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.h" -Pattern "LightDB|draw.*light|light.*zone" -CaseSensit…`
- Read `src/noggit/rendering/WorldRender.hpp`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" | Select-String -Pattern "draw_point_light|render_settings" | Select-Object -First 20`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "ImGuizmo|gizmo" | Select-Object -First 20 Path,LineNumber,Line`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "SoundEntryTypes::POINT_SOUND|SOUND_EMITTERS|POINT_SOUND" | Selec…`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\PointLightEditor\PointLightEditor.cpp" | Select-String -Pattern "ImGuizmo|gizmo|Guizmo|translate|rotate" | Select-Object -Fi…`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" | Select-String -Pattern "Sound|PointLight|LightEditor"`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\EditorWindows\ZoneMusicPickerWindow.cpp" | Select-String -Pattern "SoundEntryPlayer|play" | Select-Object -First 15`
- Read `src/noggit/BoolToggleProperty.hpp`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" | Select-String -Pattern "gizmo|point_light|PointLight|selectedPointLight" | Select-Object -First 35`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Filter "WMO*" | Select-Object Name`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "VolumetricFog|drawVolumetric|volumetric" | Select-Object -First …`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" | Select-String -Pattern "lights_zones|LightDB|draw.*light" | Select-Object -First 25`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\LightEditor\LightEditor.cpp" | Select-String -Pattern "LightDB|RadiusInner|RadiusOuter|position" | Select-Object -First 20`
- Read `src/noggit/MapChunk.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows" -Recurse | Select-Object FullName`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" | Select-String -Pattern "draw_only_inside|alpha_light|wireframe_light|light_secondary|editing_mode::light" | Select-Obj…`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" | Select-String -Pattern "draw_lights_zones|lights_zones"`
- Read `src/noggit/MapView.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" | Select-String -Pattern "draw_lights|editing_mode::light|render_settings\.editing" | Select-Object -First…`
- Read `src/noggit/ui/windows/EditorWindows/ZoneIntroMusicPickerWindow.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "sound_emitters|ENTRY_MCSE|MCSE" | Select-Object Path,LineNumber,…`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "gWMOAreaTableDB|WMOAreaTable" | Select-Object -First 15 Path,Lin…`
- Shell `Get-Content "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Particle.cpp" | Select-String -Pattern "sound" -CaseSensitive:$false`

</details>

## Executive summary

There is **no `SoundEmitter` class, sound tool, spatial playback, or in-world sound visualization** in this fork. Audio today is limited to **DBC editing + Qt `QMediaPlayer` preview**. Terrain **ADT `MCSE` (chunk sound emitters)** are **loaded and saved** but **never rendered, edited, or played**. The best template for a future sound-emitter visualizer is the **point/spot light** stack (tool, gizmos, ViewToolbar toggles, sphere/cone debug draw).

---

## 1. Terrain sound emitters (ADT `MCSE`)

**Files:** `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapHeaders.h`, `MapChunk.h`, `MapChunk.cpp`

**Data model** — each emitter is 0x1C bytes: `soundId` (→ `SoundEntriesAdvanced`), position, and axis-aligned box `size[3]`:

```180:186:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapHeaders.h
// sound emitters
struct ENTRY_MCSE
{
    uint32_t soundId; // foreign_keyⁱ<uint32_t, &SoundEntriesAdvancedRec::m_ID>
    float  pos[3];
    float  size[3];
};
```

**Load:** `MapChunk.cpp` reads `MCSE` when `MCNK.nSndEmitters > 0`, remaps coords, stores in `MapChunk::sound_emitters`.

**Save:** Full round-trip write of `MCSE` chunk exists (lines ~2258–2286).

**Gap:** New chunk init explicitly clears emitters with a TODO; no UI, no render, no tool references `sound_emitters` anywhere else:

```1958:1960:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.cpp
  //! \todo  Implement sound emitter support. Or not.
  lMCNK_header->ofsSndEmitters = 0;
  lMCNK_header->nSndEmitters = 0;
```

---

## 2. DBC sound definitions

**File:** `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\DBC.h`  
**Loaded in:** `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\DBC.cpp` (`OpenDBs()`)

| DBC class | File | Purpose |
|-----------|------|---------|
| `SoundProviderPreferencesDB` | `SoundProviderPreferences.dbc` | Reverb/EAX prefs |
| `SoundAmbienceDB` | `SoundAmbience.dbc` | Day/night ambience → `SoundEntries` |
| `ZoneMusicDB` | `ZoneMusic.dbc` | Zone music day/night |
| `ZoneIntroMusicTableDB` | `ZoneIntroMusicTable.dbc` | Intro music |
| `SoundEntriesDB` | `SoundEntries.dbc` | Core sound files, volume, min/max distance, flags |
| `AreaDB` fields | `AreaTable.dbc` | `SoundProviderPreferences`, `SoundAmbience`, `ZoneMusic`, etc. |
| `WMOAreaTableDB` | `WMOAreaTable.dbc` | Same sound fields per WMO group |
| `TerrainTypeDB::Sound` | `TerrainType.dbc` | Footstep/terrain sounds (referenced from ground effects UI) |
| `GameObjectDisplayInfoDB::Sounds` | `GameObjectDisplayInfo.dbc` | Defined, **no usage found** |

**Not loaded:** `SoundEntriesAdvanced.dbc` (referenced by `ENTRY_MCSE.soundId` comment only).

**Future note in DBC.h:** `// TODO for terrain type editing: TerrainTypeSounds, FootstepTerrainLookup, FootprintTextures`

---

## 3. How audio works today (preview only)

### `SoundEntryPlayer` — Qt multimedia playback
**Files:**  
- `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\SoundPlayer\SoundEntryPlayer.h`  
- `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\SoundPlayer\SoundEntryPlayer.cpp`

- Uses **`QMediaPlayer`** (CMake: `Qt5::Multimedia`).
- `LoadSoundsFromSoundEntry(id)` reads `gSoundEntriesDB`, lists up to 10 filenames, sets volume from DBC.
- `PlaySingleSoundFile()` extracts the file from the WoW client archive to a **`QTemporaryFile`**, then plays via local URL.
- **Not spatial** — no 3D position, no distance attenuation in the viewport.

### `SoundEntryPickerWindow` — DBC editor + per-file play
**Files:**  
- `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\EditorWindows\SoundEntryPickerWindow.h`  
- `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\EditorWindows\SoundEntryPickerWindow.cpp`

Defines sound type enums including the ones relevant to emitters:

```97:116:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\EditorWindows\SoundEntryPickerWindow.h
            POINT_SOUND_EMITTERS,
            ...
            ZONE_AMBIENCE = 50,
            SOUND_EMITTERS = 52,
            VEHICLE_STATES
```

- Full CRUD on `SoundEntries.dbc` (name, type, volume, min/max distance, flags, 10 files, directory path).
- Each file row has a **play button** → spawns `SoundEntryPlayer`.
- Saves via `gSoundEntriesDB.save()`.

### Zone / area sound UI
| File | Role |
|------|------|
| `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\ZoneIDBrowser.cpp` | Area + WMO zone editor; sound provider, day/night ambience (`SoundEntryPickerWindow`), zone music, intro music |
| `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\EditorWindows\ZoneMusicPickerWindow.cpp` | Edit `ZoneMusic.dbc`; play day/night via `SoundEntryPlayer` |
| `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\EditorWindows\ZoneIntroMusicPickerWindow.cpp` | Edit intro music table |
| `c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\GroundEffectsTool.cpp` | `TerrainTypeDB` (footprints/sounds) — UI label only, no playback |

---

## 4. WMO / M2 sound — minimal or absent

- **WMO file parsing:** No WMO sound-emitter or ambient-volume code found in `WMO.cpp` or WMO headers in this search.
- **WMO area sound:** Only via **`WMOAreaTable.dbc`** fields edited in `ZoneIDBrowser` (same pattern as `AreaTable`).
- **M2 sound events:** `ModelHeaders.h` defines `ModelEvents` / `nEvents` / `ofsEvents` — **no playback or editor** in `Model.cpp`.
- **“Emitters” elsewhere:** `Model::updateEmitters()` / `World::update_models_emitters()` are **particle/ribbon VFX**, not audio (`Model.cpp` early-returns).

---

## 5. Similar visualizer patterns (templates for sound emitters)

### A. Point / spot lights — **closest match**

| Layer | Files |
|-------|-------|
| Tool | `src\noggit\tools\PointLightTool.{hpp,cpp}` — `editing_mode::point_light` |
| Editor panel | `src\noggit\ui\tools\PointLightEditor\PointLightEditor.{hpp,cpp}` |
| World data | `World.h` (`PointLight` struct, `_point_lights`), `World_point_lights.cpp`, `map_index.cpp` (`_lgt.wdt` MPL3) |
| Rendering | `rendering\WorldRender.cpp` — sphere gizmos + spot cone `GL_LINES`; `updatePointLightsUniformBlock()` |
| Flicker | `rendering\PointLightFlicker.{hpp,cpp}` |
| Gizmos | `MapView.cpp` — ImGuizmo translate/rotate/scale bar in `point_light` mode |
| View toggles | `MapView.h`: `_draw_point_lights`, `_draw_point_light_spheres` |
| ViewToolbar | `ui\tools\ViewToolbar\Ui\ViewToolbar.cpp` lines 305–306 |

Toolbar wiring pattern:

```305:306:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\ViewToolbar\Ui\ViewToolbar.cpp
    add_tool_icon(mapView, &mapView->_draw_point_lights, tr("Point/Spot Lights"), FontNoggit::VISIBILITY_LIGHT, tb);
    add_tool_icon(mapView, &mapView->_draw_point_light_spheres, tr("Point/Spot Light Visualization"), FontAwesomeIcon(FontAwesome::circle), tb);
```

Visualization draw (spheres + cones):

```2169:2242:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp
  if (render_settings.draw_point_light_spheres)
  {
    ...
    _sphere_render.draw(... light.position ... k_point_light_sphere_radius ...);
    ...
    append_light_cone_lines(...);  // spot lights
    _line_render.draw(mvp, cone_lines, line_color, false, 0x0001);
  }
```

**Shared infrastructure:** `BoolToggleProperty` (`BoolToggleProperty.hpp`), `add_tool_icon()` connects QAction ↔ toggle, `WorldRenderParams` carries draw flags from `MapView`.

### B. Area / sky lights (`Light.dbc`) — zone visualization

| Layer | Files |
|-------|-------|
| Tool | `editing_mode::light`, `ui\tools\LightEditor\LightEditor.{hpp,cpp}` |
| Viz trigger | `WorldRender.cpp`: only when `editing_mode == light && alpha_light_sphere > 0` |
| Drawn | Zone-light polygons (`_line_render`), inner/outer radius spheres (`sky.r1`/`sky.r2`), wirebox for zone lights |
| Secondary toolbar | ViewToolbar `_light_secondary_tool`: “Draw current only”, wireframe, alpha slider |
| Disabled toggle | `_draw_lights_zones` exists in `MapView.h` but toolbar entry is **commented out** |

### C. Volumetric fog — another world-attached debug pattern
`VolumetricFog.{hpp,cpp}`, `WorldRender::drawVolumetricFogDebug()` — similar “world vector + debug draw” shape.

### D. Chunk manipulator
`ChunkCopyOptionsWidget` includes point-light copy options — no sound-emitter equivalent.

---

## 6. What’s missing for sound emitters

| Capability | Status |
|------------|--------|
| `SoundEmitter` class | ❌ |
| In-viewport visualization (box/sphere at MCSE pos/size) | ❌ |
| Sound emitter tool / editing mode | ❌ |
| ViewToolbar toggle | ❌ |
| Spatial playback at emitter position | ❌ |
| Link MCSE `soundId` → `SoundEntries` preview | ❌ |
| WMO embedded sound volumes | ❌ |
| M2 sound event playback | ❌ |

**Natural implementation path:** mirror point lights — store emitters per-chunk (already done), add `World` collection + selection, `editing_mode::sound_emitter` tool, ViewToolbar toggles (`_draw_sound_emitters` / `_draw_sound_emitter_boxes`), render axis-aligned boxes from `ENTRY_MCSE.size`, optional `SoundEntryPlayer` on click using resolved `SoundEntries` ID.

---

## 7. File index (sound-related)

**Core data:**  
`MapHeaders.h`, `MapChunk.h`, `MapChunk.cpp`, `DBC.h`, `DBC.cpp`

**UI / playback:**  
`ui\windows\SoundPlayer\SoundEntryPlayer.{h,cpp}`  
`ui\windows\EditorWindows\SoundEntryPickerWindow.{h,cpp}`  
`ui\windows\EditorWindows\ZoneMusicPickerWindow.cpp`  
`ui\windows\EditorWindows\ZoneIntroMusicPickerWindow.{h,cpp}`  
`ui\ZoneIDBrowser.{h,cpp}`

**Reference visualizer stack:**  
`tools\PointLightTool.{hpp,cpp}`, `ui\tools\PointLightEditor\PointLightEditor.{hpp,cpp}`, `World_point_lights.cpp`, `rendering\WorldRender.{hpp,cpp}`, `ui\tools\ViewToolbar\Ui\ViewToolbar.cpp`, `MapView.{h,cpp}`

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

## Sound / audio search — summary

**No dedicated sound-emitter system exists** in this codebase: no `SoundEmitter` class, no spatial playback, no in-world visualization, and no ViewToolbar toggle for sounds.

**What does exist:**

1. **ADT terrain emitters (`MCSE`)** — Loaded and saved in `MapChunk.cpp` as `ENTRY_MCSE` (position + box size + `soundId`), but never rendered or edited. New chunks explicitly zero them with a “implement or not” TODO.

2. **DBC + preview UI** — Sound DBCs are loaded (`SoundEntries`, `SoundAmbience`, `ZoneMusic`, etc.). `SoundEntryPlayer` uses Qt `QMediaPlayer` to preview files from the client MPQ. `SoundEntryPickerWindow` edits `SoundEntries.dbc` (including types `POINT_SOUND_EMITTERS` and `SOUND_EMITTERS`). Zone/area sound is edited via `ZoneIDBrowser` and related picker windows.

3. **No WMO/M2 audio in viewport** — WMO area sound is DBC-only; M2 `ModelEvents` are defined in headers but not played.

**Best template for a sound visualizer:** the **point/spot light** stack — `PointLightTool`, `PointLightEditor`, ImGuizmo in `MapView`, ViewToolbar toggles (`_draw_point_lights`, `_draw_point_light_spheres`), and sphere/box debug draw in `WorldRender.cpp`. Area lights (`editing_mode::light`) are a secondary pattern (zone polygons + radius spheres).

If you want to add sound-emitter visualization or editing, switch to Agent mode and we can sketch or implement it along the point-light pattern.
