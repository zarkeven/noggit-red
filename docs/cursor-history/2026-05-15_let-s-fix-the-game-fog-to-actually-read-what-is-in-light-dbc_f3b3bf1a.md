# let's fix the game fog to actually read what is in light.dbc

- Cursor conversation `f3b3bf1a-3614-4f01-82cb-ca7700a4c574`
- Last activity: 2026-05-15 22:59

---

## 🧑 User

let's fix the game fog to actually read what is in light.dbc

### 🤖 Assistant

Exploring how fog is implemented and whether `light.dbc` is loaded so we can connect them.

<details><summary>38 tool call(s)</summary>

- Grep `light\.dbc|Light\.dbc|LIGHT_DBC` in `.`
- Grep `fog|Fog` in `.`
- Grep `dbc|DBC` in `.`
- SemanticSearch "Where is atmospheric fog or sky fog rendered for the world?"
- Grep `dbc` in `.`
- Grep `fog` in `.`
- Glob `**/*.cpp`
- Shell `dir "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" 2>nul | head -20`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Name | Select-Object -First 30`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream" ; rg -i "fog" --glob "*.cpp" --glob "*.h" --glob "*.hpp" -l | Select-Object -First 40`
- Shell `cd "c:\Users\donal\Desktop\noggit-red-upstream" ; rg -i "light" --glob "*dbc*" -l 2>$null; rg "dbc" --glob "*.cpp" -l | Select-Object -First 30`
- Grep `fog` in `src`
- Grep `fog` in `.`
- Read `src/noggit/map_horizon.cpp`
- Grep `Fog|fog|FOG` in `src`
- Grep `atmosphere|sky|mist|haze|glFog` in `src`
- Grep `Light` in `src`
- Grep `World` in `.`
- Grep `.` in `src/noggit/World.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.cpp" -Pattern "fog|Fog|dbc|DBC|light" -CaseSensitive:$false | Select-Object -First 50`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "fog" -CaseSensitive:$false | Select-Object -First 40 Path,LineNumber,Line`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "light\.dbc|LightParams|light_param|LightData|lighting_ubo|fog_color|fo…`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.h,*.hpp | Select-String -Pattern "Light\.dbc|light_dbc|LightDbc|lightdbc" -CaseSensitive:$false | Select…`
- Read `src/noggit/Sky.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "fog|Fog|light" | Select-Object -First 80 LineNumber,Line`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\Sky.cpp" -Pattern "fog" -CaseSensitive:$false | Select-Object -First 40`
- Read `src/noggit/DBC.h`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- WebFetch https://wowdev.wiki/LightParams
- WebFetch https://wowdev.wiki/LightFloatBand
- WebSearch "wowdev LightParams.dbc 3.3.5 LightIntBand id"
- WebFetch https://trinitycore.info/files/DBC/335/lightparams
- WebFetch https://www.wowdev.wiki/DB/LightParams
- WebFetch https://trinitycore.info/files/DBC/335/lightintband
- WebFetch https://trinitycore.info/files/DBC/335/lightfloatband

</details>

Verifying `NUM_SkyColorNames`, `LightParamsDB` field layout vs Trinity 3.3.5, and shader fog usage.

<details><summary>21 tool call(s)</summary>

- Read `src/noggit/Sky.h`
- Read `src/noggit/DBC.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\*.glsl" -Pattern "Fog|fog" | Select-Object -First 35 Path,LineNumber,Line`
- Read `src/noggit/DBCFile.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\*.glsl" -Pattern "FogStart|FogEnd|fog" -CaseSensitive:$false | Select-Object -First 25`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\*.glsl" -Pattern "FogStart|FogEnd|fogParams" | ForEach-Object { "$($_.Filename):$($_.LineNumber): $($_.Line.Tr…`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src" -Pattern "AmbientColor_FogEnd\.w \* DiffuseColor_FogStart" -Recurse | Select-Object Path,LineNumber`
- Grep `AmbientColor_FogEnd\.w \* DiffuseColor_FogStart` in `.`
- Grep `DiffuseColor_FogStart\.w` in `src`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.glsl,*.cpp,*.hpp | Select-String -Pattern "FogEnd.w \* DiffuseColor_FogStart" | Select-Object Path,LineNumber`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Filter "*.glsl" | Select-String -SimpleMatch "AmbientColor_FogEnd.w * DiffuseColor_FogStart.w" | Select-Object Path,LineNumber`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl" -Filter "*.glsl" | ForEach-Object { Select-String -Path $_.FullName -Pattern "FogStart.w" }`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.cpp,*.hpp,*.h | Select-String -Pattern "LightParamsDB::" | Select-Object -Unique Line`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Recurse -Include *.cpp,*.hpp,*.h | Select-String -Pattern "LightParamsDB"`
- Read `src/noggit/Sky.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.cpp,*.hpp,*.h | Select-String -Pattern "cloudTypeID"`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\LightEditor" -Include *.cpp,*.hpp | Select-String -Pattern "LightParams|glow|water_shallow"`

</details>

Identifying the issue: `WorldRender::updateLightingUniformBlock` sets `DiffuseColor_FogStart.w` to absolute fog start and `AmbientColor_FogEnd.w` to absolute fog end (from `Skies::fog_distance_start/end()`, derived from LightFloatBand via `Sky::floatParamFor`). Shaders incorrectly compute `start = AmbientColor_FogEnd.w * DiffuseColor_FogStart.w`, which treats stored start like a multiplier and breaks fog vs. Light.dbc data. Fixing shaders to use `DiffuseColor_FogStart.w` as fog start. Aligning `LightParamsDB` field indices with 3.3.5 (Trinity/wowdev): remove erroneous `cloudTypeID`, set `glow` at index 3 and shift water/ocean/flags.

<details><summary>11 tool call(s)</summary>

- StrReplace `src/noggit/DBC.h`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.cpp,*.hpp,*.h | Select-String -Pattern "LightParamsDB|LightParams\.dbc" | Select-Object -First 40`
- Read `src/noggit/ui/tools/MapCreationWizard/Ui/MapCreationWizard.cpp`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\src" -Recurse -Include *.glsl | Select-String -Pattern "FogStart.w"`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.cpp`

</details>

Here is what was going wrong and what we changed.

### Cause
Fog distances and color already come from the Light chain (`Light.dbc` → `LightParams` id → `LightFloatBand` / `LightIntBand` in `Sky.cpp` / `Skies::update_sky_colors`). The CPU side puts **world-space** fog start/end into the lighting UBO:

```2707:2708:src/noggit/rendering/WorldRender.cpp
  _lighting_ubo_data.DiffuseColor_FogStart = {diffuse.x,diffuse.y,diffuse.z, _skies->fog_distance_start()};
  _lighting_ubo_data.AmbientColor_FogEnd = {ambient.x,ambient.y,ambient.z, _skies->fog_distance_end()};
```

Those match `Skies` (DBC-based `_fog_distance` / `_fog_multiplier`, then `/ 36`):

```1225:1232:src/noggit/Sky.cpp
float Skies::fog_distance_end() const
{
  return _fog_distance / 36.f;
}

float Skies::fog_distance_start() const
{
  return (_fog_distance / 36.f) * _fog_multiplier;
}
```

But the terrain / M2 / WMO / liquid fragment shaders used:

`float start = AmbientColor_FogEnd.w * DiffuseColor_FogStart.w;`

That only makes sense if `.w` stored **end** and **multiplier**; it is wrong when `.w` stores **end** and **start** (as the C++ does), so fog did not follow the DBC-driven distances.

### Fixes
1. **Shaders** (`terrain_frag.glsl`, `m2_frag.glsl`, `wmo_frag.glsl`, `liquid_frag.glsl`): use `float start = DiffuseColor_FogStart.w;` so fog start/end match the UBO and thus `LightFloatBand` data.
2. **`LightParams.dbc` layout in `DBC.h`**: for WotLK 3.3.5, `glow` and the water/ocean floats were one column late because a non‑existent `cloudTypeID` uint was inserted at index 3. Indices are aligned with the usual 3.3.5 layout (glow at 3, water/ocean at 4–7, flags at 8) so non-band fields from `LightParams` also match the client.

Together, viewport fog should now track **fog end**, **fog start** (end × multiplier from the float band), and **fog color** from the same Light data the game uses, instead of the previous broken start term.

---

## 🧑 User

after each iteration, lets build the project

### 🤖 Assistant

Locating the build system and running a build to verify the project compiles.

<details><summary>7 tool call(s)</summary>

- Glob `CMakeLists.txt`
- Glob `**/BUILD*.md`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream" -Name | Select-Object -First 30`
- Read `README.md`
- Shell `Get-ChildItem "c:\Users\donal\Desktop\noggit-red-upstream\build" -Name | Select-Object -First 20`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/31d4da9a-f5b8-42cf-8405-a1376f6d6ef5.txt`

</details>

Build finished successfully.

I ran:

```bash
cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release
```

Exit code was **0** (Release). There was a Qt deploy **warning** about `VCINSTALLDIR` not being set; it did not fail the build.

**Going forward:** after each change pass in this repo, I will run the same build (or `--config Debug` if you prefer that as your day-to-day config). Say which config you want as the default if it is not Release.
