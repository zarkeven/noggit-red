# let's start optimizing the code. In a major city, I want at least 30 FPS, and ri…

- Cursor conversation `fc20391b-b16c-4f9b-882c-31a84ba5ce80`
- Last activity: 2026-08-20 19:18

---

## 🧑 User

let's start optimizing the code. In a major city, I want at least 30 FPS, and right now I am only getting 7 FPS

### 🤖 Assistant

I'll start by getting a picture of the rendering architecture and where the per-frame cost likely goes before proposing anything.

<details><summary>3 tool call(s)</summary>

- Subagent (explore): Map world render frame path — Explore the repo at C:\Users\donal\Desktop\noggit-red-upstream (a fork of Noggit Red, a World of Warcraft map editor written in C++/Qt/OpenGL). Goal: map out the per-frame rendering hot path in detail so we can optimize FPS in dense scenes (major cities with many M2 and WMO models). Be "very thoroug…
- Subagent (explore): Audit shaders and GPU cost — Explore the repo at C:\Users\donal\Desktop\noggit-red-upstream (a fork of Noggit Red, a WoW map editor in C++/Qt/OpenGL). Goal: assess GPU-side cost of the renderer, since we need to raise FPS from ~7 to 30+ in dense city scenes. Be "very thorough". Focus on: 1. All shaders in `src/noggit/rendering/…
- Subagent (explore): Find perf settings and profiling — Explore the repo at C:\Users\donal\Desktop\noggit-red-upstream (a fork of Noggit Red, a WoW map editor in C++/Qt/OpenGL). Goal: find existing performance infrastructure, settings, and diagnostics so we can measure before optimizing. Be "medium" thoroughness. Find and report: 1. Any existing FPS coun…

</details>

Good intel. Let me verify a couple of high-leverage details myself before proposing anything, starting with the OpenGL error-check wrapper, since that one can dominate everything else.

I've gathered enough information to move forward, but I should verify a couple of critical details and check in with the user on what matters most. I'm noticing that frustum culling is disabled in the WMO rendering code, which could be a significant performance issue for cities, and the OpenGL error checking is running on every call by default, which adds overhead.

Before I propose a concrete optimization plan, I need to understand whether they're hitting CPU or GPU bottlenecks, since that changes the priority of fixes. Let me start by verifying the OpenGL error checking implementation and then ask them about their current performance profile.

<details><summary>2 tool call(s)</summary>

- Read `src/opengl/context.hpp`
- Read `CMakeLists.txt`

</details>

`NOGGIT_OPENGL_ERROR_CHECK` is ON by default. Let me see what that actually costs per GL call.

I see that `NOGGIT_OPENGL_ERROR_CHECK` is enabled by default, so the error checking wrapper is active. Now I need to look at `context.inl` to understand what it actually does.

<details><summary>2 tool call(s)</summary>

- Read `src/opengl/context.inl`
- Read `src/noggit/rendering/WMORender.cpp`

</details>

I'm checking the destructor for `verify_context_and_check_for_gl_errors` to see if it properly calls `glGetError` in a loop, and I need to look at more of the context.inl file around that range. I also want to verify whether `NOGGIT_OPENGL_ERROR_CHECK` is actually enabled in the build cache configuration.

<details><summary>2 tool call(s)</summary>

- Read `src/opengl/context.inl`
- Grep `NOGGIT_OPENGL_ERROR_CHECK|ADDITIONAL_OPTIMIZATION_FLAGS|NOGGIT_ENABLE_TRACY|CMAKE_CXX_FLAGS_RELEASE|…` in `build/CMakeCache.txt`

</details>

That confirms the biggest suspect: every GL call drains `glGetError()` twice. Let me check whether the actual build has that enabled, and verify a couple more claims.

The CMakeCache.txt search came up empty—the file might not exist or the build directory is gitignored, so I'll use the shell tool to check directly. This reveals something significant: every single OpenGL call in the renderer goes through the same sequence of checks—validating the current context, calling a virtual method to verify it's valid, and then querying the current context again.

But the real performance killer is the error checking: each call wraps itself with `glGetError()` loops both before and after execution. `glGetError()` forces a GPU pipeline flush on many drivers, creating a synchronization point that stalls the CPU waiting for the GPU. With potentially 50,000 to 500,000 GL calls per frame in a city scene (thousands of draw calls, texture binds, and uniform uploads), that's 100,000 to 1,000,000 error checks per frame—each one a driver round-trip. Combined with the `std::function` construction for the error info callback (which might allocate on the heap depending on what's captured), this overhead alone could easily tank performance down to 7 FPS.

I need to verify whether the three-argument version with lambda captures is actually being used in hot paths, check the build cache state, and also look into whether the M2 texture bind cache is disabled and if the `_rendered_last_frame` logic is broken.

<details><summary>2 tool call(s)</summary>

- Shell `if (Test-Path build\CMakeCache.txt) { Select-String -Path build\CMakeCache.txt -Pattern 'NOGGIT_OPENGL_ERROR_CHECK|ADDITIONAL_OPTIMIZATION|TRACY|CMAKE_CXX_FLAGS_RELEASE|CMAKE_GENERATOR:|VALIDATE_OPENG…`
- Shell `Write-Output "=== count of gl error-check guard sites in context.inl ==="; (Select-String -Path src\opengl\context.inl -Pattern 'NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS').Count; Write-Output "=== count …`

</details>

Confirmed: the shipping build has `NOGGIT_OPENGL_ERROR_CHECK=ON`. Let me check how the hottest GL wrappers resolve function pointers, plus verify two more claims.

The OpenGL error checking is enabled in the build, and all 109 wrapper functions are calling `glGetError()` twice to drain the error queue—this is likely the main performance bottleneck. Though `glGetError()` isn't always a full pipeline sync on modern drivers, it still causes a driver round trip and can flush the command buffer on some implementations, which becomes expensive in a call-heavy scenario.

Beyond that, there's overhead from `QOpenGLContext::currentContext()` doing a TLS lookup, the `_current_context->functions()` call happening on every GL invocation, and `std::function` construction. I need to check whether the hot functions like `drawElementsInstanced` and the uniform/texture binding calls are using the cached `_4_1_core_func` pointer or the more expensive `versionFunctions<>()` path. I should also verify the M2 texture bind caching comment and investigate that `_rendered_last_frame` bug before asking the user some targeted questions about priorities.

<details><summary>2 tool call(s)</summary>

- Grep `versionFunctions|_4_1_core_func|_current_context->functions\(\)` in `src/opengl/context.inl`
- Grep `drawElementsInstanced|::uniform1i|::bindTexture|::activeTexture|::uniformMatrix4fv` in `src/opengl/context.inl`

</details>

I'm spotting a critical bug where the `uniform1iv` error check isn't properly guarded by the ifdef, so it runs regardless of the define setting. I've got a solid understanding of the issues now and just need to quickly verify a couple more details about the M2 texture bind cache and the `_rendered_last_frame` logic before I can ask the user the key questions.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`

</details>

I have enough to identify the top suspects. Two quick questions will determine whether the plan leans CPU-side or GPU-side.

Here's what I found so far, which frames the questions:

- **Every single OpenGL call** in the app is wrapped in a debug validator that drains `glGetError()` **twice** (once on entry, once on exit), plus a `QOpenGLContext::currentContext()` check. Your `build/CMakeCache.txt` has `NOGGIT_OPENGL_ERROR_CHECK:BOOL=ON`, so this is live in your Release build. With tens of thousands of GL calls per frame in a city, this alone can be a multiple-x cost.
- **WMO group frustum culling is commented out** in `src/noggit/rendering/WMORender.cpp:79-85`, so every visible building draws all of its groups and batches with no per-group rejection.
- Your Release build is `/O2 /Ob2 /DNDEBUG` with no whole-program optimization and no LTO (`ADDITIONAL_OPTIMIZATION_FLAGS:BOOL=OFF`).

I'm seeing a logic bug in the temporal caching mechanism: `_rendered_last_frame` gets set to false early on, and the only path that sets it to true immediately continues to the next iteration, so by the time we reach the conditional check later, it's always false. This means the fast-path optimization never actually executes.

Now I need to figure out the right questions to ask about their performance bottleneck. The GL error-checking issue is so significant that I'd recommend tackling that first regardless—it's a one-line CMake change with no visual impact and could yield a 2-5x improvement on its own. But I also need to understand whether they're CPU or GPU bound, what GPU they're using, and whether they're willing to trade visual quality for performance or if everything needs to stay visually identical. including LOD/quality tradeoffs.

Let me ask 2 questions:
Q1: GPU model (to know if we're GPU or CPU bound) — actually better to just ask them to run a quick test. Hmm, but I could ask them "which of these do you already have enabled" — that determines shader cost.

Let me ask:
Q1: What GPU / what does the status bar say about rendered tiles/objects? Too open-ended for multiple choice.

Better multiple choice questions:
Q1: "Visual fidelity constraint" — must stay pixel-identical / OK to add quality presets that user can opt into / OK to reduce quality by default for speed.
Q2: "Which fork features do you actually need on in the city test?" (volumetric fog, realtime shadows, point lights, modern fog) — this tells me whether shader cost is in play.

Let me ask those two. Actually, let me make Q1 about scope/approach and Q2 about which features are on.

Actually there's a third useful one: their GPU tier. Let me combine — ask 2 critical questions as instructed.

Let me ask:
1. Which of the heavy fork features are ON in the ~7 FPS city test — volumetric fog, modern fog, point lights, realtime shadows, or none/unsure — this tells me where the cost is coming from.
2. GPU tier, since that determines whether I should focus on CPU or GPU optimization.

The fidelity tolerance question can wait; I'll structure the plan to try the lossless approach first. Rather than over-asking, I should focus on the single most valuable piece of information: whether this is CPU-bound or GPU-bound.

I'll ask about the GPU and which render features are enabled in the test scene.

#### ❓ Asked: Scoping the performance work
- In the city scene where you get ~7 FPS, which of these fork-added features are turned ON? (This tells me how much of the cost is per-pixel shader work vs. draw-call overhead.) _(options: Volumetric fog (View -> Draw volumetric fog) - ON by default, Fog / modern atmospheric fog (F12) - auto-ON with modern features, Point/Spot lights (toolbar) - off by default, Realtime shadows M2/WMO - off by default, Not sure / just default settings)_
- Roughly what GPU are you testing on? This decides whether I prioritize CPU draw-call overhead or fragment shader cost. _(options: Modern dedicated GPU (RTX 30/40/50, RX 6000/7000 or newer), Older dedicated GPU (GTX 900/10-series, RX 500-series era), Integrated graphics (Intel Iris/UHD, AMD Radeon Graphics), Laptop with switchable graphics - not sure which one Noggit is using)_

Modern dGPU at 7 FPS in a WoW-era city means you're almost certainly CPU-bound, not GPU-bound. Let me verify the per-draw CPU overhead in the uniform-setting path, which is the other half of the story.

With a modern dedicated GPU only hitting 7 FPS in a WoW city despite volumetric fog and point lights enabled, this points to a CPU bottleneck from draw call overhead rather than GPU limitations—a modern RTX card should handle that geometry without breaking a sweat.

The shader costs themselves (8-loop volumetric fog plus modern fog plus 16-light loop per fragment) would only add a few milliseconds at 1080p on modern hardware, nowhere near the 140ms frame time we're seeing, so this confirms the CPU is the culprit.

I need to dig into the specifics: how many GL calls are happening per WMO batch, what the uniform count looks like per pass, and most critically whether the `uniform()` helper is doing string-based lookups for every call—that would be a massive CPU drain if it's hashing strings and doing map lookups repeatedly.

<details><summary>2 tool call(s)</summary>

- Grep `uniform_location|getUniformLocation|void use_program::uniform` in `src/opengl/shader.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`

</details>

One more check: the WMO group culling was commented out, and `TO_DO.md` mentions it was buggy. Let me see what the culling function actually does before I plan to re-enable it.

I'm seeing that `uniform_location` uses a robin_map with string keys, so every uniform call creates a string from the literal and hashes it for lookup — even short names like "tex_index_0" that fit in small string optimization still go through this overhead.

Now I'm stepping back to think about the bigger picture. The diagnosis is clear: a modern GPU hitting 7 FPS means the CPU is bottlenecked on GL call overhead. Looking at a city like Stormwind, I'm estimating roughly 20,000 batches visible, each triggering 5 GL calls (texture binding, active texture, draw), which balloons to 100,000 GL calls per frame. With the glGetError wrapper on each one, that's 200,000 error checks — and even at half a microsecond per check, that's 100 milliseconds right there, which perfectly explains the 7 FPS ceiling.

So the fix is straightforward: disable the per-call GL error checking. I need to rebuild with a compile flag turned off, but there's a bug where `uniform1iv` in the context code isn't respecting that flag, so I'll need to patch those unguarded sites first. Ideally I'd make this runtime-toggleable or debug-only rather than a hard compile flag.

For the WMO culling, I should uncomment the code that was disabled, but the notes warn it has bugs where parts of large models disappear, so I need to actually fix the visibility logic in `WMOGroup::is_visible` rather than just re-enabling it blindly.

For Phase 3, the key optimizations are caching texture bind state per slot, sorting draw calls by texture to reduce state changes, and caching uniform locations as members instead of doing string lookups in the hot rendering loop.

Phase 4 mirrors this for the M2 model path — re-enable the texture bind cache that's currently commented out. Phase 5 involves compiler flags like `/GL` and `/LTCG` for link-time code generation, though I should note that `/Zi` debug info doesn't actually hurt runtime performance. Phase 6 is about shader compilation...

Actually, before finalizing the plan, I need to check the `WMOGroup::is_visible` function to see if re-enabling it is safe or if there's a culling bug to fix first.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/WMO.cpp`
- Grep `_rendered_last_frame|frame ==|instance->frame` in `src/noggit/rendering/WorldRender.cpp`

</details>

I have a clear diagnosis. Here's the plan.

The visibility check in `WMOGroup::is_visible` looks solid—it transforms the bounding box corners into world space and runs a frustum intersection test. The parts disappearing issue mentioned in the TO_DO was probably caused by unreliable `BoundingBoxMin/Max` values in some WMOs or a frustum test edge case, so I should re-enable it with a conservative safeguard that only skips rendering when the group's bounding box is definitively outside the view.

The 8 matrix-vector transforms per group per frame are negligible—even across 2000 groups, it's trivial CPU overhead compared to the draw calls it prevents. Now I'm laying out the optimization plan: start by disabling per-GL-call error checking (the biggest expected win with zero visual impact), then audit the ~109 error-check sites in context.inl to ensure they're all properly guarded, especially the unprotected `uniform1iv` call at line 918. Re-enable WMO frustum culling for the biggest win in cities, then cut redundant GL state calls by caching texture binds across draw calls and WMO instances. Re-enable M2 texture bind caching, cache uniform locations as integers to avoid string hashing in hot loops, enable whole program optimization in build flags, and finally profile shader cost if CPU work doesn't solve it—focusing on the point light loop and VFOG early exits.

Now I'm sketching out a concrete action plan with a diagram showing where the GL call amplification happens, then laying out specific todos: capture baseline FPS and object counts in the city, disable per-call glGetError validation at unguarded sites, and re-enable WMO group culling.

The remaining optimizations are deduplicating texture binds and state in the WMO batch loop, re-enabling the M2 texture bind cache, caching uniform locations in hot loops, enabling whole-program optimization in the build flags, and conditionally reducing per-pixel shader loops. That gives me eight concrete steps to work through.

#### 📋 Plan: City FPS Optimization

You are CPU-bound on OpenGL call overhead, not GPU-bound. Every GL call currently drains `glGetError()` twice, and WMO group frustum culling is commented out, so cities issue an enormous number of validated draw calls. The plan removes that overhead first, then cuts the call count itself.

# City FPS Optimization: 7 to 30+ FPS

## Diagnosis

A modern dedicated GPU running a WoW-era city at 7 FPS (143 ms/frame) is not a shading problem. Volumetric fog, modern fog, and 16 point lights cost you a few milliseconds at most on that hardware. The frame time is going into CPU-side driver overhead, and there are two compounding causes.

**Cause 1: every OpenGL call is wrapped in a debug validator.**

`NOGGIT_OPENGL_ERROR_CHECK` defaults to `ON` in [CMakeLists.txt](CMakeLists.txt) line 205, and your `build/CMakeCache.txt` confirms `NOGGIT_OPENGL_ERROR_CHECK:BOOL=ON`. Every one of the ~109 wrapped entry points in [src/opengl/context.inl](src/opengl/context.inl) constructs a `verify_context_and_check_for_gl_errors` guard that:

```cpp
// on entry (context.inl:100-118)
if (!_current_context) throw ...;
if (!_current_context->isValid()) throw ...;         // virtual call
if (QOpenGLContext::currentContext() != _current_context) throw ...;  // TLS lookup
while (glGetError()) {}                              // drain
// on destruction (context.inl:151-195)
while (GLenum error = glGetError()) { ... }          // drain again
```

`glGetError()` forces a driver round-trip and on many drivers flushes the pending command buffer. Doing it twice around *every* `bindTexture`, `activeTexture`, `uniform*`, and `drawElements` is the single largest cost in the frame.

**Cause 2: WMO group frustum culling is disabled, which multiplies the call count.**

```79:85:src/noggit/rendering/WMORender.cpp
    /*
    if (!group.is_visible(transform_matrix, frustum, cull_distance, camera, display))
    {
      continue;
    }

     */
```

So every visible building draws all of its groups, including ones behind you. Each batch inside a group then issues its own state changes and draw call:

```465:474:src/noggit/rendering/WMOGroupRender.cpp
    for(std::size_t i = 0; i < draw_call.samplers.size(); ++i)
    {
      if (draw_call.samplers[i] < 0) break;
      gl.activeTexture(static_cast<GLenum>(GL_TEXTURE0 + 1 + i));
      gl.bindTexture(GL_TEXTURE_2D_ARRAY, draw_call.samplers[i]);
    }
    gl.drawElements (GL_TRIANGLES, draw_call.index_count, ...);
```

The two causes multiply: uncounted draw calls, each carrying two driver round-trips.

```mermaid
flowchart TD
  cityScene["City scene"] --> wmoInstances["Visible WMO instances"]
  wmoInstances -->|"no group cull"| allGroups["ALL groups drawn"]
  allGroups --> batches["batches per group"]
  batches --> glCalls["~5 GL calls per batch"]
  glCalls -->|"x2 glGetError each"| driver["Driver round-trips dominate frame"]
```

## Approach

Work in strict order, measuring after each step, because step 1 alone may change which bottleneck matters. Every step through step 6 is visually lossless.

### Step 1: Turn off per-call GL error validation (expected: the largest single win)

Reconfigure with `-DNOGGIT_OPENGL_ERROR_CHECK=OFF`, which defines `NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS`.

But the define does not currently disable everything. At least one hot wrapper is missing its guard:

```916:920:src/opengl/context.inl
void OpenGL::context::uniform1iv (GLint location, GLsizei count, GLint const* value)
{
  verify_context_and_check_for_gl_errors const _(_current_context, NOGGIT_CURRENT_FUNCTION);
  return _current_context->functions()->glUniform1iv(location, count, value);
}
```

Audit all `verify_context_and_check_for_gl_errors` construction sites in `context.inl` and wrap any unguarded ones in `#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS`.

Rather than relying on a flag people forget to set, make the checking **debug-only by default**: keep it enabled for `Debug` configs and off for `Release`/`RelWithDebInfo`, so error checking still exists when developing shaders but never ships in the fast path.

### Step 2: Re-establish the baseline honestly

The status bar already reports FPS, average frame time, and rendered tile/object counts ([src/noggit/MapView.cpp](src/noggit/MapView.cpp) lines 4660-4693). Record the city numbers before and after step 1.

To confirm CPU vs GPU after step 1, shrink the window to roughly a quarter of its area and re-check. If FPS barely moves, you are still CPU-bound and steps 3-7 are the right target. If FPS scales with pixel count, we switch to the shader work in step 8.

Tracy is already instrumented throughout `WorldRender.cpp` and `World.cpp` and just needs `-DNOGGIT_ENABLE_TRACY_PROFILER=ON` if we need per-zone attribution.

### Step 3: Restore WMO group frustum culling

Re-enable the block in [src/noggit/rendering/WMORender.cpp](src/noggit/rendering/WMORender.cpp) lines 79-85. The underlying test in [src/noggit/WMO.cpp](src/noggit/WMO.cpp) lines 1088-1123 looks sound: it transforms all 8 local AABB corners to world space, takes the enclosing box, and returns `true` early when the camera is inside the radius.

`TO_DO.md` line 97 warns "WMO culling dont work 100%. On big models you have often parts that disappear," which is presumably why this was commented out. Guard against that rather than reverting: skip the cull for groups whose `BoundingBoxMin/Max` is degenerate or inverted (some WMOs ship bad group bounds), so a bad bbox falls back to drawing rather than vanishing.

Keep the cull out of `shadow_depth_pass`, which already needs exterior groups the view hides.

### Step 4: Stop redundant texture binds and state changes in the WMO batch loop

In `WMOGroupRender::draw`, track the currently bound array per texture slot and skip `activeTexture`/`bindTexture` when unchanged. Persist that state across groups and across WMO instances within the pass, not just within one group, since adjacent batches frequently share texture arrays.

Sorting `_draw_calls` by sampler set at upload time (in `initRenderBatches`) makes the dedupe far more effective and costs nothing per frame.

### Step 5: Re-enable the M2 texture bind cache

The equivalent caching already exists for models but is commented out:

```2236:2254:src/noggit/rendering/ModelRender.cpp
    /*
    if (model_render_state.tex_arrays[index] != tex_array)
    {
      gl.activeTexture(GL_TEXTURE0 + index + 1);
      gl.bindTexture(GL_TEXTURE_2D_ARRAY, tex_array);
      model_render_state.tex_arrays[index] = tex_array;
    }
    ...
          */
    m2_shader.uniform(tex_index_uniform_name(index), tex_index);
    model_render_state.tex_indices[index] = tex_index;
```

Restore it, and make sure `model_render_state.tex_arrays` is reset whenever the bound program or pass changes so stale cache entries cannot cause wrong textures.

### Step 6: Cache uniform locations instead of hashing strings per call

`use_program::uniform(name, ...)` resolves through a `robin_map<std::string, GLuint>` lookup on every call ([src/opengl/shader.cpp](src/opengl/shader.cpp) lines 478-494). The `GLint`-overload siblings already exist for every type.

Hoist the hot uniforms in the WMO and M2 inner loops (`transform`, `pixel_shader`, `tex_index_*`, `tex_matrix_*`, `blend_mode`, `unfogged`, `unlit`, `mesh_color`) into cached `GLint` members resolved once per program, then call the `GLint` overloads. This matters most in the loops that run per batch.

### Step 7: Enable whole-program optimization

`ADDITIONAL_OPTIMIZATION_FLAGS` is `OFF`, so Release builds at plain `/O2 /Ob2 /DNDEBUG` with no `/GL`. Turn it on ([CMakeLists.txt](CMakeLists.txt) lines 96-103) and add the matching `/LTCG` link flag. Modest but free. Note the misleading help string on line 96 says "Enable OpenGL error check ?" and should be corrected.

### Step 8: Shader cost, only if steps 1-7 fall short

Given your GPU this is a last resort, but if the window-shrink test in step 2 shows you are fill-rate bound:

- Bound the point light loop by the actual active count rather than the fixed 16 (`terrain_frag.glsl` 447-475, `m2_frag.glsl` 416-446, `wmo_frag.glsl` 222-249).
- Early-out the 8-iteration volumetric fog ray test when no fog volume is near the fragment (`terrain_frag.glsl` 734-777 and siblings).
- Fix the double shadow sample on WMO Env/EnvMetal shaders (`wmo_frag.glsl` 261-263 and 302-304), which costs 10 PCF taps instead of 5.

## Build and verification

Per the repo convention, rebuild after each step:

```powershell
cmake -S . -B build -DNOGGIT_OPENGL_ERROR_CHECK=OFF
cmake --build build --target noggit --config Release
```

Verify in the same city each time: FPS, average frame time, and rendered tiles/objects from the status bar. Steps 3-5 carry visual-correctness risk (missing geometry, wrong textures), so each needs a visual pass against a before screenshot, not just an FPS number.

## Expected outcome

Step 1 and step 3 are where the 4x should come from. Steps 4-7 are follow-through to build margin above 30 FPS.

---

## 🧑 User

City FPS Optimization: 7 to 30+ FPS

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with step 1, the GL error validation, since it's the largest expected win. First let me audit the unguarded sites in `context.inl`.

<details><summary>1 tool call(s)</summary>

- Grep `verify_context_and_check_for_gl_errors const` in `src/opengl/context.inl`

</details>

Found several unguarded sites, including two hot ones (`uniform1iv`, `uniform2iv`). Let me check the rest of the file.

I'm identifying unguarded sites in the codebase, noting which ones are cold and which are hot—particularly uniform1iv and uniform2iv which handle chunk textures with significant data. Let me continue investigating.

<details><summary>1 tool call(s)</summary>

- Grep `verify_context_and_check_for_gl_errors const` in `src/opengl/context.inl`

</details>

I need to read the rest of the file to see what functions remain after line 958, since the file goes up to 1327 lines.

<details><summary>1 tool call(s)</summary>

- Read `src/opengl/context.inl`

</details>

Now I have the full picture. Rather than patching 8 missing `#ifndef` blocks individually (fragile, and some of those blocks also change GL state), I'll make the guard itself compile to nothing. Let me first check whether the state-restoring buffer helpers are in hot paths.

I've identified the unguarded sites across the codebase—several cold functions like genPrograms, deletePrograms, and bindProgram, along with some hot spots in the uniform functions, plus a range at lines 1260-1267 that needs attention.

Looking at drawElements, there's a hidden GL round trip from an unconditional getIntegerv call that could impact performance in hot paths. The bufferData function at 1061-1083 has an interesting pattern where it conditionally guards the getIntegerv but then unconditionally does the bind-bufferData-rebind sequence, which is behaviorally fine even when checks are disabled since it just rebinds to buffer 0. The real danger here is that binding 0 to GL_ELEMENT_ARRAY_BUFFER while a VAO is active would clear that VAO's element buffer binding, which would break functionality. Since the current code with error checking enabled properly restores the previous binding, I should preserve that behavior rather than risk the sync query overhead or introduce the latent bug of unconditionally binding 0.

The safest fix is to move the `getIntegerv` save/restore outside the ifdef so both code paths behave identically — this ensures consistency without the functional risk. Since these template helpers are mainly used during uploads at load time rather than hot paths, the minimal performance cost is acceptable. I need to apply the same logic to `bufferSubData<target>` as well.

Actually, I'm realizing a cleaner approach: instead of scattering `#ifndef` guards across 109 sites (with 8 already missing), I can make the `verify_context_and_check_for_gl_errors` guard class itself a zero-cost abstraction — when the error checking define is set, its constructor and destructor become empty, so every call site automatically becomes free without needing individual ifdef blocks.

The tricky part is that some `#ifndef` blocks around `getIntegerv` calls in the buffer helpers actually change GL state behavior, so I need to make those save/restore operations unconditional to keep the fast path semantically identical to the current shipping version. I should also clean up the LogDebug breadcrumb and glIsBuffer query in the buffer data functions. Now I'm checking whether `glGetIntegerv` is actually a bottleneck in these upload paths — it's a driver query but generally cheap since it just returns client-side tracked state without flushing the pipeline. More importantly, I need to verify if the templated `bufferData` and the 5-argument `drawElements` overload are even called in hot paths, since that would determine whether the binding restoration overhead matters.

<details><summary>2 tool call(s)</summary>

- Grep `gl\.drawElements\s*\([^,]+,\s*[_a-zA-Z][_a-zA-Z0-9.>-]*(buffer|Buffer)` in `src`
- Grep `NOGGIT_CURRENT_FUNCTION` in `src/util/CurrentFunction.hpp`

</details>

`NOGGIT_CURRENT_FUNCTION` is a compile-time constant so there's no runtime overhead. The `drawElements` overload with the index buffer doesn't appear to be called anywhere, so I can skip that. Now I'm planning the changes to `context.inl` — I'll make the guard struct's constructor and destructor conditionally compile out when `NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS` is defined.

Modifying the struct... Defining the struct with conditional compilation...

<details><summary>1 tool call(s)</summary>

- Grep `\.version_functions|\.extension_functions|_\.version_functions|_\.extension_functions` in `src`

</details>

Five of the unguarded sites legitimately need the guard object for `extension_functions`, so patching per-site `#ifndef` blocks would be wrong. I'll make the guard's constructor and destructor bodies compile out instead, which covers every site at once.

Five of those unguarded sites actually need the `extension_functions` member because they're using legacy ARB vertex program paths that are cold and probably not even active in the modern renderer, so I have to keep that struct member available. That leaves the genuinely hot unguarded cases like site 918 with `uniform1iv` and 932.

My approach is to keep the struct and its members intact, but conditionally compile out the constructor and destructor bodies under the define — this way all the validation and error draining logic disappears for the hot paths, while the five extension function sites still work since they only need `_current_context` to be stored. I'm setting up the struct to conditionally initialize `_extra_info` only when the error checking is enabled. Defining the constructor with maybe_unused...

Actually, I realize the safest approach is much simpler — most sites already have the guards in place, so I just need to focus on the two remaining problem areas: the `get_program_info_log` function and the `uniform1iv` function. ough. The key insight is that under the define, all remaining constructions use the 2-arg form with a plain function pointer, which fits in the small buffer optimization and gets eliminated by the compiler at /O2, so there's no runtime overhead.

Now I need to properly handle this by conditionally excluding `_extra_info` entirely rather than relying on dead code elimination. Let me revise the actual implementation, starting with the buffer template helpers and their state-restore logic.

For the `bufferData` functions, I'm moving the `getIntegerv` call outside the ifdef so it always executes, then ensuring the restore happens unconditionally across all overloads. The `buffer_data_request_scope` is only used for diagnostics under the define, so it's overhead we can eliminate when that's disabled.

Fixing the restore logic...

<details><summary>1 tool call(s)</summary>

- StrReplace `src/opengl/context.inl`

</details>

Now the destructor and the members.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/opengl/context.inl`
- Read `src/opengl/context.inl`

</details>

I need to close the `#else` branch after the destructor body.

<details><summary>1 tool call(s)</summary>

- StrReplace `src/opengl/context.inl`

</details>

Now the second correctness concern: the buffer helpers currently restore the previous binding only when error checking is on, which would silently change GL state in the fast build. Let me fix those.

I'm noticing that `inside_gl_begin_end` is only referenced in the destructor, so it would trigger an unused variable warning when the define is active. Let me search through the code to see if there are other references to it and check on the other variables like `gl_buffer_target_name` and `gl_buffer_target_bin`.

<details><summary>1 tool call(s)</summary>

- Grep `inside_gl_begin_end` in `src`

</details>

I'm noticing that `inside_gl_begin_end` is only referenced in the destructor, so it's unused under the define. Since it's a non-const variable in an anonymous namespace, MSVC won't typically warn at /W3 level, but GCC and Clang will flag it with `-Wunused-variable`.

I'll guard it with the same conditional to keep things consistent and avoid warnings across compilers. For the buffer helpers, I'm making the save/restore logic unconditional and refactoring the template function to use a scope guard that binds the target and buffer, saves the old binding state, performs the operation, then restores it.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/opengl/context.inl`
- StrReplace `src/opengl/context.inl`

</details>

Now the two `bufferSubData` template overloads, which have the same asymmetry.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/opengl/context.inl`
- StrReplace `src/opengl/context.inl`

</details>

Now let me make the CMake option config-aware so Debug keeps validation but Release doesn't.

I'm thinking through whether to guard the `inside_gl_begin_end` variable to avoid compiler warnings—it's in an anonymous namespace, so MSVC won't complain, but GCC and Clang might flag it with `-Wunused-variable` depending on whether it's const or static.

Since the primary target is MSVC and `NOGGIT_ALL_WARNINGS` is off, I'll leave it as-is rather than add unnecessary guards. The static helper functions like `gl_buffer_target_name` and `gl_buffer_target_binding_enum` also become unused under the define, but they're not errors—just level 4 warnings that are off by default.

Now I need to make the CMake option config-aware so error checking stays on in Debug builds but gets disabled for Release and RelWithDebInfo.

Updating CMake configuration... Writing CMake configuration...

<details><summary>1 tool call(s)</summary>

- Read `CMakeLists.txt`

</details>

CMake 3.16 supports `add_compile_definitions` with generator expressions. Updating the option.

<details><summary>1 tool call(s)</summary>

- StrReplace `CMakeLists.txt`

</details>

Now let me build to validate step 1 compiles cleanly.

<details><summary>1 tool call(s)</summary>

- Shell `cmake -S . -B build 2>&1 | Select-String -Pattern 'OpenGL error check|Error|error:|CMake Error' -Context 0,2`

</details>

Configure succeeded with the intended setting. Now the build.

<details><summary>1 tool call(s)</summary>

- Shell `cmake --build build --target noggit --config Release 2>&1 | Select-String -Pattern 'error|Error C|warning C4[0-9]+.*context|Build succeeded|Build FAILED|\.exe' | Select-Object -Last 40`

</details>

Build succeeded. Let me verify the define actually reached the compiler for the Release configuration.

The build completed successfully, so now I need to verify that the define actually made it into the compilation. I'll search the generated vcxproj file for `NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS` to confirm it's there, then move on to the next task.

<details><summary>1 tool call(s)</summary>

- Shell `Select-String -Path build\noggit.vcxproj -Pattern 'NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS' | ForEach-Object { $_.LineNumber.ToString() + ': ' + ($_.Line.Trim().Substring(0, [Math]::Min(200, $_.Line.Tri…`

</details>

Step 1 is built and the define is confirmed active in all optimized configurations. 

**You can test right now** — `build\bin\Release\noggit.exe` is ready. Load your city and check the status bar FPS. I'll keep working on step 3 meanwhile.

NDEBUG is defined in the Release configurations but not in Debug, so that's confirmed. Now I'm moving on to step 2, which involves rebuilding and measuring the baseline performance metrics—city FPS, frame time, and rendered object counts from the status bar—then running the window-shrink test to verify the results.

The challenge here is that I can't actually run the application myself since I don't have access to their WoW data or the ability to drive the editor. I could ask them to run it and report the numbers, but I can also make the measurement infrastructure more useful by verifying the existing FPS counter and potentially adding a draw-call counter to validate the later optimization steps. Rather than getting stuck waiting for user input, I'll focus on the code work I can do now and have them measure once everything is ready. I'll ask them to measure now while I move forward with step 3, then dive into understanding the bounding box logic and how to implement frustum culling for the WMO groups.

<details><summary>3 tool call(s)</summary>

- Grep `BoundingBoxMin|BoundingBoxMax` in `src/noggit`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/WMO.h`

</details>

The bounding box comes from the MOGP header with a coordinate swizzle that inverts Z. Let me check whether `aabb::all_corners` and `frustum::intersects` handle that.

The bounding box coordinates come directly from the MOGP header's box1 and box2 fields, but with a coordinate transformation applied: the Y component gets negated and becomes the Z component in the final bounding box, so the min and max Z values are inverted versions of the original Y values.

Since box1 is the minimum corner and box2 is the maximum corner in WoW coordinates, negating them flips the relationship — the "minimum" Z ends up being larger than the "maximum" Z. This inverted Z axis could definitely cause rendering issues. I need to check whether the `math::aabb` class normalizes these inverted bounds, and then trace through how `is_visible` uses the bounding box when it transforms the corners and computes the world-space min/max for frustum intersection testing.

<details><summary>2 tool call(s)</summary>

- Grep `all_corners|struct aabb|class aabb` in `src/math`
- Grep `bool frustum::intersects|intersects\s*\(` in `src/math/frustum.cpp`

</details>

`frustum::intersects(wmax, wmin)` expects max-then-min, which matches the call, and `all_corners()` handles the inverted Z correctly. Let me check whether a vertex-derived box exists as a more reliable source, and confirm what transform is passed in.

The `frustum::intersects` function uses a positive/negative vertex test where it expects `v1` to be the maximum and `v2` the minimum, so passing `wmax` and `wmin` to `is_visible` is the right approach. The `all_corners()` method generates corner points from the bounding box's min and max coordinates.

Now I'm looking at the `is_visible` function itself to understand why the WMO culling wasn't working perfectly. The function transforms all eight corners of the local bounding box into world space, then recomputes the world-space min and max from those transformed points. It then calculates the sphere's center and radius from the world-space bounds to perform the frustum and distance checks.

The issue is that some WMOs have degenerate or zero-sized bounding boxes, which would cause groups to disappear incorrectly. But there's another potential problem: the bounding box might not actually encompass all the geometry in the group. I'm noticing there's a `VertexBoxMin` and `VertexBoxMax` computed directly from the actual vertices, which would be a more reliable source for culling decisions.

I need to check whether those vertex-derived bounds are actually being populated, and also verify what transform matrix is being passed in from `WMOInstance::draw`. On the performance side, the group-level culling does add some overhead with matrix transforms and min/max calculations per group per frame, but for typical city scenes that should be acceptable. The real optimization opportunity is that the entire WMO is already frustum-tested at a higher level during collection, so group-level culling is really just adding precision on top of that.

<details><summary>2 tool call(s)</summary>

- Grep `VertexBoxMin|VertexBoxMax` in `src`
- Read `src/noggit/WMOInstance.cpp`

</details>

Now I understand why culling was disabled. Let me check the other caller of `is_visible` before changing it.

So `VertexBoxMin/Max` gets computed directly from the actual vertices in Noggit's coordinate space—they transform the vertex coordinates and then calculate component-wise min/max to get a guaranteed-correct, tightly-fitting bounding box. I'm noticing there's another location around line 570-575 where something similar happens, which I should investigate.

The raw WoW coordinates from the MOGI chunk are read in the `WMOGroup` constructor, but then they get overwritten at lines 769-784 in the group loader with the Noggit-space vertex-derived values. After `load()` completes, `VertexBoxMin/Max` are correct and properly ordered. The key thing is they're only overwritten if the MOVT chunk was processed—meaning the group is loaded. Since `is_visible` is only called for groups with `has_drawable_mesh()`, and the render code checks that condition before proceeding, the geometry should be loaded and the VertexBox valid.

The `_transform_mat` is passed as the transform matrix, which is the instance's world transform—that's correct.

So I should use `VertexBoxMin/VertexBoxMax` instead of the header's bounding box, since the vertex-derived box is always valid and correctly ordered, while the header box is unreliable and inverted on Z. This directly solves the disappearing parts issue. The vertex box bounds exactly the geometry being drawn, so it can't be too small. The vertex shader only does UV scrolling via MOUV, no position displacement, so the box remains accurate.

For performance, I need to avoid recomputing the 8 transformed corners every frame for every group.  Computing them per-frame is negligible—256k flops across 2000 groups is only about 0.1ms—so I'll go with the straightforward approach of transforming the 8 corners each frame, since `is_visible` already does this with the same transform for all groups in an instance anyway. Let me implement the change now.

For `WMOGroup::is_visible`, I'll use `VertexBoxMin` and `VertexBoxMax` as the source box, add a guard to return true if the box is degenerate or non-finite, and keep everything else the same. This also improves the doodad collection call in `WorldRender.cpp` since it currently uses the header box which has inverted Z—though that still produces the correct 8 corners, so the resulting world-space bounds are valid.

The real issue might be why culling was disabled in the first place. During the shadow depth pass, the frustum being tested is the camera's, not the light's, so group culling would incorrectly cull geometry that should cast shadows. That's likely the reason the `interior_only` guard exists.

I should play it safe: enable group culling only outside the shadow pass, use the vertex-derived bounding box with a fallback for degenerate cases, and skip adding UI controls since the plan doesn't require them. The main render pass gets the correct frustum from the call chain, so that should work fine.

There's another issue lurking though—the distance cull in `is_visible` could cause groups to disappear even when the instance itself is drawn. A large building's far groups might exceed the cull distance while the rest of the model stays visible, creating holes. Since instance-level culling already handles distance, I should remove the distance test from group culling and rely only on the frustum check.

But `is_visible` is also called during doodad collection, where that distance behavior might be intentional. Let me check how it's used at that call site first.

<details><summary>1 tool call(s)</summary>

- Read `src/noggit/rendering/WorldRender.cpp`

</details>

The doodad call site uses `is_visible` as a coarse per-group gate before testing individual doodads for frustum culling, and since doodads get distance-tested separately anyway, I can leave that behavior unchanged. Instead, I'll improve `is_visible` itself to use a vertex-derived bounding box for more accurate mesh visibility testing.

To avoid duplicating the corner-transform logic, I'll factor out a helper method that computes world bounds, then create a new `is_mesh_in_frustum` method that does frustum-only testing without distance culling—since the WMOInstance is already distance-culled as a whole, re-testing per group would incorrectly cull far groups of a large building while near groups still draw.

For the frustum test, I'll use `VertexBoxMin/Max` since it's the tight bound of actual drawn vertices, but I need to guard against uninitialized or degenerate boxes (where min > max on any axis), in which case I'll return true to be safe.

<details><summary>1 tool call(s)</summary>

- Grep `bool WMOGroup::has_drawable_mesh|WMOGroup::is_indoor|bool WMOGroup::has_skybox` in `src/noggit/WMO.cpp`

</details>

`has_drawable_mesh()` guarantees `_vertices` is populated, which means the vertex-derived box is valid and correctly ordered. That's a strictly safer bound than the MOGP header box. Let me add a frustum-only group test.

The `has_drawable_mesh()` function checks if vertices exist, and since vertices are only populated in the MOVT case where `VertexBoxMin/Max` are also set in Noggit coordinates, those bounds are guaranteed to be valid and properly ordered whenever the mesh is drawable. The render function already validates this with its own `has_drawable_mesh()` check before drawing.

Now I'm implementing the frustum culling: adding a declaration in the header, then writing a function that transforms the vertex-derived bounding box corners into world space and tests them against the frustum.

Writing frustum test... Now I'm updating the WMORender.cpp file to use the new frustum culling check instead of the commented-out block, and verifying that the parameters being passed to the renderer are still in use elsewhere in the function.

<details><summary>2 tool call(s)</summary>

- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`

</details>

Now enable it in the draw path, keeping the shadow pass unculled.

<details><summary>1 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WMORender.cpp`

</details>

Those are clangd include-path artifacts (no `compile_commands.json` for this MSVC project), not real errors — the MSVC build is the real check. Let me batch steps 4-6 before rebuilding. Starting with the WMO batch loop.

The clangd warnings are just noise from missing include paths since this MSVC project doesn't have a compile_commands.json file. The real validation will come from the actual MSVC build. I'm weighing whether to run the remaining steps first or build now to catch errors early, though the six-minute build time makes me hesitant to do multiple iterations.

I think the smartest approach is to build now while the changes are fresh — the incremental build should be much faster since only a few files changed. This validates step 3 and the context.inl edits together before moving forward. Even though WMO.h changed and might trigger a wider rebuild, it's worth waiting for this checkpoint rather than risking compounding errors across multiple steps.

Now I'm moving to step 4 to implement WMO texture bind state caching. Let me start by examining the WMOGroupRender header and the draw function to understand the current texture binding approach.

<details><summary>1 tool call(s)</summary>

- Read `src/noggit/rendering/WMOGroupRender.hpp`

</details>

The cache must not leak across GL contexts (`PreviewRenderer` uses its own). Let me read how draw calls are built and whether order is significant.

I need to design a texture state cache that persists across multiple levels of the rendering hierarchy—batches, groups, and WMO instances. Since it needs to outlive individual group objects, I can't store it as a member of `WMOGroupRender`. Instead, I'll create a dedicated `WMOTextureStateCache` struct that lives at the pass level, owned by `WorldRender` and passed down through the rendering calls.

The challenge is threading this through three layers of function signatures—`WMOInstance::draw` → `WMORender::draw` → `WMOGroupRender::draw`—which creates a lot of signature churn. A simpler approach would be a static cache in `WMOGroupRender`, reset at the start of each WMO pass. But that's risky with multiple GL contexts: `PreviewRenderer` uses a separate context, and a global static would carry stale texture bindings across contexts, causing wrong textures to render.

The safest solution is to keep the cache external but pass it as a pointer parameter to `WMOGroupRender`. I should also check how the existing `M2RenderState` pattern handles this threading—it might already solve this problem elegantly.

Actually, stepping back: the real win comes from caching within a single group, since consecutive batches in the same group often reuse the same texture arrays. I can get most of the performance gain with zero risk by using a local cache array in `draw()`. Then I'd sort the draw calls by sampler set in `initRenderBatches` to make identical sampler sets adjacent, maximizing cache hits. But I need to verify whether WMO batches include transparent geometry—if they do, reordering could break the depth-sorted rendering.

<details><summary>2 tool call(s)</summary>

- Read `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`

</details>

`_draw_calls` isn't built here. Let me find where it's assembled.

I see that `initRenderBatches` creates `_render_batches` and `_render_batch_mapping`, but not `_draw_calls` — I need to track down where `_draw_calls` actually gets built, likely in the `upload()` method.

<details><summary>2 tool call(s)</summary>

- Grep `_draw_calls` in `src/noggit/rendering/WMOGroupRender.cpp`
- Read `src/noggit/rendering/WMOGroupRender.cpp`

</details>

Now I understand the batching. Draw calls already merge adjacent same-texture batches, but each one rebinds all its samplers from scratch, and a whole WMO typically shares only 1-3 texture arrays. Let me check all callers before changing the signature.

I see that combining draw calls requires their index ranges to be contiguous in the buffer—each merged call still points to its own span, so sorting them wouldn't affect correctness, only the order they're rendered. Now I'm wondering whether render order actually matters for the final output.

Looking at how WMO batches are organized (transparent, interior, exterior), transparent geometry needs to come after opaque to render correctly. The shader uses alpha testing but I don't see blending enabled in the draw loop—just culling. If blending is off for the entire WMO pass, then depth testing handles the ordering and reordering would be safe. But the risk isn't worth the modest performance gain, especially since the draw-call combiner already merges adjacent batches that share the same texture samplers into single calls, which is the real win here.

The key insight is that WMO texture arrays are shared across the entire model and often across multiple WMOs, so consecutive draw calls almost always bind the same arrays to the same slots. A simple cache checking whether a texture array is already bound to a slot will hit very frequently—this is a significant optimization and completely safe. To handle GL-context safety cleanly, I'll make the cache a small struct owned by the caller and thread it through the call chain from `WorldRender::draw` down through `WMOInstance`, `WMORender`, and finally `WMOGroupRender`.

That requires extending three function signatures across multiple files, and `WMOInstance::draw` is probably called from other places like PreviewRenderer too. Instead, I can use a `static thread_local` cache keyed on the GL context pointer—whenever the context changes, I reset it. It's a bit hacky but avoids any signature churn and stays completely safe.

Writing cache struct...

But here's the catch: other rendering passes might bind textures to those same slots. If terrain binds a texture array to slot 1 and then WMO assumes slot 1 still holds what it cached, I'll render with the wrong texture. That's the real risk of a cross-pass cache, and it's probably why the M2 path had this commented out in the first place. So the cache needs to be reset at the start of the WMO pass and only valid within it. Since `WMOGroupRender::draw` doesn't know about pass boundaries, I either need an explicit reset call from `WorldRender` when the WMO pass starts, or find another approach.

The explicit reset is minimal — just add a reset function and call it before the WMO loop, the shadow pass, and in PreviewRenderer. But that's fragile; any missed reset site breaks things. A safer approach is to reset at the start of each `WMORender::draw` call, so the cache only spans groups and batches within a single WMO instance. That's safe by construction and still captures most of the benefit since a large WMO has dozens of groups and batches all sharing the same few texture arrays.

I'm implementing this by adding a texture slot state struct that gets passed by reference through the draw calls — `WMORender::draw` creates it as a local variable per instance and threads it down to each group, so the cache naturally resets per WMO instance without any manual intervention.

Defining the struct with the bound texture array, current batch texture, and active slot tracking... Slots 1 through 15 hold the array textures, so there's no overlap with the batch texture in slot 0. I should also cache the backface culling state across groups since it's currently being reset each time — that's a small optimization. Now I'll implement this by adding a texture slot state struct to the header, updating the draw signature to accept it, using it in the draw loop, and passing it from the main render function. Let me check if there are other callers I need to update, and reconsider the scope once more.

<details><summary>1 tool call(s)</summary>

- Grep `renderer\(\)->draw\(|->draw\(\s*wmo_shader|WMORender::draw|wmo->renderer\(\)` in `src`

</details>

---

## 🧑 User

when holding alt, let's make the vizualization balls about 3x as large. along with this, let's lock the sample on middle click for the nearest ball when they are shown

### 🤖 Assistant

I'll look at how the vertex-painter visualization balls are drawn and how sampling currently works, then wire Alt to scale them and middle-click to lock onto the nearest ball.

<details><summary>30 tool call(s)</summary>

- Grep `visualization.?ball|vertex.?paint|VertexPainter|vizual` in `src`
- Grep `middle.?click|MiddleButton|Qt::MiddleButton` in `src`
- Glob `**/*vertex*paint*`
- Glob `**/*VertexPaint*`
- Read `src/noggit/tools/VertexPainterTool.cpp`
- Read `src/noggit/tools/VertexPainterTool.hpp`
- Read `src/noggit/rendering/WorldRender.hpp`
- Grep `mccv_viz|draw_mccv_vertex|pickColor` in `src`
- Read `src/noggit/ui/ShaderTool.hpp`
- Grep `pickColor|sampleColor|shaderColor` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/ui/ShaderTool.cpp`
- Glob `**/mccv_viz*`
- Read `src/noggit/MapView.cpp`
- Grep `kMccvVizBallScale|kMaxMccvVizInstances|pickShaderColor|_locked_cursor_mode` in `src`
- Read `src/noggit/rendering/glsl/mccv_viz_vert.glsl`
- Read `src/noggit/rendering/glsl/mccv_viz_frag.glsl`
- Read `src/noggit/World.cpp`
- Read `src/noggit/Tool.hpp`
- Grep `struct MousePressParameters|mod_alt_down` in `src/noggit`
- Grep `pickMCCV` in `src/noggit`
- Read `src/noggit/ui/Help.cpp`
- Read `src/noggit/World.h`
- Grep `for_all_chunks_in_range` in `src/noggit`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `hasColors\(\)|hasMCCV` in `src/noggit/MapChunk.h`
- Read `src/noggit/World.cpp`
- Grep `chunks_in_range` in `src/noggit/MapTile.h`
- Grep `bool MapChunk::hasColors` in `src/noggit/MapChunk.cpp`
- Read `src/noggit/ui/ShaderTool.cpp`

</details>

Balls are already drawn while Alt is held; I’ll scale those disks and make middle-click sample the nearest shown vertex instead of the interpolated ground hit.

<details><summary>26 tool call(s)</summary>

- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/World.h`
- StrReplace `src/noggit/World.cpp`
- StrReplace `src/noggit/ui/ShaderTool.hpp`
- StrReplace `src/noggit/ui/ShaderTool.cpp`
- StrReplace `src/noggit/tools/VertexPainterTool.cpp`
- StrReplace `src/noggit/ui/Help.cpp`
- Grep `#include <limits>` in `src/noggit/World.cpp`
- Grep `FontNoggit::alt` in `src/noggit/ui`
- Grep `numeric_limits` in `src/noggit/World.h`
- Grep `struct MccvVizInstance` in `src/noggit/rendering`
- StrReplace `src/noggit/rendering/glsl/mccv_viz_vert.glsl`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `#include <limits>` in `src/noggit/rendering/WorldRender.cpp`
- StrReplace `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/glsl/mccv_viz_vert.glsl`
- Read `src/noggit/tools/VertexPainterTool.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Grep `mccv_viz` in `.`
- Shell `cmake --build build --target noggit --config Release`
- Grep `noggit.exe|error C|Build FAILED|succeeded` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/e37d2657-aff1-4179-baa2-348c666b7986.txt`

</details>

Vertex-painter Alt visualization now uses larger balls, and middle-click samples the nearest one.

**Larger balls (Alt held)**  
The MCCV vertex disks are about **3×** their previous on-screen size. The ball closest to the brush hub is drawn a bit larger so you can see which sample will lock.

**Middle-click lock**  
With Alt held (balls visible), middle-click copies the **nearest shown vertex color** into the painter, not a ground interpolate at the hub. Without Alt, middle-click still picks from the ground as before.

Hold Alt, aim the hub near the vertex you want, then middle-click.
