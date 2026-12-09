# let's reimplement cursor changing functionality. when pressing shift+C, the curs…

- Cursor conversation `88c379c1-2537-4e35-b96b-9e4de6321629`
- Last activity: 2026-05-24 02:55

---

## 🧑 User

let's reimplement cursor changing functionality. when pressing shift+C, the cursor should change. The current cursor should be the default still but attached are some that i want implemented. 
- The same cursor as default but it does not wrap around terrain
- a non terrain wrapping sphere
- no outline for cursor boundaries
- a dotted outline that is color customizable for the inner and outer radius

### 🤖 Assistant

Exploring how brush cursors are implemented and whether Shift+C cycling already exists.

<details><summary>38 tool call(s)</summary>

- Subagent (explore): Explore brush cursor rendering — Search the noggit codebase at c:\Users\donal\Desktop\noggit-red-upstream for brush cursor rendering implementation. Find: 1. How the terrain-wrapping brush cursor is drawn (wireframe disk, radial lines, etc.) 2. Files/classes involved (MapView, World, shaders, etc.) 3. Any existing cursor mode or st…
- Grep `shift.*C|Shift\+C|cursor.*mode|brush.*cursor|CursorMode|cursor_style` in `.`
- Grep `wrap.*terrain|terrain.*wrap|brush.*outline|inner.*radius|outer.*radius` in `.`
- Grep `_cursorType|CursorType|draw_wireframe|wireframe_type|shift.*[Cc]` in `src/noggit`
- Grep `Shift|Qt::Key_C|Key_C` in `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/CursorRender.hpp`
- Read `src/noggit/rendering/CursorRender.cpp`
- Read `src/noggit/tool_enums.hpp`
- Grep `cursor_style|brush_cursor|display_cursor|BrushCursor|cursor_display` in `.`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `cursor|wireframe` in `src/noggit/ui/windows/settingsPanel`
- Read `src/noggit/rendering/glsl/cursor_frag.glsl`
- Grep `_cursor_render|CursorRender|brush_cursor|BrushCursor` in `.`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `addHotkey` in `src/noggit/MapView.cpp`
- Grep `cursor_render|CursorRender` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `cursor_color|inner_cursor|outer_cursor` in `src/noggit`
- Grep `GL_LINE_STIPPLE|stipple|dashed|dotted|line_stipple` in `.`
- Read `src/noggit/ToolDrawParameters.hpp`
- Read `src/noggit/MapView.h`
- Grep `CoreProfile|CompatibilityProfile|OpenGL` in `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `draw_cursor|brush.*style|cursor.*style|BrushDisplay` in `.`
- Grep `Shift\+C|brush.*cursor|cursor.*style|BrushCursor` in `c:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts`
- Grep `BrushCursorStyle|cursor_display_mode|display_style` in `.`
- Read `src/opengl/types.hpp`
- Grep `draw_wireframe|_draw_wireframe` in `src/noggit`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `contour_alpha` in `src/noggit/rendering/glsl`
- Read `src/noggit/MapView.cpp`
- Grep `void addHotkey|MOD_shift` in `src/noggit/MapView.h`
- Grep `addHotkey` in `src/noggit`

</details>

Confirming how the default cursor combines terrain-shader rings and F10 wireframe. Asking two clarifications that affect the implementation.

#### ❓ Asked: Brush cursor modes — quick clarifications
- For the **default** cursor (image 1 with radial grid on hills), should that mode always include the wireframe grid around the brush, or keep today’s behavior where the grid is only shown when **F10 Wireframe** is enabled? _(options: Always show wireframe grid in default cursor mode (independent of F10), Keep F10 toggle — default mode only changes ring/outline behavior)_
- For the **dotted outline** mode with separate inner/outer colors, where should those colors be configured? _(options: Settings panel (persisted, like wireframe color), View menu / toolbar pickers, Hard-coded defaults for now (white inner, red outer))_

<details><summary>4 tool call(s)</summary>

- Grep `statusBar|showMessage|notify.*hotkey` in `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_line_render|GL_LINE|depth_mask` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/cursor_vert.glsl`

</details>

Creating the plan from codebase research and your clarifications.

#### 📋 Plan: Brush cursor cycling

Add a persisted brush cursor display style cycled with Shift+C, keeping today’s terrain-wrapped rings as default, and implementing flat circle, sphere, no-outline, and terrain-wrapped dotted dual-color rings via terrain shader + the existing CursorRender path.

# Brush cursor style cycling (Shift+C)

## Current behavior (unchanged as default)

The live brush cursor for `CursorType::CIRCLE` is drawn in the **terrain fragment shader**, not `CursorRender` (which exists but is never called from [`WorldRender::draw`](src/noggit/rendering/WorldRender.cpp)).

```747:754:src/noggit/rendering/glsl/terrain_frag.glsl
  if(draw_cursor_circle == 1)
  {
    float diff = length(vary_position.xz - cursor_position.xz);
    diff = min(abs(diff - outer_cursor_radius), abs(diff - outer_cursor_radius * inner_cursor_ratio));
    float alpha = smoothstep(0.0, length(fw.xz), diff);
    out_color.rgb = mix(cursor_color.rgb, out_color.rgb, alpha);
  }
```

Rings follow terrain because they are evaluated per-fragment on the heightmap mesh (`vary_position`). F10 wireframe remains a **separate** toggle (per your answer).

## Target modes (cycle order)

| # | Mode | Visual | Render path |
|---|------|--------|-------------|
| 0 | **TerrainWrap** (default) | Solid inner/outer rings on terrain | Current `terrain_frag` block |
| 1 | **FlatCircle** | Same rings, flat at cursor Y | `CursorRender::circle` (disable terrain rings) |
| 2 | **Sphere** | 3D wireframe sphere at cursor | `CursorRender::sphere` |
| 3 | **NoOutline** | No boundary rings | `draw_cursor_circle = 0` |
| 4 | **DottedOutline** | Dashed rings; inner white / outer red (settings) | Extended `terrain_frag` |

Style applies only when the active tool uses `CursorType::CIRCLE` (stamp/mask tools keep `STAMP` unchanged).

```mermaid
flowchart LR
  shiftC[Shift+C] --> MapView[MapView::_brush_cursor_style]
  MapView --> params[WorldRenderParams]
  params --> terrain[terrain_frag.glsl]
  params --> glLines[CursorRender after terrain pass]
  terrain --> wrap[TerrainWrap / Dotted / NoOutline]
  glLines --> flat[FlatCircle / Sphere]
```

## 1. New enum and render params

**[`src/noggit/tool_enums.hpp`](src/noggit/tool_enums.hpp)** — add (separate from `CursorType`, which stays NONE/CIRCLE/STAMP for tool mask behavior):

```cpp
enum class BrushCursorStyle : int
{
  TerrainWrap = 0,
  FlatCircle,
  Sphere,
  NoOutline,
  DottedOutline,
};
```

**[`src/noggit/rendering/WorldRender.hpp`](src/noggit/rendering/WorldRender.hpp)** — extend `WorldRenderParams`:

- `BrushCursorStyle brush_cursor_style`
- `glm::vec4 inner_cursor_outline_color` (default white)
- `glm::vec4 outer_cursor_outline_color` (default red)

## 2. MapView: state, hotkey, persistence, wiring

**[`src/noggit/MapView.h`](src/noggit/MapView.h)** — member `BrushCursorStyle _brush_cursor_style`.

**[`src/noggit/MapView.cpp`](src/noggit/MapView.cpp)**:

- Load/save in `onSettingsSave()` / constructor via `QSettings` keys:
  - `brush_cursor/style` (int)
  - `brush_cursor/inner_color`, `brush_cursor/outer_color` (`QColor`)
- `addHotkey(Qt::Key_C, MOD_shift, ...)` cycles `(int)_brush_cursor_style + 1` modulo `DottedOutline + 1`, persists, shows a short `statusBar()->showMessage(...)` with the mode name.
- In `draw_map()`, copy into `renderParams` (only when `_cursorType == CursorType::CIRCLE`).

## 3. WorldRender: route styles to shaders / GL lines

**[`src/noggit/rendering/WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp)** (~terrain uniform block at 1121 and after terrain VAO draw ~1225):

**Terrain uniforms** (when `cursor_type == CIRCLE`):

| Style | `draw_cursor_circle` | Extra uniforms |
|-------|---------------------|----------------|
| TerrainWrap | `1` | `cursor_color` (tool color) |
| DottedOutline | `3` (new value) | `inner_cursor_color`, `outer_cursor_color` |
| NoOutline / Flat / Sphere | `0` | — |

**GL overlay** (new `drawBrushCursorOverlay(...)` helper, called after terrain chunks, before MCCV viz):

- **FlatCircle**: `_cursor_render.draw(Mode::circle, mvp, cursor_color, cursor_pos, brush_radius, inner_radius_ratio)` with depth test on, blend off (match existing line draws).
- **Sphere**: same with `Mode::sphere`.
- Enable line smoothing consistent with other overlays (~1752).

[`CursorRender`](src/noggit/rendering/CursorRender.cpp) already places geometry at `cursor_pos + position * radius` with circle in the XZ plane (flat Y) and sphere in 3D — no geometry changes needed for modes 1–2.

## 4. Shader changes

**[`src/noggit/rendering/glsl/terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl)**:

- Add uniforms: `vec4 inner_cursor_color`, `vec4 outer_cursor_color` (used only in dotted mode).
- Replace the single `draw_cursor_circle == 1` branch with:
  - `== 1` — existing solid ring logic (TerrainWrap).
  - `== 3` — **DottedOutline**:
    - Compute `dist` in XZ as today.
    - Separate `at_outer` / `at_inner` ring distances.
    - Dash via `atan` angle: `fract(angle / TWO_PI * dash_count)` (e.g. 48 segments) multiplied into ring alpha.
    - Mix `outer_cursor_color` / `inner_cursor_color` independently (whichever ring is closer wins, same as current `min()` selection).

**[`src/noggit/rendering/glsl/cursor_frag.glsl`](src/noggit/rendering/glsl/cursor_frag.glsl)** — no change required (flat/sphere use solid lines).

## 5. Settings panel

**[`src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`](src/noggit/ui/windows/settingsPanel/SettingsPanel.ui)** + **[`SettingsPanel.cpp`](src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp)**:

- New group **“Brush cursor outline”** with two `color_widgets::ColorSelector` rows:
  - Inner outline color (default white)
  - Outer outline color (default red)
- Load/save alongside existing wireframe settings; apply on save via `MapView::onSettingsSave()` (or signal already used for wireframe refresh).

## 6. Documentation

**[`src/noggit/ui/Help.cpp`](src/noggit/ui/Help.cpp)** — add hotkey row: Shift+C cycles brush cursor display style.

## Files touched (summary)

| File | Change |
|------|--------|
| `tool_enums.hpp` | `BrushCursorStyle` enum |
| `WorldRender.hpp` / `.cpp` | Params + terrain uniforms + `drawBrushCursorOverlay` |
| `terrain_frag.glsl` | Dotted mode (`draw_cursor_circle == 3`) |
| `MapView.h` / `.cpp` | State, Shift+C, QSettings, `draw_map` wiring |
| `SettingsPanel.ui` / `.cpp` | Inner/outer outline colors |
| `Help.cpp` | Hotkey help |

## Testing checklist

- Terrain tool with inner radius &gt; 0: cycle all 5 modes; default matches pre-change rings on hills.
- Flat circle stays level when moving over slopes; sphere stays centered in 3D.
- NoOutline hides rings; F10 wireframe still independent.
- Dotted mode shows white inner / red outer dashes on terrain; colors change after Settings save.
- Stamp/mask tools unaffected.
- Shift+C persists across restart.


---

## 🧑 User

Brush cursor style cycling (Shift+C)

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

Implementing brush cursor style cycling per the plan. Starting with the enum and render params.

<details><summary>28 tool call(s)</summary>

- Read `src/noggit/tool_enums.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/tool_enums.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `TWO_PI|PI` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `onSettingsSave` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- Read `src/noggit/ui/Help.cpp`

</details>

Implementing MapView changes and settings UI.

<details><summary>20 tool call(s)</summary>

- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Grep `tool_enums|#include <algorithm>` in `src/noggit/MapView.h`
- Grep `#include <algorithm>` in `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.ui`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- StrReplace `src/noggit/ui/Help.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `save_changes|onSettingsSave|emit.*settings` in `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Read `src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp`
- Grep `#include <` in `src/noggit/MapView.cpp`
- Grep `FontNoggit::c\b|enum.*FontNoggit` in `src/noggit`
- StrReplace `src/noggit/MapView.cpp`
- Grep `FontNoggit` in `src/noggit`
- Read `src/noggit/ui/FontNoggit.hpp`
- Glob `**/build*/**/Noggit*.vcxproj`

</details>

Brush cursor style cycling is implemented. Summary:

### Behavior
- **Shift+C** cycles: Terrain wrap → Flat circle → Sphere → No outline → Dotted outline → (repeat)
- Mode is stored in `brush_cursor/style` and shown in the status bar for 3 seconds
- **F10 wireframe** is unchanged and independent of cursor style

### Rendering
| Style | Implementation |
|-------|----------------|
| **Terrain wrap** (default) | Terrain shader solid rings (`draw_cursor_circle == 1`) |
| **Flat circle** | `CursorRender` circle at cursor Y; terrain rings off |
| **Sphere** | `CursorRender` wireframe sphere |
| **No outline** | No rings (terrain or GL) |
| **Dotted outline** | Terrain shader dashed rings (`draw_cursor_circle == 3`) with separate inner/outer colors |

Stamp/mask tools (`CursorType::STAMP`) are unaffected.

### Settings
**Settings → Brush cursor outline**:
- Inner outline color (default white)
- Outer outline color (default red)

Used by dotted mode; saved to `brush_cursor/inner_color` and `brush_cursor/outer_color`.

### Files changed
- [`tool_enums.hpp`](src/noggit/tool_enums.hpp) — `BrushCursorStyle` enum
- [`WorldRender.hpp`](src/noggit/rendering/WorldRender.hpp) / [`.cpp`](src/noggit/rendering/WorldRender.cpp) — params, uniforms, `drawBrushCursorOverlay`
- [`terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl) — dotted ring mode
- [`MapView.h`](src/noggit/MapView.h) / [`.cpp`](src/noggit/MapView.cpp) — state, hotkey, persistence
- [`SettingsPanel.ui`](src/noggit/ui/windows/settingsPanel/SettingsPanel.ui) / [`.cpp`](src/noggit/ui/windows/settingsPanel/SettingsPanel.cpp) — color pickers
- [`Help.cpp`](src/noggit/ui/Help.cpp) — Shift+C help entry

Rebuild the project so the updated `SettingsPanel.ui` and shaders are compiled. Then test with a terrain tool that has inner radius set to see all ring modes.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

go ahead and test

### 🤖 Assistant

Building the project to verify the brush cursor implementation compiles and runs.

<details><summary>8 tool call(s)</summary>

- Read `c:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/1.txt`
- Glob `**/CMakeLists.txt`
- Grep `BrushCursorStyle|drawBrushCursorOverlay|brush_cursor` in `src/noggit`
- Grep `brush_cursor|BrushCursor` in `.`
- Glob `CMakeLists.txt`
- Read `src/noggit/tool_enums.hpp`
- Read `src/noggit/MapView.cpp`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream" -Filter "CMakeLists.txt" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 5 FullName`

</details>

Implementation is present. Building the project to verify it compiles.

<details><summary>2 tool call(s)</summary>

- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release 2>&1 | Select-Object -Last 80`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/443584.txt`

</details>

Build succeeded. Checking that our changed files compiled and whether we can run a startup smoke test.

<details><summary>18 tool call(s)</summary>

- Grep `MapView\.cpp|WorldRender\.cpp|SettingsPanel|terrain_frag` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/443584.txt`
- Grep `--help|argc|commandLine` in `src/noggit`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `drawBrushCursorOverlay|brush_cursor_style` in `src/noggit/rendering/WorldRender.cpp`
- Shell `& "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.exe" --help 2>&1; echo "exit: $LASTEXITCODE"`
- Grep `drawBrush|BrushCursor|brush_cursor` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `drawBrushCursorOverlay` in `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-String -Pattern "MapView|WorldRender|SettingsPanel|error C|FAILED|succeeded" | Select-Ob…`
- Grep `brush_cursor` in `build`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapView.cpp`
- Glob `**/ui_SettingsPanel.h`
- Shell `(Get-Item "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp").LastWriteTime = Get-Date; (Get-Item "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp").La…`
- Shell `(Get-Item "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\windows\settingsPanel\SettingsPanel.cpp").LastWriteTime = Get-Date; cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build"…`
- Shell `$proc = Start-Process -FilePath "c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.exe" -PassThru -WindowStyle Minimized; Start-Sleep -Seconds 5; if (-not $proc.HasExited) { $proc.Cl…`

</details>

## Test results

### Automated checks (passed)

| Check | Result |
|-------|--------|
| **Release build** (`cmake --build ... --config Release`) | Success — `noggit.exe` built |
| **Forced recompile** `MapView.cpp`, `WorldRender.cpp`, `SettingsPanel.cpp` | No errors |
| **Startup smoke test** (5s launch) | No immediate crash |

### Manual checks (for you in the editor)

I can’t verify the 3D cursor visuals from here. After opening a map with a terrain tool (e.g. raise/lower):

1. **Shift+C** — Status bar should cycle: Terrain wrap → Flat circle → Sphere → No outline → Dotted outline.
2. **Terrain wrap** — Rings follow hills (same as before).
3. **Flat circle** — Rings stay level when moving over slopes.
4. **Sphere** — Wireframe sphere at the cursor.
5. **No outline** — No inner/outer rings (F10 wireframe still works separately).
6. **Dotted outline** — Dashed inner (white) and outer (red) rings on terrain.
7. **Settings** — Settings → Brush cursor outline → change colors → Save → dotted mode updates.
8. **Persistence** — Restart app; last style and colors should restore.
9. **Stamp tools** — Image-mask tools should still use stamp cursor; Shift+C should not change that.

If anything fails in manual testing, say which mode and what you see.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

Build finished successfully. `noggit.exe` is at `build\bin\Release\`, and the brush cursor changes (`MapView.cpp`, `WorldRender.cpp`, `SettingsPanel.cpp`) compiled cleanly. A short startup smoke test also passed with no crash.

You can run the app and use **Shift+C** on a terrain tool to cycle through the five cursor styles.

---

## 🧑 User

in edit, let's get a window to set the cursor as well as keeping the keybind

### 🤖 Assistant

Exploring how Edit menu items and similar settings dialogs are implemented in MapView.

<details><summary>29 tool call(s)</summary>

- Grep `edit_menu|ADD_ACTION.*edit` in `src/noggit/MapView.cpp`
- Grep `BrushCursor|brush_cursor|_brush_cursor` in `src/noggit`
- Grep `QActionGroup|addAction.*radio|exclusive` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Grep `QDialog|addMenu.*submenu|QMenu\*` in `src/noggit/MapView.cpp`
- Grep `QDialog|exec\(\)|show\(\)` in `src/noggit/MapView.cpp`
- Glob `**/*Dialog*`
- Grep `ADD_ACTION|#define ADD_` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `CMakeLists.txt`
- Read `src/noggit/ui/RampCreationTool.hpp`
- Grep `RampCreation|openRamp` in `src/noggit/MapView.cpp`
- Grep `RampCreationTool` in `CMakeLists.txt`
- Read `src/noggit/MapView.cpp`
- Glob `**/*`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\CMakeLists.txt" -Pattern "RampCreation|MapView.cpp" | Select-Object -First 10`
- Read `src/noggit/MapView.h`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\cmake\*.cmake" -Pattern "noggit.*cpp|NOGGIT_SOURCES" | Select-Object -First 15`
- Read `src/noggit/ui/RampCreationTool.cpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp" -Pattern "openRampCreation|_ramp_creation" | Select-Object -First 10`
- Read `CMakeLists.txt`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`

</details>

Adding a brush cursor tool window (like the ramp tool) and wiring it into the Edit menu, sharing logic with the Shift+C hotkey.

<details><summary>21 tool call(s)</summary>

- Write `src/noggit/ui/BrushCursorTool.hpp`
- Write `src/noggit/ui/BrushCursorTool.cpp`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Grep `#include.*QColor` in `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/Help.cpp`
- Read `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-String -Pattern "BrushCursor|MapView|error C|error LNK|FAILED"`
- Shell `cmake "c:\Users\donal\Desktop\noggit-red-upstream" -B "c:\Users\donal\Desktop\noggit-red-upstream\build" 2>&1 | Select-Object -Last 5; cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" …`

</details>

Added a **Brush Cursor** window under **Edit → Brush cursor...**, matching the ramp tool pattern.

### What you get
- **Edit → Brush cursor...** opens a floating window with:
  - Radio buttons for all 5 display styles
  - Inner/outer color pickers (enabled for dotted outline)
  - **Next style (Shift+C)** button
- **Shift+C** still cycles styles and updates the window if it’s open
- Status bar still shows the current style name when you change it

### Files
- [`src/noggit/ui/BrushCursorTool.hpp`](src/noggit/ui/BrushCursorTool.hpp) / [`.cpp`](src/noggit/ui/BrushCursorTool.cpp) — new tool window
- [`MapView.h`](src/noggit/MapView.h) / [`MapView.cpp`](src/noggit/MapView.cpp) — shared `setBrushCursorStyle()` / `cycleBrushCursorStyle()`, menu entry, window management
- [`Help.cpp`](src/noggit/ui/Help.cpp) — help text mentions the Edit menu path

Release build completed successfully after re-running CMake so the new source file is included.

---

## 🧑 User

on the dotted line cursor, let's change the color of the outer radius to the color of the vertex color when in that tool

### 🤖 Assistant

Finding how the vertex color tool exposes its color and where dotted cursor outline colors are set.

<details><summary>13 tool call(s)</summary>

- Grep `inner_cursor_outline|outer_cursor_outline|DottedOutline|brushCursor` in `src/noggit`
- Grep `shaderColor|cursor_color|VertexPainter` in `src/noggit/tools/VertexPainterTool.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/tools/VertexPainterTool.cpp`
- Grep `shaderColor|editing_mode::mccv` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Grep `mccv|vertex.*paint` in `src/noggit/tool_enums.hpp`
- Read `src/noggit/ui/ShaderTool.hpp`
- Read `src/noggit/MapView.cpp`
- Grep `terrainMode|editing_mode::mccv` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.h`
- Read `src/noggit/MapView.h`

</details>

Using the vertex color tool's brush color for the dotted cursor's outer ring in MCCV mode.

<details><summary>9 tool call(s)</summary>

- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/BrushCursorTool.cpp`
- StrReplace `src/noggit/ui/BrushCursorTool.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|FAILED|BrushCursor|MapView"`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|FAILED"`

</details>

When **Vertex Shading (mccv)** is active and the brush cursor is **Dotted outline**, the outer ring now uses the tool’s current vertex color (`ShaderTool::shaderColor()`), matching the solid cursor color there. The inner ring still uses the settings color (default white).

In other tools, the outer ring still uses the red from **Settings → Brush cursor outline**. In the brush cursor window, the outer color picker is disabled in mccv dotted mode with a tooltip explaining that it follows the vertex color.

---

## 🧑 User

looking at shadows further, it looks like it follows the borders of some of the billboard textures, can we change it to match the actual texture?

### 🤖 Assistant

Investigating how realtime shadows are rendered for models and whether alpha-tested billboards are handled.

<details><summary>34 tool call(s)</summary>

- Subagent (explore): Explore shadow rendering for billboards — Search the noggit codebase at c:\Users\donal\Desktop\noggit-red-upstream for realtime shadow rendering, especially for M2 models, billboards, foliage, alpha cutout in shadow passes. Find: 1. Shadow depth pass shaders (m2, wmo, terrain) 2. Whether alpha test / discard is used in shadow maps 3. Billbo…
- Grep `shadow|alpha.*test|discard|billboard` in `src/noggit/rendering/glsl`
- Grep `draw_realtime_shadows|sun_shadow|shadow.*pass` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `prepareDraw|blend_mode|pixel_shader` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `resources/resources.qrc`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/wmo_vert.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/RealtimeGpuShadowMap.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Pattern "renderer\(\)->draw\(" -Recurse | Select-Object -First 25`
- Grep `renderer\(\)->draw\(` in `src/noggit`
- Shell `rg "renderer\(\)->draw\(" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -l`
- Shell `Get-ChildItem -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" -Filter "*.cpp" -Recurse | Select-String -Pattern "renderer\(\)->draw\(" | Select-Object -First 15 Path,LineNumber`
- Shell `Select-String -Path "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp" -Pattern "->draw \(" | Select-Object LineNumber,Line`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`

</details>

Implementing alpha-tested shadow depth using the same M2 combiner logic as the lit pass, plus a WMO alpha shadow shader.

<details><summary>21 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Write `src/noggit/rendering/glsl/sun_shadow_wmo_depth_frag.glsl`
- StrReplace `resources/resources.qrc`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `depth_mask_setter` in `src/opengl`
- Grep `src_from_qrc|#define` in `src/opengl/shader`
- Glob `**/shader*`
- Read `src/opengl/shader.hpp`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release --target noggit 2>&1 | Select-String -Pattern "error C|error LNK|FAILED|shader"`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/294952.txt`

</details>

Shadows were being cast from full billboard quads because the sun shadow depth pass used an empty fragment shader—every triangle wrote depth, ignoring texture alpha.

### What changed

1. **M2 models (trees, foliage billboards)**  
   The shadow depth pass now uses `m2_frag.glsl` with `M2_SHADOW_DEPTH_PASS`, so it runs the same alpha/cutout rules as the lit pass (blend mode, pixel shader combiners, `discard`).  
   For **alpha-key** foliage where the opaque combiner ignores texture alpha in `color.a`, an extra texture-alpha check was added for the shadow pass.

2. **WMO**  
   New [`sun_shadow_wmo_depth_frag.glsl`](src/noggit/rendering/glsl/sun_shadow_wmo_depth_frag.glsl) discards fragments below the WMO alpha-test threshold (same as the lit pass).

3. **Shadow pass GL state**  
   Blending is disabled and depth writes stay on during the shadow depth pass, so alpha batches don’t write incorrect depth.

4. **Billboards**  
   Bone animation runs in the shadow pass (`animate = true`) so billboard bones update for the light view.

Rebuild completed successfully. With **realtime shadows** enabled (F10/view toolbar), tree and foliage shadows should follow leaf shapes instead of rectangular card outlines. If any model still looks wrong, say which asset—it may use a blend mode that needs a separate rule.
