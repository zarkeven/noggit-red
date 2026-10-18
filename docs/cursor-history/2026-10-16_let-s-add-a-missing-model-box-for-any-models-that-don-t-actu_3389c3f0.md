# let's add a missing model box for any models that don't actually exist in the cl…

- Cursor conversation `3389c3f0-feb0-43af-96be-7ede7dc13c3f`
- Last activity: 2026-10-16 11:41

---

## 🧑 User

let's add a missing model box for any models that don't actually exist in the client.

### 🤖 Assistant

I'll look at how missing models are handled today and whether a placeholder box already exists for similar assets.

<details><summary>56 tool call(s)</summary>

- Grep `missing.?model|placeholder.*box|error.?model|cube.*missing` in `.`
- Grep `model.*not found|failed to load.*m2|MissingM2|unknown model` in `.`
- Grep `failed_to_load|loadFailed|is_hidden|hidden_models|defective` in `src/noggit`
- Grep `missing.?box|error.?box|placeholder` in `.`
- Grep `exists\(|fileExists|does not exist` in `src/noggit`
- Grep `missing model` in `TO_DO.md`
- Grep `drawBox|draw_box|cube.*geom|selection.?box` in `src/noggit`
- Read `src/noggit/Model.h`
- Read `src/noggit/AsyncObject.h`
- Grep `finished_loading|failed|error_loading|_finished|_failed` in `src/noggit`
- Grep `draw_models_with_box|_draw_models_with_box` in `src/noggit`
- Read `src/noggit/ModelInstance.cpp`
- Grep `error_on_loading|loading_failed|FakeGeometry` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Grep `use_fake_geometry|_fake_geometry|particles_only` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `finishLoading` in `src/noggit`
- Grep `LogMissingAsset` in `.`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `models_to_draw` in `src/noggit`
- Grep `class WireBox|namespace Primitives` in `src/noggit`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/Primitives.hpp`
- Read `src/noggit/ModelInstance.cpp`
- Grep `loading_failed\(\)` in `src/noggit`
- Read `src/noggit/AsyncLoader.cpp`
- Read `src/noggit/Model.h`
- Read `src/noggit/World.cpp`
- Read `src/noggit/World.cpp`
- Grep `finishedLoading` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `missing.?wmo|wmo.*box` in `.`
- Read `src/noggit/AsyncObject.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Grep `bounding_box_min\s*=` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `missing_model|error.?cube|placeholder.?m2|1\.0f.*1\.0f.*1\.0f` in `.`
- Grep `intersect \(` in `src/noggit`
- Grep `_box_vertices|uploadBox|box_vbo` in `src/noggit`
- Read `src/noggit/ModelManager.cpp`
- Read `src/noggit/ModelInstance.h`
- Grep `error_on_loading` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `void ModelRender::upload|_box_indices|_uploaded` in `src/noggit`
- Read `src/noggit/World.cpp`
- Grep `transform_model_box_coords` in `.`
- Read `src/noggit/ui/tools/PreviewRenderer/PreviewRenderer.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/Misc.cpp`
- Grep `loading_failed` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

#### ❓ Asked: 
- Should the missing-model box apply only to M2 doodads that failed to load, or also to missing WMOs? _(options: M2s only (doodads that don't exist in the client), Both missing M2s and missing WMOs)_

<details><summary>14 tool call(s)</summary>

- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `draw.*box|WireBox|extents` in `src/noggit`
- Read `src/noggit/WMO.h`
- Grep `extents|bounding` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `struct ENTRY_MDDF|struct ENTRY_MODF` in `src/noggit`
- Read `src/noggit/WMOInstance.cpp`
- Grep `extents\[0\]` in `src/noggit`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/WMO.h`
- Grep `extents\[0\]` in `src/noggit`
- Read `src/noggit/SceneObject.hpp`

</details>

Missing M2s and WMOs currently finish as failed assets and then get skipped for draw, pick, and extents. We'll add an always-visible magenta placeholder box and make those instances selectable.

#### 📋 Plan: Missing model boxes

Show a magenta placeholder box for M2s and WMOs whose client files failed to load, and make those instances pickable instead of silently vanishing.

# Missing-asset placeholder boxes

Failed M2/WMO loads already set `loading_failed()` via [`AsyncObject::error_on_loading()`](src/noggit/AsyncObject.cpp) (and [`WMO::finishLoading()`](src/noggit/WMO.cpp) for empty files). After that, draw, pick, and extents all treat them as gone:

- [`ModelRender::draw`](src/noggit/rendering/ModelRender.cpp) returns immediately
- [`ModelInstance::intersect`](src/noggit/ModelInstance.cpp) / [`WMOInstance::intersect`](src/noggit/WMOInstance.cpp) return immediately
- extents collapse to a point at `pos`

Particle-only M2s already have the pattern we want: [`FakeGeometry`](src/noggit/Model.cpp) plus a red wire box queued into `model_boxes_to_draw`. Missing assets will reuse that path with a distinct **magenta** color, always on (not gated by “Models with box” or object mode).

```mermaid
flowchart LR
  load[Async load M2 or WMO]
  fail[error_on_loading]
  placeholder[Install default AABB plus FakeGeometry for M2]
  collect[collectVisibleObjects]
  box[Draw magenta wire box]
  pick[Ray and marquee hit the box]
  load --> fail --> placeholder --> collect
  collect --> box
  collect --> pick
```

## Placeholder data

Make `error_on_loading()` virtual. Override on `Model` and `WMO` so AsyncLoader (which only has `AsyncObject*`) still installs CPU-side bounds. No GL work on the loader thread.

- **M2** (`Model::setup_missing_placeholder()`): set header-style bounds to a 2-yard cube `[-1,-1,-1]..[1,1,1]`, matching radius, then `_fake_geometry.emplace(this)` so picking uses the existing fake-mesh path. [`Model::clear_cpu_state()`](src/noggit/Model.cpp) already resets `_fake_geometry` on reload.
- **WMO**: set local `extents` to a larger default cube (about 10 yards) so newly placed missing WMOs are visible. In [`WMOInstance::recalcExtents()`](src/noggit/WMOInstance.cpp), **keep MODF world extents** when they form a real box; only fall back to transforming the local placeholder. Stop collapsing failed WMOs to a point.

## Draw

- **M2** in the instanced [`ModelRender::draw`](src/noggit/rendering/ModelRender.cpp): on `loading_failed()`, `upload()` so the box VBO exists (empty mesh is fine), write instance transforms into `_transform_buffer`, always `emplace` into `model_boxes_to_draw`, then return (no mesh/particles).
- In [`WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp) (and [`PreviewRenderer.cpp`](src/noggit/ui/tools/PreviewRenderer/PreviewRenderer.cpp)) box color: **magenta** if `loading_failed()`, else existing hidden-blue / fake-red / grey.
- **WMO** in [`WMOInstance::draw`](src/noggit/WMOInstance.cpp): on `loading_failed()`, draw a magenta [`WireBox`](src/noggit/rendering/Primitives.hpp) from world extents instead of returning.

Minimap and shadow passes stay skipped.

## Selection

- [`Model::intersect`](src/noggit/Model.cpp) / [`ModelInstance::intersect`](src/noggit/ModelInstance.cpp): if failed, hit `_fake_geometry` / placeholder AABB instead of returning empty.
- [`WMOInstance::intersect`](src/noggit/WMOInstance.cpp): if failed, a ray hit on world extents counts as selecting the instance.
- [`World::select_objects_in_area`](src/noggit/World.cpp) and `intersect_model_at_transform`: stop skipping `loading_failed()` so marquee and occlusion rays see the placeholders.

## Files

- [`src/noggit/AsyncObject.h`](src/noggit/AsyncObject.h) / `.cpp` — virtual `error_on_loading()`
- [`src/noggit/Model.h`](src/noggit/Model.h) / [`Model.cpp`](src/noggit/Model.cpp)
- [`src/noggit/WMO.h`](src/noggit/WMO.h) / [`WMO.cpp`](src/noggit/WMO.cpp)
- [`src/noggit/ModelInstance.cpp`](src/noggit/ModelInstance.cpp), [`WMOInstance.cpp`](src/noggit/WMOInstance.cpp)
- [`src/noggit/rendering/ModelRender.cpp`](src/noggit/rendering/ModelRender.cpp), [`WorldRender.cpp`](src/noggit/rendering/WorldRender.cpp)
- [`src/noggit/World.cpp`](src/noggit/World.cpp), [`PreviewRenderer.cpp`](src/noggit/ui/tools/PreviewRenderer/PreviewRenderer.cpp)


---

## 🧑 User

Missing-asset placeholder boxes

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with placeholder setup: virtual `error_on_loading` and default AABBs on failed M2s and WMOs.

<details><summary>20 tool call(s)</summary>

- Read `src/noggit/AsyncObject.h`
- Read `src/noggit/Model.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/ModelInstance.cpp`
- Read `src/noggit/WMO.cpp`
- CallDynamicTool {"namespace": "cursor", "toolName": "TodoWrite", "arguments": {"merge": true, "todos": [{"id": "placeholder-setup", "content": "Virtual error_on_loading; Model/…
- Read `src/math/bounding_box.cpp`
- Grep `WMO::WMO` in `src/noggit`
- Read `src/noggit/World.cpp`
- Read `src/noggit/ui/tools/PreviewRenderer/PreviewRenderer.cpp`
- Grep `shadow_depth_pass` in `src/noggit`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/ModelInstance.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `intersect_bounds` in `src`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/SceneObject.cpp`
- Read `src/noggit/math/ray.hpp`
- Grep `getBoundingBox` in `src/noggit`

</details>

Implementing placeholder setup, then wiring draw and picking.

<details><summary>18 tool call(s)</summary>

- StrReplace `src/noggit/AsyncObject.h`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/Model.h`
- StrReplace `src/noggit/WMO.h`
- Read `src/noggit/WMO.h`
- Read `src/noggit/Model.cpp`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/Model.cpp`
- StrReplace `src/noggit/WMO.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/Misc.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/ModelInstance.cpp`
- StrReplace `src/noggit/ModelInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/ModelInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/Model.cpp`

</details>
