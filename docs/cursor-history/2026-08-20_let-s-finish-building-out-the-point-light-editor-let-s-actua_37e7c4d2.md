# let's finish building out the point light editor. Let's actually implement cube …

- Cursor conversation `37e7c4d2-38b0-4735-aace-dcc449b0c426`
- Last activity: 2026-08-20 23:48

---

## 🧑 User

let's finish building out the point light editor. Let's actually implement cube mapping on the point lights that have a texture on them, and show that texture in the editor. Along with this, let's also make displaying the vizualization spheres more efficient. right now, the spheres are a major drop in performance.

### 🤖 Assistant

I'll start by mapping the current point-light editor, cube-map path, and visualization-sphere rendering so the plan can target real bottlenecks instead of guessing.

<details><summary>3 tool call(s)</summary>

- Subagent (explore): Explore point light editor — Explore the Noggit Red codebase at C:\Users\donal\Desktop\noggit-red-upstream to understand the Point Light Editor UI and how point lights with textures work. Find and report: 1. All files related to PointLightEditor (headers, cpp, UI widgets) 2. How point lights currently store/display texture (fie…
- Subagent (explore): Explore light viz spheres — Explore the Noggit Red codebase at C:\Users\donal\Desktop\noggit-red-upstream to understand how point light visualization spheres are rendered, and why they might cause a major performance drop. Find and report: 1. How visualization spheres for lights are drawn (geometry, instancing, shaders, draw c…
- Subagent (explore): Explore wowlib cubemap lights — Explore C:\Users\donal\Desktop\wowlib (skarndev/wowlib) for how WoW client point lights / cubemap lights / LightTexture work. Also check C:\Users\donal\Desktop\noggit-red-upstream\docs for map lights, cubemaps, point lights. Search wowlib for: cubemap, cube map, LightData, LightParams, point light t…

</details>

I have the editor and viz-sphere picture; next I’ll check how BLPs and cubemaps are loaded so the plan matches existing texture code.

<details><summary>54 tool call(s)</summary>

- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- Grep `cubemap|cube.?map|samplerCube|GL_TEXTURE_CUBE_MAP|isCubemap|num_mips` in `src`
- Grep `cubemap|cube.?map|BLP_CUBEMAP|faces` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/blp`
- Grep `FileDataID|blpFromFileDataId|getTexture|scoped_blp` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/TextureManager.h`
- Grep `blp_texture|upload|GL_TEXTURE_2D|QImage|getPixel` in `src/noggit`
- Glob `**/*blp*`
- Grep `FileDataID|file_data_id` in `src`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Glob `**/*.{hpp,h,md}`
- Grep `cubemap|cube.?map|numFaces|extended` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/TextureManager.cpp`
- Grep `struct BLPHeader|extendedFlags|hasMipmaps|cubemap` in `src`
- Read `src/noggit/rendering/Primitives.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/blp/blp.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/light.hpp`
- Grep `FileKey\(|fileDataID\(\)|getPath\(` in `src`
- Grep `cookie|ShadowMask|light cookie|texture picker|FileDataID` in `.`
- Read `src/noggit/rendering/glsl/sphere_frag.glsl`
- Read `src/noggit/rendering/glsl/sphere_vert.glsl`
- Grep `QSurfaceFormat|GL_MAJOR|opengl.*version|coreProfile|setVersion` in `src`
- Read `src/noggit/ui/tools/AssetBrowser/Ui/AssetBrowser.hpp`
- Grep `render_blp_to_pixmap|BLPRenderer|texture picker|TexturePicker` in `src/noggit/ui`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/Primitives.hpp`
- Grep `mip_flags|0x8|cubemap|hasMips` in `C:/Users/donal/Desktop/wowlib`
- WebSearch "wowdev wiki BLP cubemap light cookie cube map faces packing"
- Read `src/noggit/World.h`
- Grep `map_light_forward|rotation_radians` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `PointLightEditor|sphere_vs|Primitives.cpp` in `.`
- Read `src/noggit/ui/CurrentTexture.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdt/lights/chunks/records.hpp`
- WebFetch https://wowdev.wiki/BLP
- Grep `GLOB|noggit/ui/tools/PointLightEditor|rendering/glsl` in `CMakeLists.txt`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `point_lights|position_radius` in `src/noggit/rendering/glsl`
- Read `src/noggit/TextureManager.cpp`
- Grep `texture palette|tileset_chooser|TextureList|select_texture` in `src/noggit/ui`
- Read `src/noggit/World_point_lights.cpp`
- Grep `shaders.qrc|sphere_vs|sphere_fs` in `src/noggit`
- Grep `sphere_vs|glsl.qrc|shaders.qrc|\.qrc` in `.`
- Read `src/noggit/World_point_lights.cpp`
- Grep `file\(GLOB|src/noggit` in `CMakeLists.txt`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `listfile.*blp|getPath\(|search.*texture` in `src/noggit/ui`
- Read `TO_DO.md`
- Read `resources/resources.qrc`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `drawArraysInstanced|vertexAttribDivisor|drawElementsInstanced` in `src/opengl`

</details>

#### ❓ Asked: Point-light cubemap scope
- Cookie cubemaps can be applied in two places. World shading samples the cubemap on terrain/M2/WMO (the actual light cookie). Editor visualization paints the cubemap onto the light spheres and shows it in the property dialog. Both share the same BLP loader. Which should this pass include? _(options: Both: cubemap cookies in world lighting AND editor spheres/preview, Editor only: cubemap on visualization spheres + property preview (leave world lighting as color+attenuation for now))_

<details><summary>21 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `uniform sampler|bindTexture|activeTexture|tex1|shadow_mask` in `src/noggit/rendering`
- Grep `point_lights|lDiffuse` in `src/noggit/rendering/glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `rotation|gizmo` in `src/noggit/ui/tools/PointLightEditor`
- Grep `include|#version` in `src/opengl/shader.cpp`
- Grep `GL_TEXTURE[0-9]|texture_samplers|sun_shadow` in `src/noggit/rendering`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `point_lights|_point_lights_ubo|bindBufferBase` in `src/noggit/rendering`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/TileRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `uniform\(\"textures|sun_shadow|stamp_brush|shadowmap` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `GL_TEXTURE|tex1|sun_shadow` in `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `k_shadow_tex_unit|NUM_SAMPLERS` in `src/noggit/rendering`
- Grep `GL_MAX_TEXTURE_IMAGE_UNITS|TEXTURE16|unit 16` in `src/opengl`
- Read `src/noggit/rendering/ModelRender.cpp`

</details>

World shading will sample cookie cubemaps; the editor will preview the BLP; visualization spheres will be instanced rather than textured. Drafting that plan now.

#### 📋 Plan: Point light cookies

Sample point-light cookie BLPs as cubemaps in terrain/M2/WMO lighting (the 16 GPU lights), show that texture in the property dialog, and replace per-light visualization sphere draws with a cheap instanced batch.

# Point-light cubemap cookies and faster viz spheres

wowlib: point cookies are BLP FileDataIDs (`cookie_file_data_id` → `_lgt.wdt` `MTEX`); for omni lights the cookie is a **cube map**, oriented by `rotation_radians`. Noggit already stores and edits the FDID. Shaders currently ignore it. Visualization spheres are one shared mesh but **two `glDrawElements` per light** (depth prepass + blend), which is the FPS hit.

Scope from your choice: **cookies affect world shading only**. Spheres stay solid color (just drawn efficiently). The property dialog still shows the cookie image.

```mermaid
flowchart LR
  FDID["cookie_file_data_id"] --> Atlas["LightCookieAtlas cubemap array"]
  Atlas --> UBO["PointLights UBO layer + quat"]
  Atlas --> Preview["Property dialog QPixmap"]
  UBO --> Terrain["terrain_frag"]
  UBO --> M2["m2_frag"]
  UBO --> WMO["wmo_frag"]
  Lights["point_lights[]"] --> Instanced["1-2 instanced sphere draws"]
```

## 1. Cookie cubemap atlas

Add [`src/noggit/rendering/LightCookieAtlas.hpp`](src/noggit/rendering/LightCookieAtlas.hpp) / `.cpp` (CMake already globs `src/noggit/**/*.cpp`).

- Resolve `FileKey(fdid, listfile)` the same way as [`VolumetricFog.cpp`](src/noggit/VolumetricFog.cpp) / [`map_index.cpp`](src/noggit/map_index.cpp).
- Decode with existing [`blp_texture::finishLoading`](src/noggit/TextureManager.cpp) (do **not** call `upload()` into the tileset 2D arrays). Reuse the CPU S3TC path already used by `BLPRenderer`.
- Treat as a cubemap when dimensions match WoW’s packed strip (wowdev/WoWWiki: e.g. **768×128** = 6×face). Detect:
  - `width == 6 * height` (horizontal strip — the common terrain-cubemap layout)
  - `height == 6 * width` (vertical strip)
- Split mip 0 into six square faces and upload `GL_TEXTURE_CUBE_MAP_ARRAY` (GL 4.1 is already requested in [`NoggitApplication.cpp`](src/noggit/application/NoggitApplication.cpp)). Face order: OpenGL `+X,-X,+Y,-Y,+Z,-Z` left-to-right; if a known cookie looks rotated, swap/swizzle here rather than in every shader.
- Non-strip / unloadable FDIDs: skip cookie (white/no-op), log once.
- **Layer 0** = 1×1 white cube (no cookie). Remaining layers = unique FDIDs among the **16 lights actually uploaded** to the UBO. Rebuild only when that FDID set changes.

Bind the atlas on **texture unit 16** (`sun_shadow_depth` already uses 17 in [`WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp)).

## 2. World shading sample

Extend [`PointLightsUniformBlock`](src/opengl/types.hpp) (keep std140; update **all three** GLSL copies together):

- `cookie_layer[16]` — `x` = atlas layer (`0` = none)
- `cookie_quat[16]` — cookie orientation from `rotation_radians` (`glm::eulerAngleXYZ`, same as [`map_light_forward`](src/noggit/rendering/WorldRender.cpp))

In [`updatePointLightsUniformBlock`](src/noggit/rendering/WorldRender.cpp): for **point** lights with a cookie, set layer + quat; **spots keep cone masking only** (wowlib cubemap wording is for point lights; 2D projective spot cookies are out of this pass).

In the existing 16-light loops in:

- [`terrain_frag.glsl`](src/noggit/rendering/glsl/terrain_frag.glsl) (already `#version 410`)
- [`wmo_frag.glsl`](src/noggit/rendering/glsl/wmo_frag.glsl) (already 410)
- [`m2_frag.glsl`](src/noggit/rendering/glsl/m2_frag.glsl) — **bump to 410** so `samplerCubeArray` is legal (vert can stay 330)

After attenuation + N·L (+ spot mask):

```glsl
vec3 cookie = vec3(1.0);
if (cookie_layer[i].x > 0.5)
{
  vec3 dir = quat_rotate(cookie_quat[i], ldir); // light -> surface
  cookie = texture(point_light_cookies, vec4(dir, cookie_layer[i].x)).rgb;
}
lDiffuse += color * (intensity * att * ndotl * spot_mask * cookie);
```

Bind `point_light_cookies` once per terrain/M2/WMO pass (same unit 16). Liquid has no point-light loop; leave it.

## 3. Editor texture preview

In [`PointLightPropertyDialog`](src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp):

- Extend [`BLPRenderer`](src/noggit/TextureManager.h) to accept a `FileKey` / FDID (today it only takes a path string).
- On FDID change and in `loadFromWorkingCopy()`, decode and set `_cookie_preview_lbl` pixmap (scaled, KeepAspectRatio). Show listfile path under the spin when known; “missing / not a cubemap strip” as the placeholder text.
- Keep the integer FDID control (cookies are FDIDs, not tileset paths). Optional: if the BLP is a 6-face strip, show it as-is (that *is* the cubemap).

## 4. Instanced visualization spheres

Do **not** put cubemaps on spheres. Replace the per-light `_sphere_render.draw` loop in [`WorldRender.cpp` ~2808–2959](src/noggit/rendering/WorldRender.cpp).

New small batch (own VAO/VBO so we don’t steal the full `_buffers[16]` table):

- One low-poly unit icosphere (~80 tris), not 32×18 (~1088 tris).
- Instance buffer: `pos.xyz, radius, color.rgb, alpha`.
- **Two draws total** for all markers: optional instanced depth prepass, then one blended instanced color pass (same occlusion idea, without 2N program binds).
- Honor unused `point_light_sphere_opacity`.
- Selected light only: keep core + wire AABB; draw attenuation **wireframe** (or the existing wire box only) instead of a huge filled teal sphere — that fill-rate pass is the other big cost.
- Spot cones: append **all** visible cones, then **one** `Line::draw` (today each light uploads its own VBO).
- Leave [`Primitives::Sphere`](src/noggit/rendering/Primitives.cpp) for cursor / sky / VFOG.
- Delete the leftover `gl_FragCoord.x < 0.5` discard in [`sphere_frag.glsl`](src/noggit/rendering/glsl/sphere_frag.glsl) (wasted discard on the shared primitive).

Register new shaders in [`resources/resources.qrc`](resources/resources.qrc).

## 5. Build

Release `noggit` after the shader/UBO/C++ changes so UBO size mismatches fail in this pass.


---

## 🧑 User

Point-light cubemap cookies and faster viz spheres

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

---

## 🧑 User

Point-light cubemap cookies and faster viz spheres

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with the cookie cubemap atlas, then wire it into lighting, the editor preview, and instanced spheres.

<details><summary>66 tool call(s)</summary>

- Read `src/noggit/VolumetricFog.cpp`
- Read `src/opengl/types.hpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/TextureManager.h`
- Grep `clientData\(\)->listfile|NoggitApplication::instance\(\)->clientData` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `texImage3D|texSubImage3D|texStorage3D|generateMipmap|TEXTURE_CUBE_MAP` in `src/opengl`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ContextObject.hpp`
- Read `src/opengl/context.hpp`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/TextureManager.cpp`
- Grep `genTextures|deleteTextures` in `src/opengl`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `setupMccvVizBuffers|_mccv_viz_program` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/mccv_viz_vert.glsl`
- Grep `bindTexture` in `src/opengl`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/opengl/context.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `QOpenGLFunctions|glad|glew|GL_TEXTURE_CUBE` in `src`
- Read `src/noggit/Log.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `clientData\(\)->exists` in `src/noggit/application`
- Read `src/noggit/application/NoggitApplication.hpp`
- Grep `bool exists\(` in `src/external/blizzard-archive-library/include`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/opengl/scoped.hpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Grep `point_light_sphere_opacity` in `src`
- Read `src/noggit/MapView.cpp`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/noggit/TextureManager.cpp`
- Grep `listfile\(` in `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`
- Grep `bool exists\(` in `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Grep `M2_SHADOW_DEPTH_PASS` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/Primitives.hpp`
- Read `src/noggit/rendering/Primitives.cpp`
- Read `src/opengl/scoped.ipp`
- Read `src/opengl/scoped.hpp`
- Read `src/noggit/AsyncObject.h`
- Grep `bufferData<GL_ARRAY_BUFFER` in `src/noggit`
- Grep `polygonMode` in `src`
- Grep `polygonMode` in `src/opengl`
- Grep `pixelStorei` in `src/opengl`
- Read `src/noggit/TextureManager.cpp`

</details>

I have the texture-unit conflict (WMO already uses unit 16), so cookies will bind on unit 18. Next I’ll add the atlas, decode helper, and shaders.

<details><summary>110 tool call(s)</summary>

- Read `src/noggit/TextureManager.h`
- Read `src/noggit/rendering/WorldRender.hpp`
- Write `src/noggit/rendering/LightCookieAtlas.hpp`
- Write `src/noggit/rendering/PointLightSphereBatch.hpp`
- Read `src/opengl/types.hpp`
- Write `src/noggit/rendering/LightCookieAtlas.cpp`
- Write `src/noggit/rendering/PointLightSphereBatch.cpp`
- Write `src/noggit/rendering/glsl/point_light_sphere_instanced_vert.glsl`
- Write `src/noggit/rendering/glsl/point_light_sphere_instanced_frag.glsl`
- Read `src/opengl/context.inl`
- Grep `drawElementsInstanced` in `src/noggit`
- StrReplace `src/noggit/rendering/PointLightSphereBatch.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/TextureManager.h`
- StrReplace `src/noggit/TextureManager.h`
- StrReplace `src/noggit/TextureManager.h`
- StrReplace `src/opengl/types.hpp`
- StrReplace `src/noggit/TextureManager.cpp`
- StrReplace `src/noggit/TextureManager.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/sphere_frag.glsl`
- StrReplace `resources/resources.qrc`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.hpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `point_light_cookies|_light_cookie_atlas|_point_light_sphere_batch` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `bind_gpu_sun_shadow` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Grep `#include <optional>` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- Grep `bufferData<GL_ELEMENT_ARRAY_BUFFER` in `src/opengl`
- Grep `void PointLightPropertyDialog::` in `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Grep `#include <optional>` in `src/noggit/World.h`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Grep `cookie_fdids` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.hpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `onColorChanged` in `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `#include <noggit/World.h>` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/PointLightSphereBatch.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/PointLightSphereBatch.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Grep `refreshCookiePreview` in `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Shell `cmake -S . -B build`
- Shell `cmake --build build --target noggit --config Release`

</details>

The FileKey pixmap overload clashes with `const char*` calls; I'll drop it and keep `decode_blp_to_qimage` for the editor.

<details><summary>16 tool call(s)</summary>

- StrReplace `src/noggit/TextureManager.h`
- StrReplace `src/noggit/TextureManager.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/961960.txt`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/961960.txt`
- Grep `error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/961960.txt`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Grep `#include <QPixmap>` in `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Grep `QPixmap|QImage` in `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Shell `Get-Process noggit,cl,MSBuild -ErrorAction SilentlyContinue | Select-Object Name,Id,Path | Format-Table -AutoSize`
- Shell `cmake --build build --target noggit --config Release`
- Grep `error C|noggit.vcxproj ->` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/a0781e6c-3165-46ad-8f19-92d4a7a19cf9.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/a0781e6c-3165-46ad-8f19-92d4a7a19cf9.txt`
- Grep `_light_cookie_atlas|_point_light_sphere_batch` in `src/noggit/rendering/WorldRender.hpp`

</details>

Point-light cookies now affect world shading, the property dialog shows the BLP, and marker spheres are instanced. Release `noggit` built successfully.

**World shading.** Cookie FDIDs among the 16 GPU lights are decoded as 6-face cubemap strips, packed into a `GL_TEXTURE_CUBE_MAP_ARRAY` (layer 0 is white / no cookie), and sampled in terrain, M2, and WMO after attenuation, N·L, and the spot cone. Point lights get layer + orientation from `rotation_radians`; spots stay cone-only. Liquid is unchanged.

The atlas binds on **texture unit 18**, not 16: WMO terrain-blend already owns 16, and the sun shadow map owns 17.

**Editor.** The cookie FileDataID control still takes an integer. Changing it (or loading a light) decodes the BLP and shows the strip in the preview, with the listfile path and a note if it is not a cubemap strip.

**Visualization.** All visible marker spheres are two instanced icosphere draws (depth prepass + color). Spot cones are one batched line draw. The selected light’s attenuation is a wireframe sphere plus the existing AABB, not a filled teal volume. `point_light_sphere_opacity` is applied to unselected markers. The leftover `gl_FragCoord` discard in `sphere_frag.glsl` is gone.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

Those two earlier Release builds failed (overload ambiguity, then locked `.obj` files). A later rebuild succeeded and produced `build\bin\Release\noggit.exe`.

---

## 🧑 User

noggit crashed

### 🤖 Assistant

I’ll look at the crash log and the cookie/sphere code we just added — those are the most likely crash sources.

<details><summary>19 tool call(s)</summary>

- Glob `**/noggit.log`
- Glob `**/*crash*`
- Grep `noggit\.log|crash` in `.`
- Grep `InitLogging|NOGGIT_LOG_PATH|noggit\.log` in `src/noggit`
- Glob `**/noggit.log`
- Glob `**/*noggit*`
- Glob `**/*.dmp`
- Glob `**/noggit.log`
- Read `src/noggit/application/NoggitApplication.cpp`
- Read `src/noggit/Log.cpp`
- Glob `**/noggit.log`
- Glob `**/*.{log,dmp,txt}`
- Glob `**/*`
- Shell `Get-ChildItem -Force "C:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release" -ErrorAction SilentlyContinue | Select-Object Name,Length,LastWriteTime | Format-Table -AutoSize; Write-Host '---LOG…`
- Grep `register_crash|terminationHandler|SetUnhandledExceptionFilter|crash_render_stage` in `src/noggit`
- Read `src/noggit/errorHandling.h`
- Read `build/bin/Release/noggit.log`
- Read `src/noggit/error_handling.cpp`
- Read `src/noggit/MapView.cpp`

</details>

The crash is a shader compile: `sample_point_light_cookie` is undefined in the M2 shadow-depth pass. GLSL still compiles code after `return`, so I’ll add a stub for that define.

<details><summary>7 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit.vcxproj ->|error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/7751f33f-ed07-4c0b-ba3b-dd5a522d21ad.txt`

</details>

The crash was a **shader compile** when entering a map, not a later draw bug.

The M2 sun-shadow program compiles `m2_frag.glsl` with `M2_SHADOW_DEPTH_PASS`. That path had an early `return`, but GLSL still compiles the rest of `main()`. The cookie helper was wrapped out of that define, so the compiler hit `undefined variable "sample_point_light_cookie"` and Noggit threw from `WorldRender::upload`.

The shadow pass now has a no-op stub of that function. Rebuild succeeded — relaunch `noggit.exe` and enter the map again.

---

## 🧑 User

upon closing the point light editor window, noggit crashes. also, the cubemaps for point lights still do not show

---

## 🧑 User

upon closing the point light editor window, noggit crashes. also, the cubemaps for point lights still do not show

### 🤖 Assistant

I'll check the close-dialog crash first, then trace why cookie cubemaps still aren't shading.

<details><summary>56 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- Grep `cookie_file_data_id|texture_index` in `src`
- Grep `dialogClosed|PointLightPropertyDialog` in `src`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Grep `cookie` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Read `src/noggit/tools/PointLightTool.cpp`
- Read `src/noggit/map_index.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wdt/lights/chunks/records.hpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/AsyncObject.h`
- Read `src/noggit/AsyncObject.cpp`
- Grep `flushPointLightPropertyUndoBatch|touchPointLightPropertyUndoBatch` in `src/noggit`
- Read `src/noggit/TextureManager.cpp`
- Read `src/external/blizzard-archive-library/include/Listfile.hpp`
- Grep `bool ClientData::exists|FileKey::FileKey` in `src/external/blizzard-archive-library`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `draw_point_lights|setDrawPointLightsForEditing` in `src/noggit`
- Read `src/external/blizzard-archive-library/src/Listfile.cpp`
- Read `src/external/blizzard-archive-library/src/ClientData.cpp`
- Read `src/noggit/TextureManager.h`
- Grep `blp_texture::blp_texture|blp_texture::~blp_texture|void blp_texture::upload` in `src/noggit/TextureManager.cpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/external/blizzard-archive-library/src/CASCArchive.cpp`
- Grep `cubemap|cookie` in `C:/Users/donal/Desktop/wowlib`
- Grep `cookie|cubemap strip|light cookie` in `docs`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- Read `src/external/blizzard-archive-library/src/CASCArchive.cpp`
- Read `src/external/blizzard-archive-library/include/CASCArchive.hpp`
- Grep `exists\(Listfile::FileKey` in `src/external/blizzard-archive-library`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `point_light_cookies|cookie_layer` in `src/noggit/rendering/glsl`
- Grep `sample_point_light_cookie|cookie_layer|point_light_cookies` in `src/noggit/rendering`
- Read `src/external/blizzard-archive-library/src/CASCArchive.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `closePropertyDialogs|_property_dialog` in `src/noggit`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/tools/PointLightTool.cpp`
- Grep `savePointLights` in `src/noggit/map_index.cpp`
- Read `src/noggit/map_lights/MapLightsManifest.cpp`
- Grep `x(128|256|64|32|512)` in `build/bin/Release/noggit_blp_dump.txt`
- Read `build/bin/Release/noggit_blp_dump.txt`
- WebSearch "wowdev light cookie cubemap BLP layout MTEX _lgt.wdt 6 faces"
- Read `src/noggit/World.h`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `texStorage3D` in `src/opengl`
- Read `src/noggit/tools/PointLightTool.cpp`
- Read `src/opengl/context.hpp`
- Read `src/opengl/context.inl`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Closing is likely crashing because the property dialog is parented to the GL widget. Cookies are skipped unless the BLP is a 6-face strip — I’ll accept 2D/3×2 layouts and stop parenting that window to MapView.

<details><summary>53 tool call(s)</summary>

- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/LightCookieAtlas.hpp`
- Grep `sample_point_light_cookie` in `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `sample_point_light_cookie` in `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `sample_point_light_cookie` in `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/LightCookieAtlas.hpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/TextureManager.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- StrReplace `src/noggit/tools/PointLightTool.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- Grep `blpr_blp_texture_to_qimage` in `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- Grep `point_light_cookies|bind_point_light_cookies` in `src`
- Read `src/noggit/rendering/LightCookieAtlas.hpp`
- Grep `dialogClosed` in `src/noggit/ui/tools/PointLightEditor`
- Grep `_light_cookie_atlas|cookie_layer` in `src/noggit/rendering/WorldRender.cpp`
- Grep `point_light_cookies` in `src/noggit/rendering`
- Grep `point_light_cookies` in `src/opengl`
- Grep `cookie` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `bind_point_light_cookies` in `src`
- Grep `TEXTURE0 \+ 18|texture unit 18|uniform\(.*18` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `kTextureUnit|GL_TEXTURE0 \+` in `src/noggit/rendering/WorldRender.cpp`
- Grep `void program::uniform\(std::string const& name, int` in `src/opengl/shader.cpp`
- Grep `program::uniform` in `src/opengl/shader.cpp`
- Grep `kAtlasUnit|k_shadow_tex_unit` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- Read `src/noggit/rendering/LightCookieAtlas.hpp`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- Grep `void enable \(GLenum` in `src/opengl/context.hpp`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Grep `class MapView|QOpenGLWidget` in `src/noggit/MapView.h`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/961962.txt`

</details>

Closing the point-light property window should no longer crash, and cookie textures now apply to world lighting even when they are ordinary 2D BLPs rather than 6-face strips.

**Close crash.** The property window was parented to the 3D view (`QOpenGLWidget`). Destroying that native child window on close is a known crash on Windows. It is now parented to the main Noggit window, and widget signals are blocked during teardown so color/spin controls cannot re-enter undo while the dialog dies.

**Cookies not showing.** Shading previously required a 6-face cubemap strip (`width == 6 * height`). Typical light cookies are square (or other 2D) gobos, so they were skipped and lighting stayed unmasked. Those images are now copied onto all six cube faces. Horizontal/vertical strips and 3×2 grids still work. Incomplete cubemap mipmaps were also a likely black-sample path; the atlas now uses linear filtering only.

Your last log had `Point-light cookie FileDataID 1 could not be decoded` — **1 is not a real cookie**. Set **ShadowMask Texture** to an actual client FileDataID (the listfile path should appear under the preview). FileDataID `0` means no cookie.

Rebuild is at `build\bin\Release\noggit.exe`. After you assign a valid cookie FDID on a **point** light (spots stay cone-only this pass), you should see the pattern on terrain/M2/WMO inside the attenuation radius.

---

## 🧑 User

after closing the point light editor window, noggit crashes

### 🤖 Assistant

I’ll pull the latest crash log and walk the property-dialog close path again — the last parenting fix didn’t stop it.

<details><summary>36 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`
- Glob `*crash*`
- Grep `register_crash|crash_render_stage|Stack walker|crash dump` in `src/noggit`
- Grep `WA_DeleteOnClose|Qt::Window` in `src/noggit/ui/tools`
- Read `src/noggit/error_handling.cpp`
- Grep `setUnhandledExceptionFilter|StackWalker|MiniDump|crash` in `src/noggit`
- Glob `**/*.{dmp,mdmp,RPT}`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Grep `PropertyDialog|Qt::Window` in `src/noggit/ui`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/ui/LightObjectEditor.cpp`
- Grep `ColorWheel::~|~ColorWheel|class ColorWheel` in `src/external/qt-color-widgets`
- Read `src/noggit/MapView.cpp`
- Grep `beginAction|endAction|registerPointLightsChange` in `src/noggit`
- Read `src/external/qt-color-widgets/src/color_wheel.cpp`
- Grep `light_object_editor|LightObjectEditor` in `src`
- Grep `FramelessHelper|NativeWindow` in `src/external/framelesshelper`
- Read `src/noggit/ActionManager.cpp`
- Grep `closeEvent|WA_DeleteOnClose|Qt::Tool` in `src/noggit/ui/tools/SoundEmitterEditor`
- Glob `**/*SoundEmitter*Dialog*`
- Grep `SoundEmitterProperty|class widget` in `src/noggit`
- Read `src/noggit/ui/font/widget.hpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Read `src/noggit/ui/font/noggit.hpp`
- Read `src/external/framelesshelper/framelesshelper.cpp`
- Read `src/noggit/ui/widget.hpp`
- Grep `FramelessHelper|removeWindowFrame|installEventFilter` in `src/noggit/ui/windows`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Grep `pasteFromClipboard` in `src/noggit/ui/tools/PointLightEditor`
- Read `src/noggit/tools/PointLightTool.hpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- Read `src/noggit/tools/PointLightTool.cpp`
- Read `src/external/qt-color-widgets/src/color_wheel.cpp`
- Grep `MapView::~MapView|delete _tools|~MapView` in `src/noggit/MapView.cpp`
- Grep `PointLightTool|unique_ptr<Tool>|_tools` in `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`

</details>

The property window is being destroyed on close (`WA_DeleteOnClose`) while the GL view takes focus. Other Noggit editors keep a `Qt::Tool` window alive and only hide it — I’ll match that.

<details><summary>23 tool call(s)</summary>

- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.hpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- StrReplace `src/noggit/tools/PointLightTool.cpp`
- StrReplace `src/noggit/tools/PointLightTool.cpp`
- Grep `QTimer` in `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightEditor.cpp`
- Read `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Read `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- StrReplace `src/noggit/MapView.h`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/tools/PointLightEditor/PointLightPropertyDialog.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/3a7dcaee-ea3d-4898-aba9-1a4f966f5c0d.txt`

</details>

Closing the Point/Spot Light Editor should no longer crash Noggit. The window was being **destroyed** on close (`WA_DeleteOnClose`) while focus jumped back to the 3D view; tearing down that native window next to the OpenGL widget is what blew up.

It now matches the Light Object Editor: a `Qt::Tool` window that **hides** instead of deleting. Opening another light reuses the same window. Disk save of `_lgt.wdt` is deferred until after the window is hidden, so a modal warning cannot run in the middle of close.

Rebuild is at `build\bin\Release\noggit.exe`. Open a light, close the editor with X, and the map view should keep running.

---

## 🧑 User

the cubemaps arent being shown still

### 🤖 Assistant

I’ll trace a cookie from FileDataID through the atlas and shaders, and check the latest log for why cubemaps still aren’t shading.

<details><summary>40 tool call(s)</summary>

- Grep `cookie|cubemap|ShadowMask|FileDataID` in `build/bin/Release/noggit.log`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/light.hpp`
- Grep `cookie_file_data_id|MTEX|texture_index` in `src/noggit`
- Grep `cubemap|cube map|cookie` in `C:/Users/donal/Desktop/wowlib`
- Glob `**/*blp*`
- Grep `cubemap|cube_map|num_faces|BLP2|attr_3` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats`
- Read `src/noggit/TextureManager.h`
- Grep `struct BLPHeader|attr_3|mipmap` in `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/blp/blp.hpp`
- Read `C:/Users/donal/Desktop/wowlib/.claude/context/blp-notes.md`
- Read `C:/Users/donal/Desktop/wowlib/docs/content/python/blp.md`
- Read `src/noggit/TextureManager.cpp`
- Grep `PointLightsUniformBlock|cookie_layer|cookie_quat` in `src/opengl/types.hpp`
- Read `src/opengl/types.hpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `uniform\(\"tex|TEXTURE0|activeTexture` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/TextureManager.cpp`
- Grep `void blp_texture::loadFromBgraData` in `src/noggit/TextureManager.cpp`
- Read `src/noggit/TextureManager.cpp`
- WebSearch "wow light cookie cubemap BLP texture MTEX _lgt.wdt shadowmask dimensions"
- Grep `ubo_targets::POINT_LIGHTS|POINT_LIGHTS =` in `src/noggit`
- Read `src/opengl/types.hpp`
- Read `src/opengl/shader.cpp`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `GL_TEXTURE_CUBE_MAP_ARRAY|TEXTURE_CUBE_MAP_ARRAY` in `src/opengl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `kMaxGpuPointLights|kMaxShadedPointLights` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `bind_terrain_cut|terrain_cut` in `src/noggit/rendering`
- Grep `src_from_qrc|#include` in `src/opengl`
- Read `src/opengl/shader.hpp`
- Read `src/opengl/shader.cpp`
- Grep `point_light_cookie|terrain_fs|m2_fs|wmo_fs` in `resources/resources.qrc`
- Grep `ClientFile::ClientFile|openFile` in `src/external/blizzard-archive-library/src/ClientFile.cpp`
- Read `src/external/blizzard-archive-library/src/ClientFile.cpp`

</details>

Cubemap-array sampling is likely failing on this GL 4.1 path, so I’m switching cookies to a 2D texture array (already used elsewhere) and sampling RGB or alpha so gobo masks actually show.

<details><summary>23 tool call(s)</summary>

- StrReplace `src/noggit/rendering/LightCookieAtlas.hpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- Read `src/noggit/rendering/LightCookieAtlas.hpp`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.hpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.hpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/LightCookieAtlas.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/wmo_frag.glsl`
- StrReplace `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `samplerCubeArray` in `src`
- Read `src/noggit/rendering/LightCookieAtlas.cpp`
- Grep `^ Log <<` in `src/noggit`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Grep `m2_fs|point_light_cookies` in `src/noggit/ui/tools/PreviewRenderer`
- Shell `cmake --build build --target noggit --config Release`

</details>

Cubemap cookies were going through `samplerCubeArray`, which is unreliable on this GL 4.1 path — the atlas could be incomplete and the shader would sample white, so lighting looked unmasked.

Cookies now use a **2D texture array** (six slices per light), the same target the rest of Noggit already uses. The shader maps light→surface direction onto those faces. Masks in **RGB or alpha** both count (many gobos are white RGB with the pattern in alpha). Spot lights also pick up the cookie inside the cone.

Rebuild is at `build\bin\Release\noggit.exe`.

Assign a **real client FileDataID** on the light (not `0` or `1`). A successful load logs:

`Point-light cookie FileDataID … decoded WxH (…)`

If the editor preview is blank, that ID is missing from the client and shading cannot show it either.

---

## 🧑 User

let's enable the high res terrain holes and allow users to make/remove the holes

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

let's enable the high res terrain holes and allow users to make/remove the holes

### 🤖 Assistant

I'll look up how high-res terrain holes are stored in wowlib and how Noggit currently paints or clears holes.

<details><summary>67 tool call(s)</summary>

- Grep `high.?res.*hole|highres_hole|holesHighRes|hole_high|MCNK_FLAG.*HOLE` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats`
- Grep `high.?res.*hole|holesHighRes|highres_hole|holeHigh|doNotFixAlpha|holes` in `src`
- Grep `hole` in `docs`
- Grep `editing_mode::hole|HoleTool|setHole` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/chunks/header.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/map_chunk.hpp`
- Read `src/noggit/tools/HoleTool.cpp`
- Read `src/noggit/tools/HoleTool.hpp`
- Grep `high.?res|high_res_holes|8x8` in `.`
- Read `src/noggit/adt/AdtCommon.cpp`
- Read `src/noggit/adt/AdtCommon.hpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/ui/hole_tool.hpp`
- Glob `**/hole_tool*`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/ui/hole_tool.cpp`
- Grep `high_res_holes|CHUNKS_HOLES|_holes_high_res|ofsHeight` in `.`
- Grep `hole` in `TO_DO.md`
- Grep `holes|hole_mask|draw_hole` in `src/noggit`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/MapChunk.h`
- Grep `MINICHUNKSIZE|UNITSIZE` in `src/noggit`
- Grep `holes_lo|holes_hi|hole` in `src/noggit/rendering`
- Read `src/noggit/ui/Help.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/rendering/TileRender.cpp`
- Grep `registerChunkHoleChange|ChunkUpdateFlags::HOLES` in `src`
- Grep `high_res_holes|high-res hole|8x8 hole` in `docs`
- Read `src/noggit/rendering/glsl/terrain_vert.glsl`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/Action.hpp`
- Read `src/noggit/World.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Read `src/noggit/MapHeaders.h`
- Grep `#define MINICHUNKSIZE|#define UNITSIZE|#define CHUNKSIZE` in `src`
- Grep `HOLESIZE|getHoleMask` in `src`
- Read `src/noggit/scripting/script_chunk.cpp`
- Read `src/noggit/scripting/script_vert.cpp`
- Read `src/noggit/Action.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `HOLESIZE` in `src/noggit/rendering`
- Read `src/noggit/map_horizon.cpp`
- Grep `ofsHeight\s*=` in `src`
- Grep `void MapChunk::save|save_obj|save_tex|high_res_holes\s*=` in `src/noggit`
- Read `src/noggit/MapChunk.cpp`
- Grep `getShortestDist` in `src/noggit`
- Read `src/noggit/Action.hpp`
- Read `src/noggit/scripting/script_standard_brush.cpp`
- Read `src/noggit/rendering/TileRender.cpp`
- Read `src/noggit/ui/tools/NodeEditor/Nodes/World/Holes/SetHole.cpp`
- Read `src/noggit/Action.cpp`
- Grep `MapChunk.cpp` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/ui/Help.cpp`
- Grep `cache\.holes|chunk_cache\.holes|_chunk_holes_` in `src`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- Grep `draw_hole_lines|HOLESIZE` in `src/noggit/rendering/glsl`
- Read `src/noggit/MapChunk.h`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/map_chunk.hpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Read `src/noggit/MapChunk.h`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`

</details>

Rendering already understands the 8×8 mask; save currently strips it and the hole tool still paints 4×4. I’ll persist high-res holes, paint at unit size, and keep undo/clipboard in sync.

<details><summary>44 tool call(s)</summary>

- StrReplace `src/noggit/adt/AdtCommon.hpp`
- StrReplace `src/noggit/adt/AdtCommon.cpp`
- StrReplace `src/noggit/adt/AdtCommon.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.h`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/Action.hpp`
- StrReplace `src/noggit/Action.hpp`
- Read `src/noggit/Action.hpp`
- StrReplace `src/noggit/Action.hpp`
- StrReplace `src/noggit/Action.cpp`
- StrReplace `src/noggit/Action.cpp`
- StrReplace `src/noggit/Action.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.hpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- Read `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- StrReplace `src/noggit/ui/tools/ChunkManipulator/ChunkClipboard.cpp`
- StrReplace `src/noggit/ui/hole_tool.cpp`
- StrReplace `src/noggit/ui/Help.cpp`
- StrReplace `src/noggit/rendering/glsl/terrain_frag.glsl`
- Read `src/noggit/Action.hpp`
- Grep `terrain_frag.glsl` in `resources`
- Grep `cache\.holes|ChunkHolesState` in `src/noggit`
- Read `src/noggit/MapChunk.cpp`
- Read `src/noggit/MapChunk.cpp`
- Grep `shaders are loaded|addShaderFromSourceFile|terrain_fs` in `src/noggit/opengl`
- Read `src/noggit/MapChunk.cpp`
- StrReplace `src/noggit/MapChunk.h`
- Read `src/noggit/MapChunk.cpp`
- Glob `CMakeCache.txt`
- Shell `cmake --build build --target noggit --config Release`

</details>

The save path was assigning a non-copyable header pointer. I’ll stamp the hole mask through a fresh lookup instead.

<details><summary>5 tool call(s)</summary>

- StrReplace `src/noggit/MapChunk.cpp`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/961964.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/961964.txt`
- Shell `cmake --build build --target noggit --config Release`
- Grep `error C|noggit.vcxproj ->|Build succeeded|Build FAILED` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/2b813c7f-e046-4b0a-8b5c-d6665b9e3f5e.txt`

</details>

High-res (8×8 unit) terrain holes are enabled for painting, clearing, and saving.

The hole tool already existed, but it only edited the classic 4×4 mask, and save always cleared the MoP+ `high_res_holes` flag. The viewport could show 8×8 holes from loaded maps, then painting and saving would flatten or drop them.

**What you can do now**
- **Hole Cutter** (hotkey `4`): **Ctrl+LMB** adds holes, **Shift+LMB** clears them, one terrain unit at a time.
- **Alt** with those chords fills or clears the whole chunk.
- **T** / **Alt+T** still clear or hole the entire ADT.
- The green hole grid is now the 8×8 unit grid.

**On save**
Chunks are written the way wowlib describes: `high_res_holes` set, 64-bit mask in `ofsHeight`/`ofsNormal`, MCVT/MCNR found by scanning. Classic 4×4 maps are expanded to 8×8 the first time you paint or save. Undo and chunk copy/paste keep the full mask.

---

## 🧑 User

there is something m2 wise that isnt rendering properly

### 🤖 Assistant

Those white vertical sheets look like fog M2s losing billboarding or vertex transform. I’ll compare the current M2 shaders and model renderer with how those doodads are supposed to be drawn.

<details><summary>69 tool call(s)</summary>

- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/assets/c__Users_donal_AppData_Roaming_Cursor_User_workspaceStorage_ce0a2efbbaf0165edb6e437f32d164c4_images_image-b5cffb6a-b989-427b-ae8b-a7a5aadbce2c.jpg`
- Grep `billboard|cylindrical|spherical|bone_flags|M2_BONE` in `src/noggit`
- Grep `billboard|cylindrical|spherical` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/bone.hpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.h`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `updateBonesForPlacement|animGeometry|calcBones` in `src/noggit`
- Grep `billboard|fog|m2_vert|fixCoordSystem` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/37e7c4d2-38b0-4735-aace-dcc449b0c426`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `void ModelRender::draw|animate\s*=` in `src/noggit/rendering`
- Grep `geoset_index|flags2|batch_flags|0x2u` in `src/noggit/m2`
- Grep `drape_to_terrain|skin_projected|terrain_uv_mask|world_for_terrain_projection` in `src/noggit`
- Read `src/noggit/ModelHeaders.h`
- Grep `\.draw\(|animate` in `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `appendDrapedInstance|drape` in `src/noggit/rendering`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/record/batch.hpp`
- Grep `flags2|skin_section|geoset_index|projected` in `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/records.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.hpp`
- Grep `struct ModelBoneDef|flags` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `Bone::Bone|memcpy.*flags|flags =` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Shell `git log -20 --oneline -- src/noggit/Model.cpp src/noggit/rendering/ModelRender.cpp src/noggit/rendering/glsl/m2_vert.glsl src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `m2_dump_matches|NOGGIT_M2_DUMP|M2_DUMP` in `src/noggit`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/Model.cpp`
- Grep `renderer\(\)->draw|animate true|draw\(model_view` in `src/noggit/rendering/WorldRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/track.hpp`
- Grep `bone|Billboard|flags` in `src/noggit/m2`
- Read `src/noggit/m2/M2Loader.hpp`
- Grep `nBones|ofsBones|CompBone|bone_name` in `src/noggit/m2/M2Loader.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Model.cpp`
- Grep `draw_model_animations|drawModelAnimations` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `fixCoordSystem` in `src/noggit/Model.cpp`
- Read `src/noggit/ModelHeaders.h`
- Shell `git diff HEAD -- src/noggit/Model.cpp src/noggit/Model.h src/noggit/rendering/ModelRender.cpp src/noggit/rendering/glsl/m2_frag.glsl src/noggit/rendering/glsl/m2_vert.glsl`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `^diff --git|billboard|cookie|skin_projected|geoset_index|flags2` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/aa958167-7a27-4d67-9939-87208a2c3155.txt`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/aa958167-7a27-4d67-9939-87208a2c3155.txt`
- Grep `billboard|m2_billboard` in `docs`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/track.hpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Grep `load_skeleton|ofsBones|nBones|initAnimated|isAnimated` in `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/m2/M2Loader.cpp`
- Read `src/noggit/Model.cpp`
- Grep `nBones|ofsBones|SKB1` in `src/noggit/m2`
- Read `src/noggit/m2/M2Loader.cpp`

</details>

Shadowlands fog M2s keep billboard bones in the `.skel`, but detection still only looks at the MD20 header—so those bones stay in camera space and stretch into vertical sheets. I’ll detect billboard bones after the skeleton loads and keep them updated even when animation playback is off.

<details><summary>14 tool call(s)</summary>

- Read `src/noggit/Model.h`
- Read `src/noggit/Model.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- StrReplace `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit.vcxproj ->|error C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/1e8e3d0d-f523-4d14-a2e9-baa9021f4019.txt`

</details>

Those white pillars are `shr_fog_nasty_white.m2` (and similar fog cards). They were not facing the camera.

Shadowlands doodads keep their skeleton in a `.skel` file. Billboard flags (`0x8` / cylindrical lock bits) live on those bones, but Noggit only looked at the MD20 header, which has no bones once SKID is engaged. The GPU then treated a camera-space matrix as a model-space one, which stretches the cards into tall sheets.

**What changed**
- After `.skel` bones load, billboard bones are detected and each placement gets its own aimed matrix (`view * instance`).
- Fog/smoke batches that are unlit and two-sided are no longer treated as projected decals to drape on terrain.
- Cards still face the camera when F11 animations are off.

Reload the map (or restart Noggit) so the fog models pick up the new bone path. They should look like soft volumes facing you instead of vertical planes.
