# can we add a button to toggle tileset rendering? itll be next to the vertex rend…

- Cursor conversation `04ac1218-9dc1-4848-87af-c7dc019ed798`
- Last activity: 2026-04-26 06:08

---

## 🧑 User

can we add a button to toggle tileset rendering? itll be next to the vertex rendering button

### 🤖 Assistant

Searching for the vertex-rendering button and how tileset rendering is controlled so we can add a matching toggle.

<details><summary>68 tool call(s)</summary>

- Grep `vertex.*render|render.*vertex` in `.`
- Grep `tileset` in `.`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.hpp`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Grep `_draw_` in `src/noggit`
- SemanticSearch "Where is terrain tileset or texture layer rendering toggled?"
- Grep `draw_vertex|BoolToggle|_draw` in `src/noggit/MapView.h`
- Grep `tileset|alphamap|texture.*terrain|terrain.*texture` in `src/noggit/rendering`
- Glob `**/MapView.h`
- Glob `**/MapView.*`
- Grep `_draw_vertex_color` in `src/noggit`
- Grep `_draw_vertex` in `.`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- SemanticSearch "Where is _draw_vertex_color used in rendering?"
- Grep `vertex_color|draw_vertex` in `src/noggit/MapView.cpp`
- Shell `rg "draw_vertex" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" 2>nul | head -40`
- Grep `draw_vertex` in `src/noggit/MapView.cpp`
- Grep `_draw_` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Glob `**/MapView.h`
- Grep `_draw_vertex_color` in `src/noggit`
- Grep `vertex_color` in `.`
- Read `src/noggit/MapView.h`
- Grep `vertex_color|draw_vertex` in `src/noggit/rendering/WorldRender.cpp`
- Grep `vertex_color|draw_vertex` in `src/noggit`
- Grep `vertex_color|draw_vertex` in `src/noggit`
- Shell `findstr /s /i "draw_vertex vertex_color" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.h" "c:\Users\donal\Desktop\noggit-red-up…`
- Shell `cmd /c "findstr /s /i /m draw_vertex c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.*"`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `vertex|tile|terrain` in `src/noggit/rendering/WorldRender.hpp`
- Shell `cmd /c "findstr /s /n /i draw_vertex overlay_params WorldRender c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\*.*"`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `TerrainParamsUniformBlock|draw_vertex_color` in `src`
- Shell `cmd /c "findstr /s /n /i TerrainParamsUniformBlock c:\Users\donal\Desktop\noggit-red-upstream\src\opengl\*.hpp c:\Users\donal\Desktop\noggit-red-upstream\src\opengl\*.inl 2>nul"`
- Read `src/opengl/types.hpp`
- Shell `cmd /c "findstr /s /n /i updateTerrainParamsUniformBlock c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp"`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `cmd /c "findstr /n /i WorldRenderParams draw_vertex MapView.cpp c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp | head -80"`
- Shell `cmd /c "findstr /n draw_vertex _terrain_params c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp"`
- Shell `cmd /c "findstr /n draw_vertex_color c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp"`
- Shell `cmd /c "findstr /n terrain_params_ubo_data c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\WorldRender.cpp"`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `cmd /c "findstr /n WorldRenderParams c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`
- Read `src/noggit/MapView.cpp`
- Shell `cmd /c "findstr /s /n /m draw_vertex c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp"`
- Shell `cmd /c "findstr /n draw_vertex c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `cmd /c "findstr /n getTerrainParamsUniformBlock c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `cmd /c "findstr /n initializeGL c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`
- Read `src/noggit/MapView.cpp`
- Grep `add_tool_icon` in `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Shell `cmd /c "findstr /n add_tool_icon c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\ViewToolbar\Ui\ViewToolbar.cpp"`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Shell `cmd /c "findstr /n _draw_vertex_color c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`
- Shell `cmd /c "findstr /n draw_vertex c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\World.cpp"`
- Shell `cmd /c "findstr /s /n terrain_params_ubo_data.draw_vertex c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\*.cpp"`
- Read `src/noggit/BoolToggleProperty.hpp`
- Shell `cmd /c "findstr /s /n draw_vertex_color c:\Users\donal\Desktop\noggit-red-upstream\src\*.cpp"`
- Shell `cmd /c "findstr /n _view_toolbar c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp | findstr /i connect"`
- Shell `cmd /c "findstr /n MapView::MapView c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapView.cpp"`
- Read `src/noggit/MapView.cpp`
- Shell `cmd /c "findstr /n TILE\|TEXTURE\|PAINT c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\FontNoggit.hpp"`
- Read `src/noggit/ui/FontNoggit.hpp`
- Read `src/noggit/ui/FontNoggit.hpp`
- Shell `cmd /c "findstr /n add_tool_icon c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\ui\tools\ViewToolbar\Ui\ViewToolbar.cpp"`

</details>

Adding `_draw_tileset` to the terrain overlay UBO and fragment shader (texture blending), wiring it in `MapView` (toolbar, menu, alloff, settings sync), and forcing tilesets on during minimap capture.

<details><summary>18 tool call(s)</summary>

- StrReplace `src/opengl/types.hpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmd /c "findstr /s /n overlay_params c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\rendering\glsl\*.glsl"`
- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release -j 8 2>&1`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/618011.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/618011.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/618011.txt`

</details>

Here’s what was added:

### Toolbar
- New **Tileset** toggle **immediately after Vertex Color**, using the texture-paint icon (`TOOL_TEXTURE_PAINT`).

### Behavior
- **`_draw_tileset`** (default **on**) is stored in the terrain **`overlay_params`** UBO as **`draw_tileset`**, next to **`draw_vertex_color`** in both `types.hpp` and `terrain_frag.glsl`.
- In the fragment shader, when **`draw_tileset == 0`**, the blended layer result is replaced with **white** before specular, vertex color, and lighting—so geometry, MCCV, shadows, and overlays still behave as before, only the **ground tile textures** are hidden.
- A **`changed`** connection on **`_draw_tileset`** keeps the UBO in sync when you use the **toolbar** (same idea as the view menu for this flag).
- **View → Tileset** menu entry with shortcut **Shift+F5** (F3/F4 are Vertex Color / Baked Shadows).
- **Shift+F1 “all off”** mode: saves/restores tileset like the other toggles and forces tileset **on** while the mode is active (with textures visible for ground work).
- **Minimap render** forces **`draw_tileset = true`** so captures still get real tile blending.
- **`onSettingsSave()`** refreshes **`draw_tileset`** from the toggle after GL init.

Release **build completed successfully** (`exit_code: 0`).

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed).

### 🤖 Assistant

### Result

The **tileset visibility** work is done: there is a **Tileset** toolbar button next to **Vertex Color**, it drives a new **`draw_tileset`** flag in the terrain shader UBO, and turning it off shows **white terrain** (no blended ground textures) while **lighting, vertex color, shadows, and overlays** still apply. **Shift+F5** toggles it from the **View** menu; minimap capture **forces tilesets on**; **Shift+F1** “all off” saves/restores your tileset setting. The project **built successfully** after these changes.

### Follow-up

Nothing else is required for this feature. If you want, we can next align **Vertex Color** the same way as **Tileset** (toolbar ↔ UBO) so that button also updates the shader without relying on the menu shortcut.
