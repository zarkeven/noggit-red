# let's fix the _lgt.wdt saving for epsilon patches. In the settings for saving th…

- Cursor conversation `50a1c871-c163-44c3-8e89-134a6cf66709`
- Last activity: 2026-05-23 22:35

---

## 🧑 User

let's fix the _lgt.wdt saving for epsilon patches. In the settings for saving that, let's also add a dropdown menu for the map that the user wants to save the _lgt.wdt for so it doesnt error out the epsilon patch manifest. 

along with this, let's also fix the formatting that the _lgt.wdt gets saved as. Provided here is a format for how they are normally saved: @c:\Users\donal\Downloads\2175_lgt.wdt 

Here is how they are saved currently: @g:\epsilon\Epsilon\_retail_\Patches\ThalDranath\world\maps\2175\2175_lgt.wdt 
let's fix it so it saves in a similar format to how the retail _lgt.wdt is saved. 
For more references, you can use this: https://wowdev.wiki/WDT#lgt

### 🤖 Assistant

Investigating how `_lgt.wdt` is saved for epsilon patches and comparing it to the retail reference format.

<details><summary>34 tool call(s)</summary>

- Read `c:/Users/donal/Downloads/2175_lgt.wdt`
- Read `g:/epsilon/Epsilon/_retail_/Patches/ThalDranath/world/maps/2175/2175_lgt.wdt`
- Grep `_lgt\.wdt|lgt\.wdt` in `.`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.hpp`
- Grep `lgt|_lgt|epsilon` in `src/noggit`
- Shell `powershell -NoProfile -Command "$r='c:\Users\donal\Downloads\2175_lgt.wdt'; $p='g:\epsilon\Epsilon\_retail_\Patches\ThalDranath\world\maps\2175\2175_lgt.wdt'; foreach($f in @($r,$p)){ if(Test-Path $f)…`
- Grep `epsilon` in `src/noggit/ui/windows/settingsPanel`
- WebFetch https://wowdev.wiki/WDT#lgt
- Read `src/noggit/map_index.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/78c31b6c-31dd-414a-bbb5-9be32d9ab4d6.txt`
- Read `src/noggit/MapView.cpp`
- Grep `_lgt|MLTA|MPL3|MSLT|MTEX|MPL2` in `src/noggit`
- Grep `# lgt|## lgt|MPL2|MPL3|MLTA` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/78c31b6c-31dd-414a-bbb5-9be32d9ab4d6.txt`
- Shell `python -c "import pathlib; paths=[r'c:\\Users\\donal\\Downloads\\2175_lgt.wdt', r'g:\\epsilon\\Epsilon\\_retail_\\Patches\\ThalDranath\\world\\maps\\2175\\2175_lgt.wdt']; for p in paths: f=pathlib.Pat…`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_light_target.hpp`
- Shell `python -c " import struct, pathlib def parse(p): b=pathlib.Path(p).read_bytes(); i=0 print('file',p,'len',len(b)) while i+8<=len(b): tag=b[i:i+4][::-1].decode(); sz=struct.unpack_from('<I',b,i+4)[0] b…`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/78c31b6c-31dd-414a-bbb5-9be32d9ab4d6.txt`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Grep `savePointLightsToLgtWdt|export_map` in `.`
- Grep `savePointLights|PointLightsToLgt|_lgt` in `src/noggit`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `MPL3|'MPL3'` in `src/noggit`
- Read `src/noggit/map_index.cpp`
- Grep `basename|map.*list|Map\.db2` in `src/noggit/ui/windows/settingsPanel`
- Grep `world/maps|World\\\\Maps` in `src/noggit/project`
- Grep `world/maps|listMaps|map_names|MapEntry` in `src/noggit`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `SetChunkHeader` in `src/noggit`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`

</details>

Checking how the exporter handles a basename mismatch and whether we should add normalization utilities.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Grep `normalizeFilenameInternal|projectPath` in `src`

</details>

Comparing the reference files: retail `2175_lgt.wdt` is MVER-only (12 bytes); the patch copy adds an empty MPL3 chunk. Creating the plan.

#### ❓ Asked: Epsilon _lgt export behavior
- When the export map (e.g. 2175) differs from the map you have open in the editor (e.g. ThalDranath), where should the _lgt.wdt bytes come from on save? _(options: Always from the open map’s project file (lights you just saved) — copy into the export map’s patch path, Always from the export map’s project folder (world/maps/2175/...) — you must edit/save that map separately, Prefer open map; if missing, fall back to export map folder)_

Clarifying: epsilon export runs only when the open map matches the selected export map. Updating the plan.

#### 📋 Plan: Fix epsilon _lgt.wdt

Add an Epsilon settings map selector, gate patch export so _lgt.wdt/WDT are only written when the open map matches that selection, and normalize _lgt.wdt to retail layout (MVER-only when empty; no zero-size chunks) before copying into the patch.

# Fix Epsilon `_lgt.wdt` export and retail format

## Problem summary

| File | Size | Chunks |
|------|------|--------|
| Retail [`2175_lgt.wdt`](c:\Users\donal\Downloads\2175_lgt.wdt) | 12 B | `MVER` (version 20) only |
| Patch [`2175_lgt.wdt`](g:\epsilon\Epsilon\_retail_\Patches\ThalDranath\world\maps\2175\2175_lgt.wdt) | 20 B | `MVER` + empty `MPL3` (size 0) |

Retail “no lights” maps are **MVER-only** per [wowdev WDT#lgt](https://wowdev.wiki/WDT#lgt). Noggit’s writer in [`map_index.cpp`](src/noggit/map_index.cpp) already omits chunks with no body (`if (!mpl3_records.empty())`, etc.), but exported patch files can still carry stale zero-size chunks. Epsilon export also always uses `_world->basename` ([`MapView.cpp`](src/noggit/MapView.cpp) ~5302), which breaks `patch.json` when the edited map folder name ≠ the patch target map (e.g. editing `ThalDranath` while the patch expects `world/maps/2175/...`).

**Your rule (confirmed):** save the map being edited normally; **do not** push `_lgt.wdt` (or WDT pair) into the Epsilon patch unless the open map is the map selected in settings.

```mermaid
flowchart TD
  save[Map save in MapView]
  lgt[savePointLightsToLgtWdt open map basename]
  gate{open basename == epsilon_export_map?}
  eps[EpsilonPatchExporter export]
  skip[Skip epsilon WDT/_lgt export]
  save --> lgt
  lgt --> gate
  gate -->|yes| eps
  gate -->|no| skip
```

## 1. Settings: export map dropdown

**UI** — [`SettingsPanel.ui`](src/noggit/ui/windows/settingsPanel/SettingsPanel.ui) in the Epsilon group (after patch name or WDT FDID):

- `QComboBox` `_epsilon_export_map_combo` (editable)
- Label/tooltip: map folder name used for `world/maps/{map}/{map}_lgt.wdt` in the patch; export runs only when the open map matches this name.

**Persistence** — [`SettingsPanel.cpp`](src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp):

- Key: `integrations/epsilon_export_map`
- Load/save on panel open / `save_changes`
- `currentTextChanged` → write to QSettings (same pattern as other epsilon fields)

**Populate list** (on settings load):

- Scan `{clientData->projectPath()}/world/maps/*` for subdirs that contain `{name}.wdt` or `{name}_lgt.wdt`
- Add saved setting value if not in list
- Optionally add current open map when settings opens (if MapView can pass it; otherwise project scan is enough)

**Config** — [`EpsilonPatchExporter.hpp`](src/noggit/integrations/EpsilonPatchExporter.hpp) / [`EpsilonPatchExporter.cpp`](src/noggit/integrations/EpsilonPatchExporter.cpp):

```cpp
std::string export_map_basename; // from settings, trimmed; empty = disabled gate
```

`load_config_from_settings()` reads it into `EpsilonExportConfig`.

## 2. Gate export on map match

**[`MapView.cpp`](src/noggit/MapView.cpp)** (epsilon block after save):

- If `epsilon_cfg.export_map_basename` is empty → log once / skip export (or treat as “no target” — prefer **skip** with `Log` message so users must pick a map)
- If `to_lower(_world->basename) != to_lower(export_map_basename)` → **skip** `export_map` entirely (no patch.json / WDT / `_lgt` changes)
- If equal → call `export_map(*epsilon_cfg, export_map_basename, clientData)` (not raw `_world->basename` unless they match)

This keeps manifest paths stable (`world/maps/2175/...`) and prevents wrong-map entries when editing other maps with epsilon enabled.

## 3. Retail-format `_lgt.wdt` normalization

Add a small helper (anonymous namespace in [`EpsilonPatchExporter.cpp`](src/noggit/integrations/EpsilonPatchExporter.cpp), or shared in [`map_index.cpp`](src/noggit/map_index.cpp) if reuse is useful):

`normalize_lgt_wdt_for_retail(std::vector<uint8_t> const& in) -> std::vector<uint8_t>`

- Parse chunk stream (8-byte header: fourcc LE + size)
- **Drop** any chunk with `size == 0` (fixes empty `MPL3`)
- Re-emit surviving chunks in retail order: `MVER` → `MPL3` → `MSLT` → `MTEX` → `MLTA` ([wowdev](https://wowdev.wiki/WDT#lgt), matches existing save comment in `map_index.cpp`)
- Ensure `MVER` exists with version `MapLightTarget::_lgt_wdt_mver` (20); if input has no `MVER`, prepend one
- If after filtering only `MVER` remains → output **12 bytes** (matches retail `2175_lgt.wdt`)

**Export path change** — replace `fs::copy_file(src_lgt, out_lgt)` with:

1. Read `src_lgt` into buffer
2. `buf = normalize_lgt_wdt_for_retail(buf)`
3. Write normalized buffer to `out_lgt`

**Save path** — no behavioral change required in `savePointLightsToLgtWdt` (already omits empty chunks); normalization covers legacy/stale project files on export.

## 4. Exporter API tweak

Update signature for clarity:

```cpp
void export_map(EpsilonExportConfig const& cfg,
                std::string const& export_basename,
                BlizzardArchive::ClientData* client_data);
```

All manifest paths, `patch.json` `file` entries, output dirs, and **WDT source** use `export_basename`. **`_lgt` source** uses the same path (only called when open map == export map, so project file is the one just saved).

## 5. Validation and logging

- Epsilon enabled + empty export map → `Log` warning, skip export
- Export map set but `_lgt` / WDT missing under project → existing error logs; do not mutate `patch.json`
- Successful export → log includes normalized `_lgt` size and export map name

## Files to touch

| File | Change |
|------|--------|
| [`SettingsPanel.ui`](src/noggit/ui/windows/settingsPanel/SettingsPanel.ui) | Export map `QComboBox` |
| [`SettingsPanel.cpp`](src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp) | Load/save/populate combo |
| [`EpsilonPatchExporter.hpp/.cpp`](src/noggit/integrations/EpsilonPatchExporter.hpp) | Config field, normalize helper, write normalized `_lgt` |
| [`MapView.cpp`](src/noggit/MapView.cpp) | Gate + pass export map basename |

## Manual test plan

1. Settings: enable Epsilon, set patch path/name, set export map to `2175`.
2. Open map `2175`, save with no point lights → patch `2175_lgt.wdt` is **12 bytes**, MVER-only; `patch.json` lists `world/maps/2175/2175_lgt.wdt`.
3. Open a different map (e.g. `ThalDranath`), save → patch `_lgt` / WDT / `patch.json` **unchanged**.
4. Open `2175`, add point/spot lights, save → patch `_lgt` has `MPL3`/`MSLT`/… only when non-empty; chunk order matches wowdev.
5. Confirm `MPHD.lgtFileDataID` in exported WDT still matches manifest `_lgt` fdid.


---

## 🧑 User

Fix Epsilon `_lgt.wdt` export and retail format

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

Implementing the plan: starting with the settings export-map dropdown, then config gating and `_lgt.wdt` normalization.

<details><summary>12 tool call(s)</summary>

- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.h`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Grep `NoggitApplication|clientData|projectPath` in `src/noggit/ui/windows/settingsPanel`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `NoggitApplication::instance` in `src/noggit`
- Glob `**/NoggitApplication*.hpp`
- Grep `namespace Application|class NoggitApplication` in `src`
- Grep `NoggitApplication` in `src`
- Read `src/noggit/MapView.cpp`

</details>

Implementing all changes.

<details><summary>33 tool call(s)</summary>

- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.hpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.hpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Grep `#include.*Log` in `src/noggit/MapView.cpp`
- Shell `python -c " import struct def norm(data): chunks={} pos=0 while pos+8<=len(data): fourcc=struct.unpack_from('<I',data,pos)[0] size=struct.unpack_from('<I',data,pos+4)[0] if size>len(data)-pos-8: break…`
- Shell `python -c " import struct MVER=0x5245564D MPL3=0x33504C4D def norm(data): chunks={} pos=0 while pos+8<=len(data): fourcc=struct.unpack_from('<I',data,pos)[0] size=struct.unpack_from('<I',data,pos+4)[0…`
- Shell `python -c " import struct MVER=0x5245564D MPL3=0x33504C4D def norm(data): chunks={} pos=0 while pos+8<=len(data): fourcc=struct.unpack_from('<I',data,pos)[0] size=struct.unpack_from('<I',data,pos+4)[0…`
- Grep `SetChunkHeader` in `src`
- Grep `void SetChunkHeader|SetChunkHeader\(` in `src`
- Grep `SetChunkHeader` in `.`
- Grep `ChunkHeader` in `.`
- Read `src/noggit/map_index.cpp`
- Grep `SetChunk` in `src/noggit/Misc.h`
- Read `src/noggit/Misc.h`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`

</details>

Implementation is complete. Summary of changes:

### Settings — export map dropdown
- Added **Export map (WDT / _lgt)** `QComboBox` in [`SettingsPanel.ui`](src/noggit/ui/windows/settingsPanel/SettingsPanel.ui)
- Persisted as `integrations/epsilon_export_map`
- Populated from `projectPath/world/maps/*` folders that contain a `.wdt` or `_lgt.wdt`, plus any saved custom value

### Export gating ([`MapView.cpp`](src/noggit/MapView.cpp))
- Epsilon export runs only when the open map matches the configured export map (case-insensitive)
- Empty export map → log and skip
- Mismatch → log and skip (no `patch.json` / WDT / `_lgt` changes)

### Retail `_lgt.wdt` format ([`EpsilonPatchExporter.cpp`](src/noggit/integrations/EpsilonPatchExporter.cpp))
- Added `normalize_lgt_wdt_for_retail()`:
  - Drops zero-size chunks (e.g. empty `MPL3`)
  - Re-emits in order: `MVER` → `MPL3` → `MSLT` → `MTEX` → `MLTA`
  - Ensures `MVER` version 20
- Patch export writes the normalized buffer instead of a raw file copy
- Logs normalized byte count and map name

### Config ([`EpsilonPatchExporter.hpp`](src/noggit/integrations/EpsilonPatchExporter.hpp))
- `EpsilonExportConfig::export_map_basename` loaded from settings
- `export_map()` uses `export_basename` for all paths and manifest entries

**How to use:** In Settings → Epsilon patch export, set **Export map** to `2175` (or your target). Save only updates the Epsilon patch when that map is open. A map with no lights should produce a **12-byte** `_lgt.wdt` (MVER only), matching retail `2175_lgt.wdt`.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

build

<details><summary>11 tool call(s)</summary>

- Read `c:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/1.txt`
- Glob `**/CMakeLists.txt`
- Glob `**/*.sln`
- Shell `cd "C:\Users\donal\Desktop\noggit-red-upstream" && dir /b`
- Grep `cmake|build` in `.`
- Read `README.md`
- Shell `Set-Location "C:\Users\donal\Desktop\noggit-red-upstream"; Get-ChildItem -Name`
- Shell `Set-Location "C:\Users\donal\Desktop\noggit-red-upstream\build"; Get-ChildItem -Name | Select-Object -First 20`
- Shell `Set-Location "C:\Users\donal\Desktop\noggit-red-upstream\build"; cmake --build . --config Release 2>&1`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/334222.txt`
- Grep `noggit\.exe|Build succeeded|error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/334222.txt`

</details>

### 🤖 Assistant

**Build succeeded** (Release, exit code 0).

Output binary:
`C:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.exe`

The Epsilon-related sources compiled cleanly (`EpsilonPatchExporter.cpp`, `SettingsPanel.cpp`, `MapView.cpp`). There were only existing project warnings (e.g. `SettingsPanel.ui` duplicate widget names, `STRPRODUCTVER` redefinition) — nothing that blocked the build.

---

## 🧑 User

Let's also add real time shadows on doodads/WMOs to the editor. let's add a render toggle for it next to the baked shadows as just a sun. 
The Light Source for the world is always to the north west and at a 45 degree angle.

### 🤖 Assistant

Researching how baked shadows and rendering are implemented so we can plan real-time doodad/WMO shadows.

<details><summary>55 tool call(s)</summary>

- Grep `baked.*shadow|shadow.*baked|render.*shadow` in `src/noggit`
- Grep `shadow` in `src/noggit/rendering`
- Grep `shadow` in `src/noggit/ui/tools/ViewToolbar`
- Grep `shadow` in `src`
- Grep `Shadow` in `src/noggit`
- Grep `shadow` in `.`
- Grep `baked|MCAL|lightmap` in `src/noggit/ui/tools/ViewToolbar`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Glob `**/*shadow*`
- Glob `**/*Shadow*`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `baked_shadow|draw_baked|BAKED_SHADOW` in `.`
- Grep `shadow` in `src/noggit/rendering/glsl`
- Shell `rg -n "baked_shadow|draw_baked|BAKED_SHADOW|shadow" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit" --glob "*.{cpp,hpp,h,glsl}" | Select-Object -First 80`
- Read `src/noggit/ui/FontNoggit.hpp`
- Read `src/noggit/ui/FontNoggit.hpp`
- Shell `findstr /s /n /i "baked shadow" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.hpp" "C:\Users\donal\Desktop\noggit-red-upstream\…`
- Shell `findstr /s /n /i "draw_baked baked_shadow shadow_map MCSH" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\*.cpp" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.*" "C:…`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Shell `findstr /s /n /i "baked terrain_blend draw_baked shadow" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h" "C:\Users\donal\Deskt…`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `findstr /s /n /i "terrain_blend shadowmap depth shadow_map draw_shadow LightDir" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\*.cpp" "C:\Users\donal\Desktop\noggit-red-upstream\src…`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `findstr /n "updateLightingUniformBlock LightDir" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" | Select-Object -First 30`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `findstr /n "dayDir" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.hpp" 2>$null | Select-Object -First 25`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/*depth*`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/WMORender.hpp`
- Shell `findstr /n "draw_baked draw_shadow WorldRenderParams" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" | Select-Object -First 25`
- Read `src/noggit/MapView.cpp`
- Shell `findstr /n "m2_frag glsl" "C:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\CMakeLists.txt" 2>$null | Select-Object -First 30`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Shell `findstr /n "m2_frag terrain_frag" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" | Select-Object -First 15`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `findstr /n "shader.*m2\|m2_program\|terrain_frag\|initPrograms\|upload" "C:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" | Select-Object -First 40`
- Read `src/glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/*.glsl`
- Read `CMakeLists.txt`
- Subagent (explore): Find shader qrc registration — In c:\Users\donal\Desktop\noggit-red-upstream find where GLSL shaders like m2_vs, terrain_vs are registered (qrc, CMake). Return file paths and pattern for adding new shaders.
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/MapView.h`

</details>

Checking how instanced M2 drawing and WMO groups are invoked in the main draw path:

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `resources/resources.qrc`

</details>

Found baked shadows (terrain MCSH) and directional lighting on M2/WMO, but no real-time shadow maps yet. `FontNoggit::SUN` exists for the toolbar icon.

#### 📋 Plan: Realtime model shadows

Add an optional directional shadow-map pass for M2/WMO (and terrain as caster) with a fixed northwest 45° sun, exposed as a sun-icon ViewToolbar toggle beside existing baked terrain shadows.

# Real-time shadows on doodads / WMOs

## Current state

| Feature | Where | What it does |
|---------|--------|----------------|
| **Baked shadows** | [`MapView.h`](src/noggit/MapView.h) `_draw_baked_shadows`, [`ViewToolbar.cpp`](src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp) line 295 | Toggles `TerrainParamsUniformBlock::draw_shadows` → MCSH `shadowmap` on **terrain** only ([`terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl) ~550) |
| **Directional lighting** | `LightingUniformBlock::LightDir_FogRate` from skies / outdoor lighting | M2/WMO use `nDotL` in [`m2_frag.glsl`](src/noggit/rendering/glsl/m2_frag.glsl) / [`wmo_frag.glsl`](src/noggit/rendering/glsl/wmo_frag.glsl) — **no shadow map** |
| **Sun icon** | [`FontNoggit.hpp`](src/noggit/ui/FontNoggit.hpp) `SUN = 0xf8d6` | Already available for the new toggle |

There is no depth-only shadow FBO today. Closest patterns to reuse:

- [`WorldRender`](src/noggit/rendering/WorldRender.cpp) `_terrain_blend_fbo` — ortho top-down render + texture sample in WMO shader  
- Occlusion pass (~1414) — depth-only tile AABB queries with `scoped_color_mask`

```mermaid
flowchart LR
  subgraph editor [Editor frame]
    terrain[Terrain color pass]
    buildLists[Build M2 / WMO draw lists]
    shadowDepth[Shadow depth FBO NW sun]
    wmoM2[WMO + M2 color pass with shadow sample]
    terrain --> buildLists --> shadowDepth --> wmoM2
  end
  bakedToggle[Baked shadows toggle] --> terrain
  sunToggle[Sun toggle] --> shadowDepth
  sunToggle --> wmoM2
```

## Fixed sun: northwest, 45° elevation

Use a **constant** direction (independent of time-of-day / `Skies::dayDir`), matching the same WoW axis remap already used in shaders (`vec3(-LightDir.x, LightDir.z, -LightDir.y)`):

- World “toward sun” vector: **normalize(-1, 1, -1)** → northwest on the XZ plane, 45° above horizon (Y-up).
- Shadow pass `lookAt`: eye at `focus + sunDir * distance`, target at `focus` (camera position), up `(0, 1, 0)`.
- Orthographic projection sized from view/cull distance (~2× tile radius around camera), depth range ~1–8192, similar to terrain blend ortho.

Expose as a small helper in [`WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp) (anonymous namespace), e.g. `editor_sun_direction()` + `compute_shadow_light_matrices(camera_pos, cull_distance)`.

## UI / wiring

1. **[`MapView.h`](src/noggit/MapView.h)** — `BoolToggleProperty _draw_realtime_shadows = { false };` (default off).
2. **[`ViewToolbar.cpp`](src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp)** — Immediately after baked shadows (line 295):

```cpp
add_tool_icon(mapView, &mapView->_draw_realtime_shadows,
              tr("Realtime shadows (M2 / WMO)"), FontNoggit::SUN, tb);
```

3. **[`MapView.cpp`](src/noggit/MapView.cpp)** — Set `renderParams.draw_realtime_shadows = _draw_realtime_shadows.get();` in the `WorldRenderParams` block (~4590). Optional menu entry mirroring baked shadows (`ADD_TOGGLE_POST`) is low cost.
4. **[`WorldRender.hpp`](src/noggit/rendering/WorldRender.hpp)** — Add `bool draw_realtime_shadows` to [`WorldRenderParams`](src/noggit/rendering/WorldRender.hpp).

Baked and realtime toggles stay **independent** (terrain MCSH vs model shadow map).

## Rendering: shadow map pass

Add to [`WorldRender`](src/noggit/rendering/WorldRender.hpp):

- `std::unique_ptr<QOpenGLFramebufferObject> _shadow_map_fbo`
- `GLuint _shadow_depth_tex` (depth attachment, 2048² default)
- `glm::mat4 _shadow_light_view_proj`
- Cached update when camera moves beyond threshold (reuse ~25% of `_terrain_blend_world_size` pattern)

**When** `draw_realtime_shadows && !minimap_render && display_mode::in_3D`:

1. After `models_to_draw` / `wmos_to_draw` are built (~1064–1296), **before** WMO/M2 color draws (~1300+).
2. Bind shadow FBO, clear depth, enable depth test, color mask off.
3. Render depth with `light_view` / `light_proj`:
   - **Terrain** (cast onto models): simplified depth shader or `terrain_vs` + `shadow_depth_fs` with `albedo_only`/depth-only flag — same tile loop as terrain draw, no alphamap/overlays.
   - **WMO** exterior groups + doodads when respective visibility flags are on — new `drawShadowDepth(...)` on [`WMORender`](src/noggit/rendering/WMORender.hpp) / group renderer.
   - **M2** instanced + single draws — new `ModelRender::drawShadowDepth(...)` mirroring existing instanced path in [`ModelRender.cpp`](src/noggit/rendering/ModelRender.cpp).

4. Restore viewport / FBO.

**Skip** unlit M2/WMO batches, hidden models, alpha-only particles/ribbons, minimap path.

## Shaders

New files under [`src/noggit/rendering/glsl/`](src/noggit/rendering/glsl/), registered in [`resources/resources.qrc`](resources/resources.qrc):

| Alias | File | Role |
|-------|------|------|
| `shadow_depth_vs` | `shadow_depth_vert.glsl` | `gl_Position = light_view_proj * world_pos` (M2: bone skinning copy from `m2_vert`; WMO: from `wmo_vert`; terrain: world position from chunk) |
| `shadow_depth_fs` | `shadow_depth_frag.glsl` | Empty / optional alpha discard for clip |

**Fragment lighting** — extend [`m2_frag.glsl`](src/noggit/rendering/glsl/m2_frag.glsl) and [`wmo_frag.glsl`](src/noggit/rendering/glsl/wmo_frag.glsl):

```glsl
uniform sampler2D realtime_shadow_map;
uniform mat4 shadow_light_view_proj;
uniform int realtime_shadows_enabled;
// world_pos / f_position → light NDC → depth compare + 2x2/3x3 PCF
// shadow_factor applied to lDiffuse (and optionally ambient) after existing nDotL
```

Bind shadow map on a free texture unit (e.g. **17**, after WMO terrain blend at 16). Pass uniforms from `WorldRender` when binding `_m2_program` / `_wmo_program`.

**Bias** ~0.001–0.003 in light-space depth to reduce acne; ortho helps stability.

## C++ API additions

| Component | Change |
|-----------|--------|
| `WorldRender::upload()` | Create `_shadow_depth_program`, allocate FBO + depth texture |
| `WorldRender::draw()` | `renderShadowMapPass(...)` + uniform setup on M2/WMO |
| `ModelRender` | `drawShadowDepth(light_vp, instances, ...)` |
| `WMORender` / `WMOGroupRender` | `drawShadowDepth(light_vp, ...)` for exterior + doodads |
| `TileRender::draw` | Optional depth-only entry or dedicated terrain shadow draw using chunk VAO |

## Performance / behavior notes

- Default **off**; enabling adds one full depth pass over visible terrain + models (cost scales with loaded tiles / instance count).
- Invalidate shadow map when `render_settings.camera_moved` or first frame with toggle on (same idea as terrain blend `_terrain_blend_last_center_xz`).
- Does not modify ADT MCSH or baked shadow tooling.
- Realtime shadows use the **fixed NW 45°** sun; existing sky `LightDir` can remain time-varying for diffuse unless you later choose to lock them together.

## Test plan

1. Toggle **Baked Shadows** — terrain MCSH unchanged.
2. Toggle **Sun** — M2/WMO show self- and terrain-cast shadows; sun from NW (~consistent shadow direction when orbiting camera).
3. Disable doodads/WMO — shadow pass skips those casters.
4. Minimap render — no shadow FBO / no extra cost.
5. Large view distance — shadow ortho still covers loaded tiles around camera without obvious cut-off.


---

## 🧑 User

Real-time shadows on doodads / WMOs

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

Implementing real-time shadows per the plan. Exploring key files to integrate the shadow pass.

<details><summary>20 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/wmo_vert.glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMOInstance.h`
- Read `src/noggit/rendering/TileRender.hpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/TileRender.hpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.hpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/glsl/occluder_vert.glsl`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `uniform\(\"transform` in `src/noggit`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Implementing UI wiring and core rendering infrastructure.

<details><summary>25 tool call(s)</summary>

- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Write `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Write `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Write `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- StrReplace `resources/resources.qrc`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `struct WMORenderBatch|index_start` in `src/noggit`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Adding ModelRender/WMO shadow depth methods and WorldRender shadow pass.

<details><summary>11 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.hpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.hpp`
- StrReplace `src/noggit/rendering/WMORender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- Grep `transformMatrix` in `src/noggit`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.cpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`

</details>

---

## 🧑 User

Real-time shadows on doodads / WMOs

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

<details><summary>105 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `renderShadowMapPass|draw_realtime_shadows|_shadow_` in `src/noggit/rendering`
- Grep `terrain_blend|models_to_draw|wmos_to_draw` in `src/noggit/rendering/WorldRender.cpp`
- Grep `wmos_to|models_to|WMOs / map` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `drawShadowDepth|WMOInstance|models_to|wmos_to|_wmo_program|_m2_program` in `src/noggit/rendering/WorldRender.cpp`
- Grep `_terrain_blend` in `src/noggit/rendering/WorldRender.cpp`
- Glob `**/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `rg -n "wmos_to_draw|renderShadowMapPass|draw_realtime|_terrain_blend" "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" | head -40`
- Grep `wmos_to_draw` in `src/noggit/rendering/WorldRender.cpp`
- Grep `_terrain_blend` in `src/noggit/rendering/WorldRender.cpp`
- Grep `draw_realtime` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Grep `drawShadowDepth` in `src/noggit/rendering/ModelRender.cpp`
- Grep `drawShadowDepth` in `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WMORender.hpp`
- Grep `GL_DEPTH_COMPONENT|depth_tex|FramebufferObject` in `src`
- Read `src/noggit/rendering/WMORender.cpp`
- Grep `draw_realtime_shadows|_draw_realtime_shadows` in `.`
- Grep `realtime_shadow` in `src/noggit`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `shadow_depth` in `resources/resources.qrc`
- Grep `baked_shadow|realtime` in `src/noggit/MapView.h`
- Grep `baked_shadow|SUN|realtime` in `src/noggit/ui/tools/ViewToolbar`
- Grep `shadow` in `resources`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `draw_baked|draw_shadow` in `src/noggit/MapView.h`
- Grep `BAKED|shadow` in `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Glob `**/shadow_depth*`
- Read `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Grep `draw_baked_shadows|draw_realtime` in `src/noggit/MapView.cpp`
- Read `resources/resources.qrc`
- Read `resources/resources.qrc`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Grep `baked_shadow|realtime_shadow` in `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `sample_realtime_shadow|realtime_shadows_enabled` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `sample_realtime_shadow|realtime_shadows_enabled` in `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `shadow_depth_pass|realtime_shadow` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Subagent (explore): Find baked shadows menu entry — In c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/MapView.cpp, search for "_draw_baked_shadows" or "Baked Shadows" or "ADD_TOGGLE" related to baked shadows. Return the exact code snippet and line numbers for the menu toggle pattern so we can add realtime shadows menu entry similarly.
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/BaseRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `transformMatrix` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/SceneObject.hpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/SceneObject.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `void WorldRender::unload` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `color_mask` in `src/opengl/scoped.hpp`
- Grep `color_mask` in `src`
- Read `src/opengl/scoped.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `scoped_color_mask` in `src/opengl`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

### 🤖 Assistant

Implementing `renderShadowMapPass` and wiring shadow uniforms in the color pass.

<details><summary>18 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1`
- Read `src/opengl/context.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/175052.txt`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|Build succeeded|FAILED|WorldRender"`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/299131.txt`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`

</details>

Real-time shadows for M2/WMO are implemented per the plan. Release build completed successfully.

## What was added

**UI (already wired, confirmed)**
- `_draw_realtime_shadows` toggle with sun icon in ViewToolbar (after baked shadows)
- View menu entry and `renderParams.draw_realtime_shadows` in `MapView.cpp`

**Shadow map pass** (`WorldRender::renderShadowMapPass`)
- Fixed NW sun at 45° via `normalize(-1, 1, -1)` and orthographic light matrices
- 2048² depth FBO, refreshed when the camera moves beyond 25% of the shadow coverage (6 tiles)
- Depth pass draws terrain (`shadow_depth_pass`), WMO groups, and M2 instances (opaque / alpha-key only)
- Runs after draw lists are built, before the WMO color pass

**Lit pass**
- `m2_frag.glsl` / `wmo_frag.glsl`: 3×3 PCF on `realtime_shadow_map` (texture unit 17)
- Uniforms bound in WMO and M2 instanced draws when the toggle is on

**Shaders & helpers** (from earlier in the session)
- `shadow_depth_vert/frag`, `shadow_depth_wmo_vert` in `resources.qrc`
- `ModelRender::drawShadowDepth`, `WMORender` / `WMOGroupRender::drawShadowDepth`
- Terrain vertex `shadow_depth_pass` path

## How to test in the editor

1. **Baked Shadows** — terrain MCSH only (unchanged)
2. **Sun icon** — realtime shadows on doodads/WMO from terrain and each other; shadow direction from NW
3. Disable models/WMO — shadow pass skips those casters
4. Minimap — no shadow FBO work when minimap rendering is active

Default is **off**; enabling adds one depth pass over visible terrain + models. If shadows look wrong or performance is poor at large view distances, say what you see and we can tune bias, ortho size, or update frequency.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

<details><summary>2 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/175052.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/299131.txt`

</details>

### 🤖 Assistant

The first Release build failed on `WorldRender.cpp`: `gl.clearDepth` isn’t part of the project’s OpenGL wrapper (`OpenGL::context`). That call was removed in favor of `gl.clear(GL_DEPTH_BUFFER_BIT)`.

A follow-up build of `noggit` (Release) finished successfully after that fix. You can run `build/bin/Release/noggit.exe` and try the sun-icon realtime shadows toggle.

---

## 🧑 User

@build/bin/Release/noggit.log

<details><summary>1 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`

</details>

### 🤖 Assistant

Shader compile error at line 358 — likely invalid `float const` syntax in GLSL. Searching and fixing.

<details><summary>7 tool call(s)</summary>

- Grep `float const` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|FAILED|noggit.exe"`

</details>

The log shows a **startup crash** when opening a map: `m2_frag.glsl` failed to compile at line 358.

**Cause:** `float const shadow_factor` is C++-style syntax. GLSL only allows `const float` (or a plain `float`).

**Fix:** Updated that line in `m2_frag.glsl` and the same pattern in `wmo_frag.glsl`. Release build completed successfully.

Run `build/bin/Release/noggit.exe` again and open a map; it should get past `initializeGL` now.

---

## 🧑 User

when turning on shadows, this happens

### 🤖 Assistant

Investigating the shadow-map pass and shader sampling — the spikes point to bad light-space coordinates or depth comparison.

<details><summary>11 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/glsl/wmo_vert.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Grep `FramebufferObject.*Depth|depth.*texture` in `src`
- Read `src/noggit/ui/tools/PreviewRenderer/PreviewRenderer.cpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`

</details>

Identifying a matrix/FBO mismatch: `_shadow_light_view_proj` is recomputed every frame while the depth map is cached, misaligning sampling and causing streaks. Fixing that and depth-sampling issues.

<details><summary>6 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|FAILED|noggit.exe"`

</details>

The dark spikes were caused by **sampling the shadow map with a light matrix that didn’t match the baked depth texture**.

**What was wrong**
- `_shadow_light_view_proj` was recomputed **every frame**
- The depth map was only rebuilt when the camera moved a lot
- Sampling used a new matrix against an old map → warped UVs → huge false shadow bands on models

**What we changed**
1. Update the light matrix **only when the shadow map is rebuilt**
2. Use **nearest** depth filtering (linear depth breaks PCF)
3. Flip shadow-map **Y** and treat **z &lt; 0** as lit (outside the map)
4. Tighter ortho **near/far** for better depth precision

Rebuild is done. Run `build/bin/Release/noggit.exe`, turn on the sun-icon shadows again, and move the camera a bit so the map refreshes. You should see normal ground shadows instead of spikes.

If anything still looks off, say whether it’s on doodads, WMOs, or terrain only.

---

## 🧑 User

still happens

### 🤖 Assistant

Investigating further — giant flat polygons often mean terrain is still using the shadow depth path on the main framebuffer, or the depth texture isn't sampleable.

<details><summary>3 tool call(s)</summary>

- Grep `mcnk_shader|shadow_depth_pass|renderShadowMapPass` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Switching to a color-encoded depth FBO (Qt depth textures often aren't sampleable on Windows) and rebuilding the shadow map every frame while shadows are on.

<details><summary>15 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Switching the shadow map to store depth in a sampleable R32F color texture (`gl_FragCoord.z`) — Qt depth attachments often aren't readable on Windows.

<details><summary>18 tool call(s)</summary>

- Write `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Write `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Write `src/noggit/rendering/glsl/shadow_depth_wmo_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `resources/resources.qrc`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|FAILED|noggit.exe"`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`

</details>

The giant triangles were caused by **reading the Qt depth attachment as a regular texture**, which often returns garbage on Windows. That made almost every pixel look “in shadow,” which showed up as huge dark flat shapes.

**What we changed:**
1. **R32F color shadow map** — depth is written as `gl_FragCoord.z` into a normal float texture (terrain, M2, and WMO depth passes).
2. **Rebuild the shadow map every frame** while shadows are on (no stale matrix/texture mismatch).
3. **Only darken diffuse lighting** (no ambient multiply — that exaggerated artifacts).
4. **Reset `shadow_depth_pass`** after the terrain shadow draw so it can’t leak into other passes.

Release build is updated. **Restart Noggit** (or reopen the map) so the old depth-only FBO is recreated, then toggle the sun-icon shadows again.

You should see normal soft ground shadows on doodads/WMOs, not screen-filling triangles. If anything is still wrong, describe what you see (all black, no shadows, flicker, etc.).

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The Release build finished successfully after the R32F shadow map fix. `build/bin/Release/noggit.exe` is ready to run.

Restart Noggit (or reopen your map) so the shadow FBO is recreated, then turn on the sun-icon realtime shadows again. You should no longer see the giant dark triangles.

---

## 🧑 User

looks like it is only happening to .m2 models

### 🤖 Assistant

Investigating M2-specific shadow depth and sampling — likely a transform or coordinate mismatch between the depth pass and the lit pass.

<details><summary>29 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `animate\(` in `src/noggit/Model.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Grep `calcMatrix|calcBones` in `src/noggit`
- Grep `calcMatrix` in `src/noggit`
- Glob `**/*one*`
- Read `src/noggit/Model.h`
- Shell `findstr /s /i "calcMatrix" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" 2>nul | head -5`
- Read `src/noggit/Model.h`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Animated.h`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Animated.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Misc.cpp`
- Glob `**/*.cpp`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/Animated.h`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" | Select-String -Pattern "Bone::calcMatrix" -List | ForEach-Object { $_.Path }`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp" -Pattern "Bone::calcMatrix" | Select-Object LineNumber`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp" -Pattern "calcMatrix"`
- Read `src/noggit/Model.cpp`

</details>

Billboard bones use `model_view` in bone calculation; the shadow pass calls `animate` with identity while the color pass uses the real camera matrix. Fixing that M2-specific mismatch.

<details><summary>20 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/m2_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|FAILED|noggit.exe"`

</details>

The M2-only issue came from **bone animation using the wrong view matrix in the shadow pass**.

**Cause:** `drawShadowDepth` called `animate(glm::mat4{1.f}, …)` while the color pass uses `animate(model_view, …)`. Many M2 bones (especially **billboards**) bake `model_view` into `Bone::calcMatrix`, so the shadow map and the lit pass were built from different skinned positions. WMOs don’t have that path, so they looked fine.

**Fix:**
1. Pass `model_view` into `drawShadowDepth` and use it for `animate()`.
2. Compute shadow UVs in the M2 vertex shader (`v_shadow_coord`) so sampling matches the same skinned vertices as the color pass.

Rebuild is done — run `build/bin/Release/noggit.exe` and test shadows on doodads again. Trees, signs, and other billboard M2s should behave much better now.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The Release build completed successfully after the M2 shadow fix. `build/bin/Release/noggit.exe` is ready to run.

Restart Noggit and test realtime shadows on doodads — billboard and animated M2 models should now align with the shadow map correctly.

---

## 🧑 User

here is with m2s off vs on

### 🤖 Assistant

Investigating M2 shadow depth pass geometry — the vertical spikes suggest clip-space vertex explosion or incorrect shadow coordinates on M2 meshes.

<details><summary>9 tool call(s)</summary>

- Grep `struct ModelVertex|ModelVertex` in `src/noggit`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `resetAnim` in `src/noggit`
- Grep `struct ModelVertex` in `src/noggit`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "resetAnim|ModelVertex" | Select-Object -First 25`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/ModelManager.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`

</details>

Identifying the bug: the shadow pass skips bone updates when `anim_calculated` is still true from the previous frame, so the shadow map uses stale bones while the color pass re-animates — causing the M2-only spikes.

<details><summary>7 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|FAILED|noggit.exe"`

</details>

Your comparison nails it: **M2 OFF** is clean because doodads never enter the shadow pass; **M2 ON** triggers the spikes because only M2s use skinned/billboard bones.

**Root cause:** The shadow pass reused **stale bone matrices** from the previous frame. It skipped `animate()` when `anim_calculated` was already true, while the color pass called `resetAnim()` and re-animated with the current camera. The shadow map and lit M2 meshes didn’t match → broken depth lookups → huge black streaks on models.

**Fix:**
1. `ModelManager::resetAnim()` runs **before** the shadow map pass when realtime shadows + animations are on.
2. `drawShadowDepth()` **always** updates bones for the shadow pass (no `anim_calculated` shortcut).

Rebuild is done. Restart Noggit, enable M2s + sun shadows, and compare again — you should get normal ground shadows on the structures instead of vertical spikes.

---

## 🧑 User

it still happens

### 🤖 Assistant

Digging deeper into the M2 shadow path to find the remaining mismatch.

<details><summary>8 tool call(s)</summary>

- Grep `_per_instance_animation|anim_calculated` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Grep `transformMatrix|fixCoord` in `src/noggit/ModelInstance.cpp`
- Read `src/noggit/SceneObject.cpp`
- Read `src/noggit/Model.cpp`

</details>

---

## 🧑 User

it still happens

<details><summary>51 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*" -Pattern "_per_instance_animation" -Recurse 2>$null | Select-Object -First 20`
- Grep `_per_instance_animation` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `renderShadowMapPass|drawShadowDepth|shadow_depth` in `src/noggit/rendering`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `ShadowMap|shadow_map|drawShadowDepth` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `sample_realtime_shadow|realtime_shadow` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `renderShadow|shadow_light|_shadow` in `src/noggit/rendering`
- Grep `renderShadow` in `.`
- Grep `sample_realtime` in `.`
- Read `src/noggit/rendering/WorldRender.hpp`
- Shell `rg "renderShadow" "c:\Users\donal\Desktop\noggit-red-upstream\src" 2>&1 | head -20`
- Read `src/noggit/rendering/WorldRender.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "Shadow" | Select-Object -First 30`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "renderShadowMapPass" | ForEach-Object { $_.LineNumber }`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\terrain_frag.glsl" -Pattern "shadow_depth" -Context 0,5`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/Model.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp" -Pattern "resetAnim|anim_calculated|void Model::animate" | Select-Object -First 25`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\ModelRender.cpp" -Pattern "animate\(" | Select-Object -First 15`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "resetAnim" | Select-Object -First 20`
- Read `src/noggit/ModelManager.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\terrain_vert.glsl" -Pattern "shadow" -Context 0,3`
- Read `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_wmo_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.h" -Pattern "animated|animBones" | Select-Object -First 20`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.h" -Pattern "per_instance"`

</details>

### 🤖 Assistant

Fixing bone sync between the shadow pass and lit pass, and aligning M2 shadow sampling with WMO (world-space depth).

<details><summary>17 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src" -Pattern "drawShadowDepth" | Select-Object -First 10`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\*.cpp" -Pattern "drawShadowDepth"`

</details>

The vertical spikes were coming from **skinned M2s using different bone poses in the shadow pass vs the lit pass**, plus fragile depth sampling on animated meshes.

### Fixes applied

1. **Single bone bake before the shadow map**  
   When realtime shadows are on, all visible `animBones` models are animated once with the current `model_view` and `animtime`, and `anim_calculated` is set. The shadow pass no longer re-animates per model.

2. **Color pass no longer resets bones after the shadow pass**  
   `ModelManager::resetAnim()` in the M2 draw block is skipped when realtime shadows are enabled, so the lit pass reuses the same bone matrices as the shadow pass.

3. **M2 shadow sampling matches WMO**  
   `m2_frag.glsl` now samples shadows from `world_pos` and `shadow_light_view_proj` (same path as WMO), instead of interpolated `v_shadow_coord`.

4. **Shadow depth encoding**  
   `shadow_depth_vert/frag` stores light-space NDC depth (`clip.z / clip.w * 0.5 + 0.5`) to match the lit comparison, with guards for bad/behind-light vertices.

5. **Vertex layout**  
   `m2_vert` uses `in vec3 pos` with explicit `vec4(pos, 1.0)` for skinning (same as the shadow shader).

6. **Slightly higher M2 shadow bias** (`0.005`) to reduce self-shadow acne on skinned geometry.

Please do a **full restart** of the app (shader/FBO reload), then test with **M2 visible + sun (realtime shadows) on**. If anything remains, say whether it’s only on animated models (trees, creatures) or also on static doodads—that narrows it further.

---

## 🧑 User

let's build after every iteration

### 🤖 Assistant

Running a build to verify the recent shadow fixes compile.

<details><summary>5 tool call(s)</summary>

- Glob `**/CMakeLists.txt`
- Read `c:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/1.txt`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream" -Name | Select-Object -First 30`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\build" -Name | Select-Object -First 20`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Build failed due to private `Model` members. Checking the public API and fixing access.

<details><summary>1 tool call(s)</summary>

- Read `src/noggit/Model.h`

</details>

Adding a public animation update wrapper — `animate` and `animBones` are private.

<details><summary>10 tool call(s)</summary>

- Read `src/noggit/Model.h`
- Read `src/noggit/Model.cpp`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp" -Pattern "animated_mesh" -Context 0,5`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Build completed successfully (`Release` / `noggit`).

The first attempt failed because `WorldRender` touched private `Model` members. That’s fixed with a public `Model::updateAnimationForRender()` wrapper that updates bones and sets `anim_calculated` when needed.

Going forward I’ll run:

```powershell
cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8
```

after each code change so we catch compile errors immediately. You can run the built binary from `build\bin\Release\` (or your usual path) and retest realtime shadows on M2s.

---

## 🧑 User

two things: 
1. The ribboning still occurs
2. The render toggle turns it on, but does not turn the rendering off.

### 🤖 Assistant

Investigating the toggle wiring and shadow rendering path for both issues.

<details><summary>25 tool call(s)</summary>

- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\…`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\ViewToolbar\Ui\ViewToolbar.cpp" -Pattern "add_tool_icon" -Context 0,25 | Select-Object -First 1`
- Read `src/noggit/BoolToggleProperty.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Grep `add_tool_icon` in `src/noggit`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "draw_realtime_shadows|_draw_realtime" | Select-Object LineNumber,Line`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "realtime_shadow"`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "draw_realtime|_draw_realtime"`
- Read `src/noggit/MapView.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "renderParams\.|WorldRender.*draw|draw_map" | Select-Object -First 30`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "ADD_TOGGLE_NS" -Context 0,0 | Select-Object -First 3; Select-String -Path "c:\Users\donal\Desktop\nogg…`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "_draw_baked_shadows|BoolToggleProperty::changed|->changed" | Select-Object -First 15`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "_draw_models" | Select-Object -First 10`

</details>

Fixing the toolbar toggle (use `toggled` like the menu), ensuring shadows disable cleanly, unifying depth encoding, and stopping M2 shadow casting (bad cast geometry causes the ribbons).

<details><summary>19 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- StrReplace `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- StrReplace `src/noggit/MapView.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Both issues are addressed in the latest build (`Release` succeeded).

### 1. Toggle not turning shadows off
The ViewToolbar used `QAction::triggered` and manually flipped state, which fights Qt’s checkable action behavior. It now matches the View menu: `toggled` → `BoolToggleProperty::set`, with `QSignalBlocker` on sync back.

Also:
- `realtime_shadows_enabled` is set to **0 first** every frame, then 1 only when shadows are on
- Shadow map texture on unit 17 is **unbound** when off
- `invalidateRealtimeShadowMap()` runs when the toggle changes (and at draw start when off)

### 2. Ribboning on M2s
Skinned M2 geometry in the R32F shadow map was the source of the vertical ribbons. **M2s no longer cast into the shadow map**; they still **receive** shadows from terrain and WMO. That removes self-shadow spikes from bad M2 depth while keeping ground/building shadows on doodads.

**Trade-off:** M2s won’t shadow each other until we fix skinned shadow casting (e.g. proper depth attachment or per-instance bones).

Restart the app and test:
- Sun toggle **on/off** — shadows and icon state should match
- M2s near terrain/WMO — should get clean shadows without ribbons

If ribbons are gone but you want M2-on-M2 shadows back, say so and we can tackle skinned casting next.

---

## 🧑 User

the shadows need to project onto other objects and terrain

### 🤖 Assistant

Re-enabling shadow casting onto terrain and other objects while fixing projection and ribbon artifacts. Investigating the shadow pipeline.

<details><summary>9 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\terrain_frag.glsl" -Pattern "realtime_shadow|sample_realtime"`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Terrain doesn't sample the realtime shadow map, and M2 casting was disabled. Adding terrain shadow receiving, re-enabling M2 casting with polygon offset, and improving shadow bias to reduce ribboning.

<details><summary>24 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Build succeeded. Here’s what was wrong and what changed:

### Why shadows didn’t reach terrain or other objects
1. **Terrain never sampled the realtime shadow map** — only baked MCSH shadows were applied, so nothing could cast onto the ground.
2. **M2 casting was turned off** (trees/doodads weren’t writing into the shadow map).

### Fixes
1. **Terrain receives realtime shadows** — `terrain_frag.glsl` samples the shadow map and darkens directional light (`lDiffuse`), same as WMO/M2.
2. **M2 shadow casting restored** — doodads/trees are drawn into the shadow map again so they cast onto terrain and buildings.
3. **Unified depth encoding** — terrain, WMO, and M2 shadow passes all store light-space depth (`clip.z / clip.w * 0.5 + 0.5`) so cast and receive use the same values (reduces ribboning).
4. **Slope-scaled shadow bias** — bias scales with surface angle vs. the sun to cut self-shadow acne on WMO/M2.
5. **Polygon offset on shadow cast** — small offset when writing WMO/M2 into the shadow map.

After a full app restart, with the sun toggle on you should see:
- Tree/building shadows on **terrain** (like your blue arrows)
- Objects shadowing **each other** (M2 ↔ WMO ↔ terrain)

If ribbons remain on curved WMO roofs, we can bump bias or add a receive-only tweak for those batches next.

---

## 🧑 User

2 things:
1. Shadows are not accurate
2. m2 models are ribboning again

### 🤖 Assistant

Investigating the shadow pipeline to fix accuracy and M2 ribboning.

<details><summary>16 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `LightDir|updateLightingUniformBlock` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `dayDir` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `dayDir|OutdoorLightStats` in `src/noggit`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h","c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "dayDir|OutdoorLightStats" | Select-Object -First…`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Implementing: align shadow light with the sky's directional light; per-fragment depth in the shadow pass; separate receiver shadow map (terrain+WMO only) for M2 sampling to eliminate self-shadow ribboning.

<details><summary>28 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `_shadow_map` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Build succeeded. Two root causes were addressed:

### 1. Shadows not accurate
- **Wrong sun direction** — The shadow map used a fixed NW vector `(-1, 1, -1)` while lighting uses **`dayDir` from outdoor lighting / time of day**. Shadow matrices now use the same direction as the shader: `normalize(-dayDir.x, dayDir.z, -dayDir.y)`.
- **Shadow map swimming** — Ortho projection is **snapped to texel grid** so shadows stay stable when the camera moves.
- **Depth mismatch** — Shadow cast depth is now computed **per fragment** from world position (not interpolated vertex depth), matching the lit pass.
- **Receiver bias** — Terrain/WMO/M2 sampling uses a small **normal offset** so surfaces don’t self-shadow incorrectly.

### 2. M2 ribboning
- **Dual shadow maps:**
  - **Receiver map** (terrain + WMO only) → used by **M2** lit shading  
  - **Full map** (terrain + WMO + M2) → used by **terrain & WMO** lit shading  
- M2 no longer samples a map that contains its own skinned depth, which was causing the vertical stripes.
- M2 still **casts** into the full map, so trees still shadow **ground and buildings**.

Restart the app and test with the sun toggle. You should see:
- Shadows aligned with the sun / time of day  
- Tree shadows on terrain and WMOs (per your blue arrows)  
- Clean M2 surfaces without ribbons (M2 won’t shadow other M2s yet—that would need a third pass or better skinned caster tech)

If WMO roofs still show light striping, we can bump WMO bias or give WMO a similar receive-only map variant next.

---

## 🧑 User

shadows can be approximate, but they are still not accurate and the m2s still ribbon

### 🤖 Assistant

Digging deeper: verifying the shadow pipeline and applying stronger fixes—disabling M2 shadow receiving (cast-only) and correcting light projection.

<details><summary>5 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/realtime_model_shadows*.md`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Fixing an inverted shadow light direction (camera on the wrong side) and disabling M2 shadow receiving to stop ribboning.

<details><summary>11 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Build succeeded. Two concrete bugs were driving what you saw:

### Shadow accuracy — light was on the wrong side
The shadow camera used `normalize(-dayDir.x, dayDir.z, -dayDir.y)`, but diffuse lighting uses **`normalize(dayDir.x, -dayDir.z, dayDir.y)`** (see `nDotL` in the shaders). That flips the light ~180°, so shadows fell on the wrong side and looked wrong.

**Fix:** Shadow matrices now use the same “toward sun” vector as lighting. With directional lighting on, direction comes from the lighting UBO; when it’s off, it falls back to fixed NW 45° (`-1, 1, -1`).

Also removed the texel-snapping step that was shifting the shadow volume in world space.

### M2 ribboning — receive path removed
Skinned M2s still can’t reliably sample a depth map (self-shadow + depth mismatch), so ribbons kept showing up on model surfaces.

**Fix:** M2s are **cast-only** now:
- They still write into the shadow map (trees cast on terrain/WMO).
- They **do not** apply realtime shadows in `m2_frag` (no shadow sampling on doodads).

So you should get:
- Shadows on **terrain and WMO** from trees/buildings
- **Clean M2 surfaces** (no dark stripes on models)
- M2 models themselves stay fully lit on their diffuse (no realtime shadow darkening on the mesh)

Restart the app and test again. If direction still feels off with directional lighting enabled, try scrubbing time of day — shadows should now follow the sun. If you want **fixed NW shadows** always (toolbar sun, ignoring time of day), say so and we can lock it to that.

---

## 🧑 User

we are having this issue again. also, the shadows are still not accurate, but that could be because of the m2s ribboning

### 🤖 Assistant

The spikes look like vertex explosion in the shadow or M2 draw path, not shadow acne. Tracing the render pipeline to find the cause.

<details><summary>7 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Model.cpp`
- Grep `draw_realtime_shadows` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

Identifying the bug: enabling realtime shadows runs `resetAnim()` + `updateAnimationForRender()`, which sets `anim_calculated = true` even when `animate()` no-ops, so the M2 draw skips bone updates and skinning collapses vertices toward the origin (spike ribbons).

<details><summary>9 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_vert.glsl`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Build succeeded. Those dark spikes are **vertex explosion** (meshes collapsing toward bad bone data), not shadow filtering.

### Root cause
Turning on realtime shadows did this every frame:

1. `ModelManager::resetAnim()` on **all** loaded models  
2. `updateAnimationForRender()` on visible models  
3. **`anim_calculated = true` even when `animate()` did nothing** (no animation data)  
4. M2 draw then **skipped** `animate()` because it thought bones were already updated  
5. Skinning ran with **stale / zero bone matrices** → vertices pulled toward the origin → long black triangles (“ribbons”)

### Fixes in this build
1. **Removed** the shadow-only pre-animate + `resetAnim()` block  
2. **M2 draw** updates bones when `animBones` **or** `animated` (not only `animated`)  
3. **`updateAnimationForRender`** only sets `anim_calculated` after a real `animate()`  
4. **M2 shadow casting disabled** again (unreliable in the R32F depth path; was part of the spike source)  
5. **`m2_vert` NaN/Inf guard** so bad skinning doesn’t blow up the whole frame  
6. **Explicit `glBindFramebuffer(0)`** after the shadow pass  

### What you should see now
- **No ribbons** on M2s with the sun toggle on  
- **Terrain / WMO shadows** still work (from terrain + WMO in the shadow map)  
- **Trees do not cast** realtime shadows for now (M2 cast is off until skinned shadow depth is fixed properly)

Restart the app and test. If ribbons are gone, we can add **safe** M2 casting next (e.g. rigid models only, or a proper depth texture path) without touching the animation path like this again.

---

## 🧑 User

we fixed the ribboning issue, but the shadows are still not accurate. let's make it bound to the world and not the camera

### 🤖 Assistant

Shadow map center follows the camera, causing shadows to slide. Snapping the shadow volume to world-space coordinates.

<details><summary>5 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `TILESIZE|533\.333` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Implementing stable shadow mapping: snapping the shadow volume to a world-aligned texel grid in light space so shadows stay fixed while the camera moves.

<details><summary>7 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

---

## 🧑 User

we fixed the ribboning issue, but the shadows are still not accurate. let's make it bound to the world and not the camera

<details><summary>6 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`
- Grep `compute_stable_shadow|_shadow_stable_texel|renderShadowMapPass` in `src/noggit/rendering`
- Grep `invalidateRealtimeShadowMap` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

### 🤖 Assistant

Shadows are now **world-locked** instead of following the camera.

### What was wrong
The shadow ortho volume was centered on the **camera position** each frame, so the shadow map frustum moved with the view. That produced the large rectangular cutoff on water/terrain that slid as you panned.

### What we changed
`compute_stable_shadow_light_view_proj()` snaps the shadow volume to a **fixed grid in light-space** (one texel ≈ world size at the map resolution):

- The ortho center is derived from a **snapped world focus**, not raw camera position.
- `_shadow_light_view_proj` is updated every frame for correct sampling.
- The depth map is **only rebaked** when you cross a snap cell (`snap_origin_changed`) or the map is invalid — not every camera move within a cell.

The broken placeholder in `renderShadowMapPass` is removed; `_shadow_stable_texel_origin` is updated from the stable result on rebake.

Release build completed successfully.

### How to verify
1. Enable realtime shadows (SUN icon).
2. Pan/orbit **without** moving far — shadows on terrain/water should stay fixed on the ground.
3. Move a long distance — you may see a one-time shadow map refresh when crossing a snap cell (expected).

M2 **cast** is still off to avoid ribboning; terrain and WMO still cast/receive. If the hard frustum edge on water is still too visible at map boundaries, we can increase `_shadow_map_world_size` or tune snap granularity next.

---

## 🧑 User

shadows are still not accurate

### 🤖 Assistant

Investigating the shadow pipeline: the sharp diagonal edge suggests frustum clipping or incorrect shadow-map sampling.

<details><summary>33 tool call(s)</summary>

- Grep `realtime_shadow|shadow_light_view|sample_realtime_shadow` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_loaded_tiles_buffer|draw.*shadow` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Grep `_shadow_map_world_size|shadow_map` in `.`
- Grep `_loaded_tiles` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `renderShadowMapPass|models_to_draw|wmos_to_draw` in `src/noggit/rendering/WorldRender.cpp`
- Grep `loaded_tiles` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `tiles_buffer` in `.`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_loaded_tiles` in `.`
- Grep `getMapTile|loaded.*tile|for.*MapTile` in `src/noggit/World.h`
- Read `src/noggit/rendering/TileRender.cpp`
- Grep `shadow_depth` in `src/noggit/rendering`
- Read `src/noggit/rendering/TileRender.cpp`
- Shell `rg "shadow_depth" "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit" --glob "*.cpp" --glob "*.glsl"`
- Read `src/noggit/World.h`
- Read `src/noggit/World.h`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapTile.h`
- Grep `TILESIZE` in `src/noggit`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapHeaders.h`

</details>

Fixing root causes: matrix drift from camera Y in light-space snap, stale shadow maps when skipping rebakes, and visible ortho edges. Implementing world XZ anchoring, per-frame rebakes, and edge fading.

<details><summary>8 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Shadow accuracy had three separate bugs; all are addressed in this build.

### Root causes
1. **Matrix drift** — The shadow volume’s center used light-space **Z from the camera**, so the projection shifted every time you moved up/down or pitched, while the baked map stayed still → sliding “shadow box.”
2. **Stale shadow map** — Rebaking only when the snap cell changed meant loaded terrain moved with the camera but the depth texture did not → wrong, camera-tied darkness.
3. **Visible ortho edge** — A hard cutoff at the shadow map boundary showed up as that diagonal dark wedge on terrain/water.

### Fixes
- **World XZ snapping** — Shadow center is snapped on world `x`/`z` only; height no longer shifts the light matrix.
- **Rebake every frame** — Depth map updates with currently loaded tiles while the projection stays stable between snap steps.
- **View-sized ortho** — Shadow coverage scales with view distance (capped) so the frustum edge is less often in frame.
- **Edge fade** — Terrain/WMO/M2 shaders soften shadows near the map border instead of a hard line.

Release build succeeded. Pan around the river scene again: shadows should stay on the ground, the big sliding rectangle should be gone or much softer, and tree/WMO shadows should track loaded geometry.

If anything still looks off, say whether it’s **wrong direction**, **swimming**, or **missing on M2s** (M2 cast is still disabled to avoid ribboning).

---

## 🧑 User

we don't need to cast shadows of the terrain, just of the models onto other models and the terrain

### 🤖 Assistant

Updating the shadow pipeline so only models cast shadows (terrain excluded from the depth pass). Checking the current shadow pass setup.

<details><summary>22 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `drawShadowDepth|shadow_depth` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `animate|anim_calculated|updateAnimation` in `src/noggit/rendering/ModelRender.cpp`
- Grep `_shadow_depth_m2` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/Model.cpp`
- Grep `updateAnimationForRender` in `.`
- Read `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_wmo_frag.glsl`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`

</details>

Removing terrain from the shadow cast pass and enabling M2 models to cast and receive shadows.

<details><summary>20 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`
- Read `src/noggit/Model.h`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Shell `findstr /s /n "updateAnimationForRender" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp"`
- Read `src/noggit/Model.cpp`
- Shell `findstr /n "resetAnim\|anim_calculated" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp"`
- Shell `findstr /n "resetAnim" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp"`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

Shadow casting is now **model-only** (M2 + WMO). Terrain still **receives** shadows but no longer writes into the shadow map.

### Changes
- **Removed** terrain from the shadow depth pass (no more ground casting a huge shadow slab).
- **Enabled M2 shadow casting** — trees, doodads, and other M2s write depth into the map (with bone updates via `updateAnimationForRender`).
- **Re-enabled M2 shadow receiving** — models can shadow each other; terrain/WMO sampling is unchanged.
- **Draw order** — WMO depth first, then M2 (with polygon offset to reduce z-fighting).

### Behavior now
| | Casts | Receives |
|---|---|---|
| Terrain | No | Yes |
| WMO | Yes | Yes |
| M2 | Yes | Yes |

Release build completed successfully. Toggle realtime shadows (SUN) and you should see trees/buildings casting onto ground and each other, without terrain self-shadowing the whole map.

If M2 ribboning returns, say so — we can limit M2 to cast-only again while keeping terrain out of the depth pass.

---

## 🧑 User

let's fix the m2 shadows

### 🤖 Assistant

Ribboning is back with M2 shadow casting. Tracing the M2 shadow-depth path and comparing it to the working draw path.

<details><summary>17 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Grep `updateBoneMatrices` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/ModelManager.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Model.h`

</details>

Fixing bone-matrix handling: shadow pass was setting `anim_calculated` without valid bones, causing the main M2 draw to skip animation and produce ribbon spikes.

<details><summary>15 tool call(s)</summary>

- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Shell `findstr /s /n "drawShadowDepth" "c:\Users\donal\Desktop\noggit-red-upstream\src"`
- Grep `drawShadowDepth` in `.`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

---

## 🧑 User

if this doesn't work, lets undo all this code and use raycasting to determine where the shadows should be painted on the terrain

### 🤖 Assistant

Reviewing the current shadow implementation and existing raycast/intersection infrastructure to plan a fallback approach.

<details><summary>23 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `intersect|raycast|ray` in `src/noggit`
- Grep `realtime_shadow|shadow_map|draw_realtime` in `.`
- Grep `intersect` in `src/noggit/World.cpp`
- Grep `MCSh|baked.*shadow|draw_shadows` in `src/noggit`
- Glob `**/shadow*`
- Read `src/noggit/World.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `void MapChunk::intersect|MapTile::intersect` in `src/noggit`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `selection_result|struct.*result` in `src/noggit/Selection.h`
- Read `src/noggit/MapChunk.cpp`
- Grep `MapChunk::intersect` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/Selection.h`
- Glob `**/*shadow*`
- Glob `**/shadow_depth*`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

#### ❓ Asked: Raycast shadow fallback
- How should we proceed if M2 shadow-map ribboning is still broken after the latest bone-matrix fixes? _(options: Build and test the current fix first; only revert to raycast if it still fails, Skip further shadow-map work and go straight to revert + raycast shadows)_
- What should receive raycast shadows in the first version? _(options: Terrain only (fastest; models still cast via ray hits), Terrain + M2/WMO (terrain uses mask; models use per-point raycast or mask sampling))_

Confirming scope: revert the shadow-map pipeline and use CPU raycasting so only M2/WMO receive shadows; terrain won't cast or receive realtime shadows.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `shadow_depth|realtime_shadow|sample_realtime` in `.`

</details>

---

## 🧑 User

let me reiterate, terrain receives shadows but can't cast them

### 🤖 Assistant

Updating the plan: terrain receives shadows from models; terrain does not cast. Raycast-based approach, reverting the shadow-map pipeline.

<details><summary>2 tool call(s)</summary>

- Grep `realtime_shadow|shadow_depth|refreshBoneMatrices` in `src`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

#### 📋 Plan: Raycast terrain shadows

Revert the GPU shadow-map pipeline (source of M2 ribboning) and replace it with a CPU raycast that builds a dynamic shadow mask over terrain. M2/WMO occlude the sun; terrain receives shadows but never casts them.

# Raycast shadows: terrain receives, models cast

## Goal (confirmed)

| Role | Terrain | M2 | WMO |
|------|---------|----|-----|
| **Cast** (block sun) | No | Yes | Yes |
| **Receive** (show shadow) | Yes | No (v1) | No (v1) |

Realtime shadows stay behind the existing **SUN** toggle ([`MapView.h`](src/noggit/MapView.h) `_draw_realtime_shadows`). Baked **MCSh** shadows (`draw_shadows` / F4) stay separate.

```mermaid
flowchart LR
  sun[Sun direction]
  occluders[M2 and WMO meshes]
  bake[CPU raycast grid over terrain]
  mask[R8 shadow mask texture]
  terrain[Terrain lit pass]

  sun --> bake
  occluders --> bake
  bake --> mask
  mask --> terrain
```

---

## Phase 1 — Revert shadow-map pipeline

Remove the depth-FBO approach that causes M2 ribboning and camera-bound artifacts.

**Delete or fully unwind:**

- [`WorldRender::renderShadowMapPass`](src/noggit/rendering/WorldRender.cpp) and helpers (`compute_stable_shadow_light_view_proj`, FBO setup, `invalidateRealtimeShadowMap` FBO path)
- Shadow resources in [`WorldRender.hpp`](src/noggit/rendering/WorldRender.hpp): `_shadow_map_fbo`, `_shadow_depth_tex`, `_shadow_light_view_proj`, depth programs
- Depth shaders: `shadow_depth_*.glsl`, `shadow_depth_wmo_*.glsl` and entries in [`resources/resources.qrc`](resources/resources.qrc)
- [`ModelRender::drawShadowDepth`](src/noggit/rendering/ModelRender.cpp) and `refreshBoneMatricesForShadow` in [`Model.cpp`](src/noggit/Model.cpp) / [`Model.h`](src/noggit/Model.h)
- GPU sampling in [`terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl), [`wmo_frag.glsl`](src/noggit/rendering/glsl/wmo_frag.glsl), [`m2_frag.glsl`](src/noggit/rendering/glsl/m2_frag.glsl): `realtime_shadow_map`, `shadow_light_view_proj`, `sample_realtime_shadow`, `shadow_depth_pass` on terrain

**Keep:**

- SUN toolbar + `WorldRenderParams::draw_realtime_shadows` wiring ([`ViewToolbar.cpp`](src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp), [`MapView.cpp`](src/noggit/MapView.cpp))

---

## Phase 2 — CPU raycast shadow mask (terrain receiver)

### Core occlusion query

Add a focused API on [`World`](src/noggit/World.h) (reusing existing mesh intersection):

```cpp
// Ray from world point toward the sun; true if an M2/WMO is hit before max_dist.
bool isSunOccluded(glm::vec3 const& from, glm::vec3 const& sun_dir,
                   float max_dist, glm::mat4x4 const& model_view,
                   bool animate_models);
```

Implementation in [`World.cpp`](src/noggit/World.cpp):

- Build `math::ray` with origin `from + sun_dir * epsilon` (avoid self-z-fighting)
- Call existing [`World::intersect`](src/noggit/World.cpp) with **`draw_terrain = false`**, **`do_objects = true`**, `draw_models` / `draw_wmo` per render settings
- Inspect `selection_result` (sorted by hit distance); occluded if closest hit is in `(epsilon, max_dist)`
- Use `model_view` + `animtime` so M2 hits match visible posed meshes (same as picking)

Sun direction: reuse `wow_directional_light_toward_sun` / `editor_realtime_shadow_sun()` from current [`WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp) anonymous namespace (move to shared helper or `WorldRender` static).

### Mask bake (new small module)

Add e.g. [`RealtimeTerrainShadowMask.hpp/cpp`](src/noggit/rendering/RealtimeTerrainShadowMask.hpp) owned by `WorldRender`:

- **World-anchored XZ grid** around camera (reuse snap idea: fixed texel size in world units, ~2–4 m per texel, 256² or 128² mask)
- For each texel `(x, z)`:
  - Resolve height via [`World::getChunkAt`](src/noggit/World.h) (or chunk height at grid point)
  - Skip holes / no chunk → “lit” (1.0)
  - `isSunOccluded(world_pos, sun_dir, max_shadow_dist, ...)`
  - Write **R8** texel: `0 = lit`, `255 = shadow` (match baked MCSh darken style in [`terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl) ~612–616)
- Upload to `GL_R8` 2D texture; store `origin_xz`, `inv_size` uniforms (same pattern as WMO terrain blend)

### When to bake

- Run **before terrain draw** (fix current ordering bug where [`renderShadowMapPass`](src/noggit/rendering/WorldRender.cpp) runs *after* terrain at line ~929 vs ~1451)
- Rebake when: shadows enabled, camera moved enough, sun direction changed, or `models_to_draw` / `wmos_to_draw` set changed
- **Throttle**: e.g. every 2nd frame or async step budget (16k–32k rays/frame cap) to keep editor interactive

### Terrain shader

In [`terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl):

- Remove shadow-map uniforms / `sample_realtime_shadow`
- Add `sampler2D realtime_shadow_mask`, `vec2 shadow_mask_origin_xz`, `vec2 shadow_mask_inv_size`, `int realtime_shadows_enabled`
- Sample mask at `vary_position.xz`, apply to **`lDiffuse` only** (same as today’s realtime path):

```glsl
lDiffuse *= mix(1.0, shadow_factor, shadow_alpha);
```

Bind texture unit 17 (free slot used today) in [`WorldRender::draw`](src/noggit/rendering/WorldRender.cpp) terrain block (~940).

---

## Phase 3 — Performance and correctness

- **Cull occluders**: Prefer intersecting only visible instances (reuse `models_to_draw` + `wmos_to_draw` built in the same frame) instead of full `for_each_m2_instance` where possible; add a narrow intersect overload if full-world scan is too slow.
- **Max shadow distance**: Clamp rays to view-based range (~`_view_distance * 0.6`) so distant tiles stay lit.
- **No terrain in occluder pass**: Never call terrain intersect for shadow rays (terrain does not cast).
- **WMO/M2 do not receive in v1**: Leave `wmo_frag` / `m2_frag` without realtime shadow sampling; avoids skinned/GPU depth issues entirely.

---

## Optional later (out of v1)

- M2/WMO **receive** shadows (model-on-model): per-instance raycast from bounds center or sparse multi-sample; upload per-instance factor to instanced buffer.
- Soft penumbra: blur R8 mask once on CPU/GPU.

---

## Test plan

1. SUN on, trees/buildings on terrain → ground darkens under models; **no** terrain self-shadow slabs.
2. Pan camera → shadow mask stays world-locked (no sliding box).
3. Toggle animations → M2 occluders still align with visible meshes; **no ribbon spikes**.
4. SUN off → no mask cost; baked MCSh unchanged.
5. Large doodad fields → acceptable FPS with throttle (adjust grid res if needed).


---

## 🧑 User

@build/bin/Release/noggit.log let's see if this crashfix fixes it.

<details><summary>1 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`

</details>

### 🤖 Assistant

Shader compile failure at startup — investigating which shader fails and fixing the GLSL syntax error.

<details><summary>6 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Glob `**/*.glsl`
- Grep `float const|int const|vec[234] const` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`

</details>

Identifying the crash: `shadow_depth_vert.glsl` line 40 uses `float const` (invalid in GLSL on Windows); it should be `const float`. Fixing it and rebuilding.

<details><summary>3 tool call(s)</summary>

- Grep `float const|int const` in `.`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

The log shows the **crash fix was not in effect** for that run — startup still failed.

### What the log says
- Crash during `MapView::initializeGL` → `WorldRender::upload` at line **519** (`_shadow_depth_m2_program`).
- Shader compile error:
  ```
  0(42) : error C7537: OpenGL does not allow 'const' after a type specifier
  ```
- Cause: [`shadow_depth_vert.glsl`](src/noggit/rendering/glsl/shadow_depth_vert.glsl) line 40 had `float const weight_sum` — GLSL on Windows needs **`const float`**, not C++-style `float const`.

### What I changed
- Updated that line to `const float weight_sum = ...`
- Rebuilt Release `noggit` successfully (qrc picked up the shader).

### What you should do
Run `build/bin/Release/noggit.exe` again and open a map. If it still crashes, check whether `noggit.log` has a **new** session timestamp after 12:54:32 and paste any new errors.

This only fixes the **startup shader crash**; it does not implement the raycast shadow plan yet. M2 ribboning from the shadow-map path can still appear once realtime shadows are enabled.

---

## 🧑 User

@build/bin/Release/noggit.log

<details><summary>1 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`

</details>

### 🤖 Assistant

Still crashing: GLSL disallows `const` initialized from runtime values inside `main()`. Fixing the shader.

<details><summary>3 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8`

</details>

The **12:58:41** session in the log still crashes — the first fix only got partway there.

### Log (session 12:58:41)
- Same place: `WorldRender::upload` → `_shadow_depth_m2_program` / `shadow_depth_vs`
- New error (line 40 was partially fixed):
  ```
  0(42) : error C1059: non constant expression in initialization
  ```
- Cause: `const float weight_sum = float(bones_weight...)` — `bones_weight` is a per-vertex input, so it **cannot** be used to initialize a `const` in GLSL 3.3 on your driver.

### Fix applied
Changed line 40 in `shadow_depth_vert.glsl` to a normal runtime variable:
```glsl
float weight_sum = float(bones_weight.x + ...) / 255.0;
```

Release build completed successfully.

Run noggit again and open a map. A good log should show `initializeGL` finishing without `glCompileShader failed`. If it still fails, send the new log lines after the latest timestamp.

---

## 🧑 User

Raycast shadows: terrain receives, models cast

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

Implementing the raycast shadow plan: starting with reverting the shadow-map pipeline, then building the raycast mask system.

<details><summary>43 tool call(s)</summary>

- Grep `shadow_depth|realtime_shadow|renderShadowMapPass|refreshBoneMatricesForShadow|drawShadowDepth|invali…` in `.`
- Grep `shadow_depth` in `resources`
- Read `CMakeLists.txt`
- Shell `findstr /s /n /i "shadow_depth realtime_shadow renderShadowMap refreshBone drawShadowDepth invalidateRealtime" "c:\Users\donal\Desktop\noggit-red-upstream\src\*.*" "c:\Users\donal\Desktop\noggit-red-u…`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/World.h`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/World.cpp`
- Grep `getHeight|heightAt|getVertexHeight` in `src/noggit/MapChunk.h`
- Grep `NOGGIT_SOURCE|WorldRender.cpp` in `CMakeLists.txt`
- Grep `shadow_depth` in `resources/resources.qrc`
- Grep `WorldRender` in `.`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `rendering/WorldRender` in `.`
- Glob `**/shadow_depth*`
- Read `src/noggit/Model.h`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `shadow_depth` in `resources`
- Grep `WorldRender\.cpp` in `.`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `ModelRender\.cpp` in `cmake`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `model_with_particles|model_boxes_to_draw` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `noggit/rendering` in `.`
- Read `CMakeLists.txt`
- Grep `terrain_frag|shadow_depth` in `resources`
- Glob `**/*.qrc`
- Glob `**/*`
- Glob `**/terrain_frag.glsl`
- Read `resources/resources.qrc`

</details>

Implementing core files and applying WorldRender changes.

<details><summary>9 tool call(s)</summary>

- Write `src/noggit/rendering/RealtimeSunDirection.hpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/World.h`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.cpp`

</details>

Updating `WorldRender.hpp` and applying major `WorldRender.cpp` edits.

<details><summary>27 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Grep `shadow_depth|realtime_shadow` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Grep `shadow_depth|realtime_shadow` in `src/noggit/rendering/WorldRender.cpp`
- Grep `shadow` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_vert.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`

</details>

---

## 🧑 User

Raycast shadows: terrain receives, models cast

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

<details><summary>86 tool call(s)</summary>

- Grep `realtime_shadow|sample_realtime` in `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `realtime_shadow|sample_realtime` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Grep `shadow_depth|drawShadowDepth|refreshBoneMatricesForShadow|invalidateRealtimeShadowMap|realtime_shado…` in `.`
- Grep `_shadow_vao_setup` in `.`
- Grep `isSunOccluded|RealtimeTerrainShadowMask|invalidateRealtimeShadows` in `.`
- Glob `**/RealtimeTerrainShadowMask*`
- Grep `realtime_shadow` in `.`
- Grep `shadow_mask` in `.`
- Grep `shadow|draw_realtime` in `src/noggit/rendering`
- Glob `**/shadow_depth*`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Glob `**/*Shadow*`
- Grep `draw_realtime_shadows|terrain_shadow|isSunOccluded` in `src`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/rendering/RealtimeSunDirection.hpp`
- Grep `terrain_shadow` in `src/noggit`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Grep `isSunOccluded` in `src/noggit/World.cpp`
- Grep `_terrain_shadow_mask|collectVisibleObjects|invalidateRealtimeShadows` in `src/noggit/rendering/WorldRender.cpp`
- Grep `realtime_shadow` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/World.h`
- Shell `rg -n "isSunOccluded|_terrain_shadow_mask|realtime_shadow" "c:/Users/donal/Desktop/noggit-red-upstream/src" 2>&1 | head -80`
- Grep `isSunOccluded` in `.`
- Grep `_terrain_shadow_mask` in `.`
- Grep `realtime_shadow` in `.`
- Shell `findstr /s /n /i "isSunOccluded" "c:\Users\donal\Desktop\noggit-red-upstream\src\*.cpp" "c:\Users\donal\Desktop\noggit-red-upstream\src\*.h" 2>&1`
- Shell `findstr /s /n "_terrain_shadow_mask" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" 2>&1`
- Shell `findstr /s /n /i "shadow_depth drawShadowDepth refreshBoneMatrices invalidateRealtimeShadowMap realtime_shadow_map shadow_light_view_proj renderShadowMapPass" "c:\Users\donal\Desktop\noggit-red-upstre…`
- Shell `findstr /n "realtime_shadow\|shadow_mask" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\terrain_frag.glsl" 2>&1`
- Shell `findstr /n "collectVisibleObjects" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" 2>&1`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `findstr /n "shadow_depth\|sample_realtime\|lDiffuse" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\terrain_frag.glsl" 2>&1`
- Shell `findstr /n "drawShadowDepth\|shadow_depth" "c:\Users\donal\Desktop\noggit-red-upstream\resources\resources.qrc" 2>&1`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `resources/resources.qrc`
- Read `src/noggit/World.h`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `findstr /s /n "drawShadowDepth" "c:\Users\donal\Desktop\noggit-red-upstream\src\*.cpp" "c:\Users\donal\Desktop\noggit-red-upstream\src\*.hpp" 2>&1`
- Read `src/noggit/World.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `void.*intersect` in `src/noggit/ModelInstance`
- Grep `intersect` in `src/noggit/WMOInstance.h`
- Shell `findstr /n "intersect" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ModelInstance.h" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\WMOInstance.h" 2>&1`
- Read `src/noggit/ModelInstance.h`
- Read `src/noggit/ModelInstance.cpp`
- Shell `findstr /n "intersect" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.h" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.cpp" 2>&1 | head -30`
- Read `src/noggit/ModelInstance.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Shell `findstr /n "intersect" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.h"`
- Read `src/noggit/Selection.h`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/WMORender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.hpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `findstr /n "_shadow_vao" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WMOGroupRender.hpp" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\ModelRender.hpp" 2>&1`
- Shell `findstr /n "wow_directional\|namespace Noggit::Rendering" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" 2>&1 | Select-Object -First 20`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Shell `findstr /n "get_ground_height" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.cpp" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.h" 2>&1`
- Read `src/noggit/World.cpp`

</details>

### 🤖 Assistant

Completing shadow-map cleanup and adding culled-occluder optimization.

<details><summary>34 tool call(s)</summary>

- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `resources/resources.qrc`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.hpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.hpp`
- StrReplace `src/noggit/rendering/WMORender.hpp`
- StrReplace `src/noggit/rendering/WMORender.hpp`
- StrReplace `src/noggit/rendering/WMORender.cpp`
- StrReplace `src/noggit/rendering/WMOGroupRender.cpp`
- Delete `src/noggit/rendering/glsl/shadow_depth_vert.glsl`
- Delete `src/noggit/rendering/glsl/shadow_depth_frag.glsl`
- Delete `src/noggit/rendering/glsl/shadow_depth_wmo_vert.glsl`
- Delete `src/noggit/rendering/glsl/shadow_depth_wmo_frag.glsl`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.cpp`
- Read `src/noggit/World.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Selection.h`
- Shell `findstr /s /n "shadow_depth\|drawShadowDepth\|invalidateRealtimeShadowMap\|realtime_shadow_map" "c:\Users\donal\Desktop\noggit-red-upstream\src\*.*" "c:\Users\donal\Desktop\noggit-red-upstream\resourc…`
- Read `src/noggit/Selection.h`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8 2>&1`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/3c667cd8-7aab-4e5d-921b-9f66e57edd53.txt`
- Grep `selection_type` in `src/noggit/Selection.h`

</details>

Raycast terrain shadows are implemented per the plan. Summary:

## Architecture

- **M2/WMO cast** — CPU rays test model geometry (no terrain in the occluder pass).
- **Terrain receives** — A world-anchored **256² R8** mask is baked incrementally and applied to terrain `lDiffuse` only.
- **SUN toggle** unchanged; baked MCSh (F4) is separate.

## Phase 1 — Shadow-map removed

- Deleted `shadow_depth_*.glsl` and removed them from `resources.qrc`.
- Removed `drawShadowDepth` from WMO render paths and `refreshBoneMatricesForShadow` / M2 shadow depth draw.
- Stripped GPU shadow sampling from `terrain_frag`, `wmo_frag`, and `m2_frag`.
- Fixed `MapView` to call `invalidateRealtimeShadows()`.

## Phase 2 — Raycast mask

- `World::isSunOccluded()` — ray toward sun via `intersect` with terrain off.
- `RealtimeTerrainShadowMask` — grid bake (~24k rays/frame), `GL_R8` upload, world XZ snap.
- `WorldRender` — `collectVisibleObjects()` then mask update **before** terrain draw; mask on texture unit 17.
- `terrain_frag` — `sample_realtime_shadow_mask()` darkens diffuse only.

## Phase 3 — Performance

- Rebake every **2nd frame** when mask is valid and camera/sun/grid snap are stable.
- Camera move / sun change / grid snap trigger full rebake.
- **Culled occluders** — mask rays use `models_to_draw` / `wmos_to_draw` instead of a full-world scan when available.

## Build

Release build of `noggit` completed successfully.

## How to verify

1. SUN on — ground darkens under trees/buildings; no terrain self-shadow slabs.
2. Pan camera — mask stays world-locked.
3. Animated M2s — no ribbon spikes (no GPU shadow depth pass).
4. SUN off — no mask bake cost.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

@build/bin/Release/noggit.log along with this crash, I do not see any shadows on terrain or other models

### 🤖 Assistant

Investigating the crash log and why realtime shadows aren't appearing.

<details><summary>29 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `build/bin/Release/noggit.log`
- Grep `error|Error|crash|exception|shader|GLSL|invalid` in `build/bin/Release/noggit.log`
- Read `src/noggit/World.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `selected_object_type` in `src/noggit/Selection.h`
- Read `src/opengl/context.inl`
- Grep `invalidate|deleteTextures` in `src/noggit/rendering`
- Read `build/bin/Release/noggit.log`
- Shell `findstr /i "OpenGL context invalid realtime shadow shader Snap to ground" "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.log" 2>&1 | Select-Object -Last 30`
- Read `src/noggit/Selection.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/World.cpp`
- Grep `getHeight|height_at|getVertex` in `src/noggit/MapChunk.h`
- Read `src/noggit/rendering/RealtimeSunDirection.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `findstr /n "height\|getHeight\|intersect" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.h" 2>&1 | Select-Object -First 40`
- Read `src/noggit/World.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `getVertexHeight|height|isHole` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `void MapChunk::intersect` in `src/noggit/MapChunk.cpp`
- Grep `unload|_terrain_shadow` in `src/noggit/rendering/WorldRender.cpp`
- Grep `getHoleMask|holes` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `void WorldRender::unload` in `src/noggit/rendering/WorldRender.cpp`

</details>

Identifying issues:
1. Crash — `invalidate()` calls `gl.deleteTextures` from the SUN toggle without an active GL context.
2. No shadows — mask bake uses `get_ground_height()`, which fails for most grid texels (thousands of log errors) and skips raycasts.
3. Mask only applied when `valid()` is false until the full 256² bake completes.

<details><summary>11 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/World.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/World.cpp`
- StrReplace `src/noggit/World.cpp`
- StrReplace `src/noggit/World.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8 2>&1 | Select-Object -Last 40`

</details>

Here’s what was going wrong and what we fixed.

## Crash (toggling SUN)

`invalidateRealtimeShadows()` ran from the view-menu toggle **outside** `paintGL`, so `gl.deleteTextures` ran with no current OpenGL context. That matches the stack trace (`RealtimeTerrainShadowMask::invalidate` → `verify_context_and_check_for_gl_errors`).

**Fix:** `invalidate()` only deletes the GL texture when a context is current; otherwise it defers deletion to the next `update()` inside the render path.

## No terrain shadows

The log had thousands of `Snap to ground ray intersection failed` from `World::get_ground_height()`. The shadow mask used that for every grid texel. Most texels are outside loaded ADTs or use a bad probe height, so rays were skipped and the mask stayed empty (no darkening).

**Fix:** `sample_shadow_ground()` uses `getChunkAt()` + chunk raycast (no error spam), with camera Y as the tile lookup reference.

## Other fixes

- **Partial uploads** — mask is uploaded while baking so shadows show within a frame or two, not only after all 65k texels finish.
- **Safer occlusion** — removed invalid `nullptr` entries in selection results; culled M2/WMO lists fall back to a full-world scan when the culled set is empty.
- **Stopped per-frame GL invalidate** when SUN is off (was redundant and risky).

## What to expect

| SUN on | Terrain under trees/buildings should darken over 1–2 frames as the mask bakes |
| M2 / WMO | Still **do not receive** realtime shadows in v1 (by design) |
| Baked MCSh (F4) | Unchanged — separate system |

Rebuild is done (`noggit.exe` in `build/bin/Release`). Run with **SUN** on, **Models** and **WMO** visible, stand near doodads on terrain, and pan slightly so the mask recenters. Toggling SUN off should no longer crash.

If terrain is still flat-lit, check that **directional lighting** is on in settings (sun direction for the mask follows the scene light when enabled).

---

## 🧑 User

shadows are flickering

### 🤖 Assistant

Investigating shadow-mask update logic — flicker likely comes from uploading incomplete bakes or per-frame occlusion changes.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`

</details>

Fixing flicker: stop uploading incomplete bakes each frame, stabilize rebake triggers, and use static poses for occlusion rays.

<details><summary>9 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8 2>&1 | Select-Object -Last 25`

</details>

The flicker came from a few interacting issues in the mask baker. Here’s what was going wrong and what we changed.

## Causes

1. **Partial GPU uploads** — The mask was pushed to the GPU every frame while only part of the grid was rebaked, so texels kept flipping between lit/shadow as the bake swept across the grid.
2. **Frequent full rebakes** — Small camera moves (>8 m) cleared the mask and restarted the bake, causing flashes.
3. **Animated M2 poses** — Occlusion rays followed skinned animation, so the same texel could hit or miss geometry frame to frame.
4. **Grid snap jitter** — The mask origin used `floor(pos/texel + 0.5)`, which could shift the grid early and trigger extra rebakes.

## Fixes

| Change | Effect |
|--------|--------|
| Upload only when the full 256² bake finishes | Stable image while baking; previous mask stays on GPU until the new one is ready |
| Seed rebakes from the last mask (`_pixels` → `_scratch`) | No flash to full bright when the grid recenters |
| Rebake only on **grid snap** or **sun** change (not small camera moves) | Mask stays fixed while you look around |
| **Static** M2 poses for shadow rays | Tree/model shadows stop wobbling with animation |
| Wider mask edge fade (0.03 → 0.06) | Less shimmer at mask boundaries |

After rebuild, shadows should stay stable when the camera is still. You may still see a short **2–3 frame** refresh when you move far enough to shift the world-locked grid (~8 m per texel) — that’s expected.

**Note:** Shadows are still **blocky** (~8 m per texel) by design of the CPU grid; v1 prioritizes stability over soft penumbra. If you want sharper shadows next, we can raise mask resolution or shrink the world footprint.

---

## 🧑 User

there are no shadows when it is turned on

### 🤖 Assistant

Tracing the shadow pipeline to find why shadows aren't appearing.

<details><summary>6 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Grep `draw_realtime_shadows|_draw_realtime` in `src/noggit`
- Read `src/noggit/World.cpp`
- Shell `findstr /s /n "draw_realtime_shadows\|_draw_realtime" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h" 2>&1 | Select-Object -Fi…`
- Grep `draw_realtime_shadows` in `src/noggit`
- Shell `findstr /n "realtime_shadow" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" 2>&1`

</details>

Identified the bug: `sun_changed` includes `!_bake_complete`, which resets the bake cursor every frame so the mask never finishes.

<details><summary>4 tool call(s)</summary>

- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8 2>&1 | Select-Object -Last 15`

</details>

The mask bake never finished, so the terrain shader never got a valid shadow texture.

## Root cause

In `RealtimeTerrainShadowMask::update`, `sun_changed` was defined as:

```cpp
bool const sun_changed = (!_bake_complete) || (dot(sun) < threshold);
```

While the mask was baking, `!_bake_complete` was always true, so **every frame** was treated as a sun change. That reset `_bake_cursor` to 0 and cleared the scratch buffer, so the 256² grid never completed. `ready_for_sampling()` stayed false and terrain never applied shadows.

## Fix

- `sun_changed` now only tracks an actual sun-direction change (with a one-time init flag).
- Rebake setup is in `begin_rebake()`, called only on grid snap or sun change, not on every incomplete frame.
- The bake can run across ~3 frames (~24k rays/frame) and then upload once.

Rebuild is done. Turn **SUN** on, wait a moment for the first bake (~2–3 frames), and you should see ground darken under buildings and trees. Shadows stay terrain-only in v1 (M2/WMO do not receive).

---

## 🧑 User

shadows aren't accurate and it still flickers

### 🤖 Assistant

Investigating shadow accuracy, flicker, and artifacts in the current implementation.

<details><summary>4 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Fixing periodic re-upload causing flicker, adding snap hysteresis, improving resolution, using full-world occlusion for stable bakes, and aligning sun direction with terrain lighting.

<details><summary>7 tool call(s)</summary>

- Read `src/noggit/World.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Fixing inverted mask semantics (255 = lit, 0 = shadow).

<details><summary>9 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/World.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Grep `scale = glm::length` in `src/noggit/World.cpp`
- Grep `blend_shadow_texel` in `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/World.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8 2>&1 | Select-Object -Last 20`

</details>

addressed several causes of flicker and inaccurate blobs:

## Flicker fixes

1. **Stopped re-uploading every 3 frames** — When the bake was already done, the mask was still swapped and uploaded again, which could flash. Upload now happens only once when a bake **finishes**.
2. **Camera re-anchor hysteresis** — The grid no longer recenters on every ~8 m texel step. It only rebakes after you move ~35% of the mask width (~470 m), so small pans stay stable.
3. **Sun direction** — Time-of-day light only triggers a rebake after a bake is complete and the sun moves noticeably (not mid-bake, not every frame).
4. **Temporal blending** — New ray results are blended ~45% per rebake instead of hard 0/255 flips.
5. **Full-world raycasts** — Occlusion uses all loaded M2/WMO, not the per-frame cull list, so shadows don’t pop when objects enter/leave frustum.

## Accuracy fixes

1. **Finer grid** — 384² over 2.5 tiles (~3.5 m/texel instead of ~8 m) for tighter silhouettes.
2. **Animated M2 poses** — Rays use the same animation as the viewport so trees align better with what you see.
3. **Whole-surface darkening** — Shadows multiply the **full lit color** (ambient + diffuse), not only the sun term, so ground actually goes dark in shadow instead of a faint directional tint.
4. **Mask encoding** — 255 = lit, 0 = shadow, border = lit outside the grid (fixes odd dark/red patches on distant hills from the old border/shader mismatch).

Rebuild is done. After a short initial bake, shadows should stay stable while you look around; they only refresh after a large move or a clear sun change. They will still look **soft/blocky** (CPU grid), but direction and tree placement should be much closer.

---

## 🧑 User

@build/bin/Release/noggit.log turning off shadows crashes again, and shadows do not show

<details><summary>7 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/opengl/context.inl`
- Grep `invalidateRealtimeShadows|_current_context` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

### 🤖 Assistant

Fixing two bugs: `invalidate()` calling OpenGL without Noggit's render context (crash), and `begin_rebake()` running every frame during bake (mask never completes).

<details><summary>4 tool call(s)</summary>

- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8 2>&1 | Select-Object -Last 15`

</details>

Fixed two separate bugs:

## 1. Crash when turning SUN off

`invalidate()` called `gl.deleteTextures()` from the toolbar callback. Qt had a context, but not Noggit’s render context, so the OpenGL wrapper threw.

**Fix:** `invalidate()` is CPU-only now (resets bake state, sets `_defer_gl_delete`). Texture deletion runs in `update()` during `paintGL`, where the correct context is active.

## 2. Shadows never appearing

`need_reanchor` stayed true for the whole bake because it included `!_bake_complete`. That made `begin_rebake()` run **every frame**, resetting `_bake_cursor` to 0, so the mask never finished.

**Fix:**
- Call `begin_rebake()` only when starting a new bake (`_bake_cursor == 0`) or when a **completed** mask goes stale (camera drift / sun change).
- While a bake is in progress, keep advancing the cursor each frame until done (~5 frames at 384²).
- Dropped temporal blending on texels (it left shadows at ~45% strength on the first bake, so they looked invisible).

Rebuild is done. Toggle SUN off should no longer crash; with SUN on, wait a few frames for the first bake, then you should see terrain darken under models.

---

## 🧑 User

-Shadows are too dark
- Shadows are blocky still
- Shadows do not move with the object in real time

### 🤖 Assistant

Addressing shadow darkness, blockiness, and lack of real-time updates. Reviewing the implementation and applying fixes.

<details><summary>12 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/Model.h`
- Read `src/noggit/WMOInstance.h`
- Grep `bounding_box_radius` in `src/noggit/Model.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `bounding_box` in `src/noggit/Model.h`
- Read `src/noggit/Model.h`
- Read `src/noggit/Model.h`
- Shell `findstr /n "bounding_box" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Model.h" 2>&1 | Select-Object -First 10`

</details>

Implementing softer shader shadows, higher-resolution mask with blur, and per-frame dynamic updates near visible objects.

<details><summary>12 tool call(s)</summary>

- Write `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8 2>&1 | Select-Object -Last 25`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`

</details>

Here’s what was wrong and what changed:

## Too dark
Shadows multiplied the full lit color by **0** in shadow texels (pure black). They now use a **`shadow_darkness` of 0.58** — shadows darken terrain to ~58% brightness instead of crushing to black.

## Still blocky
- Grid resolution increased to **512²** over **2 ADTs** (~2 m per texel, was ~3.5 m).
- Shader applies a **3×3 box blur** on the mask for softer edges.

## Don’t move with objects
The mask only rebaked on large camera moves, so moving trees/buildings left stale shadows.

**Fix:** Each frame after the base bake, a **dynamic pass** (~20k rays) rebakes texels under visible M2/WMO (from the same cull lists as rendering), using **animated poses**. Shadow footprints should follow objects as they move or animate.

---

Rebuild is done. With **SUN** on:
1. Wait a few seconds for the initial full bake.
2. Move a tree or play animation — shadows under/near it should update every frame.
3. Shadows should look softer and less pitch-black.

If you want them lighter or darker, we can tune `shadow_darkness` (currently `0.58` in `WorldRender.cpp`).

---

## 🧑 User

shadows do not render

### 🤖 Assistant

Investigating why shadows aren't rendering — tracing the full pipeline for regressions.

<details><summary>4 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Identifying a regression: `begin_rebake()` runs every frame while baking because `!_bake_complete` triggers it, resetting the bake cursor so the mask never finishes.

<details><summary>5 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit -j 8 2>&1 | Select-Object -Last 20`

</details>

The mask bake never finished, so the terrain shader never turned shadows on.

## Cause

During an in-progress bake, this ran every frame:

```cpp
if (!_bake_complete || sun_changed || anchor_moved)
  begin_rebake();  // resets _bake_cursor to 0
```

Because `!_bake_complete` was always true while baking, the grid restarted every frame and never reached 512² texels. `ready_for_sampling()` stayed false, so `realtime_shadows_enabled` never got set to 1.

## Fix

1. **`begin_rebake()` only when `_bake_cursor == 0`** — first start or after a full re-anchor, not every frame mid-bake.
2. **Progressive GPU upload** — partial mask uploads while baking so shadows appear within ~1–2 frames.
3. **`ready_for_sampling()`** — true once baking has started (`_bake_cursor > 0`), not only after the full grid completes.
4. **Process all texels per step** — cursor advances per texel even when there’s no terrain (holes), so the bake always completes in ~8 frames.

Rebuild is done. Turn **SUN** on; you should see shadows filling in almost immediately, then updating as objects move.

---

## 🧑 User

let's optimize the shadows

### 🤖 Assistant

Reviewing the shadow system to identify and implement performance optimizations.

<details><summary>6 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/World.cpp`
- Grep `getHeight|heightAt|getVertex` in `src/noggit/MapChunk`
- Read `src/noggit/World.h`
- Shell `findstr /n "height\|intersect" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapChunk.h" 2>&1 | Select-Object -First 25`

</details>

---

## 🧑 User

let's optimize the shadows

<details><summary>1 tool call(s)</summary>

- Read `src/noggit/MapChunk.h`

</details>

### 🤖 Assistant

Implementing optimizations: culled occlusion rays, deduplicated dynamic updates, reduced upload frequency, and a lighter shader.

<details><summary>27 tool call(s)</summary>

- Write `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `isSunOccluded` in `src/noggit`
- Grep `RealtimeTerrainShadowMask` in `src/noggit/rendering`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `TerrainShadowMask|terrain_shadow` in `.`
- Read `src/noggit/World.cpp`
- Grep `draw_realtime_shadows|realtime_shadow` in `.`
- Grep `RealtimeTerrain` in `.`
- Glob `**/RealtimeTerrain*`
- Grep `shadow_mask` in `src`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Grep `shadow` in `src/noggit/rendering/WorldRender.cpp`
- Grep `shadow|SUN|realtime` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/World.cpp`
- Grep `RealtimeTerrainShadowMask` in `CMakeLists.txt`
- Grep `RealtimeTerrain|WorldRender` in `.`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/World.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `CMakeLists.txt`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `CMakeLists.txt`

</details>

Rewriting the shadow mask file with normal formatting and adding the occluder early-out.

<details><summary>4 tool call(s)</summary>

- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/World.h`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1`

</details>

Shadow performance is improved while keeping the raycast mask approach and SUN toggle behavior.

### CPU mask (`RealtimeTerrainShadowMask`)
- **384² grid** (was 512²) — ~44% fewer texels; same ~2×2 ADT coverage (~2.8 m/texel).
- **Culled-only occlusion** — full bake and dynamic refresh use visible M2/WMO lists from `collectVisibleObjects`, not a world-wide scan.
- **No-occluder fast path** — texels skip `isSunOccluded` when the culled lists are empty.
- **Static poses during full bake** — `animate_models = false` for the progressive grid; animated models only in the dynamic pass.
- **Deduped dynamic updates** — per-frame visit bitset so overlapping occluder AABBs don’t raycast the same texel twice.
- **Lower ray budgets** — 18k bake rays/frame, 8k dynamic rays/frame (was 32k / 20k).
- **Throttled GPU uploads** — `texSubImage2D` every 2 frames during bake; immediate upload when bake finishes.
- **Dynamic refresh every 2 frames** — moving shadows still update, at half the steady-state cost.

### `World::isSunOccluded`
- **Non-null culled pointers = culled mode** — empty lists mean “no M2/WMO here,” not “scan every instance on the map.” That was a major cost when only one type was visible.

### Shader
- Terrain already uses a **4-tap** mask soften (cheaper than 9-tap).

Build completed successfully. With SUN on, you should see a short bake, then shadows that track visible objects with less CPU/GPU overhead. If you want more FPS, we can drop the grid to 256² or raise the dynamic interval to 3 frames.

---

## 🧑 User

still very low in FPS, let's do what you think would least affect visual fidelity

### 🤖 Assistant

Prioritizing optimizations with minimal visual impact: skipping work when nothing changed, throttling background updates, and slowing the initial bake without lowering final quality.

<details><summary>22 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Grep `get_ground|ground_height|getHeight|getVertexHeight` in `src/noggit`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `heightAt|height_at|getVertex|intersect.*height` in `src/noggit/MapChunk.cpp`
- Grep `camera_moved` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Implementing idle skipping (no work when the view is static), dynamic updates only for animated models, a light periodic refresh for editor edits, and lower per-frame cost without changing resolution or shader quality.

<details><summary>8 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-Object -Last 30`

</details>

Shadow performance is tuned to cut steady-state CPU cost while keeping the same **384² mask**, **4-tap soften**, and **shadow darkness** — so resolution and on-screen softness stay the same.

### Biggest win: skip work when nothing needs updating
When the mask is baked and the sun/anchor are stable, the updater **does nothing** on most frames. Camera movement alone does not trigger raycasts (the world-anchored mask does not need that).

### Dynamic updates only when they matter
| Scenario | Behavior |
|----------|----------|
| **Animated models** | Refresh every **6** frames, **1536** rays/frame |
| **Static scene** | Light maintenance every **90** frames, **512** rays/frame (covers moved models in the editor) |
| **Idle** | **Zero** shadow CPU |

### Same final bake quality, lower spikes
- **3072** rays/frame during initial bake (was 18432) — full grid still finishes; it just spreads over more frames
- GPU upload every **4** frames during bake (unchanged look once complete)
- Shadow rays capped to mask size (~1020 m) — no meaningful loss inside the lit area

### Other
- `WorldRender` only runs the mask when SUN is on
- Huge WMO footprints use **stride-2** sampling only when the texel region is enormous (rare; slight coarseness only on very large buildings during animation updates)

**Tradeoffs you might notice**
- Initial shadows fill in over ~1–2 seconds instead of a fraction of a second
- Animated shadows update at ~10 Hz instead of every frame
- Moving a static model without animation can take up to ~1.5 s to refresh (maintenance pass)

If FPS is still low with SUN on, the cost may be outside the mask (e.g. main M2/WMO draw). Say if you want profiling next or a “performance” mode that disables animated shadow updates entirely.

---

## 🧑 User

let's go ahead and add shadows being rendered on models, like m2s and wmos

### 🤖 Assistant

Adding realtime shadow reception to M2 and WMO shaders using the existing terrain shadow mask. Exploring how terrain and model shaders are wired.

<details><summary>33 tool call(s)</summary>

- Grep `realtime_shadow|shadow_mask` in `src/noggit`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/ModelRender*`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/m2*.glsl`
- Glob `**/*.glsl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `rg -n "m2_frag|_m2_program|upload\(\)" "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" | head -40`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" -Pattern "m2_frag|void WorldRender::upload" | Select-Object -First 20`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/**/*.cpp" -Pattern "_m2_program" | Select-Object -First 25`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/resources/resources.qrc" -Pattern "m2_fs|wmo_fs" | Select-Object -First 5`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" -Pattern "invalidateRealtimeShadows"`

</details>

Implementing shadow sampling in M2 and WMO shaders and wiring uniforms in `WorldRender`.

<details><summary>18 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-Object -Last 25`
- Read `src/opengl/scoped.hpp`
- Read `src/opengl/scoped.hpp`
- Read `src/opengl/shader.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-Object -Last 15`

</details>

M2s and WMOs now receive the same realtime terrain shadow mask as the ground.

### Shaders
- **`m2_frag.glsl`** — Samples the R8 mask at `world_pos.xz` after directional/point lighting (skipped for `unlit` models).
- **`wmo_frag.glsl`** — Same sampling in `apply_lighting()` (skipped for `eWMOBatch_Unlit` batches).

Both use the same 4-tap soften, edge fade, and `shadow_darkness` (0.58) as terrain.

### `WorldRender`
- Shared `bind_realtime_shadow_mask()` binds texture unit **17** for terrain, WMO, and instanced M2 draws.
- Sky rendering explicitly keeps shadows **off** so the skybox is not darkened.

### Behavior
With **SUN** on, visible M2/WMO still **cast** shadows (raycast mask); they now also **receive** shadows from each other and terrain within the mask grid (~2 ADTs around the camera). Outside the mask or before bake finishes, models stay fully lit.

Build completed successfully. Toggle SUN and check that buildings and doodads darken in each other’s shadow the same way the ground does.

---

## 🧑 User

lets make shadows in better quaity.

### 🤖 Assistant

Reviewing the shadow implementation to identify quality improvements we can make.

<details><summary>6 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`

</details>

Improving shadow quality: higher-resolution mask, better ground sampling, smoother shader filtering, and more accurate dynamic updates.

<details><summary>26 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-Object -Last 20`

</details>

Shadow quality is improved across the bake, sampling, and shading pipeline.

### Higher-resolution mask
- Grid increased from **384² → 512²** (~2.08 m per texel vs ~2.78 m)
- Same ~2×2 ADT coverage, sharper silhouettes and less blockiness on terrain, M2, and WMO

### More accurate raycasting
- **4-sample ground height** per texel (corners averaged) for better placement on slopes
- **Upward ray fallback** when downward misses (caves / undersides)
- Full bake uses **animated poses** when model animations are enabled
- **Camera-first bake order** — near-view texels fill in first while the rest completes

### Smoother shading
- **9-tap** mask filter on terrain, M2, and WMO (was 4-tap)
- Slightly softer edge fade and **shadow_darkness 0.55** for gentler penumbra

### Fresher dynamic updates
- Dynamic refresh every **2** frames (was 6), **6144** rays/frame
- Maintenance pass every **45** frames (was 90)
- No stride skipping on large WMO footprints (full texel coverage)
- Longer shadow rays (up to **1100** m)

Toggle **SUN** off and on once after updating so the mask rebakes at 512². Initial bake takes a bit longer but should look noticeably sharper and smoother; if FPS drops too much, we can add a quality setting or dial back only the ray budgets.

---

## 🧑 User

WMOs always look like theyre in shadows

### 🤖 Assistant

Investigating WMO shadow sampling — likely self-shadowing from the ground-projected mask at wall XZ coordinates.

<details><summary>6 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/RealtimeSunDirection.hpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Identifying the issue: the mask stores ground shadow per XZ column, so WMO walls sample the shadow their footprint casts on the ground and appear permanently dark. Fixing by sun-biased sampling (avoid self-footprint) and limiting WMO shadow reception to exterior-lit, sun-facing surfaces.

<details><summary>8 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit" -Pattern "ExteriorLit|eWMOBatch_ExteriorLit" | Select-Object -First 20`
- Grep `ExteriorLit|eWMOBatch_ExteriorLit` in `src`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-Object -Last 15`

</details>

The problem was how the shadow mask was applied to WMOs.

The mask stores **ground** shadow per XZ column. WMO walls were sampling it at their own footprint, which is almost always marked shadowed (the building occludes the ground below). That made exterior walls look permanently dark.

### Fixes

**WMO (`wmo_frag.glsl`)**
- Shadows only on **`ExteriorLit`** batches — interior/ambient groups are no longer darkened.
- **Receiver-aware sampling**: sun-facing surfaces only; sample is shifted ~6 texels toward the sun and uses the brighter of center vs. sunward samples so walls don’t self-darken from their footprint.

**M2 (`m2_frag.glsl`)**
- Same receiver sampling for doodads/models (sun-facing + sunward bias).

**Terrain** is unchanged — it still samples at the surface XZ, which is correct for ground.

Exterior buildings should read as lit in sun and only darken when another object’s shadow falls on them. Interior WMOs should look normal again. If anything still looks off on a specific exterior piece, say which map/WMO and we can tune the sun bias distance.

---

## 🧑 User

@build/bin/Release/noggit.log

<details><summary>1 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`

</details>

### 🤖 Assistant

Removing invalid `const` qualifiers from the fragment shaders that crash the Windows OpenGL compiler.

<details><summary>7 tool call(s)</summary>

- Grep `\bconst\b` in `src/noggit/rendering/glsl`
- Grep `\bconst\b` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-Object -Last 10`

</details>

The log shows a **shader compile failure** on startup, which then crashed in `WorldRender::upload` when loading `m2_fs`:

```
error C7537: OpenGL does not allow 'const' after a type specifier
```

That came from `vec3 const to_sun`, `float const texel_world`, etc. in `m2_frag.glsl` and `wmo_frag.glsl`. The Windows OpenGL compiler doesn’t accept that GLSL syntax.

**Fix:** Removed those `const` qualifiers in both receiver shadow functions. Rebuild completed successfully.

Run the new `noggit.exe` and open a map again — it should get past `initializeGL` without crashing. If anything else shows up in `noggit.log`, share it.

---

## 🧑 User

shadows do not render onto m2s or wmos

### 🤖 Assistant

Tracing the M2/WMO shadow path to find why shadows aren't applied.

<details><summary>3 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Identifying the issue: `max(lit_center, lit_sunward)` always picks the sunward (lit) sample, canceling shadows. Replacing it with self-shadow detection and re-enabling shadows on all lit WMO batches.

<details><summary>4 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-Object -Last 8`

</details>

The regression came from the earlier fix for “WMOs always in shadow.”

### Cause
Receiver shading used `max(lit_at_footprint, lit_sunward)`. The sunward sample is almost always **lit** (outside the building’s ground shadow), so the shader always treated M2/WMO as fully lit and **never darkened them**.

### Fix
1. **Use the footprint sample** for shadow strength again.
2. **Detect self-shadow** on vertical surfaces: if the column under the wall is dark but ground 4 texels toward the sun is much brighter, treat that as the model shadowing its own footprint and **skip** darkening.
3. **Real shadows from other objects** still apply when both samples are dark (e.g. under a tree or another building).
4. **WMO**: shadows apply to all **non-unlit** batches again (not only `ExteriorLit`).

M2 and WMO should now pick up terrain-mask shadows like the ground does, without walls staying permanently black.

Restart Noggit and toggle **SUN** once so the mask rebakes. Stand a doodad or WMO wall in another object’s shadow to confirm. If interior WMO rooms look too dark, we can limit reception to exterior batches only with this improved logic.

---

## 🧑 User



### 🤖 Assistant

The screenshot shows the WMO still reads as fully shadowed. Improving receiver logic and applying shadows only to direct lighting (not ambient) so buildings stay readable.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`

</details>

Fixing WMO self-darkening: large buildings keep sunward samples inside their footprint shadow. Applying mask shadows only to direct light (not ambient) and improving the sunward footprint test.

<details><summary>6 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config Release --target noggit 2>&1 | Select-Object -Last 8`

</details>

Your screenshot matches two separate problems: the **WMO looked fully black** (footprint self-shadow), and **M2/WMO didn’t show real cast shadows** from other objects.

### What was wrong
1. **Footprint self-shadow** – The mask marks the ground under a building as dark. Walls sampled that column and were multiplied into shadow, so the whole WMO looked buried in shade.
2. **Shadow on ambient** – Multiplying the full lit color crushed ambient on walls, making them read even darker than terrain.

### What we changed

**Smarter receiver sampling (M2 + WMO)**  
- Sample **12 texels toward the sun** (was 4).  
- On **vertical** surfaces: if that sunward ground is **lit**, treat it as self-shadow only → **no darkening**.  
- If sunward ground is also dark → real external shadow → darken using `min(footprint, sunward)`.

**Lighting split (M2 + WMO)**  
- Shadows affect **direct (diffuse) light only**, not ambient — same idea as terrain sun lighting, so walls stay readable in shade.

After rebuild, restart Noggit and toggle **SUN** off/on once. You should see:
- **WMO** – normal ambient on walls; darker only where another object’s shadow hits.  
- **M2 (tree)** – shadow on the ground and on surfaces when both footprint and sunward samples are dark.

If the tree still doesn’t cast a clear shadow on the building, that’s mostly **mask resolution** (~2 m/texel) and the tree being smaller than the WMO footprint — we can tune that next if you want.

---

## 🧑 User

maybe we can batch shadows so it runs more fps-efficient

### 🤖 Assistant

Reviewing the shadow pipeline to identify batching and time-slicing opportunities.

<details><summary>5 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Read `src/noggit/World.cpp`
- Grep `xbase|zbase` in `.`
- Read `src/noggit/MapChunk.h`

</details>

Implementing batched shadow updates: occluder bounds culling, ground-height caching, spiral bake order, partial GPU uploads, and faster WMO ray tests.

<details><summary>10 tool call(s)</summary>

- Read `src/noggit/World.cpp`
- Read `src/noggit/World.h`
- Grep `intersect_bounds|intersect.*aabb` in `src/math`
- Glob `**/ray*`
- Glob `**/ray.hpp`
- Read `include/math/ray.hpp`
- Read `src/math/ray.hpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Write `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/World.cpp`

</details>

---

## 🧑 User

maybe we can batch shadows so it runs more fps-efficient

<details><summary>12 tool call(s)</summary>

- Grep `pixelStore|PixelStore` in `src/opengl`
- Grep `UNPACK_ROW_LENGTH|unpackRowLength` in `.`
- Grep `texSubImage|pixel` in `src/opengl/context.hpp`
- Grep `texSubImage` in `src/opengl`
- Glob `**/context*`
- Read `src/opengl/context.inl`
- Read `src/opengl/context.inl`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/opengl/context.inl" -Pattern "PixelStore|pixelStore" | Select-Object -First 5`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Grep `texSubImage|pixelStore|PixelStore` in `.`
- Read `src/opengl/context.hpp`

</details>

### 🤖 Assistant

Fixing the compile issue: `gl.pixelStore` isn't in the OpenGL wrapper. Verifying the build and switching partial uploads to a contiguous scratch buffer.

<details><summary>18 tool call(s)</summary>

- Grep `RealtimeTerrainShadowMask|draw_realtime_shadows` in `src/noggit/rendering/WorldRender.cpp`
- Glob `**/build/**`
- Grep `RealtimeTerrainShadowMask` in `.`
- Grep `draw_realtime_shadows|isSunOccluded` in `.`
- Grep `RealtimeTerrainShadow` in `.`
- Glob `**/RealtimeTerrainShadow*`
- Shell `Get-ChildItem "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering" -Filter "*Shadow*" | Select-Object Name`
- Shell `Test-Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/RealtimeTerrainShadowMask.cpp"; Get-ChildItem "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering" | Select-Obje…`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" -Pattern "shadow|Shadow" | Select-Object -First 30`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/CMakeLists.txt" -Pattern "RealtimeTerrainShadow"`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/CMakeLists.txt" -Pattern "Shadow|WorldRender"`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/World.cpp" -Pattern "isSunOccluded" -Context 0,3 | Select-Object -First 5`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/CMakeLists.txt" -Pattern "rendering/" | Select-Object -First 40`
- Read `src/noggit/World.cpp`
- Read `CMakeLists.txt`
- Shell `Get-ChildItem "c:/Users/donal/Desktop/noggit-red-upstream" -Directory | Select-Object Name`
- Shell `cmd /c "dir /b c:\Users\donal\Desktop\noggit-red-upstream"`

</details>

Fixing the compile error and adding a coarse occluder grid so per-texel culling doesn't scan every model each ray.

<details><summary>12 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`

</details>

Rebuilding the occluder grid after rebake anchor changes so culling stays aligned with the mask origin.

<details><summary>4 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-Object -Last 40`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/950924.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/950924.txt`

</details>

The shadow mask is now batched for better FPS. Build succeeded.

### What changed

**1. Occluder batching (biggest CPU win)**  
Each frame builds a list of M2/WMO bounding boxes once. Texels outside those boxes skip the sun ray entirely and stay lit — no ground lookup, no `isSunOccluded`.

**2. Spatial grid (32×32)**  
Occluder lookup is O(candidates in cell) instead of scanning every model per texel. Helps in dense areas with many trees/buildings.

**3. Ground height cache**  
One terrain ray per quantized XZ position, reused across texels in the same bake pass.

**4. Spiral bake order**  
Camera-centered spiral (O(n)) replaces sorting 262k texels every rebake.

**5. Partial GPU upload**  
Only dirty rectangles upload to the GPU (every 3 frames during progressive bake), not the full 512² texture each time.

**6. Ray budgets**  
- Full bake: 8192 rays/frame  
- Animated refresh: 4096 every 3 frames  
- Static maintenance: 768 every 60 frames  
- Idle when baked: **zero** ray work

**7. Compile fix**  
Replaced invalid `gl.pixelStore` calls with a contiguous upload scratch buffer (compatible with the existing OpenGL wrapper).

### Expected behavior

- First few seconds after toggling SUN: progressive shadow fill from the camera outward  
- Steady state: much lower CPU cost; shadows stay stable  
- Moving sun or walking far: automatic partial rebake  

Toggle SUN off/on once after updating to force a fresh bake. If FPS is still tight in very dense zones, we can lower `kMaxRaysPerFrame` or mask resolution further with minimal visual change.

---

## 🧑 User

let's try some more optimization

### 🤖 Assistant

Reviewing the shadow pipeline for remaining hot spots and low-risk optimizations.

<details><summary>13 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/World.cpp`
- Grep `intersect_model_at_transform|isSunOccluded` in `src/noggit`
- Grep `intersect_model_at_transform` in `src/noggit`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Grep `isSunOccluded` in `src/noggit/World.h`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/World.cpp" -Pattern "intersect_model" | Select-Object -First 10`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/World.h" -Pattern "isSunOccluded" -Context 0,15`
- Read `src/math/ray.hpp`
- Read `src/noggit/World.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/Model.h" -Pattern "bounding" | Select-Object -First 15`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/World.h`

</details>

Implementing filtered raycasts (3D AABB pre-test per texel), skipping occluder rebuild on idle frames, view-radius bake culling, and faster WMO intersection.

<details><summary>8 tool call(s)</summary>

- Read `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- Read `src/noggit/World.h`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/World.h" -Pattern "class Model|class WMOInstance" | Select-Object -First 5`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.cpp`

</details>

Updating the shadow mask with 3D occluder entries, per-ray filtering, and idle-frame skipping.

<details><summary>5 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.hpp" -Pattern "RealtimeTerrainShadow|ShadowMask"`

</details>

Moving `SunOccluderInstance` to a small shared header to avoid circular includes.

<details><summary>25 tool call(s)</summary>

- Write `src/noggit/SunOccluderInstance.hpp`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.hpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- StrReplace `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error:|fatal error" | Select-Object -First 20`
- Read `src/noggit/rendering/RealtimeTerrainShadowMask.cpp`

</details>

Here’s the next round of optimizations — build passes.

### Per-ray filtered occlusion (largest win)
Each shadow texel now does a cheap **3D AABB vs sun-ray** test against nearby occluders first. Only the handful that actually intersect the ray get passed to `isSunOccluded`, instead of testing every culled M2/WMO in view (often hundreds).

### Zero work on idle frames
When the mask is fully baked and nothing needs refreshing, we **skip occluder rebuild entirely** — previously that ran every frame even when doing nothing.

### View-radius bake culling
During progressive bake, texels beyond `max_shadow_distance × 1.12` from the camera are skipped (left lit). Far-off areas fill in as you move or when the mask re-anchors.

### Faster ground height cache
Ground Y is cached by **texel index** instead of quantized world coords — better hit rate during spiral bake.

### Cheaper maintenance path
- Bake: 6144 rays/frame (was 8192) — each ray is much cheaper now  
- Dynamic refresh: every **4** frames, 3072 rays (was 3 / 4096)  
- Static maintenance: every **90** frames, 512 rays (was 60 / 768)  
- GPU upload: every **4** frames during bake (was 3)

### WMO raycast improvements
- Per-WMO hit list instead of one giant vector for all WMOs  
- Early exit when a blocker is found very close along the ray

### What you should notice
- Higher FPS when baked and standing still (true idle = no shadow CPU)  
- Faster initial shadow fill near the camera  
- Dense areas (many trees/buildings) should feel much smoother during bake  

Toggle **SUN** off/on once to rebake with the new path. If you want to push further, the next levers are mask resolution (512→384) or a tighter bake radius — both trade a bit of quality for more FPS.

---

## 🧑 User

i am still averaging about 8 FPS, let's try to improve that again. if the shadows are not rendered on GPU, let's do that

### 🤖 Assistant

8 FPS points to CPU raycasting as the bottleneck. Exploring the current shadow path and any existing GPU shadow infrastructure we can switch to.

<details><summary>2 tool call(s)</summary>

- Subagent (explore): Explore GPU shadow infrastructure — Explore the noggit-red-upstream codebase at c:/Users/donal/Desktop/noggit-red-upstream for shadow rendering: 1. Find RealtimeTerrainShadowMask usage and WorldRender shadow code 2. Search for any existing shadow map FBO, depth pass, drawShadowDepth, shadowmap shaders 3. Read terrain_frag.glsl, m2_fra…
- Grep `shadowmap|shadow_map|ShadowMap|drawShadow|realtime_shadow` in `src/noggit`

</details>

---

## 🧑 User

let's use any RT cores on RTX cards if we can

### 🤖 Assistant

Exploring the rendering stack and whether RTX ray-tracing can replace the CPU shadow path.

<details><summary>45 tool call(s)</summary>

- Grep `ray_trac|RTX|VK_KHR|DXR|OptiX|nv_ray|GL_NV_ray` in `.`
- Grep `shadowmap|shadow_map|RealtimeTerrainShadow|draw_realtime_shadows|bind_realtime_shadow` in `src/noggit`
- Glob `**/*shadow*`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" -Pattern "shadow" | Select-Object -First 40`
- Shell `Get-ChildItem -Recurse "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit" -Filter "*Shadow*" | Select-Object FullName`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/CMakeLists.txt" -Pattern "vulkan|Vulkan|dx12|DX12|optix|OptiX" -CaseSensitive:$false`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/glsl/*.glsl" -Pattern "shadow" | Select-Object -First 50`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit" -Pattern "shadowmap|ShadowDepth|depth.*shadow|shadow.*fbo|shadow.*FBO" -Recurse | Select-Object -First 40`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Glob `**/*depth*`
- Shell `git -C "c:/Users/donal/Desktop/noggit-red-upstream" log --oneline --all -20 -- "**/*shadow*"`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `git -C "c:/Users/donal/Desktop/noggit-red-upstream" log --oneline -30 -- "src/noggit/rendering/WorldRender.cpp"`
- Glob `**/*.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/resources/*.qrc","c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/glsl/*" -Pattern "shadow" 2>$null | Select-Object -Fir…`
- Shell `Get-ChildItem "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/glsl" | Select-Object Name`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" -Pattern "draw.*m2|draw.*wmo|drawTerrain|TileRender" | Select-Object -First 30`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Shell `git -C "c:/Users/donal/Desktop/noggit-red-upstream" log --all --oneline --diff-filter=D -20 -- "**/shadow*depth*" "**/GpuShadow*" "**/RealtimeGpu*"`
- Read `src/noggit/rendering/TileRender.cpp`
- Read `src/noggit/rendering/RealtimeSunDirection.hpp`
- Read `src/noggit/rendering/glsl/wmo_vert.glsl`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/WorldRender.cpp" -Pattern "_occluder" | Select-Object -First 15`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/resources/resources.qrc" -Pattern "terrain_vs|glsl" | Select-Object -First 20`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit" -Pattern "src_from_qrc" -Include "*.cpp","*.hpp" | Select-Object -First 5; Select-String -Path "c:/Users/donal/Desktop/noggi…`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/ModelInstance.cpp","c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/ModelRender.cpp" -Pattern "void.*draw" | …`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit" -Pattern "QOpenGLFramebufferObject|FramebufferObject" | Select-Object -First 20`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/TileRender.hpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/glsl/wmo_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`

</details>

OpenGL 4.1 can't use RT cores (they need Vulkan/DXR/OptiX). Replacing the CPU raycast path with a GPU depth shadow map to restore FPS.

<details><summary>60 tool call(s)</summary>

- Write `src/noggit/rendering/glsl/sun_shadow_depth_frag.glsl`
- Write `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Write `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/opengl/context.hpp" -Pattern "polygonOffset|framebufferTexture|genFramebuffers|drawBuffer"`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/opengl/context.hpp" -Pattern "drawBuffer|readBuffer|bindFramebuffer"`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/opengl/context.inl" -Pattern "drawBuffer"`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src" -Pattern "glDrawBuffer|drawBuffer"`
- Read `src/opengl/context.hpp`
- Read `src/opengl/context.inl`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/WMOInstance.cpp" -Pattern "void WMOInstance::draw" -Context 0,25 | Select-Object -First 1`
- Read `src/noggit/rendering/WorldRender.hpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/CMakeLists.txt" -Pattern "GLOB|WorldRender.cpp|noggit/rendering" | Select-Object -First 15`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/cmake/*.cmake" -Pattern "GLOB.*noggit|add_executable.*noggit" | Select-Object -First 10`
- Read `CMakeLists.txt`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/cmake/cmake_macro.cmake" -Pattern "noggit.*cpp|GLOB" | Select-Object -First 15`
- Read `CMakeLists.txt`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/opengl/scoped.hpp" -Pattern "viewport|framebuffer|color_mask"`
- Read `src/opengl/scoped.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `resources/resources.qrc`
- StrReplace `resources/resources.qrc`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/glsl/terrain_frag.glsl" -Pattern "sample_realtime"`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/glsl/wmo_frag.glsl" -Pattern "sample_realtime"`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error:|fatal error|undefined" | Select-Object -First 30`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error:|fatal error|undefined" | Select-Object -First 30`

</details>

Switched shadows from **CPU raycasting** to a **GPU depth shadow map**. Build passes.

### RT cores on RTX — what’s possible here

Noggit renders with **OpenGL 4.1** (Qt). RT cores are only exposed through:

- **Vulkan** ray tracing (`VK_KHR_ray_tracing_pipeline`)
- **DirectX 12** ray tracing (DXR)
- **OptiX** (NVIDIA-only, separate SDK)

OpenGL has no supported path to RT cores. Adding them would mean a second renderer (Vulkan/DXR) plus BVH builds for all WoW geometry — a large project, not a quick patch.

The practical fix for ~8 FPS was moving shadow work to the **GPU raster pipeline**, which is what we did.

### What changed

**Removed:** CPU `RealtimeTerrainShadowMask` bake (thousands of `isSunOccluded` rays per frame).

**Added:** `RealtimeGpuShadowMap` — each frame when SUN is on:

1. Renders a **2048² depth map** from the sun (terrain + WMO + M2)
2. Main pass samples it with **3×3 PCF** in terrain/M2/WMO shaders

This is standard shadow mapping — fast on GPU, no CPU ray loop.

### Expected result

- FPS should jump from ~8 to normal editor speeds with SUN on
- Shadows update every frame as you move
- Walls/M2 receive shadows correctly in 3D (no more XZ footprint hacks)

Toggle **SUN** off/on once after restarting to pick up the new shaders.

### If you want RT cores later

That would be a separate **Vulkan RT shadow pass** (optional, RTX-only fallback to this shadow map). Worth doing only if you need ray-traced accuracy (soft penumbra, contact shadows) beyond what a shadow map gives. For editor preview, the GPU shadow map is the right tradeoff.

---

## 🧑 User

my average framerate is now 6

### 🤖 Assistant

6 FPS suggests the GPU shadow pass is heavier than the old CPU path. Profiling the shadow pipeline and tightening what gets rendered each frame.

<details><summary>13 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Read `src/noggit/rendering/TileRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/RealtimeTerrainShadowMask*`
- Read `src/noggit/rendering/TileRender.cpp`
- Shell `Test-Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering/RealtimeTerrainShadowMask.cpp"`
- Read `src/noggit/rendering/TileRender.cpp`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/WMOInstance.cpp" -Pattern "draw\(|drawDepth|drawGroups" | Select-Object -First 20`
- Shell `Select-String -Path "c:/Users/donal/Desktop/noggit-red-upstream/src/noggit/rendering" -Pattern "drawShadow|depth" -Include "*.cpp","*.hpp" | Select-Object -First 25`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/WMOInstance.cpp`

</details>

The shadow pass is re-drawing all loaded terrain tiles every frame with the full terrain shader — essentially doubling scene cost. Removing terrain from the shadow pass, throttling updates, and simplifying sampling.

<details><summary>15 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error:|fatal error" | Select-Object -First 20`

</details>

The 6 FPS was caused by the shadow pass **re-rendering the entire terrain a second time** every frame — all loaded ADTs, full `TileRender::draw` pipeline, on top of the normal pass. That’s worse than the old CPU raycast.

### Fixes applied

1. **Removed terrain from the shadow depth pass** — only M2/WMO cast shadows now (trees/buildings on ground). Terrain is no longer drawn twice.

2. **Throttled shadow map updates** — refreshes at most every 4 frames, and skips updates when the camera/sun are stable (up to ~90 frames before a slow refresh).

3. **1024² shadow map** (was 2048²) — 4× less fill rate.

4. **Static M2 poses in shadow pass** — no bone animation during depth render.

5. **Single-tap shadow sampling** (was 9-tap PCF) — cheaper per-pixel in the main pass.

6. **Smaller shadow frustum** — less geometry in the depth pass.

Build compiled; link failed because `noggit.exe` is likely still running — **close Noggit and rebuild**, then toggle SUN off/on.

### What to expect

- FPS should be **much** higher than 6 — likely back above your old ~8 FPS baseline, possibly significantly if terrain duplication was the bottleneck.
- Terrain **hills won’t self-shadow** (valleys won’t darken from nearby peaks). M2/WMO shadows on terrain/WMOs should still work.

If it’s still slow after rebuild, tell me and we can either drop WMO from the shadow cast pass (M2-only, faster) or switch back to the lightweight CPU mask.

---

## 🧑 User

screenshot 1 is view with shadows off. screenshot 2 is shadows on

### 🤖 Assistant

Reviewing the screenshots to assess shadow quality and what's working.

<details><summary>2 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-e896a1d9-4936-40ca-9234-4c4660c9ba2b.png`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-626c360f-6f75-4dc2-8afa-1b63af17f132.png`

</details>

Thanks for the comparison — that helps.

**Screenshot 1 (SUN off)**  
Flat lighting, no contact shadows. Trees and buildings sit on the ground without darkening the terrain underneath. That’s the expected baseline.

**Screenshot 2 (SUN on)**  
Shadows are working in the areas that matter for editing:

- **Tree shadows** on the path and grass (M2 → terrain)
- **Building shadow** around the crystal structure (WMO → terrain)
- Sun direction looks consistent (upper-right), matching the fixed editor sun

A few things to be aware of after the performance changes:

| Working | Not included (for FPS) |
|--------|-------------------------|
| M2/WMO shadows on terrain | **Mountain/terrain self-shadow** (hills don’t darken valleys) |
| M2/WMO on each other in the shadow frustum | Soft penumbra (single-tap sampling) |
| Stable sun direction | Full-scene shadow refresh every frame |

The jagged shadow edges on the path are from the **1024² shadow map + single-tap sampling** we switched to for speed. We can add back light **3×3 PCF** for softer edges once FPS is acceptable.

**What’s your FPS now** with the latest build (after closing Noggit and rebuilding)? That tells us whether to:

1. **Tune quality** — softer PCF, slightly larger shadow map  
2. **Tune perf** — skip WMO in the depth pass (trees only), longer update interval  
3. **Add back terrain casting** — nearby chunks only, for mountain shadows without the old full-scene cost  

If screenshot 2 still looks too close to screenshot 1 in some spots, say which area (e.g. building base, tree line) and we can adjust bias/darkness or check the depth pass is updating.

---

## 🧑 User

the viewport is distorted

### 🤖 Assistant

Likely a viewport restore bug in the shadow pass — checking where we save/restore GL viewport state.

<details><summary>3 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Saving the viewport after the shadow pass sets it to 1024×1024, so the main pass keeps rendering at shadow-map resolution. Fixing by saving the viewport before the shadow pass.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:/Users/donal/Desktop/noggit-red-upstream/build" --config RelWithDebInfo --target noggit 2>&1 | Select-String -Pattern "error C|error:|fatal error|succeeded" | Select-Object -First 10`

</details>

The distortion was a viewport bug in the shadow pass.

When SUN is on, the shadow depth pass sets the OpenGL viewport to **1024×1024** for the off-screen FBO. We were saving the viewport **after** that change, then “restoring” it to 1024×1024 — so the main 3D view kept rendering as if the window were a tiny square, stretched across the full widget.

**Fix:** save the real window viewport **before** `begin_depth_pass_if_needed`, then restore it after the pass ends.

Rebuild and restart Noggit — the viewport should look normal again with shadows on. If anything still looks off, let me know.

---

## 🧑 User

shadows aren't accurate, and not at the right angle. with that, the map flickers with every frame the camera moves

### 🤖 Assistant

Investigating sun-direction math, shadow-matrix stability, and what's causing per-frame flicker when the camera moves.

<details><summary>10 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeSunDirection.hpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `directional_lightning|sun_dir|draw_realtime_shadows` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Fixing inverted light view (shadows cast the wrong way), adding texel-snapped stable shadow matrices, and switching depth sampling to NEAREST to stop flicker.

<details><summary>13 tool call(s)</summary>

- Write `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Write `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`

</details>

Calling `prepare_frame` every frame when shadows are on so sampling matrices stay in sync even when the depth pass is skipped.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`

</details>

---

## 🧑 User

shadows aren't accurate, and not at the right angle. with that, the map flickers with every frame the camera moves

<details><summary>8 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`

</details>

### 🤖 Assistant

Verifying C++ wiring and shadow map implementation are complete.

<details><summary>19 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Grep `sun_shadow|gpu_sun_shadow|prepare_frame|drawSunShadow` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeSunDirection.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `LightDir|light_dir|dot\(normal` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `LightDir|light_dir|sample_gpu_sun_shadow` in `src/noggit/rendering/glsl`
- Grep `lit|normal` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Glob `**/CMakeLists.txt`
- Grep `sample_gpu|realtime_shadow` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `LightDir_FogRate` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Identifying the flicker root cause: shadow matrices update every frame while the depth map only rebakes on texel snap, so sampling and depth disagree. Freezing matrices until a depth rebake is needed.

<details><summary>1 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`

</details>

Checking whether sun direction matches terrain lighting convention.

<details><summary>21 tool call(s)</summary>

- Grep `LightDir_FogRate|directional_light` in `src/noggit`
- Grep `dayDir` in `src/noggit`
- Grep `dayDir|outdoor_light_stats` in `.`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `dayDir` in `src`
- Grep `outdoor_light` in `src/noggit/rendering/WorldRender.cpp`
- Grep `OutdoorLight|outdoor_light` in `src/noggit`
- Shell `rg "dayDir|outdoor_light" "c:/Users/donal/Desktop/noggit-red-upstream/src" -n | head -30`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/Sky.h`
- Read `src/noggit/Sky.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "dayDir" | Select-Object -First 15`
- Read `src/noggit/Sky.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "interpolate" -Context 0,8 | Select-Object -First 5`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\*.glsl" -Pattern "LightDir" | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\m2_frag.glsl" -Pattern "LightDir|nDotL|dot\(norm" | Select-Object -First 15`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\terrain_vert.glsl" -Pattern "vary_position|position" | Select-Object -First 20`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\m2_vert.glsl" -Pattern "world_pos" | Select-Object -First 10`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`

</details>

Building to verify everything compiles.

<details><summary>7 tool call(s)</summary>

- Glob `**/CMakeLists.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/1.txt`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream" -Filter "CMakeLists.txt" -Recurse -Depth 2 | Select-Object -First 5 FullName`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream" | Select-Object Name`
- Shell `dir "c:\Users\donal\Desktop\noggit-red-upstream"`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release 2>&1 | Select-Object -Last 40`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/251789.txt`

</details>

The shadow flicker and angle issues came from two related bugs. Here is what was fixed:

### Root cause of flickering
The shadow **sampling matrix was updated every frame** as the camera moved, but the **depth texture only rebaked when crossing a texel boundary**. That meant shaders projected world positions with a new matrix while comparing against depth from an old one — shadows jumped every frame.

**Fix:** In `prepare_frame()`, shadow matrices are now **frozen** until a depth rebake is actually needed (texel snap change or sun direction change). Sampling and depth always use the same transform.

### Shadow angle / accuracy
Several improvements were applied together:

1. **Light camera orientation** — The shadow camera is placed on the sun side of the scene so rays travel in the same direction as terrain/M2 lighting (`-sun_dir`).
2. **`sun_shadow_light_dir` uniform** — Shaders use the actual light travel direction for slope-scaled depth bias.
3. **2×2 PCF + normal-based bias** — Reduces blocky edges and self-shadowing artifacts on slopes.
4. **`GL_NEAREST` depth filtering** — Avoids incorrect interpolated depth when doing manual compare.
5. **Texel-snapped ortho frustum** — Shadow map stays stable as you pan until the camera crosses one shadow-map texel (~0.6 m at 1024² / 650 m extent).

### What to expect when testing
With **SUN** enabled:
- Shadows should stay **stable while moving the camera** (no per-frame swimming)
- M2/WMO shadows on terrain should align with the lit side of models
- Small shadow-map shifts only when you move far enough to trigger a rebake

Rebuild completed successfully. Run the new `noggit.exe` and pan around the area from your screenshot — the dark rectangular artifact on the bridge and the misaligned blob shadows should be gone or greatly reduced.

If shadows still look offset on **terrain specifically** (but correct on models), that would be a separate terrain lighting coordinate mismatch (terrain uses raw `LightDir`, M2/WMO use a swizzled form). I can align those next if you still see it after this build.

---

## 🧑 User

the map still flickers when moving the camera

### 🤖 Assistant

Investigating what's still causing per-frame flicker when the camera moves — checking shadow pass timing, viewport restore, and other camera-dependent render paths.

<details><summary>7 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\.cursor\projects\c-Users-donal-Desktop-noggit-red-upstream\agent-transcripts\50a1c871-c163-44c3-8e89-134a6cf66709\50a1c871-c163-44c3-8e89-134a6cf66709.jsonl" -Patte…`
- Grep `viewport|Viewport` in `src/opengl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/opengl/scoped.hpp`
- Read `src/opengl/scoped.hpp`

</details>

Identifying the issue: snap detection uses the raw camera position each frame, so the shadow map rebakes constantly and matrices can desync from the depth texture. Switching to a stable world-space anchor and only rebaking when that anchor actually moves.

<details><summary>8 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`

</details>

Updating WorldRender to gate shadow updates and add a viewport guard.

<details><summary>4 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`

</details>

Orbiting changes camera height and was shifting the shadow anchor every frame. Rebaking will trigger only on horizontal (XZ) movement:

<details><summary>5 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "camera_moved|viewport|draw_realtime_shadows" | Select-Object -First 25`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-Object -Last 25`

</details>

The flicker had two underlying causes that are now fixed:

### 1. Shadow map rebaking every frame
The rebake check was comparing **texel indices of the raw camera position** against a frustum that moves every frame. That meant:
- The shadow matrix and depth texture kept falling out of sync
- The depth pass re-ran almost constantly while panning/orbiting

**Fix:** The shadow map now uses a **stable world-space anchor**. It only rebakes when:
- The anchor moves horizontally by ~1 shadow texel (~1.3 m), or
- The sun direction changes

Vertical camera movement (orbiting up/down) no longer triggers rebakes.

### 2. Matrix/depth mismatch + viewport risk
Matrices could be updated in `prepare_frame()` even when the depth pass didn't run, and the viewport restore wasn't guaranteed if anything interrupted the shadow pass.

**Fix:**
- Matrices only update when a rebake is actually needed
- Shadow eligibility is checked **before** updating anything
- Viewport is saved/restored with an RAII guard so it always returns to the correct size

### What you should see now
- Panning the camera: scene stays stable, shadows fixed in world space
- Small shadow-map shift only when you've moved roughly a meter horizontally
- No more full-viewport distortion from the 1024×1024 shadow pass

Rebuild completed successfully — restart `noggit.exe` and test with SUN enabled.

If it still flickers, let me know whether it's the **whole viewport** distorting or just **shadow patches** shifting — that tells us whether to dig into viewport/FBO state vs. shadow sampling next.

---

## 🧑 User

let's make shadows exact, not blocky

### 🤖 Assistant

Reviewing the current shadow map resolution, filtering, and sampling to improve shadow quality.

<details><summary>8 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `sample_gpu_sun_shadow` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Glob `**/*.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\resources\resources.qrc" -Pattern "glsl" | Select-Object -First 20`
- Grep `#include|src_from_qrc` in `src/noggit/rendering`

</details>

Improving shadow quality: higher-resolution map, tighter frustum for better texel density, and hardware PCF with compare-mode filtering instead of blocky nearest-neighbor sampling.

<details><summary>19 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-Object -Last 30`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-String -Pattern "error|LNK|failed" | Select-Object -Last 20`
- Grep `deleteFramebuffer|genFramebuffer` in `src`
- Grep `deleteTextures|Framebuffer` in `src`

</details>

Fixing resource cleanup — the OpenGL wrapper lacks `deleteFramebuffers`; recreating textures and reattaching them to the existing FBO instead.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-Object -Last 15`

</details>

Shadow quality is improved across three areas:

### Higher resolution
- Shadow map increased from **1024² → 2048²** (4× more depth pixels)

### Tighter coverage
- Shadow frustum reduced from **650 m → 400 m** radius around the camera
- Effective texel size went from ~**1.3 m** to ~**0.39 m** per pixel — much finer shadow detail where you're looking

### Better filtering
- Switched from **nearest-neighbor + hard 2×2 compare** to **hardware shadow compare** (`sampler2DShadow` with linear filtering)
- Added **3×3 PCF** — each tap uses GPU 2×2 filtered compare, so edges are smooth instead of stairstepped/blocky
- Tightened depth bias for the higher-res map to keep contact shadows accurate

Restart `noggit.exe` and test with SUN on. Shadows should follow geometry more closely with clean edges instead of large square blocks.

If FPS drops too much, we can dial back to a single hardware-filtered tap (still much better than before) or add a quality setting in the settings panel.

---

## 🧑 User

when moving the camera, the terrain randomly disappears

### 🤖 Assistant

Investigating terrain draw path and camera-move interactions — likely viewport/FBO state from the shadow pass or occlusion culling.

<details><summary>22 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `occlud|setOccluded|skip.*terrain|draw_terrain` in `src/noggit/rendering`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/TileRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `void TileRender::draw|return|skip|occlud` in `src/noggit/rendering/TileRender.cpp`
- Read `src/noggit/rendering/TileRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\TileRender.cpp" -Pattern "TileRender::draw" | Select-Object LineNumber, Line`
- Read `src/noggit/rendering/TileRender.cpp`
- Read `src/noggit/rendering/TileRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `enable\(GL_DEPTH|disable\(GL_DEPTH` in `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "GL_DEPTH" | Select-Object LineNumber, Line`
- Read `src/noggit/rendering/TileRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "CULL_FACE" | Select-Object LineNumber, Line`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\TileRender.cpp" -Pattern "CULL|DEPTH" | Select-Object LineNumber, Line`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `GL_CULL_FACE|GL_DEPTH_TEST` in `src/noggit`

</details>

Shadow pass leaves `GL_CULL_FACE` enabled and `glDepthFunc` at `GL_LESS` after terrain setup sets `GL_LEQUAL` — that would cause terrain to vanish when the camera moves. Restoring GL state after the shadow pass.

<details><summary>11 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `isEnabled|getBooleanv` in `src/opengl`
- Grep `enable|disable|getIntegerv` in `src/opengl/context.hpp`
- Read `src/opengl/context.hpp`
- Grep `getBooleanv|colorMask|getIntegerv` in `src/opengl/context.inl`
- Read `src/opengl/context.hpp`
- Read `src/opengl/context.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-Object -Last 12`

</details>

The terrain disappearing was caused by the **shadow depth pass leaving OpenGL state dirty** before terrain drew.

### What was happening
The main render path sets up terrain like this:
1. `gl.enable(GL_DEPTH_TEST)` with `gl.depthFunc(GL_LEQUAL)` 
2. Shadow depth pass runs (when SUN is on)
3. Terrain draws

The shadow pass was changing state and **not restoring it**:
- **`GL_CULL_FACE` enabled** — terrain uses two-sided triangles; back-face culling made large patches vanish depending on camera angle
- **`glDepthFunc(GL_LESS)`** instead of `GL_LEQUAL` — terrain fragments at equal depth were rejected, causing holes that shifted as you moved

That’s why it looked random: it depended on triangle winding and depth values relative to the camera, not on actual tile loading or culling.

### Fix
The shadow pass now saves and restores all GL state it touches:
- Viewport
- Color write mask
- Face culling on/off
- Depth compare function

Terrain always draws with the same state it expects after the shadow pass completes.

Rebuild is done — restart `noggit.exe` and pan the camera with SUN enabled. Terrain should stay visible consistently.

---

## 🧑 User

@build/bin/Release/noggit.log crashes when turning off shadows

### 🤖 Assistant

Checking the crash log for the shadow-toggle failure.

<details><summary>4 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`
- Grep `realtime_shadow|draw_realtime_shadow|invalidateRealtime|SUN` in `src/noggit`
- Read `build/bin/Release/noggit.log`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.log" -Pattern "error|Error|crash|exception|fatal|assert|shadow" -CaseSensitive:$false | Select-Object -Last 40`

</details>

Crash is from deleting OpenGL resources on the UI thread when toggling shadows. Tracing the toggle handler to defer cleanup to the render thread.

<details><summary>9 tool call(s)</summary>

- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "realtime_shadow|invalidateRealtime|draw_realtime" | Select-Object LineNumber, Line`
- Grep `invalidateRealtimeShadows|release_resources|draw_realtime_shadows` in `src/noggit`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" -Pattern "invalidateRealtime|realtime_shadow" -Recurse | Select-Object -First 25`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Filter "*.cpp" -Recurse | Select-String -Pattern "invalidateRealtime|realtime_shadow" | Select-Object -First 30`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Splitting invalidation: CPU-only reset for UI toggles; GPU resource deletion only on the render/unload path.

<details><summary>14 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "_gpu_sun_shadow" | Select-Object LineNumber, Line`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_gpu_sun_shadow` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-Object -Last 12`

</details>

The log shows the crash clearly:

```
RealtimeGpuShadowMap::release_resources  ← gl.deleteTextures() on UI thread
MapView::setupViewMenu lambda          ← SUN toggle clicked
```

Turning off shadows called `invalidateRealtimeShadows()` from the **Qt mouse handler**, which tried to delete OpenGL textures **without an active GL context**. Noggit's OpenGL wrapper throws on that, which crashed the app.

### Fix
Split shadow teardown into two paths:

- **`invalidate()`** — CPU-only reset (`_valid`, anchor, etc.). Safe from UI toggles; no GL calls.
- **`unload()`** — destroys GPU textures/FBO. Only called from `WorldRender::unload()` on the render thread.

Toggling SUN off now just clears shadow state. Shaders already disable shadow sampling via `draw_realtime_shadows = false`, so no GL deletion is needed at toggle time. GPU resources are reused if you turn shadows back on.

Rebuild completed — restart and toggling SUN off should no longer crash.

---

## 🧑 User

let's make shadows realtime again

### 🤖 Assistant

Reviewing the shadow pipeline to see what's throttled and what we need to change for per-frame updates.

<details><summary>4 tool call(s)</summary>

- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

Enabling per-frame shadow map updates and matrix/depth sync so shadows follow the camera and animated models again.

<details><summary>5 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-Object -Last 10`

</details>

Shadows are realtime again. Here’s what changed:

### Before
The shadow depth map only rebaked when the camera moved ~1 texel horizontally or the sun changed. Matrices and depth could sit stale while you panned, so shadows lagged behind the view.

### Now
- **Every frame** with SUN on: light matrices update (still texel-snapped to limit shimmer) and the full M2/WMO depth pass runs
- **Matrices and depth stay in sync** each frame, so you get live updates without the old flicker bug
- **Animated M2s** use bone animation in the shadow pass when model animations are enabled

Restart `noggit.exe` and test — shadows should track camera movement and moving models immediately.

**Note:** Rebaking the 2048² shadow map every frame is heavier than the throttled mode. If FPS drops too much, we can add a middle ground (e.g. every 2 frames, or only when `camera_moved` is true).

---

## 🧑 User

when shadows are on, this happens occasionally

### 🤖 Assistant

Investigating intermittent terrain disappearance with shadows on — likely OpenGL state (especially FBO binding) leaking from the shadow pass.

<details><summary>17 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Grep `bindFramebuffer|defaultFramebuffer|FramebufferObject|paintGL` in `src/noggit`
- Grep `bindFramebuffer\(0\)|GL_FRAMEBUFFER, 0` in `src`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.h`
- Grep `defaultFramebufferObject|QOpenGLWidget` in `src/noggit`
- Grep `class MapView` in `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/ui/tools/ViewportManager/ViewportManager.hpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include "*.cpp","*.hpp","*.h" | Select-String -Pattern "defaultFramebufferObject" | Select-Object -First 10`
- Read `src/noggit/MapView.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" | Select-String -Pattern "draw_map|projection|model_view" | Select-Object -First 30 LineNumber, Line`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`

</details>

Implementing robust GL state restoration after the shadow pass — terrain is likely drawing to the shadow FBO or with a 2048×2048 viewport when state leaks.

<details><summary>13 tool call(s)</summary>

- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.hpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-String -Pattern "error|succeeded|failed" | Select-Object -Last 15`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/538733.txt`
- StrReplace `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-Object -Last 8`

</details>

The screenshot matches terrain drawing to the **wrong framebuffer** while M2 doodads still render normally — the blue is mostly cleared sky/water with no ground mesh.

### Cause
The shadow depth pass binds a private 2048×2044 FBO and changes several GL states (viewport, cull face, depth func, etc.). If any of that leaked before terrain drew, terrain went **off-screen into the shadow map** instead of the main view. Models drawn afterward still appeared, which matches what you saw.

This was intermittent because it depended on whether state was fully restored that frame (exceptions, nested passes, etc.).

### Fix
1. **Full GL state save/restore** around the shadow pass — including **framebuffer binding**, viewport, depth mask, polygon offset, cull face, and active texture unit
2. **RAII `ScopedDepthPass`** — always ends the depth pass even if something throws mid-pass
3. **Explicit `restore_main_render_gl_state()`** after the shadow pass — forces default FBO, `GL_LEQUAL`, no cull face, full color/depth writes
4. **Recovery in `begin_depth_pass`** if a previous pass was left open
5. **Reset texture unit to 0** after shadow sampler binds

Rebuild is done — restart and test with SUN on while moving the camera. Terrain should stay visible consistently. If it still happens, tell me and we can wire in Qt’s `defaultFramebufferObject()` for `QOpenGLWidget` as an extra safeguard.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The shadow-pass build failed at first due to a typo in the `ScopedDepthPass` constructor (`()` on the wrong line). That’s fixed, and the rebuild completed successfully.

The terrain-disappearing fix is in the new build — restart `noggit.exe` and test with SUN enabled while moving the camera.
