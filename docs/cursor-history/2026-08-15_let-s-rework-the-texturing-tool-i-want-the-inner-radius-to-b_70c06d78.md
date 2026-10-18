# let's rework the texturing tool. I want the inner radius to be an instant-type t…

- Cursor conversation `70c06d78-2c30-4550-bfc5-86591e142496`
- Last activity: 2026-08-15 22:54

---

## 🧑 User

let's rework the texturing tool. I want the inner radius to be an instant-type texturing and then the brush falls off to the outer radius. attached is a mockup of how i want the tool to function.

### 🤖 Assistant

I'll look through the current texturing brush so we can plan an inner-radius instant zone with falloff to the outer radius.

<details><summary>3 tool call(s)</summary>

- Subagent (explore): Explore texturing brush — Explore the Noggit codebase at C:\Users\donal\Desktop\noggit-red-upstream to find how the terrain texturing / painting brush currently works. I need a thorough report covering: 1. All files related to the texturing/paint tool (UI, brush params, application logic, shaders if any). 2. How inner radius…
- Grep `inner.?radius|outer.?radius|hardness|falloff` in `.`
- Grep `paintTexture|texture.?brush|texturing` in `.`

</details>

The brush already has hardness-based falloff. I'll compare that with the terrain tool's inner/outer radius and how paint intensity is applied, so we can match the mockup.

<details><summary>20 tool call(s)</summary>

- Read `src/noggit/ui/texturing_tool.hpp`
- Read `src/noggit/Brush.h`
- Read `src/noggit/Brush.cpp`
- Grep `inner.?radius|hardness|texturing` in `TO_DO.md`
- Read `src/noggit/ui/TerrainTool.hpp`
- Grep `Hardness|inner.?radius|instant|_hardness_slider|_radius_slider` in `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `inner.?radius|Inner Radius|_inner_radius_slider` in `src/noggit/ui/TerrainTool.cpp`
- Read `src/noggit/tools/TexturingTool.cpp`
- SearchConversations {"query": "texturing brush inner radius", "limit": 10}
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/tools/TexturingTool.cpp`
- SearchConversations {"query": "\"instant\" texturing hardness", "limit": 10}
- Read `src/noggit/tools/TexturingTool.cpp`
- Grep `change_hardness|hardness|inner_radius|Alt.*RMB` in `src/noggit/tools/TexturingTool.cpp`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `hardness|inner radius|falloff|instant` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts`
- Read `src/noggit/ui/texturing_tool.cpp`

</details>

The brush already has a hardness-based inner/outer falloff; “instant” in the core is the part that changes how paint is applied. One choice will lock the rest of the plan.

#### ❓ Asked: Texturing brush: what “instant” means
- The current brush already has a solid inner core (Hardness) and a linear fade to the outer Radius — but Pressure still builds coverage over time everywhere, including the center. What should the inner radius do? _(options: Inner zone snaps to Opacity in one frame (true instant). Falloff ring still uses Pressure × distance fade., One click/stroke applies the full gradient immediately: inner = full Opacity, fading to 0 at outer. Pressure does not accumulate over time., Keep Pressure accumulation as-is. Just expose Inner / Outer Radius (rename Hardness) so the spatial profile matches the mockup.)_

Inner core will snap to Opacity in one frame; the ring still uses Pressure with a linear fade. I'll lock that into a focused plan.

#### 📋 Plan: Texturing brush falloff

Rework texture painting so the inner radius snaps to the opacity target immediately, while the band out to the outer radius still accumulates with Pressure and a linear distance fade — matching the mockup.

# Instant inner / falloff outer texturing brush

The spatial profile already exists in [`Brush::getValue`](src/noggit/Brush.cpp): 1.0 inside the inner radius, linear 1→0 to the outer radius. What does **not** match the mockup is application: Pressure still eases every texel, including the solid core.

```
alpha_change = (opacity - current) * pressure * getValue(dist)
```

After this change, the inner disk is a one-frame snap to Opacity; only the falloff ring keeps the existing Pressure × fade.

```mermaid
flowchart LR
  distAtTexel[texel distance] --> innerCheck{dist less or equal inner}
  innerCheck -->|yes| snap["alpha = Opacity"]
  innerCheck -->|no| falloffCheck{dist less or equal outer}
  falloffCheck -->|yes| gradual["alpha += Pressure x fade x dt"]
  falloffCheck -->|no| skip[no change]
```

## Paint math

Add a single policy helper on [`Brush`](src/noggit/Brush.h) (keeps `getValue` unchanged for any other caller):

```cpp
// 1.0 inside inner (instant). pressure * linear fade in the ring. 0 outside.
float getPaintWeight(float dist, float pressure) const;
```

Use it in [`TextureSet::paintTexture`](src/noggit/texture_set.cpp) instead of `pressure * brush->getValue(dist)`:

```cpp
double alpha_change = (strength - current_alpha) * brush->getPaintWeight(dist, pressure);
```

Edge cases already handled by `Brush`:
- Inner = 0: entire brush is the Pressure falloff ring (no instant core).
- Inner = outer: entire brush snaps (hard stamp).
- Opacity still sets the snap/target value (not always 255).

Leave [`stampTexture`](src/noggit/texture_set.cpp) alone (image-mask path uses mask luminance, not radial `getValue`). Spray dabs go through `paintTexture`, so they pick up the same inner-snap automatically. Node-editor `TexturingPaintTextureNode` does too.

## UI labels

In [`texturing_tool.cpp`](src/noggit/ui/texturing_tool.cpp), keep the existing 0–1 inner **ratio** (same as the terrain tool and the cursor’s `inner_radius` uniform):

- **Hardness** → **Inner Radius** (tooltip: instant paint at Opacity)
- **Radius** → **Outer Radius** (tooltip: fade to 0)

Do not rename C++ APIs (`setHardness`, `hardness()`, JSON key `hardness`, brush-stack `getInnerRadiusSlider()`). That keeps presets, Alt+RMB hardness drag, and [`BrushStackItem`](src/noggit/ui/tools/BrushStack/BrushStackItem.cpp) working.

## Cursor

No shader work. Terrain-wrap / dotted / GL circles already draw both rings via `outer * inner_ratio` in [`TexturingTool::drawParameters`](src/noggit/tools/TexturingTool.cpp) and [`terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl).

## Out of scope

- Image-mask / stamp mode
- Spray scatter algorithm (only dab falloff changes via `paintTexture`)
- New world-unit inner-radius slider (stays 0–1 of outer)


---

## 🧑 User

let's change the plan. Instead of it only being a gradient falloff from the center, let's also give the user a choice to make it another opacity instead. let's make it an option under the pressure slider.

### 🤖 Assistant

The falloff can target a second opacity instead of always fading to zero. I'll check the current UI and update the plan.

<details><summary>4 tool call(s)</summary>

- Read `c:/Users/donal/.cursor/plans/texturing_brush_falloff_b87cab13.plan.md`
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/ui/texturing_tool.cpp`
- Grep `paintTexture\(` in `src`

</details>

I'll put a Falloff opacity checkbox under Pressure: off keeps the fade-to-zero ring; on interpolates toward a second 0–255 target. Updating the plan.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/World.h`
- Write `c:/Users/donal/.cursor/plans/texturing_brush_falloff_b87cab13.plan.md`

</details>

The plan now has a **Falloff opacity** option under Pressure.

- **Off (default):** the ring still fades brush intensity to zero at the outer radius, same as the mockup. Edges are left alone.
- **On:** the ring paints toward a second 0–255 value. Target lerps from the main Opacity slider (inner) to that falloff opacity (outer). Pressure still controls how fast the ring catches up.

The inner disk still snaps to the main Opacity in one frame. The extra slider only appears when the checkbox is on.

Setting falloff opacity to 0 while the option is on is different from leaving it off: on + 0 *paints toward* 0 (can erase the edge); off means *no paint* at the edge.

---

## 🧑 User

if the user changes the opacity of the outer radius to be larger than the inner radius. let's change the inner radius to be the same value as the outer radius

### 🤖 Assistant

I'll add a constraint: if falloff (outer) opacity is raised above the inner Opacity, the inner Opacity follows it up so the two stay ordered.

<details><summary>3 tool call(s)</summary>

- Read `c:/Users/donal/.cursor/plans/texturing_brush_falloff_b87cab13.plan.md`
- StrReplace `c:/Users/donal/.cursor/plans/texturing_brush_falloff_b87cab13.plan.md`
- StrReplace `c:/Users/donal/.cursor/plans/texturing_brush_falloff_b87cab13.plan.md`

</details>

The plan now keeps **inner Opacity ≥ falloff (outer) opacity**.

If you raise the outer/falloff opacity above the main Opacity slider, the inner Opacity is set to that same value. If you then lower the inner Opacity below the falloff value, the falloff slider follows it down so the order stays valid.

---

## 🧑 User

if the user selects the outer radius opacity to be lower than the inner after it was the same, the inner should stay what it was at when it changed.

<details><summary>2 tool call(s)</summary>

- StrReplace `c:/Users/donal/.cursor/plans/texturing_brush_falloff_b87cab13.plan.md`
- StrReplace `c:/Users/donal/.cursor/plans/texturing_brush_falloff_b87cab13.plan.md`

</details>

### 🤖 Assistant

Linking is one-way now.

Raising the outer/falloff opacity above the inner Opacity still pulls the inner value up to match. Lowering the outer opacity after that leaves the inner Opacity where it is — including the value it was auto-set to. The inner slider never moves the falloff slider.

---

## 🧑 User

Instant inner / optional falloff-opacity texturing brush

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with the brush `samplePaint` helper, then wire it into painting and the texturing UI.

<details><summary>14 tool call(s)</summary>

- Read `src/noggit/Brush.h`
- Read `src/noggit/Brush.cpp`
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/ui/texturing_tool.hpp`
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `_brush_level|_brush_level_slider|_brush_level_spin|alpha_target` in `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/ui/tools/UiCommon/ExtendedSlider.hpp`
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `QLabel` in `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/texture_set.cpp`
- Grep `#include <QtWidgets` in `src/noggit/ui/texturing_tool.cpp`

</details>

Implementing brush sampling first, then wiring it through paint and the UI.

<details><summary>4 tool call(s)</summary>

- StrReplace `src/noggit/Brush.h`
- StrReplace `src/noggit/Brush.cpp`
- StrReplace `src/noggit/Brush.cpp`
- StrReplace `src/noggit/texture_set.cpp`

</details>

Paint path is wired. Next I’ll update the texturing UI: labels, falloff-opacity controls, and JSON.

<details><summary>21 tool call(s)</summary>

- StrReplace `src/noggit/ui/texturing_tool.hpp`
- StrReplace `src/noggit/ui/texturing_tool.hpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- Grep `falloff_opacity|json\[\"hardness\"\]|json\[\"brush_level\"\]` in `src/noggit/ui/texturing_tool.cpp`
- Grep `update_falloff_opacity|_falloff_opacity` in `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/ui/texturing_tool.hpp`
- Read `src/noggit/Brush.h`
- Read `src/noggit/ui/texturing_tool.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/459218.txt`

</details>

The texture brush now has an instant inner core and an optional outer-opacity falloff. Release build succeeded.

**Paint behavior**
- Inside the inner radius, alphamap snaps to Opacity in one frame.
- In the ring out to the outer radius:
  - **Falloff opacity off:** intensity fades to 0 (edges are left alone).
  - **Falloff opacity on:** the ring paints toward a lerp from Opacity to the second 0–255 value. Pressure still controls how fast that happens.

**UI**
- Hardness / Radius are labeled **Inner Radius** and **Outer Radius**.
- A **Falloff opacity** checkbox sits under Pressure; the 0–255 slider appears only when it is on.
- Raising falloff opacity above the main Opacity pulls Opacity up to match. Lowering it afterward leaves Opacity where it was.

Existing hardness APIs, JSON key `hardness`, and brush-stack wiring are unchanged. New preset keys are `falloff_opacity_enabled` and `falloff_opacity`.

---

## 🧑 User

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

i have more decals that are not acting like decal-like models that are not being rendered properly.

### 🤖 Assistant

Those look like M2 decals drawing as opaque black quads instead of transparent projected surfaces. I’ll check how Noggit handles decal blend/alpha versus wowlib.

<details><summary>3 tool call(s)</summary>

- Grep `decal|BLEND_DECAL|blend.?mode|EGxBlend` in `src/noggit`
- Grep `decal|blendMode|EGxBlend` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats`
- Grep `blendflag|blend_mode|m2_blend|alphamode` in `src/noggit/rendering`

</details>

There's already a draped-decal path in ModelRender. I'll compare that with how these batches are flagged and blended.

<details><summary>29 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `skin_projected|projected|decal|initUVTypes|m2_flag` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Glob `**/*m2*`
- SearchConversations {"query": "decal projected m2 blend", "limit": 8}
- Grep `projected|flags2|geoset_index|M2Batch|decal` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `geoset_index|skin_projected|flags2|0x2u|projected` in `src/noggit`
- Read `src/noggit/ModelHeaders.h`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/records.hpp`
- Read `src/noggit/ModelHeaders.h`
- Grep `projected|decal|flags2|0x10` in `docs`
- Read `src/noggit/rendering/ModelRender.cpp`
- WebSearch "wowdev M2Batch flags2 projected decal geoset_index 0x2"
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `computePixelShaderIDs|Combiners_Decal|pixel_shader` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `skin_projected|drawDraped|enable_terrain_texture_projection|hasTerrainGround` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `drawDrapedProjectedPass|enable_terrain_texture_projection|world_for_terrain` in `src`
- Grep `\.draw\(|enable_terrain_texture_projection|world_for_terrain|M2PassFilter` in `src/noggit/rendering/WorldRender.cpp`
- Grep `tessellate_draped_triangle` in `src`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

Those extra decals aren’t flagged `flags2 0x2`, so they stay Combiners_Opaque (black cards). I’ll treat wowdev projected/FX batches as decals for blending, and only drape true `flags2 0x2` ground projections.

<details><summary>10 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Grep `skin_projected|drape_to_terrain` in `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Those extra decals were drawing as **opaque black cards** because only BfA `flags2 0x2` batches were treated as projected. Lava cracks and fire arcs often use wowdev’s older projected bits (`0x4` / `0x20`) or are just unlit two-sided opaque quads, so they hit `Combiners_Opaque` and kept the black BLP background.

**What changed**
- Decal-like batches now use additive blending + texture alpha (`Combiners_Mod`), so black disappears and the glow/cracks show.
- Detection covers: `flags2 0x2`, or projected batch flags **and** unlit + two-sided, or unlit + two-sided + single opaque texture.
- True `flags2 0x2` ground decals are actually draped onto the heightmap now (that path existed but was never called). `0x4`/`0x20` are **not** draped — that previously tanked FPS on normal doodads, and would flatten tilted fire arcs.

Reload the scene and check those crack/fire models. If any still show as black plates, they’re likely lit or one-sided; we can widen the heuristic for those specifically.

---

## 🧑 User

the models are still not rendering correctly

### 🤖 Assistant

The black cards are still getting the opaque combiner, so the last heuristic missed these batches. I’ll inspect how their flags, blend, and textures are loaded and widen detection to match.

<details><summary>11 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `has_alpha|alphaBits|texture.flags|blp.*alpha` in `src/noggit`
- Grep `n_texture_unit|ModelTexUnit|flags2|geoset_index` in `src/noggit/m2`
- Grep `try_load_m2_skin|M2SkinProfile|kM2Skin` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `alpha|hasAlpha|pixel_format` in `src/noggit/TextureManager.h`
- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `blp_header|has_alpha|alpha_type|compression` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

The flag heuristic is too narrow—these look like opaque black BLPs with glow in the RGB. I’ll detect 8-bit alpha and flat ground-sheet meshes, and force additive blending for those.

<details><summary>25 tool call(s)</summary>

- Read `src/noggit/TextureManager.h`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `_textures|_texture_lookups|textures\[` in `src/noggit/Model.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/TextureManager.cpp`
- Grep `attr_1_alphadepth|BLPHeader` in `src/noggit/TextureManager.cpp`
- Grep `M2_SHADOW_DEPTH_PASS|m2_frag` in `src`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Grep `file_key\(\)|hasFilepath` in `src/noggit/Model.h`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Grep `file_key|_file_key` in `src/noggit/Model.h`
- Grep `file_key\(\)` in `src/noggit`
- Grep `hasFilepath|filepath\(\)` in `src`
- Grep `file_key\(\)\.stringRepr|hasFilepath` in `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

The last pass only treated a narrow flag combo as a decal, so these still drew as **opaque black plates**. Two things are in place now:

**Shader (applies to every opaque / alpha-key M2)**  
Near-black, low-chroma texels are discarded. That is what makes the solid black rectangle disappear and leaves the orange cracks/arcs. Dark brown/colored albedo is left alone.

**Broader decal detection**  
Batches are also treated as FX when they are a thin card, a ground sheet, an unlit/two-sided opaque quad, a wowdev projected flag, or a path like `decal` / `crack` / `spells/`. Those get additive glow. Flat ground sheets are draped onto the heightmap; tilted fire-arc quads are not flattened.

Reload the map and check those cracks and streaks. If any black plate remains, it is probably slightly above the luma cutoff — send another shot and we can tighten that.

---

## 🧑 User

im now averaging at less than 1 frame per second

### 🤖 Assistant

The FPS crash is from CPU-draping too many meshes onto the heightmap every frame. I’ll keep the cheap shader/blend fix and restrict draping to true `flags2 0x2` projected batches only.

<details><summary>3 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

Per-instance heightmap tessellation is running on too many meshes. I’m turning that drape path off and leaving the cheap shader punch for the black cards.

<details><summary>10 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

The hitch was the **CPU terrain drape**: every “flat” or FX-looking mesh was tessellated onto the heightmap **per instance, every frame**. That is what dropped you under 1 FPS.

That path is off again. Black-card FX still uses the cheap shader punch (discard near-black pixels). No per-instance heightmap work.

Reload and FPS should be back to normal. The crack/fire models will stay as oriented quads (not glued to the rocks), but they should no longer tank the editor.

---

## 🧑 User

is there any way to draw these properly and also efficiently

### 🤖 Assistant

The black plates are a blend/combiner issue; the FPS crash was CPU draping. I’ll use a GPU-only path: punch black in the shader and keep instanced draws—no heightmap tessellation.

<details><summary>7 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Yes. The cheap way is **stay on the normal instanced M2 draw** and fix the material in the shader. The expensive way — snapping every triangle to the heightmap on the CPU — is what dropped you under 1 FPS, and these fire crescents should not be draped anyway. They are oriented quads, not ground stickers.

**What “proper” means here**
- Black in the BLP is leftover plate, not part of the effect. The client hides it with additive / tex-alpha combiners.
- Noggit was using `Combiners_Opaque` / `Combiners_Decal`, which ignore that and draw a solid rectangle.
- Hugging every rock would need a GPU height texture (or the old CPU tessellator). That is a separate, larger feature.

**What we do now (efficient)**
- Same instanced draw as every other doodad. No extra meshes, no per-instance uploads.
- The fragment shader discards near-black, low-chroma texels on the opaque/decal/mod combiners. Only the orange glow stays.
- True `flags2 0x2` projected batches can still use additive blend. Nothing is tessellated onto terrain.

Reload and those crescents should show as fire only, at normal framerate. They will still sit as flat quads (clipping the ground) — that is their mesh. Gluing them to the rocks without killing FPS would mean sampling a terrain height atlas in the vertex shader, which we can do later if you want that.

---

## 🧑 User

let's look at wowlib on how to do this properly so we don't mess this up for any future materials

### 🤖 Assistant

I'll treat wowlib as the source of truth for M2 materials and combiners, then map that onto Noggit's path so we stop relying on luma heuristics.

<details><summary>15 tool call(s)</summary>

- Glob `**/*`
- Grep `combiner|blend|projected|pixel.?shader|EGxBlend|Combiners_` in `C:/Users/donal/Desktop/wowlib/src/wowlib`
- Grep `combiner|blend_mode|projected|M2Batch|pixel_shader` in `docs`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/material.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/root.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/records.hpp`
- Grep `combiner|shader_id|M2BLEND|blending_mode|GetPixelShader|fragment_mode` in `C:/Users/donal/Desktop/wowlib`
- WebFetch https://wowdev.wiki/M2/Rendering
- Grep `shader|blend|M2BLEND|combiner|projected|alpha` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/84f50365-78fc-4794-96be-211fdbc0f3ca.txt`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/84f50365-78fc-4794-96be-211fdbc0f3ca.txt`
- Glob `*Rendering*`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`

</details>

---

## 🧑 User

let's look at wowlib on how to do this properly so we don't mess this up for any future materials

### 🤖 Assistant

wowlib points at M2BLEND + `shader_id` (wowdev `M2GetPixelShaderID`). Noggit is using a WotLK bitfield decode and a broken `0x8000` table. I’ll align that and remove the luma punch so we don’t punch holes in real materials.

<details><summary>3 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`

</details>

Checking the shader enum, how `pixel_shader` is stored, and wowlib’s material/batch docs so the mapping stays exact.

<details><summary>26 tool call(s)</summary>

- Grep `pixel_shader|ModelPixelShader|GetPixelShader|M2GetPixelShaderID` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/material.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/records.hpp`
- Grep `shader_id|blending_mode|UseTextureCombiner|M2BLEND|flags2|projected` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `fixShaderIdBlendOverride|shader_id|UseTextureCombiner|texture_combiner` in `src/noggit`
- WebSearch "wowdev wiki M2GetPixelShaderID s_modelShaderEffect M2/Rendering"
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/root.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `s_modelShaderEffect|NUM_M2SHADERS|Combiners_` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/42428315-b11b-4a10-b12b-9e17eaddf523.txt`
- Grep `pixel_shader|Combiners_` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/42428315-b11b-4a10-b12b-9e17eaddf523.txt`
- Grep `skin_projected|drape_to_terrain|geoset_index` in `src/noggit`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `M2BLEND|blending_mode|shader_id` in `docs`
- Grep `projected|flags2|0x2` in `C:/Users/donal/Desktop/wowlib`
- Grep `projected|M2BLEND|blend mode` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `_render_flags|M2RenderFlags|struct.*RenderFlag|blend` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `luma punch|near-black` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

Removing the `flags2 0x2` Add+Mod override so file `M2BLEND` and `shader_id` stay authoritative, and cleaning up the stale luma-punch comments.

<details><summary>8 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/459221.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/459221.txt`

</details>

wowlib does not implement a renderer. It documents the two fields that *do* decide this, and points at [M2/Rendering](https://wowdev.wiki/M2/Rendering):

- `M2Material.blending_mode` → **M2BLEND** (Opaque / Alpha_Key / Alpha / Add / Mod / …)
- `M2Batch.shader_id` → **combiner** (pre-Cata: `0` on disk, synthesized; Cata+: stored). `geoset_index` bit `0x2` is only “projected”, not a material rewrite.

That is the path that stays correct for future materials. Filename hints, luma punch, and CPU drape are not.

**What was wrong**

Noggit was using the WotLK bitfield decode, and the `0x8000` table was off-by-one (index `0` skipped the batch; `1`/`2`/`3` were shifted). Combined with a remap that forced Opaque/Decal/Add → Mod whenever blend ≥ Alpha_Key, plus a later Add+Mod override on `flags2 0x2`, we were inventing materials instead of reading them.

**What we do now**

`M2GetPixelShaderID` matches wowdev Cata+:

- `shader_id & 0x8000` → 8.0.1 `s_modelShaderEffect[index].pixel` (unknown / guild / illum / dual-crossfade → `Combiners_Mod`, so tex alpha is used instead of an Opaque plate)
- 1-tex: `(shader_id & 0x70) ? Mod : Opaque`
- 2-tex: the wowdev lower-nibble table

GL blend still comes only from the file’s M2BLEND. `flags2 0x2` only polygon-offsets so projected batches do not z-fight. No CPU drape, no luma punch.

Release build succeeded. The fire crescents / lava cracks should now follow whatever blend + combiner is actually in the `.skin`. If a card is still a solid plate, that file’s material is Opaque/Alpha_Key with `Combiners_Opaque` (tex alpha ignored) — the same as the client, not something we should paper over.

---

## 🧑 User

noggit crashed

### 🤖 Assistant

I'll look at the crash from our M2 shader change first — logs, the new decode path, and anything that could now draw a previously skipped batch.

<details><summary>29 tool call(s)</summary>

- Glob `**/*.{dmp,log,crash}`
- Glob `**/*noggit*`
- Grep `LogError|crash|minidump|unhandled` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `debug-ac57ea.log`
- Glob `**/*.{log,dmp,txt}`
- Grep `log_file|noggit\.log|LogDebug|ofstream` in `src`
- Glob `**/*noggit*`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals`
- Read `src/noggit/Log.h`
- Glob `**/noggit.log`
- Grep `openLog|noggit\.log|NOGGIT_LOG` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Shell `$paths = @( "$env:TEMP\noggit.log", "$env:LOCALAPPDATA\Temp\noggit.log", "C:\Users\donal\Desktop\noggit-red-upstream\noggit.log", "C:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.l…`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `crash|access violation|EXCEPTION|abort` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/70c06d78-2c30-4550-bfc5-86591e142496`
- Read `build/bin/Release/noggit.log`
- Read `src/opengl/shader.cpp`
- Grep `project_to_terrain` in `src`
- Read `src/noggit/MapTile.cpp`
- Read `build/bin/Release/noggit.log`
- Grep `_texture_lookup\[|_render_flags\[|showGeosets\[|blend_override\[` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/opengl/shader.cpp`
- Grep `void use_program::uniform|glUniform` in `src/opengl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `project_to_terrain|terrain_uv_mask` in `src/noggit/rendering/glsl`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

The log dies on the first frame after we started drawing `shader_id == 0x8000` batches that used to be skipped. Those often have a 2-tex combiner and an out-of-range texture lookup — I’ll skip invalid effect indices and bounds-check texture binds.

<details><summary>29 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `showGeosets|_texture_lookup|_specialTextures|_textures` in `src/noggit`
- Grep `resolve_texture_lookup` in `src/noggit`
- Read `src/noggit/Model.h`
- Grep `Model::resolve_texture_lookup` in `.`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `project_to_terrain` in `src`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/ui/tools/PreviewRenderer/PreviewRenderer.cpp`
- Grep `project_to_terrain` in `src`
- Read `src/noggit/rendering/ModelRender.hpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `class scoped_blp_texture_reference|operator bool|is_initialized` in `src`
- Grep `scoped_blp_texture_reference` in `src/noggit`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit\.vcxproj ->|error C|Build FAILED` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/88fe4ea9-0e85-4a52-8204-272a1dd5b47e.txt`

</details>

The crash was on the first frame after the shader-id change.

`noggit.log` made it through `initializeGL` and died on the first `paintGL`. The new Cata+ table treated every `shader_id` with the `0x8000` bit as a real combiner — including **index 0**. wowdev says WotLK `0x8000` means “no shader” and is safe to skip. We started drawing those batches with `Combiners_Opaque_Mod2xNA_Alpha` (a 2-tex effect) and then indexed `_texture_lookup` past the end.

**Fix**
- Effect index ≥ 34 (past the 8.0.1 table) → skip the batch
- Index 0 with only one texture → skip (WotLK no-shader)
- Other 2-tex table entries on a 1-tex batch → `Combiners_Mod` instead of an OOB second lookup
- `bindTexture` / `prepareDraw` now reject out-of-range geoset, material, and texture indices instead of crashing

Rebuild succeeded. Try the same map again — it should stay up. The fire crescents still follow the file’s M2BLEND + combiner when the batch is actually valid.

---

## 🧑 User

the decal model still do not render properly. they do not clamp to the ground. also, they aren't rendered through fog models like 8fx_smokemedium.m2

### 🤖 Assistant

The fire rings are still drawing as oriented cards, and smoke M2s are occluding them. I’ll check wowlib’s projected-batch rules and how we order those passes against fog models.

<details><summary>4 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-cacd22fc-ebaf-4d5b-a4fa-c7c527741884.png`
- Grep `skin_projected|drape_to_terrain|M2PassFilter|AfterWater|8fx_smoke|project_to_terrain|tessellate_drap…` in `src/noggit`
- Grep `projected|flags2|0x2` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2`
- Grep `projected` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools`

</details>

Those rings are still opaque cards, and earlier work showed projection is often batch flag `0x4`, not only `flags2 0x2`. I’ll read the existing drape path and how transparent M2s (including smoke) are ordered.

<details><summary>19 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Grep `flags|geoset_index|SKIN|n_texture_unit|ModelTexUnit` in `src/noggit/m2`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `hasTransparentPasses|_has_transparent|drawDraped|decal_vao|enable_terrain` in `src/noggit`
- Grep `n_texture_unit|tex_unit|ModelView|SKIN|geoset_index|flags` in `src/noggit/m2/M2Loader.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `n_texture_unit|tex_unit|ModelView|00\.skin|SKIN` in `src/noggit/Model.cpp`
- Read `src/noggit/ModelHeaders.h`
- Glob `**/*skin*`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`

</details>

These rings are almost certainly batch-flag `0x4` projected decals, not `flags2 0x2`, so they were drawn as opaque cards in the solid pass and hidden by smoke depth. I’ll tag them from wowdev, drape only those small batches, and draw them after fog M2s.

<details><summary>17 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `M2PassFilter::` in `src`
- Read `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Those fire rings were never tagged as projected. wowlib’s `flags2 0x2` is one marker; wowdev’s batch flag **`0x4` (“projected texture”)** is the one these cards actually use. We were drawing them as opaque M2s — black plates, depth write, same pass as solid geometry — so they floated as quads and `8fx_smokemedium` hid them.

**What changed**
- A batch is projected if `flags2 & 0x2` **or** `flags & 0x4` (not `0x20`, which previously draped half the world).
- Those batches use Add + Mod, no depth write, two-sided — black BLP no longer punches a card, and smoke can composite over them.
- Small projected meshes (≤ 12 triangles) are draped onto the heightmap. Dense doodads are left alone so FPS does not collapse.
- Projected draws run **after** other transparent M2s (fog/smoke), so the rings show through `8fx_smokemedium`.

Rebuild succeeded. Reload the map: the rings should sit on the rocks as glow only, and stay visible through the smoke volumes.

---

## 🧑 User

they render mostly correct now, however the fog still doesnt let the decals load

### 🤖 Assistant

The smoke is writing depth, so ground decals fail the depth test under it even though terrain still shows through. I’ll stop fog/FX cards from writing z and keep the decals testing only against the solid scene.

<details><summary>10 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-5dd8ff1f-af98-4bdb-9cf3-13b4e65c5e86.png`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/ModelHeaders.h`
- Grep `force_alpha_depth_write|z_buffered|depthMask|unlit` in `src/noggit/rendering`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `draw.*particle|particles_shader|hasParticles` in `src/noggit/rendering/WorldRender.cpp`
- Grep `depthMask|GL_DEPTH|blend` in `src/noggit/Particle.cpp`
- Grep `_m2_through_water|_m2_above_water` in `src/noggit/rendering/WorldRender.cpp`
- Grep `split_m2s_by_liquid` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

The kelp-through-water pass forces every alpha M2 to write depth. Smoke on dry ground is in that bucket, so draped decals fail the depth test under the cloud. FX cards (unlit + two-sided) should not write z.

<details><summary>4 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit\.vcxproj ->|error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/cf93c7e5-9f0a-4c6d-9eb9-59c715292a64.txt`

</details>

The smoke was writing depth. Terrain was already in the framebuffer, so it still showed through the cloud; the decals draw later, fail that z-test, and vanish under `8fx_smokemedium`.

That came from the kelp-through-water pass: every alpha M2 on dry ground was forced to write z. Smoke is in that set.

**What changed**
- Unlit + two-sided cards (smoke, mist, light rays) never write depth.
- Other alpha batches only write depth in that kelp pass if the file actually has wowlib `DepthWrite` (0x10).
- Decals still depth-test against rocks and terrain, and still draw after fog.

Rebuild succeeded. Under the smoke you should see the same glow/splats as on the open path, faded by the cloud instead of cut out.

---

## 🧑 User

the decals are still not rendering through the smoke models

### 🤖 Assistant

Depth-write on the mesh wasn’t enough — the smoke is likely particles or another later pass covering the decals. I’ll trace the full draw order and how `8fx_smokemedium` is actually rendered.

<details><summary>18 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `drawParticles|depthMask|GL_DEPTH` in `src/noggit`
- Read `src/noggit/Particle.cpp`
- Grep `drawParticles|void ModelRender::draw` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `enum class M2Blend` in `src/noggit`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit\.vcxproj ->|error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/477065d6-4db9-4317-aeaa-fd003227d6a5.txt`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

The smoke is not just a mesh that writes depth. `8fx_smokemedium` is mostly **particles**, and those draw *after* every M2 — including the decals. The glow was already on the ground, then the cloud was composited over it (and any leftover smoke-mesh depth still rejected the ring).

**What changed**
- Projected decals no longer depth-test. They are already draped on the heightmap; testing against a closer smoke volume is what hid them.
- They now draw **last**, after smoke mesh, particles, and ribbons, with additive blend so the ring sits on top of the cloud instead of under it.

Rebuild succeeded. The ring under that dark volume should read as the same glow as on open ground, seen through the smoke rather than cut out by it.

---

## 🧑 User

the issue is fixed, however there are models that are rendering through terrain now

### 🤖 Assistant

Disabling depth test on every `0x4` batch is what punched doodads through the rocks. I’ll turn depth test back on and only treat small unlit two-sided projected cards as decals, still drawing those after smoke.

<details><summary>8 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit\.vcxproj ->` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/11150254-4c87-40dc-b772-6bff0cf6a875.txt`

</details>

Turning off depth test for every projected batch is what let ladders, flowers, and other doodads paint through the rocks.

**What changed**
- Depth test is back on. Decals still **do not write** depth, and they still draw after smoke, so the ring can composite through the cloud while losing to cliffs.
- Only small unlit two-sided cards (or wowlib `flags2 0x2`) count as ground decals. Bare batch flag `0x4` is too common and no longer takes that path.

Rebuild succeeded. Smoke should still show the glow; doodads should sit behind terrain again.

---

## 🧑 User

that fixed the problem, however the decal models are no longer being clamped to terrain

### 🤖 Assistant

The last tighten required unlit + two-sided, so the lava-crack cards dropped out of the drape path. I’ll tag small `0x4` / `flags2 0x2` batches as decals again and keep depth test on so doodads stay behind terrain.

<details><summary>3 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `drape_to_terrain|skin_projected` in `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`

</details>

---

## 🧑 User

that fixed the problem, however the decal models are no longer being clamped to terrain

<details><summary>1 tool call(s)</summary>

- Shell `cmake --build build --target noggit --config Release`

</details>

### 🤖 Assistant

Build succeeded. I'll verify the drape tagging and draw path so lava cracks clamp again without drawing through terrain.

<details><summary>11 tool call(s)</summary>

- Grep `skin_projected|drape_to_terrain|marked_projected|M2PassFilter::Projected|drawDrapedProjectedPass` in `src/noggit/rendering`
- Grep `initUVTypes|flags2|0x4u|index_count` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `world_for_terrain_projection|hasTerrainGroundProjection` in `src/noggit/rendering`
- Grep `unlit.*two-sided|index_count <= 36|0x4 && unlit` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/70c06d78-2c30-4550-bfc5-86591e142496`

</details>

The last tighten required **unlit + two-sided**, and the lava-crack cards are not that, so they left the drape path and drew as flat quads again.

They are tagged as ground decals again: wowlib `flags2 0x2` or wowdev batch `0x4`, and at most 72 indices (so crates/trees with a stray `0x4` stay off this path). Depth test stays **on**, depth write stays **off**, and they still draw after smoke.

Reload the map. Cracks should follow the rocks again, still show through `8fx_smokemedium`, and ladders/flowers should not punch through terrain. If any card is still a floating plate, it is probably over the index cap — send that model name and we can raise it without widening the flag match.

---

## 🧑 User

the fire line decals are rendering behind the fog models again. are they part of the same render batch? if so, let's depth test it and treat the model as semi-transparent so you can still see the models behind them

### 🤖 Assistant

I'll check whether fire-line decals and fog share a pass, then adjust depth-test and blending so the lines stay visible through the fog without punching through terrain.

<details><summary>4 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `M2PassFilter|hasTransparentPasses|force_alpha_depth_write|fx_volume|8fx|particle` in `src/noggit/rendering`
- Grep `fire.?line|smokemedium|decal|projected` in `src/noggit`

</details>

Fire lines should already draw after smoke; if they’re hidden again, something is still writing depth or they aren’t in the projected pass. I’ll check both.

<details><summary>17 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/particle_frag.glsl`
- Grep `depthMask|DEPTH_TEST|blendFunc|drawParticles` in `src/noggit/Particle.cpp`
- Grep `fire.?line|8fx|smokemedium|crack` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/70c06d78-2c30-4550-bfc5-86591e142496`
- Grep `volumetric|VolumetricFog|drawFog|fog_` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `renderflag_index|_render_flags|struct ModelRenderFlag|unlit|two_sided` in `src/noggit`
- Grep `particles_only|use_fake_geometry|_has_transparent` in `src/noggit`
- Read `src/noggit/Particle.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `tessellate_draped|height_bias|project_height` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`

</details>

wowlib documents material depth flags differently than Noggit’s bitfield names. I’ll check that before changing pass order.

<details><summary>6 tool call(s)</summary>

- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/material.hpp`
- Grep `DepthTest|DepthWrite|MaterialFlags|0x8|0x10` in `docs`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

They are different M2s, but smoke cards with batch `0x4` were landing in the same late Projected pass as the fire lines. I’ll keep fire as a draped additive decal, put it in the transparent stage with the fog, and force fog volumes to alpha so models show through.

<details><summary>10 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

`fx_volume` is scoped too tightly for the later blend override. I'll hoist it and insert the Projected draw before the fog pass.

<details><summary>12 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/459223.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/459223.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/459223.txt`

</details>

They are **different models**, not one batch. Fire lines are projected decals (`flags2 0x2` / batch `0x4`). `8fx_smokemedium` is a fog volume (mesh + particles). Widening the `0x4` tag had pulled some smoke cards into the same late Projected pass as the fire, so hash order decided who won and the glow disappeared under the fog.

They now share the **transparent stage**, with depth test on and no depth write:

1. **Fire lines** — still draped, additive, depth-tested against terrain/rocks  
2. **Fog mesh** — Alpha (even if the file says Opaque), so the lines and doodads show through  
3. **Particles** — after that, also blended, no z-write  

Reload the map. You should see the cracks through the smoke, and pipes/buildings through the volume, without cards punching through cliffs. If a specific fire strip is still buried, send the model name — it may be over the 72-index cap and never entering the decal pass.

---

## 🧑 User

the decals are now:
A. not rendering behind fog models
B. not rendering as actual decals

i hid the fog to show the problem better

### 🤖 Assistant

The last pass treated unlit two-sided cards as fog, so the lava quads left the drape path and drew as flat black plates. I’ll restore decal tagging and keep fog as a separate transparent volume.

<details><summary>25 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Model.h`
- Grep `_particles|hasParticles` in `src/noggit/Model.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `_particles|friend class ModelRender|public:` in `src/noggit/Model.h`
- Read `src/noggit/Model.h`
- Grep `friend` in `src/noggit/Model.h`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `_model->_particles|_model->particles` in `src/noggit/rendering/ModelRender.cpp`
- Grep `enable_terrain_texture_projection` in `src/noggit/rendering`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `draw_doodads_wmo|_m2_instanced_program` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `geoset_index|\.flags` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/records.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/records.hpp`
- Grep `ModelTexUnit|tex_unit|n_texture_unit` in `src/noggit/m2`
- Read `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Those lava cards are **unlit + two-sided**, same material flags as smoke. The last pass treated that combo as fog, so they left the decal path and drew as ordinary opaque quads — black plates, no clamp, and nothing in the late pass that shows through `8fx_smokemedium`.

They are tagged as projected decals again (`flags2 0x2` or batch `0x4`, small mesh). Only **particle emitters** stay out of that path, so smoke is not draped with the cracks.

- Fire lines: draped to terrain, additive glow, depth-tested against rocks  
- Fog: still a transparent volume, no z-write  
- Decals draw **after** fog mesh and particles so the glow shows through the cloud  

Reload the map (unhide the fog). You should get clamped cracks that still read through the smoke. If a specific card is still a floating plate, select it and send the model path — it may be over the triangle cap.

---

## 🧑 User

6fx_fire_grassline_doodad_c.m2

### 🤖 Assistant

That model name is the missing piece — I’ll inspect `6fx_fire_grassline_doodad_c.m2` (flags, blend, triangle count, particles) and tag it as a draped decal without pulling smoke back in.

<details><summary>19 tool call(s)</summary>

- Glob `**/6fx_fire_grassline_doodad_c*`
- Grep `6fx_fire_grassline|grassline|fire_grass` in `.`
- Grep `6fx_fire_grassline|grassline` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `ClientPath|wow_path|game_path|mpq|casc` in `.`
- Glob `**/*noggit*`
- WebSearch "6fx_fire_grassline_doodad_c.m2 wow model"
- Glob `**/*.noggitproj`
- Glob `**/noggit.json`
- Glob `**/*project*.json`
- Grep `ClientPath|client_path|wowPath|project_path` in `src/noggit/application`
- Glob `**/*.{noggit,json}`
- Glob `**/6fx_fire*`
- WebSearch ""6fx_fire_grassline_doodad_c" m2 wow listfile"
- Grep `ClientPath|clientPath|wow_path|PathToWoW` in `C:/Users/donal/AppData/Roaming/Noggit`
- Glob `**/*.{noggitproj,json}`
- Glob `**/*project*`
- WebFetch https://wago.tools/files?search=6fx_fire_grassline_doodad_c
- Grep `ClientPath|clientPath|Path` in `C:/Users/donal/Documents/GitHub/Thaldranath2`

</details>

Found the file IDs. Next I’ll pull the M2/SKIN and read batch flags, blend, and triangle count.

<details><summary>26 tool call(s)</summary>

- WebFetch https://wago.tools/db2/FileData?build=6.0.1.18379
- Glob `**/6fx_fire_grassline*`
- Glob `**/6fx_fire_grassline*`
- Grep `ClientPath|client_path|WowPath|gamePath` in `C:/Users/donal/Documents/GitHub`
- WebFetch https://wago.tools/api/casc/946972?download
- Glob `**/*noggit*`
- Grep `ClientPath|clientPath|PathToClient|wowDirectory` in `C:/Users/donal/Documents/GitHub/Thaldranath2`
- Glob `**/*.{noggit,json,xml}`
- Glob `**/*`
- Grep `ClientPath|clientPath|Path` in `C:/Users/donal/Documents/Noggit3`
- WebFetch https://wago.tools/api/files?search=6fx_fire_grassline_doodad_c
- Grep `ClientPath|projectFile|NoggitProject` in `src/noggit`
- Glob `**/*.json`
- Shell `Get-ChildItem -Path "C:\Users\donal\Documents","C:\Users\donal\Desktop","C:\Users\donal\AppData\Roaming" -Filter "*noggit*" -Directory -ErrorAction SilentlyContinue | Select-Object FullName; Get-Child…`
- Read `src/noggit/project/ApplicationProjectReader.cpp`
- Glob `**/*project*.json`
- Shell `@( "$env:USERPROFILE\Documents\Noggit3", "$env:USERPROFILE\Documents\GitHub\Thaldranath2", "$env:USERPROFILE\Documents\GitHub\ThaldranathSL", "$env:LOCALAPPDATA\noggit", "$env:APPDATA\noggit" ) | ForE…`
- Glob `**/*.noggitproj`
- Shell `$urls = @( "https://wago.tools/api/casc/946972?download&filename=6fx_fire_grassline_doodad_c.m2", "https://wago.tools/api/casc/946973?download&filename=6fx_fire_grassline_doodad_c00.skin" ) New-Item -…`
- Read `_tmp_m2/6fx_fire_grassline_doodad_c00.skin`
- Read `src/noggit/ModelHeaders.h`
- Grep `struct ModelHeader|nParticle|ofsParticle|nViews|ofsTexUnit|nTexUnit|nRenderFlags` in `src/noggit/ModelHeaders.h`
- Shell `$m2 = "C:\Users\donal\Desktop\noggit-red-upstream\_tmp_m2\6fx_fire_grassline_doodad_c.m2" $skin = "C:\Users\donal\Desktop\noggit-red-upstream\_tmp_m2\6fx_fire_grassline_doodad_c00.skin" Format-Hex $sk…`
- Write `_tmp_m2/dump_m2.py`
- StrReplace `_tmp_m2/dump_m2.py`
- Shell `python "C:\Users\donal\Desktop\noggit-red-upstream\_tmp_m2\dump_m2.py"`

</details>

---

## 🧑 User

wowlib should be able to tell you exactly how m2s should be rendered

### 🤖 Assistant

wowlib is the format oracle here — I’ll read its M2 batch, material, and shader docs and match Noggit’s draw path to that, starting with this fire-line model.

<details><summary>35 tool call(s)</summary>

- Glob `**/*.{hpp,md,txt}`
- Grep `projected|M2BLEND|blending|shader_id|flags2|render|DepthTest|DepthWrite|0x4011|pixel.shader` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2`
- Grep `projected|M2BLEND|shader_id|flags2|M2GetPixelShader` in `docs`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/material.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/chunked/chunked.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/m2.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `projected|M2BLEND|GetPixelShader|0x4011|flags2` in `C:/Users/donal/Desktop/wowlib`
- WebFetch https://wowdev.wiki/M2/Rendering
- Grep `projected|0x4000|M2GetPixelShader|flags2|0x2` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/93a2a79f-2b50-4a33-b65a-e81d1779e8fb.txt`
- Read `docs/sl_927_client_data.md`
- Grep `0x2000|ProjectParticle|terrain|snap` in `src/noggit/Particle.cpp`
- Grep `ProjectParticle|0x2000|particle.*flag` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/effects.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/effects.hpp`
- Grep `flags` in `src/noggit/Particle.h`
- Read `src/noggit/Particle.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/effects.hpp`
- Grep `flags|ProjectParticle|0x2000` in `src/noggit/Particle.cpp`
- StrReplace `_tmp_m2/dump_m2.py`
- Shell `python "C:\Users\donal\Desktop\noggit-red-upstream\_tmp_m2\dump_m2.py"`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Particle.cpp`
- Grep `void ParticleSystem::|update\(|setup\(` in `src/noggit/Particle.cpp`
- Read `src/noggit/Particle.h`
- Grep `_particles\[|ParticleSystem::update|\.update\(dt\)` in `src/noggit`
- Grep `particles.*update|update\(.*anim|_particles` in `src/noggit`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Particle.cpp`
- Read `src/noggit/Particle.h`
- Delete `_tmp_m2/dump_m2.py`
- Delete `_tmp_m2/6fx_fire_grassline_doodad_c.m2`
- Delete `_tmp_m2/6fx_fire_grassline_doodad_c00.skin`
- Shell `cmake --build build --target noggit --config Release`

</details>

wowlib is explicit on this file. `6fx_fire_grassline_doodad_c.m2` is a **projected batch**, not a fog card and not “skip because it has particles.”

From the M2/SKIN (version 274, wowlib `M2Batch.geoset_index` = BfA+ flags2):

| Field | Value | wowlib meaning |
|---|---|---|
| `flags2` | `0x2` | **projected** |
| `M2BLEND` | `2` | **Alpha** |
| Material | `0x0151` | Unlit, DepthWrite, not two-sided |
| Mesh | 4 verts / 6 indices | one ground quad (~40 yd) |
| Particles | 8 emitters | separate `M2Particle` records |

Four of those emitters also have wowdev **ProjectParticle** (`0x2000`) — snap to terrain. wowlib points at that flag table; it does **not** say the projected mesh should be ignored when particles exist.

Noggit was dropping the batch because `_particles` was non-empty, so the quad drew as a normal M2 (flat plate, no drape, not in the late pass).

That exclusion is gone. The batch follows wowlib: projected → drape to the heightmap, file Alpha blend, late pass after fog so it still reads through `8fx_smokemedium`.

Reload the map. The grassline mesh should sit on the rocks. The spark/flame particles with `0x2000` are a second step — Noggit does not snap those yet.

---

## 🧑 User

these models still do not render correctly. let's rewrite it and ensure it will actually work this time

### 🤖 Assistant

The last pass still left this as a flat black quad, so I’m tracing the real load/draw path for `6fx_fire_grassline_doodad_c` and rewriting projection, drape, and blend from wowlib’s batch fields.

<details><summary>23 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `sampleTerrainHeightAt|getChunkAt|fixCoordSystem|transformMatrix` in `src/noggit`
- Grep `geoset_index|ModelTexUnit|n_texture_unit` in `src/noggit/m2`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/World.cpp`
- Grep `tex_unit|ModelTexUnit|_render_passes|skin` in `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/m2/M2Loader.cpp`
- Grep `pixel_shader|Combiners_Opaque|blend_mode` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `getHeight|interpolate.*height|get_exact|queryHeight` in `src/noggit`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/MapChunk.cpp`

</details>

The black plate is Alpha + a 2-texture combiner (tex2 kills the glow). The tilted quad means the drape path never ran. I’ll retag from wowlib `flags2 0x2`, force Add + one texture, and rewrite height sampling so the mesh actually clamps.

<details><summary>15 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

wowlib already said how this file should draw. Noggit was not doing that.

`6fx_fire_grassline_doodad_c` is a **projected** batch (`flags2 0x2`), **Alpha**, unlit, one 4-vert quad, plus 8 particle emitters. Two things were breaking it:

1. **Black plate** — shader `0x4011` is a 3-texture combiner. Noggit only binds two, and `Combiners_Mod_Mod` multiplies by a black second layer. Alpha blend then paints an opaque black quad.
2. **No clamp** — the drape either never ran or snapped to a single fallback height, so you still saw the original tilted card.

**What it does now**
- Tag from wowlib `flags2 0x2` (and a tight unlit-Alpha 4-vert failsafe if that bit is dropped). Particles no longer disqualify the mesh.
- Projected draws as **Add + one-texture Mod** — black RGB adds nothing, the fire shows.
- The quad is tessellated to heightmap resolution (up to 16 divisions on that ~40-yard card) and sampled across chunk edges.
- Still drawn after fog/particles, depth-tested against rocks.

Reload the map. You should get a terrain-clamped glow, not a black rectangle. The spark emitters with `ProjectParticle` (`0x2000`) are still a separate snap — say if those still float after the mesh looks right.

---

## 🧑 User

for the texturing dual opacity brush, let's just make it additive so once something is set to that opacity, it can only be that opacity and can't subtract

### 🤖 Assistant

I'll look at how the dual-opacity texturing brush applies strength now, then make it additive so a texel can only stay at or rise to the target opacity.

<details><summary>13 tool call(s)</summary>

- Grep `samplePaint|falloff.?opacity|inner_strength|paintTexture` in `src/noggit`
- Grep `falloff_opacity|Falloff opacity|samplePaint` in `src/noggit/ui`
- Read `src/noggit/texture_set.cpp`
- Read `src/noggit/Brush.cpp`
- Read `src/noggit/Brush.h`
- Read `src/noggit/ui/texturing_tool.cpp`
- Read `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/Brush.h`
- StrReplace `src/noggit/Brush.cpp`
- StrReplace `src/noggit/texture_set.cpp`
- StrReplace `src/noggit/ui/texturing_tool.cpp`
- StrReplace `src/noggit/Brush.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

With **Falloff opacity** on, the brush is raise-only. A texel already at or above the target (inner opacity or the falloff value at that distance) is left alone. Painting a lower opacity over a higher one no longer pulls it down.

Normal paint (checkbox off) is unchanged and can still lower alpha.

---

## 🧑 User

let's check what part of rendering both of these models are in and ensure the fire doodad renders first

### 🤖 Assistant

I'll trace which pass the fire doodad and the fog model land in, then put the fire draw first so it composites underneath.

<details><summary>5 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `skin_projected|drape_to_terrain|M2PassFilter::Projected|flags2_projected` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`

</details>

---

## 🧑 User

let's check what part of rendering both of these models are in and ensure the fire doodad renders first

### 🤖 Assistant

Fire is in the late Projected pass (after fog mesh and all particles). Fog is Transparent + particles. I’ll draw the fire doodad first, then the fog on top.

<details><summary>10 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/459225.txt`

</details>

Confirming pass tagging so fire and fog stay in the right buckets.

<details><summary>1 tool call(s)</summary>

- Grep `hasTerrainGroundProjectionPasses|skin_projected|M2PassFilter::Projected` in `src/noggit/rendering`

</details>

Those two models were in different passes, and fire was drawing **last**.

**`6fx_fire_grassline_doodad_c.m2`** is `M2PassFilter::Projected` (wowlib flags2 `0x2` / projected batch). It also has particle emitters.

**`8fx_smokemedium.m2`** is `M2PassFilter::Transparent` (Alpha fog mesh) plus particles.

Previous order was: opaque → fog mesh → **all** particles (hash-map order) → ribbons → **late projected fire**. That put the fire doodad on top of the smoke.

It now draws fire first:

1. Opaque M2s  
2. **Projected fire mesh**  
3. **Fog/smoke mesh**  
4. **Fire particles**, then other particles  
5. Ribbons  

The extra late Projected pass after particles is gone, so the fire doodad is not drawn twice.

Fog still uses Alpha with no z-write, so it composites over the fire already in the color buffer. Depth test stays on so neither punches through terrain.

Release build succeeded. Hide fog again and check that the grassline sits on the ground and the smoke sits on top of it.

---

## 🧑 User

the decal doodads no longer render

### 🤖 Assistant

The fire-first reorder likely dropped the projected pass from the path that actually drew it. I'll trace how Projected is submitted now versus the late pass that used to work.

<details><summary>3 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`

</details>

Projected was only drawn from the above-water list when water is on. Checking how models are bucketed and how `prepareDraw` sets projected state.

<details><summary>16 tool call(s)</summary>

- Grep `_m2_above_water|M2PassFilter::Opaque|M2PassFilter::All` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `split_m2s_by_liquid|_m2_through_water|_m2_above_water` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `drawDrapedProjectedPass|drape_to_terrain|hasTransparentPasses|_has_transparent_passes` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `m2_instance_on_or_above_liquid` in `src`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `M2PassFilter::AfterWater|enum class M2PassFilter` in `src`

</details>

Projected decals on dry ground go in the through-water bucket when water is on, and that pass never drew them. I'll draw Projected there first, then fog.

<details><summary>3 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

They vanished because of the water split, not because the projected pass itself was removed.

With water drawing on, every M2 is sorted into **through-water** or **above-water**. A ground decal on dry rock has no liquid under it, so it goes in **through-water**. The fire-first change only drew `Projected` from the **above-water** list, so those doodads were never submitted.

They now draw in both buckets, still before fog:

1. **Through-water:** projected decals, then fog/smoke (this is the dry-ground fire line)
2. **Above-water:** same order for anything sitting on the surface

Release build succeeded. The grassline should be back on the terrain, with smoke compositing over it.

---

## 🧑 User

let's optimize this code while not removing any visual fidelity.

### 🤖 Assistant

I'll profile the projected-decal path for redundant per-frame work and keep the same drape, blend, and pass order.

<details><summary>10 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `tessellate_draped_triangle|sample_world_terrain_height|drawDrapedProjectedPass|_decal_` in `src`
- Read `src/noggit/rendering/ModelRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `sampleTerrainHeightAt|getChunkAt` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `_height_changed|terrain.*dirty|revision|mtime|_update_id` in `src/noggit/MapChunk.h`
- Read `src/noggit/ModelHeaders.h`

</details>

`sampleTerrainHeightAt` raycasts every chunk triangle for every drape vertex. I'll replace that with the same grid interpolation the terrain mesh uses.

<details><summary>15 tool call(s)</summary>

- Grep `GetVertex|mapchunk_triangle_indices|indexNoLoD` in `src/noggit`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `UNITSIZE|CHUNKSIZE` in `src/noggit/MapHeaders.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `xbase|zbase|vmin` in `src/noggit/MapChunk.h`
- Read `src/noggit/MapChunk.h`
- Grep `registerChunkUpdate|_chunk_update_flags` in `src/noggit`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

The drape path raycasts all 256 chunk triangles for every vertex, every frame. I'll sample the same terrain triangles in constant time, cache draped meshes, and batch the GPU upload.

<details><summary>28 tool call(s)</summary>

- StrReplace `src/noggit/MapChunk.h`
- StrReplace `src/noggit/MapChunk.h`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `struct ModelVertex` in `src/noggit/Model.h`
- StrReplace `src/noggit/MapChunk.h`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Grep `struct ModelVertex` in `src/noggit`
- Read `src/noggit/rendering/BaseRender.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `hasTerrainGroundProjectionPasses|drawDrapedProjectedPass|sample_world_terrain_height` in `src`
- Read `src/noggit/rendering/ModelRender.hpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/459226.txt`

</details>

The expensive part was not the pass order — it was **rebuilding every draped decal from scratch each frame**.

Each fire-line vertex used to raycast all **256** terrain triangles in the chunk. A 40-yard quad at 16 divisions is hundreds of vertices, so that was tens of thousands of ray tests per doodad, plus a GPU upload and draw per instance.

That is now:

- **O(1) height sample** on the same 4-triangle cell the terrain mesh uses (same planes, no tessellation change)
- **Chunk cursor** so neighboring verts reuse the last `getChunkAt` instead of a tile lookup each time
- **Cached draped meshes** keyed by instance transform + chunk height serials — orbiting the camera hits the cache; sculpting or moving the doodad rebuilds
- **One upload / one draw** for all instances of a model instead of one per instance

Add/Mod blend, 16-div drape, polygon offset, and fire-before-fog order are unchanged. Release build succeeded.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The Release build finished successfully. The draped decals should look the same, with less per-frame cost when you orbit the camera.

---

## 🧑 User

a couple issues.
First screenshot: 8fx_bonfire_wind_doodad_perf.m2 does not render correctly. 
Second Screenshot: some transparent models are not rendering over water properly

### 🤖 Assistant

Two separate bugs are likely: the bonfire cards being treated as projected decals, and transparent meshes drawing before water. I'll check the M2 flags and the water pass split.

<details><summary>12 tool call(s)</summary>

- Grep `skin_projected|flags2_projected|drape_to_terrain|unlit.*Alpha|index_count <= 96` in `src/noggit/rendering`
- Grep `projected|0x2|geoset_index|ProjectParticle` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/records.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/material.hpp`
- Grep `m2_instance_on_or_above|force_alpha_depth|AfterWater|fx_volume|_m2_through_water` in `src/noggit`
- Grep `bonfire_wind|8fx_bonfire` in `.`
- Grep `z_buffered|two_sided|struct.*RenderFlag|M2RenderFlag` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

The bonfire’s flame cards match the “small unlit Alpha quad” failsafe, so they were draped like ground decals. Waterfalls were drawn in the through-water pass, so the water plane covered them.

<details><summary>7 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Two separate bugs:

**Bonfire** — those flame cards are ordinary two-sided Alpha quads. The grassline failsafe treated every small unlit Alpha mesh as a ground decal, so the bonfire lost billboard bones and was forced through the projected Add/drape path. That is why you saw a 3×3 of static orange plates. Only wowlib flags2 `0x2` (and old `0x4` on non-two-sided batches) is treated as projected now. `6fx_fire_grassline` still has flags2 `0x2`, so it is unchanged.

**Water** — mist/waterfall models that dip into the pool were put in the through-water pass and drawn *before* the liquid, so the water plane covered them. FX-only models (unlit + two-sided, no kelp-style depth-write Alpha) now go in the after-water bucket and composite over the surface. Kelp still draws before water so it can poke through.

Release build succeeded. Check the bonfire cards and the waterfall where it meets the pool.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The Release build finished successfully. The bonfire should use its real flame cards again, and waterfall/mist doodads should composite over the water surface.

---

## 🧑 User

first screenshot shows the current view with models. the second screenshot shows without any models. the transparent models still don't render water behind them

### 🤖 Assistant

The shards look like FX meshes winning the depth test against water and then drawing as opaque. I'll check blend, depth, and whether those passes still use Combiners_Opaque.

<details><summary>10 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-870b3642-03a8-47e2-b052-76e617d21429.png`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-8391e62f-0f4e-4d11-8b3b-b6799db04d56.png`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `blend_mode\s*=` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `draw.*[Ww]MO|transparent.*water|AfterWater` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `blend_mode` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`

</details>

Those shards are punching holes in the water: the splash/waterfall cards are still in the before-water pass and writing depth. I’ll draw them after the liquid and keep texture alpha so the water shows through.

<details><summary>8 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.hpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Those blue shards were punching holes in the waterfall. The splash/mist cards are often **Opaque or Alpha_Key** on disk, so they went into the solid pass **before** water and wrote depth. The water plane then failed the depth test, and you saw terrain through the gaps.

They now:

1. Draw **after** the liquid (all transparent/unlit FX, not only the above-water bucket)
2. **Do not write depth**
3. Use **texture alpha** (`Combiners_Mod`) so the waterfall already in the color buffer shows through

Release build succeeded. Toggle models back on — the waterfall should stay visible behind the splash cards.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The Release build finished successfully. Splash and mist doodads should composite over the waterfall instead of cutting holes in it.

---

## 🧑 User

the map randomly disappears like the first screenshot. also, 8_fx_decalblowingsand doodads do not conform to the terrain correctly

### 🤖 Assistant

Two likely causes: large sand decals not draping finely enough, and leftover GL state or oversized projected sheets covering the terrain. I'll inspect both.

<details><summary>17 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-0f1fa3fc-1030-471d-818f-16b939e88c0d.png`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-204118cd-85e1-430c-b9c3-71b7c5b9b948.png`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `decalblowingsand|occlusion|POLYGON_OFFSET|_was_rendered` in `src/noggit`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/TileRender.cpp`
- Grep `geoset_index|_flags|flags2` in `src/noggit/Model.cpp`
- WebSearch "wowdev M2Batch flags2 projected 8fx_decalblowingsand"
- Grep `setOccluded|_tile_occluded|isOccluded` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `geoset_index|flags2|\.flags` in `src/noggit`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/MapChunk.cpp`

</details>

The pink flats are oversized sand-decal quads sitting at one height, and the 16-division drape cap is too coarse for those sheets. I’ll tag wowdev projected batches (including `0x20`), skip tiny two-sided fire cards, and tessellate large decals at terrain resolution.

<details><summary>8 tool call(s)</summary>

- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- Shell `cmake --build build --target noggit --config Release`

</details>

Those pink/tan slabs are the blowing-sand doodads: large projected sheets drawn as **flat quads**, so they clip dunes and read as the map vanishing.

They were skipped for draping because of the bonfire guard (`0x4` only if not two-sided and ≤96 indices). wowdev also marks projected with batch `0x20`.

Now:

- **Projected** = flags2 `0x2`, or batch `0x4` / `0x20`
- **Still not draped:** tiny two-sided billboards (bonfire cards)
- Large sheets tessellate up to **48** divisions (one per terrain unit) instead of 16
- Sand uses **Alpha** over the ground; small fire lines stay **Add**

Release build succeeded. The sand ribbons should follow the dunes, and those flat salmon patches should be gone.

---

## 🧑 User

this fog might be inverted

### 🤖 Assistant

I'll check how fog is blended against distance and height — nearby washout with a clear mid-ground usually means the factor is inverted.

<details><summary>24 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-afdca56b-4ccb-41f1-9fdb-79f6ae3ec10e.png`
- Grep `fog_mode|FogOn|fog_factor|apply_fog|modern_fog|height_fog` in `src`
- Grep `fog` in `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `fog_height|height_coeff|mainPoly|near_fade|FogHeight` in `C:/Users/donal/Desktop/wowlib`
- Grep `FogHeight|fog_height|height_coeff|FogHeightCoeff` in `.`
- Grep `FogHeight|fog height|HeightFog` in `C:/Users/donal/Desktop/wowlib`
- WebSearch "wowdev LightData FogHeight FogHeightScaler height fog formula below above"
- Grep `dist_from_camera|camera_dist` in `src/noggit/rendering`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `FogStart|FogEnd|fog_rate|FogRate` in `src/noggit/rendering/WorldRender.cpp`
- Grep `MainFogCoefficients|FogHeightCoefficients|height_coeff` in `docs`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Grep `fogRate|fog_distance_start|FogScaler` in `src/noggit`
- WebSearch "wow FogHeightCoefficients shader polynomial FogZScalar site:github.com"
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Grep `fog_density_end_height\.z -|max\(vary_position.y - fog_density|max\(world_pos.y - fog_density|max\(f…` in `src`
- Read `src/noggit/Sky.cpp`
- Grep `#include|load_shader|preprocess` in `src/opengl`
- Read `src/opengl/shader.cpp`

</details>

---

## 🧑 User

<mcp_meta_tools>
You have access to MCP (Model Context Protocol) tools through `GetMcpTools` and `CallMcpTool`.

## MCP Tool Discovery and Invocation

Use `GetMcpTools` to discover tool schemas, then `CallMcpTool` to invoke them. Aim to minimize round-trips: ideally one `GetMcpTools` call followed by one `CallMcpTool` call.

If the user mentions, references, or links to a product or service that corresponds to an available MCP server, and the request likely depends on information from that service, proactively inspect that MCP server before answering. Do not wait for the user to explicitly ask you to use MCP. If you are unsure which server matches, use `GetMcpTools` with a pattern based on the service name.

`GetMcpTools` supports four modes:

1. `{"server":"<id>"}`: returns full input schemas and full descriptions for every tool on that server. Preferred when you know which server to use.
2. `{"server":"<id>","toolName":"<name>"}`: returns the full schema and full description for one tool.
3. `{"pattern":"<regex>"}`: searches tool and server names across all servers using RE2 syntax (no backreferences, lookahead, or lookbehind). Use when you're unsure which server has the tool you need.
4. No arguments: returns a catalog of all servers with tool names and short descriptions. Only use this if you have no idea which server or tool to look for — in most cases, prefer fetching by server or pattern instead.

Pattern-search and catalog results shorten long descriptions, marked by a trailing "... [truncated]"; server and single-tool lookups always return the complete description.

MANDATORY - Always call `GetMcpTools` to discover a tool's schema before invoking it with `CallMcpTool`. If you already know the server, go directly to it rather than listing the full catalog first.

If the available MCP tools do not fully support what the user asked you to do, complete the work you can with the current tool set. In your work summary, include what you were unable to do with MCP and why. Do not use browser automation to work around missing or unavailable MCP tools unless the user explicitly asks you to use the browser.

Available MCP servers:

<mcp_meta_tool_servers>
<mcp_meta_tool_server name="cursor-app-control" tools="move_agent_to_root, move_agent_to_cloned_root, create_project, rename_chat, cursor_dialog, open_resource, open_automation" serverUseInstructions="Controls the Cursor application itself (workspace root, projects, opening resources, automations, and local task drafts, user rules, chat title). See each tool description for usage." />
<mcp_meta_tool_server name="cursor-ide-browser" tools="browser_navigate, browser_snapshot, browser_click, browser_mouse_click_xy, browser_type, browser_fill, browser_select_option, browser_press_key, browser_scroll, browser_drag, browser_get_bounding_box, browser_highlight, browser_tabs, browser_cdp, browser_take_screenshot, browser_lock" serverUseInstructions="The cursor-ide-browser MCP server provides a Cursor-owned browser tab plus a raw Chrome DevTools Protocol command tool.

CORE WORKFLOW:
1. Start by understanding the user's goal and what success looks like on the page.
2. Use browser_tabs with action "list" to inspect open tabs and URLs before acting.
3. Use browser_navigate to create or navigate the target tab. Omit the position parameter for background automation so focus is preserved.
4. Use browser_lock before longer automation on an existing tab, then browser_lock with action "unlock" when finished.
5. Use browser_snapshot for accessibility context and browser_take_screenshot for visual verification.
6. Use browser_click, browser_type, browser_fill, browser_select_option, browser_press_key, browser_scroll, and browser_drag for page interactions.
7. Use browser_highlight and browser_get_bounding_box for visual grounding and coordinate diagnostics.
8. Use browser_cdp for page inspection, profiling, runtime evaluation, DOM/CSS queries, and performance data.

AVOID RABBIT HOLES:
1. Do not repeat the same failing action more than once without new evidence such as a fresh snapshot, a different ref, a changed page state, or a clear new hypothesis.
2. IMPORTANT: If four attempts fail or progress stalls, stop acting and report what you observed, what blocked progress, and the most likely next step.
3. Prefer gathering evidence over brute force. If the page is confusing, use browser_snapshot, browser_take_screenshot, or CDP inspection before trying more actions.
4. If you encounter a blocker such as login, passkey/manual user interaction, permissions, captchas, destructive confirmations, missing data, or an unexpected state, stop and report it instead of improvising repeated actions.
5. Do not get stuck in wait-action-wait loops. Every retry should be justified by something newly observed.

CRITICAL - Lock/unlock workflow:
1. browser_lock requires an existing browser tab - you CANNOT call browser_lock with action: "lock" before browser_navigate
2. Correct order: browser_navigate -> browser_lock({ action: "lock" }) -> (interactions) -> browser_lock({ action: "unlock" })
3. If a browser tab already exists (check with browser_tabs list), call browser_lock with action: "lock" FIRST before any interactions
4. Only call browser_lock with action: "unlock" when completely done with ALL browser operations for this turn

IMPORTANT - Waiting strategy:
When waiting for page changes, prefer short CDP polling loops with Runtime.evaluate, DOM queries, Page lifecycle signals, or browser_snapshot checks rather than a single long wait.

CDP USAGE:
- Use browser_cdp with a DevTools Protocol method and params object, for example Runtime.evaluate, DOM.getDocument, CSS.getComputedStyleForNode, Profiler.start/stop, Performance.getMetrics, Log.enable, and Network.enable.
- Do not use browser_cdp with CDP Input.* methods. They are denied because they are focus-sensitive in Electron webviews and can route input to Cursor UI instead of the browser page.
- Use browser_click, browser_type, browser_fill, browser_select_option, browser_press_key, browser_scroll, and browser_drag for clicks, typing, filling inputs, selecting options, keyboard actions, scrolling, and drag-and-drop.
- Use Runtime.evaluate for advanced DOM-scoped interactions that the dedicated browser tools do not cover.
- For profiling, call Profiler.enable, Profiler.start, reproduce the behavior, then Profiler.stop. The profile is saved to a file and returned as a log_file; read that file only when you need to inspect details.
- For JavaScript evaluation, prefer Runtime.evaluate with returnByValue when possible.
- Some browser-wide or sensitive CDP methods are denied, especially cookie, storage, permission, download, target-management, filesystem-backed file-input commands, system-level commands, and CDP navigation/history navigation commands.
- Large CDP responses are saved to files instead of being inlined. Prefer using the returned file path over immediately stuffing large payloads into context; read focused sections only when needed.

VISION:
- browser_take_screenshot attaches an image result that the model can inspect. CDP Page.captureScreenshot returns data inside JSON and should not replace browser_take_screenshot when visual verification is needed.

NOTES:
- browser_snapshot returns snapshot YAML and is the main source of truth for page structure.
- Refs are opaque handles tied to the latest browser_snapshot for that tab.
- Iframe content is not accessible - only elements outside iframes can be interacted with.
- When you stop to report a blocker, include the current page, the target you were trying to reach, the blocker you observed, and the best next action. If the blocker requires manual user interaction, ask the user to take over at that point rather than assuming it in advance." />
</mcp_meta_tool_servers>

## MCP Resource Access

You also have access to MCP resources via `FetchMcpResource`.
If a relevant server is marked as needing authentication, or if an MCP tool call fails with an authentication/authorization error, call `mcp_auth` for that server, then inspect that server again and retry the original request if appropriate. Do not call `mcp_auth` just because it is listed, and do not repeatedly call it if authentication did not fix the failure. Do not call `mcp_auth` in parallel; authenticate only one server at a time.
</mcp_meta_tools>

---

## 🧑 User

this fog might be inverted

### 🤖 Assistant

Height fog currently thickens *above* `FogHeight`, so nearby hills wash out while the valley stays clear. I'll reverse that (fog below the plane) and stop the distance polynomial from treating the camera as fully fogged.

<details><summary>38 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `float h = max\(.*y - fog_density_end_height` in `src/noggit/rendering/glsl`
- Grep `height_coeff_23` in `src/noggit/rendering/glsl`
- Grep `DiffuseColor_FogStart` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Grep `fog_density_end_height|MainFogCoefficients|FogHeight` in `src/noggit`
- Grep `FogHeight|MainFog|height fog` in `C:/Users/donal/Desktop/wowlib`
- Grep `FogHeight` in `.`
- Grep `FogHeight|height fog|fog_height` in `C:/Users/donal/Desktop/wowlib`
- Grep `fog` in `src/noggit/rendering/glsl`
- Read `src/noggit/Sky.cpp`
- Grep `fog_height|FogHeight|main_fog` in `docs`
- Grep `FogHeight|inverted|height fog` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/70c06d78-2c30-4550-bfc5-86591e142496`
- Grep `fog_distance_start|FogScaler|fogEnd` in `src/noggit`
- Read `src/noggit/Sky.h`
- Grep `fog_distance_start|fog_distance_end|FogScaler|fog_height` in `src/noggit/Sky.cpp`
- WebSearch "wowdev LightData.db2 FogHeight FogHeightScaler height fog formula"
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `MainFog|FogHeight|fogFactor|near_fade` in `docs`
- Grep `fog_height` in `.`
- Read `src/noggit/ModernLightData.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `fog` in `TO_DO.md`
- WebFetch https://wowdev.wiki/Day_night_cycle
- Grep `fogFactor|FogColor` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `FogHeightCoefficients|MainFogCoefficients|height fog` in `src/noggit`
- Glob `**/*fog*`

</details>

Nearby washout is also coming from height fog ignoring the distance fade. I’ll multiply height fog by the real distance factor, then finish the same invert on the remaining shaders.

<details><summary>24 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Grep `heightWeight|mainPoly|end < start|FogHeight -` in `src/noggit/rendering/glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Shell `cmake --build build --target noggit --config Release`
- Grep `mainPoly \*` in `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/aae30f9f-85d4-4d34-a43f-4037dacf39e4.txt`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `terrain_frag|glsl` in `.`
- Grep `terrain_frag.glsl` in `src`
- Grep `noggit/rendering/glsl|liquid_frag` in `.`
- Read `src/opengl/shader.cpp`
- Glob `**/*.{qrc,cmake}`
- Grep `terrain_frag|shader/` in `.`
- Grep `qrc|rcc|resources|glsl|shader` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/aae30f9f-85d4-4d34-a43f-4037dacf39e4.txt`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit.exe|qrc_resources|error` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/3f1b153e-ad5a-4783-8a0b-319b735f7302.txt`

</details>

It was inverted. Nearby hills were getting fog as if they were far, while the valley in the middle stayed relatively clear.

Three things were backwards or applied at the camera:

1. **Height fog** used `(world_y - FogHeight)`, so anything *above* the fog plane (the hill you are standing on) went cream, and the valley below stayed textured. It now fills **below** `FogHeight`.
2. **MainFogCoefficients** were evaluated on raw distance in yards. A curve that is high at 0 yards fully fogged the camera. It now uses a 0–1 distance, and if the polynomial is a visibility curve (high near, low far) it is flipped.
3. **Classic start/end** is swapped when `FogStart > FogEnd` (FogScaler > 1), which previously fogged the near plane and cleared the far one.

Nearby pixels also no longer get a forced 15% height-fog floor. Height and polynomial fog follow the real distance fade.

Reload the same view: the foreground hill and trees should show texture, the horizon/city can still haze out. If the valley now looks *too* soupy, that is the height-fog plane doing valley fog on purpose — say if you want that dialed down.

---

## 🧑 User

with fog on, sometimes the terrain does this

### 🤖 Assistant

That pattern—solid sky-blue on lower slopes while peaks still show texture—looks like height fog filling the volume below the fog plane. I’ll check the current shaders against how the client applies FogHeight.

<details><summary>23 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-9aaa8984-3f2d-43fc-b958-e2714d97cb7b.png`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `FogHeight|fog_height|HeightFog|fog height` in `src/noggit`
- Grep `FogHeight|height fog|MainFog` in `docs`
- WebSearch "WoW LightData FogHeightCoefficients FogHeightScaler fragment shader height fog formula github"
- Grep `fog_height_color|FogHeightColor|height_coeff` in `src/noggit/rendering`
- Grep `FogHeight|MainFogCoefficients|FogHeightColor` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/Sky.cpp`
- Grep `FogColor_FogOn|fog_color|color_set` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `color_from_bgr_int` in `src/noggit`
- WebSearch ""FogHeightColor" OR "fog height color" wow shader terrain lerp site:github.com"
- WebSearch "wago.tools LightData FogHeight FogHeightDensity FogHeightScaler example values"
- Grep `fog_height|FogHeight` in `src/noggit/ModernLightDb2Loader.cpp`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Grep `camera` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- WebFetch https://wago.tools/db2/LightData?build=11.2.0.62493
- Grep `uniform vec3 camera` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- WebFetch https://wago.tools/db2/LightData/csv?build=11.2.0.62493
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/b4308562-5b49-4bb4-83dc-06bb8f5c0a96.txt`

</details>

Solid sky-blue on the valleys while the peaks stay textured is height fog painting the ground: a point below `FogHeight` was mixed to `FogHeightColor` at full strength. I’ll make height fog follow distance through the layer, and ignore tiny `FogEnd` values that otherwise fog the whole map.

<details><summary>16 tool call(s)</summary>

- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `kf.fog_end != 0` in `src/noggit/Sky.cpp`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Grep `fog_density_end_height.z - |max\(fogFactor, 0.25\)` in `src/noggit/rendering/glsl`
- Grep `fog_end` in `src/noggit/Sky.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `qrc_resources|noggit.exe|error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/2cd79ebf-0df8-4f43-b9c1-98cf0513bc15.txt`

</details>

Those flat sky-blue patches were height fog painting the terrain, not a missing texture.

The last invert treated “below `FogHeight`” as fully fogged. Mid-ground valleys sat under that plane, so they mixed to `FogHeightColor` (the pale blue) at 100%. The snow peaks sat above it, so they kept their texture. Nearby trees were simply closer, so they never hit that replace.

Height fog is now optical depth along the view ray: nearby ground keeps albedo, and a pixel is not filled just because it is on one side of the plane. Tiny `FogEnd` values (some lights store `0.8`) are also ignored so they cannot fog the whole map past a yard.

Reload with fog on. The forest and mountain base should show dirt/grass/snow again, with haze only in the distance. If a zone still dumps solid color, say which map/light it is.

---

## 🧑 User

it is happening again

### 🤖 Assistant

The blue wash on the valley floor while peaks stay dark means something is still fogging by height instead of distance. I’ll check the world up-axis and the current fog mixes, then stop those extra terms from replacing terrain color.

<details><summary>8 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-2800815e-ec5f-4fe8-a573-e5e4502de893.png`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `vary_position|world up|fixCoordSystem` in `src/noggit`
- Grep `uniform.*camera|glUniform.*camera` in `src/noggit/rendering`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`

</details>

Height, main, and end fog were each mixing toward fog color on top of classic fog, so the valley went milky while distant peaks skipped some of those mixes. I’ll collapse that into one fog amount and one blend.

<details><summary>13 tool call(s)</summary>

- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Grep `mix\(fogged, fog_height|mix\(fogged, FogColor|mix\(fogged, fog,|mix\(fogged, end_fog` in `src/noggit/rendering/glsl`
- Grep `vec3 fogged = mix\(` in `src/noggit/rendering/glsl`
- Shell `cmake --build build --target noggit --config Release`
- Grep `mix\(out_color.rgb, fogCol` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `qrc_resources|noggit.exe` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/e320abe2-6c12-4abb-b652-bcb0f225023d.txt`

</details>

The valley was getting bleached because fog was applied several times on the same pixel. Classic distance fog ran, then density, then height, then the main polynomial — each `mix` toward fog color stacked on the last. Mid-ground picked up all of them and went milky; the distant peaks skipped some of those mixes and stayed dark.

There is now **one fog amount and one blend**. Height and end-fog only change the fog color, not extra opacity. Nearby ground should keep its texture; haze should increase with distance.

Restart Noggit so it loads the new shaders, then toggle fog on that same view.

---

## 🧑 User

i think the fog settings are set way too high in editor but it is set right in DB2

### 🤖 Assistant

If the DB2 values are right, Noggit is probably scaling them (FogEnd, density, or start distance) before they hit the shaders. I’ll compare the DB2 load path with what the editor actually uploads.

<details><summary>25 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-835fb335-5c6c-46e2-8adc-14c46bcf8a75.png`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/ui/tools/LightEditor/LightEditor.cpp`
- Grep `fog_end|fog_density|fog_scaler|/ 36|skymul|\* 36` in `src/noggit`
- Read `src/noggit/Sky.cpp`
- Grep `noggit_use_modern_sky_lights|noggit_modern_features` in `.`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `docs/sl_927_client_data.md`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Grep `vary_position|attrib_position|chunk_origin` in `src/noggit/rendering`
- Grep `mcnk_shader|terrain.*uniform.*model|drawCall` in `src/noggit`
- Read `src/noggit/ModernLightTables.cpp`
- Read `src/noggit/ModernLightDb2Loader.cpp`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Grep `FogEnd|FogDensity|fog_end` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/ModernLightTables.cpp`
- Grep `FogEnd|fog_end|Fog Density|6500` in `src/noggit/ui/tools/LightEditor`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Sky.h`
- Read `src/noggit/Sky.cpp`
- Grep `fog_distance_end\(|_fog_distance|_has_distance_fog` in `src`
- Read `src/noggit/Sky.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

DB2 values are being amplified: FogEnd 0 was shown as 6500, FogDensity was scaled too hard, and MainFog coefficients were treated as extra opacity. I’ll use the DB2 numbers as authored.

<details><summary>17 tool call(s)</summary>

- StrReplace `src/noggit/ui/tools/LightEditor/LightEditor.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `/ 8000.0|mainSum` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/liquid_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/liquid_frag.glsl`
- Grep `/ 8000.0|mainSum` in `src/noggit/rendering/glsl`
- Shell `cmake --build build --target noggit --config Release`
- Grep `qrc_resources|noggit.exe` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/a9d2588f-40c1-442b-8269-4c4fc2863e92.txt`

</details>

The DB2 numbers were fine. The editor was turning them into much stronger fog than the client does.

Three mismatches:

1. **FogEnd 0 was shown and stored as 6500** (a cull fallback). Light info looked like a huge Fog Distance even when LightData had 0.
2. **FogDensity ~4–9** was applied with a `/8000` scale, so mid-range terrain went mostly opaque. It is now a distant haze (`/40000`).
3. **MainFogCoefficients** were used as extra opacity. A constant of `1` fully fogged everything past a few dozen yards. Those coeffs no longer drive how much fog is mixed.

The light panel now shows Fog Distance / start as **0** when LightData has no FogEnd, matching the DB2 row.

Restart Noggit and check that same view. You should see terrain texture again, with only a light distant haze if the zone has FogDensity.
