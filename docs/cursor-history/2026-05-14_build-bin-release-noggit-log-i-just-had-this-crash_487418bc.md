# @build/bin/Release/noggit.log i just had this crash

- Cursor conversation `487418bc-243a-491a-83e6-deb1fa598e97`
- Last activity: 2026-05-14 10:48

---

## 🧑 User

@build/bin/Release/noggit.log i just had this crash

### 🤖 Assistant

Reading the crash log to diagnose the issue.

<details><summary>1 tool call(s)</summary>

- Read `build/bin/Release/noggit.log`

</details>

Tracing the crash: SIGSEGV in `MapIndex::tileLoaded` (line 1435) called from the minimap's `paintEvent` after a missing `Zandalar.wdl` error. Inspecting those code paths.

<details><summary>3 tool call(s)</summary>

- Read `src/noggit/map_index.cpp`
- Read `src/noggit/ui/minimap_widget.cpp`
- Read `src/noggit/map_horizon.cpp`

</details>

Checking `TileIndex` bounds, `hasTile`/`tileLoaded` consistency, and `MapTile::finishedLoading()` — the crash may be out-of-bounds access or a use-after-free.

<details><summary>12 tool call(s)</summary>

- Grep `struct TileIndex|class TileIndex|is_valid` in `src/noggit`
- Grep `finishedLoading` in `src/noggit`
- Grep `TileIndex` in `src/noggit`
- Grep `finishedLoading|finished_loading` in `src/noggit`
- Grep `finishedLoading` in `src/noggit`
- Read `src/noggit/map_index.hpp`
- Read `src/noggit/TileIndex.hpp`
- Grep `finished|Loading` in `src/noggit/MapTile.h`
- Read `src/noggit/TileIndex.cpp`
- Read `src/noggit/MapTile.h`
- Read `src/noggit/AsyncObject.h`
- Read `src/noggit/AsyncObject.cpp`

</details>

Investigating a possible data race: UI thread painting the minimap while tiles load or unload on another thread.

<details><summary>4 tool call(s)</summary>

- Read `src/noggit/map_index.hpp`
- Grep `mutex|lock|mTiles` in `src/noggit/map_index.cpp`
- Grep `_mutex` in `src/noggit/map_index.cpp`
- SemanticSearch "Where does MapIndex lock _mutex for tile access?"

</details>

---

## 🧑 User

it is probably expecting a WDL but when it didnt get one, it crashed. let's not do that.

### 🤖 Assistant

Tracing horizon/minimap initialization when the WDL is missing so we can make it safe.

<details><summary>8 tool call(s)</summary>

- Read `src/noggit/map_horizon.hpp`
- Read `src/noggit/map_horizon.cpp`
- Read `src/noggit/ui/minimap_widget.cpp`
- Glob `**/map_horizon*`
- Grep `map_horizon` in `.`
- Glob `**/map_horizon.*`
- Read `src/noggit/map_horizon.h`
- Read `src/noggit/map_horizon.cpp`

</details>

Confirming: early return when the WDL is missing skips `set_minimap`, leaving `_qt_minimap` null; `paintEvent` then calls `drawImage` on it and can crash. Checking callers for a null `index` and other paths that skip `set_minimap`.

<details><summary>5 tool call(s)</summary>

- Grep `map_horizon\(` in `src/noggit`
- Shell `rg "map_horizon\(" "c:\Users\donal\Desktop\noggit-red-upstream\src\noggit" 2>nul`
- Grep `horizon` in `src/noggit/World.cpp`
- Glob `**/World.cpp`
- Read `src/noggit/World.cpp`

</details>

Identifying the issue: when the WDL is missing, the constructor returns early and never calls `set_minimap(index)`, so `_qt_minimap` stays a null `QImage`. The minimap then calls `drawImage` with it, which can crash. Calling `set_minimap(index)` on the missing-WDL path builds the same WDT-based fallback minimap (orange tiles where ADTs exist).

<details><summary>1 tool call(s)</summary>

- StrReplace `src/noggit/map_horizon.cpp`

</details>

Here is what was going wrong and what we changed.

**Cause:** If `World\Maps\<name>\<name>.wdl` is missing, `map_horizon` logged the error and returned immediately. It never called `set_minimap`, so `_qt_minimap` stayed a **default (null) `QImage`**. The map creation wizard still paints the minimap with `painter.drawImage(..., world()->horizon._qt_minimap)`, which is unsafe on a null image and matches the crash coming from `paintEvent`.

**Fix:** On the missing-WDL path, call `set_minimap(index)` when `index` is non-null. That is the same routine used after a successful WDL read: it allocates a 1024×1024 ARGB minimap and fills it from the WDT via `update_minimap_tile` (height colors where WDL has MARE data, orange “has ADT but no WDL cell” where the WDT says there is a tile). So you get a sensible minimap without any WDL file.

```103:114:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\map_horizon.cpp
  if (!Application::NoggitApplication::instance()->clientData()->exists(_filename))
  {
    LogError << "file \"World\\Maps\\" << basename << "\\" << basename << ".wdl\" does not exist." << std::endl;
    // Still build the Qt minimap from the WDT (tile flags) so UI code never draws a null QImage.
    if (index)
    {
      set_minimap(index);
    }
    return;
  }
```

The `tileLoaded` frame in the stack was almost certainly from the same paint: invalid/minimal image state made the failure show up there; the important part was never initializing `_qt_minimap` without a WDL.

Rebuild and try selecting a map that has no `.wdl` again; it should stay up and show the WDT-based minimap instead of crashing.

---

## 🧑 User

build

<details><summary>4 tool call(s)</summary>

- Shell `cmake --build "c:\Users\donal\Desktop\noggit-red-upstream\build" --config Release`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/89acb7c7-30a0-4cf1-abb4-6361193f7778.txt`
- Grep `noggit\.(exe|vcxproj)|Building|error` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/89acb7c7-30a0-4cf1-abb4-6361193f7778.txt`
- Grep `noggit\.exe|noggit\.vcxproj ->` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/89acb7c7-30a0-4cf1-abb4-6361193f7778.txt`

</details>

### 🤖 Assistant

**Release build finished successfully** (exit code 0).

`noggit.exe` was produced here:

`c:\Users\donal\Desktop\noggit-red-upstream\build\bin\Release\noggit.exe`

MSVC reported only existing warnings (e.g. `STRPRODUCTVER` redefinition, `GroundEffectsTool` C4805, linker LNK4286/LNK4098, etc.); there were no errors.
