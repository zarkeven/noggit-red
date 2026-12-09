# let's look into the 8dru_burltreecanopy m2 models. they seem to not be rendering

- Cursor conversation `5e7f8194-84d9-432d-9ab8-168a5a00c491`
- Last activity: 2026-08-31 00:31

---

## 🧑 User

let's look into the 8dru_burltreecanopy m2 models. they seem to not be rendering

### 🤖 Assistant

I’ll fetch the files through wago’s same-origin API in the browser and parse the M2/skin headers there.

<details><summary>4 tool call(s)</summary>

- CallDynamicTool {"arguments": {"action": "list"}, "namespace": "cursor-ide-browser", "toolName": "browser_tabs"}
- CallDynamicTool {"arguments": {"action": "select", "index": 0}, "namespace": "cursor-ide-browser", "toolName": "browser_tabs"}
- CallDynamicTool {"arguments": {"action": "lock"}, "namespace": "cursor-ide-browser", "toolName": "browser_lock"}
- CallDynamicTool {"arguments": {"method": "Runtime.evaluate", "params": {"awaitPromise": true, "returnByValue": true, "expression": "\n(async () => {\n const names = {\n 1725795…

</details>

Canopy M2s use Alpha_Key blend with one texture. The WMO dump used the wrong fourCC byte order — I’ll re-parse MODS/MODI/MODD and check UVs plus the leaf BLP alpha.

<details><summary>2 tool call(s)</summary>

- CallDynamicTool {"arguments": {"method": "Runtime.evaluate", "params": {"awaitPromise": true, "expression": "\n(async () => {\n const u32 = (v,o) => v.getUint32(o,true);\n cons…
- CallDynamicTool {"arguments": {"method": "Runtime.evaluate", "params": {"awaitPromise": true, "expression": "\n(async () => {\n const u32 = (v,o) => v.getUint32(o,true);\n cons…

</details>

Canopies live in WMO doodad sets 1–3; set 0 is empty. Next I’ll compare that to Noggit’s doodad-set handling and the Alpha_Key threshold.

<details><summary>106 tool call(s)</summary>

- Grep `doodadset|doodad_set|doodads_per_group|Set_\$Default` in `src/noggit`
- Grep `DefaultGlobal|doodad.?set` in `C:/Users/donal/Desktop/wowlib`
- Grep `alpha_test|224\.f|Alpha_key|blend.?mode` in `src/noggit`
- Grep `uv_lookup|tex_unit_lookup|nTexTrans|transparency` in `src/noggit`
- Grep `alphaRef|224|128` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/WMO.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/wmo/root/chunks/doodad.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/adt/chunks/object.hpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Grep `MWDR|MWDS|m_wdr|doodad_set_range` in `.`
- Grep `Alpha_Key|alpha.?test|224` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/ModelHeaders.h`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `alpha_encoding|alphaEnc|DXT5|blp.*7` in `src`
- Grep `ProjectVersion|WotLK|Cata` in `src`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/blp/codec.hpp`
- Read `src/noggit/rendering/glsl/m2_frag.glsl`
- Read `src/noggit/TextureManager.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `projectVersion|ProjectVersion` in `src/noggit`
- Read `src/noggit/project/ApplicationProject.hpp`
- Grep `texture_mapping_lookup|tex_unit_lookup|nTexUnitLookup` in `C:/Users/donal/Desktop/wowlib`
- CallDynamicTool {"arguments": {"method": "Runtime.evaluate", "params": {"awaitPromise": true, "expression": "\n(async () => {\n const u32 = (v,o) => v.getUint32(o,true);\n cons…
- Read `src/noggit/project/ApplicationProject.h`
- Grep `struct M2RenderState|m2_blend_state` in `src`
- WebFetch https://wowdev.wiki/M2/Rendering
- CallDynamicTool {"arguments": {"method": "Runtime.evaluate", "params": {"awaitPromise": true, "expression": "\n(async () => {\n const u32=(v,o)=>v.getUint32(o,true);\n const f3…
- Read `src/noggit/Animated.h`
- Grep `ModelTransparency|class M2Value|uses\\(` in `src/noggit`
- Grep `burltreecanopy|not render|canopy` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-transcripts/5e7f8194-84d9-432d-9ab8-168a5a00c491`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `MWDS|MWDR|doodad_set` in `C:/Users/donal/Desktop/wowlib`
- Grep `doodad.?color|modd.*color|CImVector|ddcColor` in `src/noggit`
- Read `src/noggit/WMO.h`
- Glob `**/m2/**/*.hpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/common/map_placements.hpp`
- Grep `use_sets_from_mwds|mwds|MWDS|doodadSet` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/material.hpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/skin/records.hpp`
- Grep `SFID|try_load_m2_skin|try_open_m2_skin|_render_passes|showGeosets` in `src/noggit/Model.cpp`
- Grep `MWMO|MODF|flags.*0x80` in `src/noggit`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/root.hpp`
- Grep `m2_flag_` in `src/noggit/Model.cpp`
- Read `src/noggit/WMO.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `tex_matrix|_texture_animations|animation_combo` in `src/noggit/rendering`
- Read `src/noggit/MapHeaders.h`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `doodad_color|modelis|wmo_doodad_instance` in `src/noggit`
- Read `src/noggit/WMOInstance.cpp`
- Grep `use_sets_from_mwds|MWDS` in `C:/Users/donal/Desktop/wowlib`
- Grep `TXID|texture_file_data|txid|_textures` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Read `src/noggit/rendering/glsl/m2_vert.glsl`
- Grep `TXID|texture_ids|file_data_id` in `src/noggit/m2`
- Grep `anim_bones|animBones|bone_matrices` in `src/noggit`
- Read `src/noggit/Model.cpp`
- Grep `isAnimated|animBones` in `src/noggit/Model.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/ModelRender.cpp`
- Grep `instanced|draw_wmo_doodads|wmo doodad` in `src/noggit/rendering`
- Read `src/noggit/Model.cpp`
- CallDynamicTool {"arguments": {"method": "Runtime.evaluate", "params": {"awaitPromise": true, "expression": "\n(async () => {\n const u32=(v,o)=>v.getUint32(o,true);\n const i1…
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/rendering/WorldRender.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Grep `MWDS|mwds|use_sets_from_mwds` in `C:/Users/donal/Desktop/wowlib`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Grep `MWDR|MWDS|'MWD` in `src/noggit/MapTile.cpp`
- Read `C:/Users/donal/Desktop/wowlib/src/wowlib/formats/m2/root/record/bone.hpp`
- Read `src/noggit/ui/tools/AssetBrowser/Ui/AssetBrowser.cpp`
- Grep `MODF|mWmos|WMOInstance|doodadSet|obj0` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/ui/tools/AssetBrowser/BrowserModelView.cpp`
- WebSearch "wowdev wiki ADT MWDS MWDR Shadowlands doodad set"
- Grep `MWDR|MWDS` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/cc1125ae-4a96-409b-820e-9242e96cef8a.txt`
- CallDynamicTool {"arguments": {"method": "Runtime.evaluate", "params": {"awaitPromise": true, "expression": "\n(async () => {\n const searches = ['8dru_burltreewmo','kultiras/d…
- Read `src/noggit/WMO.h`
- Grep `struct WMODoodadSet` in `src/noggit`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/adt/SplitAdtWriter.cpp`
- Read `src/noggit/WMOInstance.h`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/cc1125ae-4a96-409b-820e-9242e96cef8a.txt`
- Read `src/noggit/WMO.h`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/adt/AdtTileReader.hpp`
- Read `src/noggit/ui/tools/AssetBrowser/BrowserModelView.cpp`
- Grep `WMOInstance\(` in `.`
- Read `src/noggit/MapTile.cpp`
- Grep `add_wmo_instance` in `src/noggit`
- Read `src/noggit/adt/AdtCommon.hpp`
- Read `src/noggit/ui/tools/AssetBrowser/Ui/AssetBrowser.cpp`
- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/MapHeaders.h`
- Grep `AdtTileReader` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/WMOInstance.cpp`

</details>

Wago dump shows the canopy M2s are fine; they’re WMO doodads in sets 1–3 while set 0 is empty. Noggit never reads SL MWDR/MWDS and the asset-browser doodad-set picker is broken. Implementing those next.

<details><summary>54 tool call(s)</summary>

- Read `src/noggit/WMOInstance.cpp`
- Read `src/noggit/ui/tools/AssetBrowser/BrowserModelView.hpp`
- Read `src/noggit/WMO.h`
- Read `src/noggit/ui/tools/AssetBrowser/BrowserModelView.hpp`
- Grep `void PreviewRenderer::setModel|void ModelViewer::setModel` in `src/noggit/ui/tools`
- Grep `setModel\(` in `src/noggit/ui/tools/PreviewRenderer`
- Read `src/noggit/ui/tools/AssetBrowser/BrowserModelView.cpp`
- Read `src/noggit/ui/tools/PreviewRenderer/PreviewRenderer.cpp`
- StrReplace `src/noggit/adt/AdtTileReader.hpp`
- StrReplace `src/noggit/adt/AdtTileReader.cpp`
- StrReplace `src/noggit/adt/AdtTileReader.cpp`
- StrReplace `None`
- StrReplace `None`
- StrReplace `None`
- StrReplace `None`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/WMO.cpp`
- StrReplace `src/noggit/adt/AdtTileReader.cpp`
- StrReplace `src/noggit/WMO.h`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMO.cpp`
- StrReplace `src/noggit/WMOInstance.h`
- StrReplace `src/noggit/WMOInstance.h`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- Grep `change_doodadset\(_doodadset\)` in `src/noggit/WMOInstance.cpp`
- Read `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- Read `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/WMOInstance.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/ui/tools/AssetBrowser/BrowserModelView.hpp`
- StrReplace `src/noggit/ui/tools/AssetBrowser/BrowserModelView.cpp`
- StrReplace `src/noggit/ui/tools/AssetBrowser/Ui/AssetBrowser.cpp`
- Read `src/noggit/adt/AdtTileReader.hpp`
- Read `src/noggit/ui/tools/AssetBrowser/BrowserModelView.cpp`
- Grep `rebuild_doodads_from_sets|change_doodadset` in `src/noggit/WMOInstance.cpp`
- Read `src/noggit/adt/AdtTileReader.cpp`
- Read `src/noggit/ui/tools/AssetBrowser/BrowserModelView.cpp`
- Read `src/noggit/WMOInstance.h`
- Read `src/noggit/MapTile.cpp`
- StrReplace `src/noggit/ui/tools/AssetBrowser/BrowserModelView.cpp`
- CallDynamicTool {"arguments": {"action": "unlock"}, "namespace": "cursor-ide-browser", "toolName": "browser_lock"}
- Shell `cmake --build build --target noggit --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/608879.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/608879.txt`

</details>

Pulled the files from wago (no local CASC) and the canopies themselves are fine. They were never being instanced.

**What the files actually are**

`8dru_burltreecanopy_d01.m2` (FDID 1725799) is a normal BfA M2: Alpha_Key, one texture (`8dru_burltree_canopy01.blp`), Combiners_Mod, two-sided, weighted verts, no projected-decal/EDGF flags. The leaf BLP is a hard cutout (~43% opaque either way), so the old WotLK Alpha_Key threshold of 224 vs Cata+ 128 is not why they vanish.

The leafy tops live on the **WMO**, not in the trunk mesh. `8dru_burltreewmo_d01.wmo` has:

| Set | Name | Doodads |
|---|---|---|
| 0 | `Set_$DefaultGlobal` | **empty** |
| 1 | `Set_Canopy01` | `d01` canopy |
| 2 | `Set_Canopy03` | `d02` + FDID 1797417 |
| 3 | `Set_Canopy02` | `d02` |

**Why Noggit showed trunks with no leaves**

1. **Set 0 is empty.** Preview and any placement still on doodad set 0 draw no canopies. wowlib says set 0 is additive; Noggit only loaded the selected set.
2. **Shadowlands MWDR/MWDS was ignored.** With MODF flag `0x80`, `doodadSet` is an MWDR index into MWDS, not a MODS index. Noggit treated it as set 0 and skipped the canopy sets. Those chunks were also dropped when merging `_obj0.adt`.
3. **Asset browser doodad-set picker was broken.** It applied every set in order and ignored the name, and it always opened on empty DefaultGlobal.

**What changed**

- WMO doodads always include set 0, plus the selected set(s).
- `_obj0` MWDR/MWDS is parsed; placements with flag `0x80` load the full MWDS range.
- Asset browser matches the named set and, when DefaultGlobal is empty, opens on the first set that actually has doodads (`Set_Canopy01` on this tree).

Release build succeeded. On a Drustvar tile you should see the canopies on the WMOs; in the asset browser, open the WMO and it should pick a canopy set instead of the empty default. Opening the M2 directly should already have drawn if the earlier skin/bone fixes were in.
