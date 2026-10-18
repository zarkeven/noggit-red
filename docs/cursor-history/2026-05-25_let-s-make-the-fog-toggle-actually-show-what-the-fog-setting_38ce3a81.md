# let's make the fog toggle actually show what the fog settings look like in game.…

- Cursor conversation `38ce3a81-404d-480e-bb37-a2e59935ef96`
- Last activity: 2026-05-25 14:55

---

## 🧑 User

let's make the fog toggle actually show what the fog settings look like in game. for the non modern version, we can easily do that.

FOR "CLASSIC"
-Find out how light.dbc is structured
-implement reading that light.dbc

FOR "MODERN"
-Find out how light.db2, lightdata.db2, and other db2 files are structured
-implement reading that structure

Classic's version should be a basic fog and skyboxes. 
modern's version has a ground fog, skyboxes, and a couple other things along with the basic fog.

### 🤖 Assistant

I'll explore how fog toggling works today and how light DBC/DB2 data is loaded so we can plan classic vs modern in-game fog preview.

<details><summary>4 tool call(s)</summary>

- Subagent (explore): Explore fog toggle implementation — Explore the noggit-red-upstream codebase at c:\Users\donal\Desktop\noggit-red-upstream to find: 1. How fog toggle works currently (UI, settings, rendering) 2. Where fog is applied in rendering (WorldRender, shaders, Sky, etc.) 3. What happens when fog is toggled on/off 4. Any existing fog-related se…
- Subagent (explore): Explore light DBC/DB2 reading — Explore the noggit-red-upstream codebase at c:\Users\donal\Desktop\noggit-red-upstream to find: 1. How DBC files are read (especially light.dbc if any) 2. Modern light DB2 files: light.db2, lightdata.db2 - any existing ModernLightTables, ModernLightData 3. Sky.cpp/h and light-related DBC structures …
- Grep `fog.*toggle|toggle.*fog|showFog|enableFog|fog_enabled` in `.`
- Grep `light\.dbc|Light\.dbc|light\.db2|lightdata` in `.`

</details>

---

## 🧑 User

https://wowdev.wiki/DBC https://wowdev.wiki/DB2

### 🤖 Assistant

I'll pull the wowdev DBC/DB2 references and scan the codebase for fog toggle and light loading so we can refine the plan.

<details><summary>94 tool call(s)</summary>

- WebFetch https://wowdev.wiki/DBC
- WebFetch https://wowdev.wiki/DB2
- Grep `fog|Fog` in `.`
- Grep `ModernLight|light\.dbc|Light\.dbc|light\.db2|lightdata` in `.`
- Grep `fog|Fog` in `src`
- Grep `ModernLight|light\.dbc|Light\.dbc|lightdata|VolumetricFog` in `src`
- WebFetch https://wowdev.wiki/Light.dbc
- WebFetch https://wowdev.wiki/Light.db2
- Glob `**/*Fog*`
- Glob `**/*Light*`
- Glob `**/Sky.*`
- WebFetch https://wowdev.wiki/DB/Light
- WebFetch https://wowdev.wiki/DB/LightData
- Shell `ls "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit" | Select-Object -First 30`
- Read `src/noggit/Sky.h`
- Read `src/noggit/ModernLightTables.hpp`
- Read `src/noggit/DBC.h`
- Read `src/noggit/ModernLightData.hpp`
- Read `src/noggit/ModernLightTables.cpp`
- Grep `fog|Fog|show_fog|draw_fog` in `src/noggit`
- WebFetch https://wowdev.wiki/LightParams.dbc
- Shell `rg -n "fog|Fog|show_fog|draw_fog|volumetric" "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit" --glob "*.{cpp,h,hpp,glsl}" | head -80`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/VolumetricFog.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\nogg…`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\nogg…`
- Read `src/noggit/Sky.cpp`
- Glob `**/*DB2*`
- Glob `**/noggit-definitions/**`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.h","c:\Users\donal\Desktop\noggit-red-upstream\sr…`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/VolumetricFog.cpp`
- Read `src/noggit/DBCFile.h`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/fcf431c5-47dd-4c81-a9b3-38fd2a5a02ed.txt`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.h" -Pattern "draw_skybox|draw_sky" | ForEach-Object { "…`
- Read `src/noggit/MapView.cpp`
- Glob `**/*DB2*`
- Glob `**/ClientData*`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\nogg…`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/noggit/MapView.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.h" -Pattern "volumetric|Skies|gLight" | ForEach-Objec…`
- Glob `**/*`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream" -Recurse -Filter "*DB2*" -ErrorAction SilentlyContinue | Select-Object -First 20 FullName; Get-ChildItem -Path "c:\Users\donal\Desktop\…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\**\*.h" -Pattern "gLightDB|gLightParamsDB|gLightIntBandDB|gLightFloatBandD…`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Glob `**/*`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\dist\noggit-definitions\db2" | Select-Object Name`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\db2" -ErrorAction SilentlyContinue; Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\dist\noggit-definitions\db2" -ErrorAction Si…`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\*.glsl" -Pattern "FogColor|FogOn|modern_fog|apply.*fog" | ForEach-Object { "$($_.Filename):$($_.LineNumber): $…`
- Read `src/noggit/DBC.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\**\*.h","c:\Users\donal\Desktop\noggit-red-upstream\**\*.hpp" -Pattern "DB2File|db…`
- Read `src/db2/Light.csv`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp" -Pattern "setVolumetricFogs|load_volumetric|volumetric" | ForEach-Object { "$($_.Filename):$($_.LineNumber): $($_.L…`
- Read `src/db2/LightData.csv`
- Read `src/db2/LightParams.csv`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/tools/LightEditor/LightEditor.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt","c:\Users\donal\Desktop\noggit-red-upstream\src\**\CMakeLists.txt" -Pattern "db2|ModernLight|LightData" -ErrorAction Sil…`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/db2/LightSkybox.csv`
- WebFetch https://wowdev.wiki/LightIntBand.dbc
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\**\*.cpp" -Pattern "load_volumetric|setVolumetricFogs|volumetric_fog" | ForEach-Object { "$($_.Filename):$($_.LineNumber): $($_.Line…`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream" -Recurse -Include "*.cpp","*.h","*.hpp" -ErrorAction SilentlyContinue | Select-String -Pattern "DB2File|WDC1|WDC3|db2_header" -List | Select-…`
- Read `src/noggit/Sky.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/989344.txt`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\external\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\external\**\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\…`
- Read `src/noggit/project/WowExportListfileDownload.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\**\*.hpp" -Pattern "modern_features" | Select-Object -First …`
- Read `src/noggit/application/Configuration/NoggitApplicationConfiguration.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "fog_distance_end|fog_distance_start|fogRate" | ForEach-Object { "$($_.LineNumber): $($_.Line.Trim())" }`
- Read `src/noggit/Sky.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-archive-library\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-archive-library\**\*.h…`
- Glob `**/blizzard-archive-library/**`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream" -Recurse -Filter "ClientData.hpp" -ErrorAction SilentlyContinue | Select-Object -First 5 FullName`
- Read `CMakeLists.txt`
- Read `None`

</details>

The codebase already has classic DBC loading and a modern CSV path; I need one detail on the target client before finalizing the DB2 reader plan.

#### ❓ Asked: Modern DB2 target
- For MOD/.db2 reading, which client data should we target first? (This determines DB2 format/compression support.) _(options: Retail / latest CASC (WDC5+ compressed DB2), Legion–BfA era (WDC5, simpler than latest retail), Ship CSV fallback first, add binary DB2 reading in a follow-up)_

---

## 🧑 User

let's keep skybox rendered at all times

### 🤖 Assistant

Updating the plan so skyboxes always render, independent of the fog toggle.

<details><summary>4 tool call(s)</summary>

- Glob `**/*.md`
- Glob `**/*plan*`
- Read `C:/Users/donal/.cursor/plans/modern_fog_support_e439bca5.plan.md`
- Read `C:/Users/donal/.cursor/plans/modern_fog_lightdata_e53444a9.plan.md`

</details>

Incorporating always-on skybox rendering into the plan, separate from the fog toggle.

#### 📋 Plan: In-game fog preview

Make the Fog toolbar toggle drive accurate in-game fog preview from client light databases: classic uses the existing Light.dbc chain; modern reads Shadowlands-era DB2 tables (with CSV fallback). Skyboxes stay visible at all times in the 3D viewport—fog toggle only affects fog shading, not sky rendering.

# In-game fog preview (Classic DBC + Shadowlands DB2)

## Goal

When the user toggles **Fog** (`_draw_fog`), the viewport should show fog colors, distances, and modern extras (height fog, end-fog color, localized VFOG) as they appear in-game—sourced from client databases. **Skyboxes render at all times** in normal 3D view; the fog toggle must not gate sky/skybox visibility.

## Current state (what already exists)

| Layer | Classic (`modern_features=false`) | Modern (`modern_features=true`) |
|-------|-----------------------------------|-------------------------------- trying to read retail CSV |
| Light enumeration | [`gLightDB`](src/noggit/DBC.cpp) via [`Skies` ctor](src/noggit/Sky.cpp) | [`ModernLightTables`](src/noggit/ModernLightTables.cpp) from bundled [`src/db2/*.csv`](src/db doesn't read binary DB2 yet) |
| Param colors/fog | `LightIntBand.dbc` + `LightFloatBand.dbc` | `LightData.csv` keyframes → [`LightDataKeyframe`](src/noggit/ModernLightData.hpp) |
| Skybox | `LightSkybox.dbc` filename string | **Broken**: CSV loader stub; [`init_sky_param`](src/noggit/ModernLightTables.cpp) still calls WotLK `gLightSkyboxDB` |
| Fog GPU | [`LightingUniformBlock`](src/opengl/types.hpp) + `FogColor_FogOn.w` | + [`ModernFogUniformBlock`](src/noggit/rendering/WorldRender.cpp) when fog on |
| VFOG | N/A | [`load_volumetric_fogs_from_client`](src/noggit/VolumetricFog.cpp) from `_fogs.wdt` |

Fog toggle today only sets `renderParams.draw_fog` → [`updateLightingUniformBlock`](src/noggit/rendering/WorldRender.cpp) / `updateModernFogUniformBlock`. Sky rendering is separately gated by `_draw_sky` and `_draw_skybox` in [`MapView.h`](src/noggit/MapView.h).

Reference structures: [wowdev DBC](https://wowdev.wiki/DBC), [wowdev DB2](https://wowdev.wiki/DB2), [DB/Light](https://wowdev.wiki/DB/Light), [DB/LightData](https://wowdev.wiki/DB/LightData).

```mermaid
flowchart LR
  subgraph always [Always in 3D view]
    SkyDome[Skies gradient dome]
    SkyboxM2[Light skybox M2]
  end
  subgraph fogToggle [Fog toggle ON only]
    LegacyFog[Lighting UBO fog]
    ModernFog[ModernFog UBO]
    Horizon[WDL horizon tint]
    VFOG[VFOG localized fog]
  end
  LightDB[Light.dbc / Light.db2] --> Skies
  Skies --> always
  Skies --> fogToggle
```

---

## Design decision: skybox always on

**User requirement:** keep skybox rendered at all times.

Implementation in [`WorldRender::draw`](src/noggit/rendering/WorldRender.cpp) (~971–1027):

- Always run sky + skybox draw in 3D mode (when `_m2_program` exists), **independent of `_draw_fog`**.
- Pass `draw_skybox = true` into [`Skies::draw`](src/noggit/Sky.cpp) unconditionally for normal 3D renders (still skip for minimap / screenshot paths that already force `draw_sky=false`).
- Optionally keep `_draw_sky` as a manual override to hide the entire sky stack; do **not** add fog→sky coupling.
- WMO interior skybox path (global WMO) continues to take priority over outdoor skybox when present.

Fog toggle remains responsible only for:
- `FogColor_FogOn.w` (shader fog mix)
- Extended cull distance ([`draw_cull_distance_with_fog`](src/noggit/rendering/WorldRender.cpp))
- Horizon draw + fog color
- Modern fog UBO + VFOG debug/additive fog

---

## Classic path (`modern_features=false`)

Structures per [DB/Light](https://wowdev.wiki/DB/Light) (WotLK 3.3.5):

| File | Role | Already in [`DBC.h`](src/noggit/DBC.h) |
|------|------|--------|
| `Light.dbc` | Map zones, falloff radii, 8 param IDs | `LightDB` |
| `LightParams.dbc` | Skybox ref, glow, water alphas | `LightParamsDB` |
| `LightIntBand.dbc` | 18 color rows × time (incl. `SkyFogColor`) | `LightIntBandDB` |
| `LightFloatBand.dbc` | Fog distance, fog multiplier, cloud density | `LightFloatBandDB` |
| `LightSkybox.dbc` | Skybox model path + flags | `LightSkyboxDB` |

**Work items:**

1. **Verify classic fog preview end-to-end** with a WotLK client: confirm [`Skies::update_sky_colors`](src/noggit/Sky.cpp) blends sphere weights + WotLK zone CSV, and fog distances match wowdev (`FogEnd` stored ×36, divided in [`fog_distance_end()`](src/noggit/Sky.cpp)).
2. **Ensure modern CSV path does not contaminate classic**: in [`SkyParam` ctor](src/noggit/Sky.cpp), skip `ModernLightTables::init_sky_param` when `!modern_features` (already gated—verify no CSV reads leak).
3. **Fix coordinate conversion if preview zones are wrong**: apply wowdev world-coord remap when reading DBC positions (currently simple `/36` on raw DBC floats in [`Sky::Sky(DBCFile::Iterator)`](src/noggit/Sky.cpp)).

Classic fog preview = distance fog + fog color from bands + **always-on skybox** from `LightSkybox.dbc`.

---

## Modern path (`modern_features=true`, Shadowlands DB2)

Target: **Shadowlands-era DB2** (WDC5 compressed records in client CASC). Tables:

| DB2 | Maps to | Key fields |
|-----|---------|------------|
| `Light.db2` | [`ModernLightRecord`](src/noggit/ModernLightData.hpp) | ID, ContinentID, GameCoords, falloff, LightParamsID_0..7 |
| `LightParams.db2` | `ModernLightParamRecord` | HighlightSky, LightSkyboxID, Glow, water alphas, Flags |
| `LightData.db2` | `LightDataKeyframe` | Time, 18 color ints, FogEnd/Scaler/Density, FogHeight*, EndFogColor, SunFog*, coeffs |
| `LightSkybox.db2` | skybox path | Name (string), SkyboxFileDataID |
| `ZoneLight.db2` + `ZoneLightPoint.db2` | [`ZoneLight`](src/noggit/Sky.h) polygons | MapID, LightID, polygon points |

Official color row IDs: [DB/LightData enumerated strings](https://wowdev.wiki/DB/LightData) (rows 0–27; current code uses 18 legacy-mapped slots).

### Phase A — DB2 reader (new module)

Add [`DB2File.hpp/.cpp`](src/noggit/) (or `src/db2/DB2File.*`):

- Open `DBFilesClient/<Table>.db2` from CASC via existing [`ClientData`](src/noggit/DBCFile.h) pattern used by `DBCFile`.
- Support **WDC5** header parsing per [wowdev DB2](https://wowdev.wiki/DB2): field data section, ID map, common data, pallet, sections; decompress int fields using section `field_storage_info`.
- **Pragmatic v1 scope**: hardcode field layouts for the 6 light tables above (from Shadowlands build metadata / bundled CSV headers as ground truth), rather than a fully generic DB2Meta parser.
- Expose iterator API mirroring `DBCFile::Record` (`getUInt`, `getFloat`, `getString`).
- Fallback: if DB2 missing or parse fails → existing CSV loader in [`ModernLightTables::load_from_csv`](src/noggit/ModernLightTables.cpp).

### Phase B — Wire DB2 into ModernLightTables

Refactor [`ModernLightTables`](src/noggit/ModernLightTables.hpp):

```
ensure_loaded():
  if client has DB2 → load_from_db2()
  else → load_from_csv()   // src/db2 bundled defaults
```

- Implement **`load_from_db2()`** populating `_lights`, `_params`, `_zone_lights`, `_zone_light_points`.
- **Fix skybox loading**:
  - Parse `LightSkybox.db2` into id → {name, fileDataId, flags}.
  - Resolve model path: `Name` if present, else listfile lookup for `SkyboxFileDataID` (reuse project [`listfile.csv`](src/noggit/project/WowExportListfileDownload.hpp) infrastructure).
  - Store in map used by `init_sky_param`; remove dependency on WotLK `gLightSkyboxDB` when modern.
- **Fix SkyParam overwrite bug**: when modern + DB2/CSV param exists, **do not** let WotLK `gLightParamsDB` / int/float bands overwrite modern keyframes or skybox ([`SkyParam` ctor](src/noggit/Sky.cpp) lines 87–213 should early-return after modern init when `uses_modern_light_data`).

### Phase C — Modern fog extras (already partially done)

When fog toggle ON + modern:

- CPU: [`apply_light_data_fog`](src/noggit/Sky.cpp) / [`blend_light_data_fog`](src/noggit/Sky.cpp) from interpolated `LightDataKeyframe`.
- GPU: [`updateModernFogUniformBlock`](src/noggit/rendering/WorldRender.cpp) → shaders [`terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl) / m2 / wmo / liquid modern_fog branch.
- VFOG: already loaded in [`map_index.cpp`](src/noggit/map_index.cpp) when modern; tune intensity scaling if preview too weak/strong.

Modern fog preview = legacy distance fog **plus** FogDensity exponent, EndFogColor blend, height fog, localized VFOG volumes, **plus always-on skybox**.

---

## Files to change (primary)

- [`src/noggit/rendering/WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp) — always-on skybox draw; fog-only gating
- [`src/noggit/Sky.cpp`](src/noggit/Sky.cpp) — SkyParam modern/legacy separation; optional DBC coord fix
- [`src/noggit/ModernLightTables.cpp`](src/noggit/ModernLightTables.cpp) — DB2 loader + skybox table + CSV fallback
- **New** `src/noggit/DB2File.cpp` / `DB2File.hpp` — WDC5 reader for light tables
- [`src/noggit/DBC.cpp`](src/noggit/DBC.cpp) / [`CMakeLists.txt`](CMakeLists.txt) — register new sources
- [`src/noggit/ui/tools/LightEditor/LightEditor.cpp`](src/noggit/ui/tools/LightEditor/LightEditor.cpp) — ensure fog panel reflects active classic vs modern fields

---

## Testing checklist

- **Classic, fog OFF**: sky gradient + skybox still visible; terrain/objects unfogged.
- **Classic, fog ON**: same skybox; distance fog + horizon WDL tint match Elwynn/Northrend spot checks vs client.
- **Modern, fog OFF**: retail skybox (FileDataID path) visible; no height/VFOG fog contribution.
- **Modern, fog ON**: height fog + EndFogColor + VFOG zones visible; FogDensity affects falloff curve.
- **Toggle fog mid-session**: skybox never flickers off; only fog mix changes.
- **No client / CSV fallback**: bundled `src/db2` still loads; skybox resolves from `LightSkybox.csv` Name column.

---

## Risks / scope limits

- **WDC5 parser** is the largest piece; field layouts are table-specific. Start with Shadowlands layouts validated against existing [`src/db2/*.csv`](src/db2) exports.
- **Height fog / MainFogCoefficients** remain approximations in shaders; tune visually, not pixel-perfect.
- **Saving** edited fog back to DB2/DBC is out of scope; load + preview only.
- **Sun fog color / color grading BLP** deferred (not required for basic fog preview).


---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

<details><summary>1 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/989344.txt`

</details>

### 🤖 Assistant

The repo search found an existing DB2 reader — I'll check which formats it supports and update the plan accordingly.

<details><summary>10 tool call(s)</summary>

- Read `src/external/blizzard-database-library/include/readers/BlizzardTableReaderFactory.h`
- Read `src/external/blizzard-database-library/include/flags/TableFormatSignatures.h`
- Read `src/external/blizzard-database-library/include/readers/IBlizzardTableReader.h`
- Grep `blizzard-database|BlizzardDatabase` in `.`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\**\CMakeLists.txt" -Pattern "blizzard-database|BlizzardDatabase" -ErrorAction SilentlyContinue | ForEach-Object { "$($_.Path):$($_.LineN…`
- Grep `blizzard-database` in `.`
- Read `C:/Users/donal/.cursor/plans/in-game_fog_preview_405ba2ba.plan.md`
- StrReplace `C:/Users/donal/.cursor/plans/in-game_fog_preview_405ba2ba.plan.md`
- StrReplace `C:/Users/donal/.cursor/plans/in-game_fog_preview_405ba2ba.plan.md`
- StrReplace `C:/Users/donal/.cursor/plans/in-game_fog_preview_405ba2ba.plan.md`

</details>

The repo search turned up an existing DB2 reader in [`src/external/blizzard-database-library`](src/external/blizzard-database-library). It already handles **WDBC** (classic `.dbc`) and **WDC3** via `BlizzardTableReaderFactory` and `WDC3TableReader`, with a `RecordById()` API suitable for light tables.

Two caveats: the library isn’t wired into the noggit build yet, and it only declares WDBC/WDC3 signatures — Shadowlands retail uses **WDC5**, so we’ll either need to extend that library or confirm your SL light tables are readable as-is.

I’ve updated the plan to use this library instead of building a new `DB2File` from scratch, with CSV fallback unchanged.

---

## 🧑 User

In-game fog preview (Classic DBC + Shadowlands DB2)

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

Implementing the plan, starting with always-on skybox rendering and exploring the codebase in parallel.

<details><summary>42 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/*`
- Read `src/noggit/Sky.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-database-library" -Recurse -File | Select-Object -First 40 FullName`
- Read `src/noggit/ModernLightTables.hpp`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/external/blizzard-database-library/include/readers/wdc3/WDC3TableReader.h`
- Read `src/external/blizzard-database-library/src/readers/BlizzardTableReaderFactory.cpp`
- Grep `blizzard|external` in `CMakeLists.txt`
- Shell `dir "c:\Users\donal\Desktop\noggit-red-upstream\src\external" 2>$null; dir "c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-database-library" 2>$null`
- Read `CMakeLists.txt`
- Read `src/external/blizzard-database-library/include/structures/FileStructures.h`
- Read `src/external/blizzard-database-library/CMakeLists.txt`
- Read `src/external/blizzard-database-library/include/structures/Types.h`
- Grep `blizzard-archive|add_subdirectory|TARGET_SOURCES` in `CMakeLists.txt`
- Read `CMakeLists.txt`
- Read `src/external/blizzard-database-library/test/TestConsole.cpp`
- Read `CMakeLists.txt`
- Glob `**/*`
- Grep `BlizzardTableReaderFactory|WDC3TableReader|BlizzardDatabaseLib` in `src`
- Read `src/external/blizzard-database-library/src/readers/wdc3/WDC3TableReader.cpp`
- Read `src/external/blizzard-database-library/include/readers/wdc3/WDC3RecordReader.h`
- Glob `**/*`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\dist" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 30 FullName; Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src…`
- Read `src/noggit/DBCFile.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-database-library" -Recurse | Select-Object FullName | Select-Object -First 50`
- Grep `VersionDefinition|load_from_db2|Light\.db2` in `src`
- Read `src/external/blizzard-database-library/README.md`
- Glob `**/*.cpp`
- Read `src/external/blizzard-database-library/src/readers/wdbc/WDBCTableReader.cpp`
- Grep `WoWDBDefs|VersionDefinition|definitions` in `src/external/blizzard-database-library`
- Grep `listfile|FileDataID|file_data_id` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\**\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\**\*.hpp" -Pattern "listfile|Listfile|FileData" -ErrorAction SilentlyConti…`
- Read `src/external/blizzard-database-library/include/stream/StreamReader.h`
- Read `src/external/blizzard-database-library/src/readers/wdc3/WDC3RecordReader.cpp`
- Read `src/external/blizzard-database-library/src/readers/wdbc/WDBCTableReader.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `ModernLight` in `CMakeLists.txt`
- Read `src/external/blizzard-database-library/include/stream/StreamReader.h`
- Glob `**/Listfile.hpp`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`

</details>

Implementing changes: starting with WorldRender and SkyParam, then adding the DB2 loader.

<details><summary>12 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/external/blizzard-database-library/include/flags/TableFormatSignatures.h`
- StrReplace `src/external/blizzard-database-library/src/readers/BlizzardTableReaderFactory.cpp`
- StrReplace `src/external/blizzard-database-library/src/readers/wdc3/WDC3TableReader.cpp`
- StrReplace `src/noggit/ModernLightData.hpp`
- Write `src/noggit/ModernLightDb2Loader.hpp`
- StrReplace `src/noggit/ModernLightTables.hpp`
- StrReplace `src/noggit/ModernLightTables.hpp`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`

</details>

Creating the DB2 loader implementation.

<details><summary>1 tool call(s)</summary>

- Write `src/noggit/ModernLightDb2Loader.cpp`

</details>

---

## 🧑 User

<user_query>Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

for the csv fallback, let's have the location it looks for be in dbfilesclient in the project directory

### 🤖 Assistant

Updating the CSV fallback path to the project's `DBFilesClient` directory. Checking how project paths are resolved today.

<details><summary>18 tool call(s)</summary>

- Read `src/noggit/ModernLightTables.cpp`
- Grep `DBFilesClient|ApplicationNoggitDefinitionsPath|ProjectPath` in `src/noggit`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/ModernLightTables.hpp`
- Read `src/noggit/project/CurrentProject.hpp`
- Grep `DBFilesClient` in `src/noggit`
- Glob `**/ModernLightDb2Loader.*`
- Shell `Test-Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ModernLightDb2Loader.cpp"; Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\DBCFile.cpp" -Pattern "DBFilesCli…`
- Read `src/noggit/DBCFile.cpp`
- Read `src/noggit/project/ApplicationProject.h`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Grep `try_load_from_db2|clear_tables|find_skybox|_skyboxes` in `src/noggit`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Read `src/noggit/ModernLightTables.hpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `CurrentProject::get|_app_project|ProjectPath` in `src/noggit`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "CurrentProject::get" | Select-Object -First 10 | ForEach-Object { "$($_.Filename):$($_.LineNumber)" }`

</details>

Updating CSV fallback to use the project's `DBFilesClient` folder and finishing the remaining `ModernLightTables` wiring.

<details><summary>12 tool call(s)</summary>

- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/ModernLightData.hpp`
- Read `src/noggit/ModernLightData.hpp`

</details>

CSV fallback now reads from the **project’s `DBFilesClient` folder** instead of `noggit-definitions/db2/`.

When client DB2 loading fails, `ModernLightTables` looks for exported CSVs here:

```
<your-project>/DBFilesClient/Light.csv
<your-project>/DBFilesClient/LightData.csv
<your-project>/DBFilesClient/LightParams.csv
<your-project>/DBFilesClient/LightSkybox.csv
<your-project>/DBFilesClient/ZoneLight.csv
<your-project>/DBFilesClient/ZoneLightPoint.csv
```

If a file is missing, it logs an error pointing at that path. You can copy the reference exports from `src/db2/` into your project’s `DBFilesClient/` folder.

Load order is unchanged: **client DB2 first**, then **project CSV fallback**. Skybox resolution uses `LightSkybox.csv` / DB2 plus listfile `FileDataID` lookup when the name column is empty.

---

## 🧑 User

let's go ahead and build

<details><summary>3 tool call(s)</summary>

- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\build" -ErrorAction SilentlyContinue | Select-Object Name -First 10; if (Test-Path "c:\Users\donal\Desktop\noggit-red-upstream\build\CMakeCach…`
- Shell `dir "c:\Users\donal\Desktop\noggit-red-upstream\build" 2>$null; dir "c:\Users\donal\Desktop\noggit-red-upstream" | Select-Object Name`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1`

</details>

---

## 🧑 User

let's go ahead and build

### 🤖 Assistant

Fixing the missing `#include <string>` in `ModernLightData.hpp`, then rebuilding.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/noggit/ModernLightData.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\*.txt" -Pattern "error C" 2>$null; cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --targ…`

</details>

Inspecting the namespace mismatch causing the build error.

<details><summary>3 tool call(s)</summary>

- Read `src/noggit/ModernLightDb2Loader.hpp`
- Read `src/noggit/ModernLightTables.hpp`
- Read `src/noggit/ModernLightTables.cpp`

</details>

The nested `class ModernLightTables` declaration is shadowing the global class. Checking the loader implementation and fixing the references.

<details><summary>1 tool call(s)</summary>

- Read `src/noggit/ModernLightDb2Loader.cpp`

</details>

Fixing the namespace shadowing: `class ModernLightTables` inside `Noggit::ModernLightDb2` was declaring a nested type instead of referencing the global class.

<details><summary>4 tool call(s)</summary>

- StrReplace `src/noggit/ModernLightTables.hpp`
- StrReplace `src/noggit/ModernLightDb2Loader.hpp`
- StrReplace `src/noggit/ModernLightDb2Loader.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|noggit.vcxproj ->|Build succeeded|FAILED"`

</details>

The forward declaration must come before the namespace block; using `::ModernLightTables` there was invalid because the class isn't defined yet.

<details><summary>4 tool call(s)</summary>

- Read `src/noggit/ModernLightTables.hpp`
- StrReplace `src/noggit/ModernLightTables.hpp`
- StrReplace `src/noggit/ModernLightDb2Loader.hpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|noggit.vcxproj ->|Build succeeded|FAILED"`

</details>

Build succeeded. Updating task status.

Build completed successfully.

Two compile issues were fixed along the way:

1. **`ModernLightData.hpp`** — added `#include <string>` for `ModernLightSkyboxRecord::name`
2. **Namespace shadowing** — `class ModernLightTables&` inside `Noggit::ModernLightDb2` was declaring a nested type instead of referencing the global class. Fixed with a global forward declaration and `ModernLightTables&` (no `class` keyword in the namespace block).

Binary output:

`C:\Users\donal\Desktop\noggit-red-upstream\build\bin\RelWithDebInfo\noggit.exe`

For runtime testing:
- **Classic mode** (`modern_features=false`): fog from `Light.dbc`; skyboxes always render regardless of fog toggle
- **Modern mode** (`modern_features=true`): loads from client CASC DB2 first; falls back to `<project>/DBFilesClient/*.csv` if DB2 isn't available

If you want CSV fallback, place exports like `Light.csv`, `LightData.csv`, `LightParams.csv`, etc. in your project's `DBFilesClient/` folder.

---

## 🧑 User

@build/bin/RelWithDebInfo/noggit.log

<details><summary>1 tool call(s)</summary>

- Read `build/bin/RelWithDebInfo/noggit.log`

</details>

### 🤖 Assistant

Crash during DB2 load: `ClientFile` throws when a table is missing. Inspecting how other code handles that and fixing the loader to fall back gracefully.

<details><summary>21 tool call(s)</summary>

- Read `src/external/blizzard-archive-library/src/ClientFile.cpp`
- Grep `ClientFile\(` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Read `src/external/blizzard-archive-library/include/ClientFile.hpp`
- Grep `NEW_FILE_T|ClientFile` in `src`
- Grep `ClientFile` in `.`
- Grep `FileReadFailedError|readFile` in `.`
- Grep `ClientFile` in `.`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`
- Grep `readFile|exists\(` in `src/noggit`
- Glob `**/IMemStream*`
- Glob `**/StreamReader*`
- Glob `**/*`
- Read `src/external/blizzard-database-library/include/stream/StreamReader.h`
- Read `src/external/blizzard-database-library/include/stream/IMemStream.h`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Grep `bool ClientData::exists` in `src/external/blizzard-archive-library`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`

</details>

Crash is from `ClientFile` throwing when DB2 tables are missing. Updating the loader to check existence first and fall back to CSV.

<details><summary>11 tool call(s)</summary>

- StrReplace `src/noggit/ModernLightDb2Loader.cpp`
- StrReplace `src/noggit/ModernLightDb2Loader.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|noggit.vcxproj ->|Build succeeded|FAILED"`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- StrReplace `src/noggit/ModernLightDb2Loader.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|noggit.vcxproj ->|Build succeeded|FAILED"`

</details>

The log shows a crash on map load during OpenGL init:

**Crash chain:**
```
MapView::initializeGL
  → WorldRender::upload
    → Skies::Skies (modern_features=true)
      → ModernLightTables::ensure_loaded
        → ModernLightDb2::try_load_into
          → open_db2_table
            → ClientFile::ClientFile  ← throws FileReadFailedError
```

**Cause:** `open_db2_table` used `ClientFile(path, client_data)`, which throws when `Light.db2` (or other DB2 tables) aren't in the client archive — e.g. WotLK MPQ with `modern_features` enabled, or a CASC client missing those files.

**Fix applied:**
1. Check `client_data->exists()` before reading; use `readFile()` instead of the throwing `ClientFile` constructor
2. Wrap `try_load_from_db2()` in try/catch so any DB2 failure falls back to CSV instead of crashing

Rebuilt successfully. On next launch it should either load DB2 from a Shadowlands+ client, or log a CSV fallback message and continue — as long as you have exports in `<project>/DBFilesClient/` (or the core tables exist in the client).

If it still fails after relaunch, check the log for lines like:
- `ModernLightDb2: core tables missing or unreadable; using CSV fallback.`
- `ModernLightTables: missing .../DBFilesClient/Light.csv`

Those would mean you need CSV exports in the project's `DBFilesClient/` folder.

---

## 🧑 User

there is no sky but i know that there is one for this map

### 🤖 Assistant

Investigating why the skybox isn't rendering — tracing sky loading and the render path for this map.

<details><summary>41 tool call(s)</summary>

- Grep `draw_sky|drawSky|Skies::draw|render.*sky` in `.`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`
- Grep `_skies|draw_sky|draw_fog|Skies::` in `src/noggit/rendering/WorldRender.cpp`
- Grep `init_sky_param|SkyParam|skybox` in `src/noggit`
- Read `build/bin/RelWithDebInfo/noggit.log`
- Shell `rg -n "draw_sky|_skies|Skies::|skybox|draw_fog" "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" | head -60`
- Shell `rg -n "init_sky_param|SkyParam|skybox|Sky::" "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/Sky.cpp" | head -80`
- Shell `rg -n "init_sky_param|find_skybox|LightSkybox" "c\" --glob "*ModernLight*" 2>$null; rg -n "ModernLight|skybox|No global" "c:/Users/donal/Desktop/noggit-red-upstream/build/bin/RelWithDebInfo/noggit.log…`
- Grep `draw_sky|_skies|skybox|draw_fog` in `src/noggit/rendering/WorldRender.cpp`
- Grep `SkyParam|init_sky_param|skybox|draw\(` in `src/noggit/Sky.cpp`
- Grep `init_sky_param|find_skybox|skybox` in `src/noggit/ModernLightTables.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "draw_sky|_skies|skybox|draw_fog" | Select-Object -First 40`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "SkyParam|init_sky_param|skybox|void Skies::draw" | Select-Object -First 50`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\RelWithDebInfo\noggit.log" -Pattern "ModernLight|skybox|No global|Light\.csv|CSV" | Select-Object -First 30`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ModernLightData.hpp`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/Sky.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\RelWithDebInfo\noggit.log" -Pattern "ModernLight|No global|LightParams|skybox|missing|could not open" | Select-Object -First 4…`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Pattern "draw_sky" -Recurse | Select-Object -First 30`
- Read `src/noggit/Sky.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Filter "*.cpp" -Recurse | Select-String -Pattern "draw_sky" | Select-Object -First 25`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ModernLightTables.hpp`
- Read `src/noggit/MapView.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Filter "*.hpp" -Recurse | Select-String -Pattern "draw_skybox" | Select-Object -First 20`
- Read `src/noggit/Sky.h`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" | Select-String -Pattern "loadZoneLights" | Select-Object -First 10`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/DBC.h`
- Read `src/noggit/DBC.h`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Filter "MapView.h" -Recurse | ForEach-Object { Select-String -Path $_.FullName -Pattern "_draw_sky" }`

</details>

Identifying the issue: with `modern_features` enabled, empty or partial modern light tables block the classic `Light.dbc` fallback, leaving sky colors black and no skybox. Fixing the dual-path logic.

<details><summary>9 tool call(s)</summary>

- StrReplace `src/noggit/ModernLightTables.hpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/ModernLightTables.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|noggit.vcxproj ->|Build succeeded|FAILED"`

</details>

The black sky was caused by a bug in the modern/classic light dual-path logic.

**What went wrong**

With `modern_features` enabled, the code tried to load lights from DB2/CSV first. When that data was missing or incomplete (common with a WotLK client and no project CSVs), it still blocked the classic `Light.dbc` path:

1. **No skies loaded** — empty modern tables meant zero `Light` records for the map, so nothing was drawn.
2. **Black sky colors** — if a `LightParams` row existed without `LightData` keyframes, `SkyParam` skipped DBC color bands and returned all-black colors.
3. **No skybox model** — modern skybox resolution failed without falling back to `LightSkybox.dbc`.

**Fixes applied**

- Fall back to classic `Light.dbc` when modern tables have no usable `LightData` keyframes.
- Only skip DBC initialization when modern data actually has keyframes or a loaded skybox.
- Fall back to `LightSkybox.dbc` when the modern skybox path can't resolve a model path.
- Zone lights also use the classic path when modern tables aren't usable.

Rebuild is done — relaunch and reload the map. You should see the sky gradient and skybox again.

**Also check in the View menu:**
- **Draw Sky** — must be on (default: on)
- **Draw Skybox** — must be on for the 3D skybox model (default: on)

If you're intentionally using modern fog with a Shadowlands+ client, place CSV exports in `<project>/DBFilesClient/` for fallback when DB2 isn't available.

---

## 🧑 User

2 things:
everything is white
models no longer properly render transparent textures.

### 🤖 Assistant

Investigating the white washout and broken model transparency — likely tied to sky/lighting state or GL blend settings left over from sky rendering.

<details><summary>27 tool call(s)</summary>

- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`
- Shell `git diff "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" | Select-Object -First 120`
- Shell `git diff "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/Sky.cpp" | Select-Object -First 150`
- Shell `git diff "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" | Select-String -Pattern "draw_sky|draw_fog|skybox|GL_BLEND" -Context 2,2`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "update_color_buffer|SkyColor::" | Select-Object -First 20`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\ModelRender.cpp" -Pattern "GL_BLEND|blend" | Select-Object -First 30`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\terrain_frag.glsl" -Pattern "modern_fog|mf_meta|FogColor" | Select-Object -First 25`
- Read `src/noggit/Sky.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "curr_sky_param" | Select-Object -First 20`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/Sky.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "skycolors|highlight" | Select-Object -First 20`

</details>

Checking whether the Light.dbc coordinate transform broke global light detection — that would explain the white sky and broken lighting.

<details><summary>2 tool call(s)</summary>

- Shell `git show HEAD:src/noggit/Sky.cpp | Select-String -Pattern "Sky::Sky\(DBCFile" -Context 0,15`
- Read `src/noggit/Sky.cpp`

</details>

Reverting the incorrect Light.dbc coordinate transform — it moved global lights off `(0,0,0)`, breaking default sky lookup and forcing white fallback colors. Restoring GL blend state after sky rendering.

<details><summary>6 tool call(s)</summary>

- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|noggit.vcxproj ->|Build succeeded|FAILED"`

</details>

Both issues traced back to the same root cause, plus a GL state leak.

**1. Everything white**

The Light.dbc coordinate “fix” was wrong for WotLK. It applied the retail DB2 axis swap to classic DBC positions:

```cpp
// This moved global lights from (0,0,0) to ~(17066, 17066, 0)
pos = glm::vec3(17066.666f - raw_z/36, 17066.666f - raw_x/36, raw_y/36);
```

That broke global light lookup (`findSkyWeights` searches for a sky at `(0,0,0)`). With no default light found, `update_sky_colors` fell back to **pure white** `(1,1,1)` for all sky/light colors — white sky, washed-out lighting, white fog on foliage.

**Fix:** Reverted classic `Light.dbc` reading to the original `/ 36` scaling. Also made `findSkyWeights` recognize the `sky.global` flag (for the light-id-1 fallback).

**2. Broken transparent textures**

Skybox rendering calls `gl.disable(GL_BLEND)` and never re-enables it. Model foliage uses alpha-key (discard), but other alpha-blended passes need blend enabled. Stale GL state after sky draw caused the blocky white quads on trees.

**Fix:** Re-enable `GL_BLEND` immediately after sky drawing in `WorldRender`.

Rebuild is done — relaunch and reload the map. You should get normal sky colors, proper lighting, and correct foliage transparency again.

---

## 🧑 User

when fog is on, the water becomes the color of the fog 
model transparent textures are still not fixed.

### 🤖 Assistant

Investigating water fog shading and model transparency — tracing the liquid and M2 render paths.

<details><summary>15 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_vert.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Shell `git show HEAD:src/noggit/rendering/glsl/liquid_frag.glsl | Select-String -Pattern "FogColor|fogParams|start" -Context 1,3`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `M2RenderState` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Shell `git show HEAD:src/noggit/rendering/ModelRender.cpp | Select-String -Pattern "blend_mode|model_render_state.blend" -Context 0,2 | Select-Object -First 25`
- Shell `git diff "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/ModelRender.cpp" | Select-String -Pattern "shadow_depth|blend_mode|prepareDraw" -Context 2,4 | Select-Object -First 60`

</details>

Found two bugs: the liquid fog shader uses a wrong fog-start formula, and a shadow-pass refactor broke `blend_mode` uniform updates for transparent models.

<details><summary>3 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|noggit.vcxproj ->|Build succeeded|FAILED"`

</details>

Two separate bugs caused both issues:

**1. Water turning fog-colored**

The liquid shader had a bad fog start calculation:

```glsl
// Wrong — multiplied fog start × fog end (e.g. 500 × 5000 = 2.5M)
float start = AmbientColor_FogEnd.w * DiffuseColor_FogStart.w;
```

That pushed fog to nearly 100% on water at normal viewing distances. Fixed to match terrain/M2:

```glsl
float start = DiffuseColor_FogStart.w;
```

**2. Broken transparent model textures (tree foliage)**

The shadow depth pass refactor split `prepareDraw()` into two blocks: one updated GL blend state, the other updated the `blend_mode` shader uniform. The first block set `model_render_state.blend` before the second ran, so **`blend_mode` never updated** and stayed at `0` (opaque).

Foliage uses alpha-key (`blend_mode = 1`) to discard transparent texels. With `blend_mode` stuck at 0, nothing was discarded — you got solid dark rectangles around the leaves.

Fixed by always updating the uniform when blend mode changes, while only touching GL blend state outside the shadow pass.

Rebuild is done — relaunch and test with fog on. Water should keep its normal color at distance, and tree/canopy transparency should look correct again.
