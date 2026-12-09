# In a recent BlizzCon panel, Blizzard has confirmed that the impassible angle for…

- Cursor conversation `d299547f-72dc-4004-ad00-3dea4b38aeeb`
- Last activity: 2026-10-01 04:46

---

## 🧑 User

In a recent BlizzCon panel, Blizzard has confirmed that the impassible angle for players is 47 degrees. let's set that to the default.

### 🤖 Assistant

I'll look up where the player impassable slope angle is defined and set the default to 47 degrees.

<details><summary>16 tool call(s)</summary>

- Grep `impassable|impassible|slope.?angle|walkable.?angle|max.?slope|47` in `.`
- Grep `angle` in `src`
- Grep `climb|impassible|impassable_angle|max_angle|slope_angle` in `src`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/rendering/glsl/terrain_frag.glsl`
- Grep `climb_value|856` in `.`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Grep `climb|49 degree|impass` in `docs`
- Grep `climb_value|856|impassible` in `src/noggit`
- Read `src/opengl/types.hpp`
- Grep `climb` in `src/noggit`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/opengl/types.hpp`
- Grep `#include <opengl/types.hpp>|#include <cmath>|#include <math.h>` in `src/noggit/MapView.cpp`
- Read `docs/retail_client_live_update.md`

</details>

The climb overlay’s default is about 49° on the slider and 1 radian in the shader. I’ll point both at 47°, the walkable limit Blizzard confirmed.

<details><summary>12 tool call(s)</summary>

- StrReplace `src/opengl/types.hpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- StrReplace `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Read `src/noggit/ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`
- Shell `cmake --build build --target noggit --config Release`
- CallDynamicTool {"namespace": "cursor", "toolName": "AwaitShell", "arguments": {"shell_id": "946099", "pattern": "error C|error LNK|Build succeeded|noggit.vcxproj ->", "block_u…
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/946099.txt`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/946099.txt`
- CallDynamicTool {"arguments": {"block_until_ms": 180000, "pattern": "error C|error LNK|Build succeeded|\\bnoggit\\.exe", "shell_id": "946099"}, "namespace": "cursor", "toolName…
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/946099.txt`
- CallDynamicTool {"arguments": {"block_until_ms": 120000, "pattern": "exit_code", "shell_id": "946099"}, "namespace": "cursor", "toolName": "AwaitShell"}

</details>

The climb overlay now treats **47°** as the default impassable slope, matching the walk limit Blizzard confirmed at BlizzCon.

- The terrain shader starts at exactly 47° (previously 1 radian, about 57°).
- The Climb toolbar slider and its Reset button use the closest step, 820 milliradians (46.98°), and the label shows **47 degrees**.

Anything steeper than that is marked impassable when View → Climb (`Shift+F2`) is on. The Release build completed successfully.

---

## 🧑 User

let's allow this to send ADT refreshes like Marlamin's map converter does so we can have similar functionality.

### 🤖 Assistant

The climb-angle change is in place. Next I’ll look through how this project reloads ADTs and how Marlamin’s map converter sends those refreshes, so we can match that behavior.

<details><summary>5 tool call(s)</summary>

- Grep `ADT refresh|adt refresh|refreshAdt|ReloadTile|map converter|mapupconverter|Marlamin` in `.`
- Glob `docs/**/*.md`
- Grep `refresh` in `docs`
- Read `docs/retail_client_live_update.md`
- Grep `clientRefresh|RequestMapTileUpdate|Epsilon|live.?update|LiveUpdate|convertOnSave` in `src`

</details>

The docs treat in-game tile reload as MapUpconverter’s job. I’ll read that refresh path and Noggit’s semi-live save so we can plan the same ADT updates from here.

<details><summary>26 tool call(s)</summary>

- Grep `semi.?live|ingame_live|clientRefresh|auto_save|idle_sec` in `src/noggit`
- CallDynamicTool {"namespace": "cursor", "toolName": "WebSearch", "arguments": {"search_term": "MapUpconverter clientRefresh RequestMapTileUpdate EpsilonConnection site:github.c…
- Read `src/noggit/MapView.cpp`
- CallDynamicTool {"arguments": {"url": "https://github.com/search?q=repo%3AModernWoWTools%2FMapUpconverter+clientRefresh&type=code"}, "namespace": "cursor", "toolName": "WebFetc…
- CallDynamicTool {"arguments": {"explanation": "Find the MapUpconverter source files that implement client ADT refresh.", "search_term": "MapUpconverter EpsilonConnection Reques…
- CallDynamicTool {"arguments": {"url": "https://marlamin.github.io/modern-map-making/hot-reloading"}, "namespace": "cursor", "toolName": "WebFetch"}
- CallDynamicTool {"arguments": {"url": "https://api.github.com/search/code?q=repo:ModernWoWTools/MapUpconverter+RequestMapTileUpdate"}, "namespace": "cursor", "toolName": "WebFe…
- CallDynamicTool {"arguments": {"url": "https://github.com/ModernWoWTools/MapUpconverter/tree/main"}, "namespace": "cursor", "toolName": "WebFetch"}
- CallDynamicTool {"arguments": {"explanation": "Locate the Arbiter DLL or Epsilon client refresh protocol that MapUpconverter uses to reload ADTs.", "search_term": "Arbiter DLL …
- CallDynamicTool {"arguments": {"url": "https://github.com/ModernWoWTools/MapUpconverter/tree/main/MapUpconverter.Epsilon"}, "namespace": "cursor", "toolName": "WebFetch"}
- Grep `RequestMapTileUpdate|EpsilonConnection|clientRefresh|Arbiter` in `.`
- CallDynamicTool {"arguments": {"url": "https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/MapUpconverter.Epsilon/MapUpconverter.Epsilon.csproj"}, "namespace":…
- CallDynamicTool {"arguments": {"url": "https://api.github.com/repos/ModernWoWTools/MapUpconverter/contents/MapUpconverter.Epsilon"}, "namespace": "cursor", "toolName": "WebFetc…
- CallDynamicTool {"arguments": {"url": "https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/MapUpconverter.Epsilon/EpsilonConnection.cs"}, "namespace": "cursor"…
- CallDynamicTool {"arguments": {"url": "https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/MapUpconverter.Epsilon/General.proto"}, "namespace": "cursor", "tool…
- CallDynamicTool {"arguments": {"url": "https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/MapUpconverter.Epsilon/CASC.proto"}, "namespace": "cursor", "toolNam…
- CallDynamicTool {"arguments": {"url": "https://api.github.com/repos/ModernWoWTools/MapUpconverter/contents/MapUpconverter"}, "namespace": "cursor", "toolName": "WebFetch"}
- CallDynamicTool {"arguments": {"url": "https://api.github.com/repos/ModernWoWTools/MapUpconverter/contents/MapUpconverter/Epsilon"}, "namespace": "cursor", "toolName": "WebFetc…
- CallDynamicTool {"arguments": {"url": "https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/MapUpconverter/Program.cs"}, "namespace": "cursor", "toolName": "Web…
- CallDynamicTool {"arguments": {"url": "https://api.github.com/repos/ModernWoWTools/MapUpconverter/git/trees/main?recursive=1"}, "namespace": "cursor", "toolName": "WebFetch"}
- Grep `zmq|protobuf|ZeroMQ|NetMQ|38415` in `.`
- Grep `saveChangedForLivePreview|hasLivePreviewWork` in `src/noggit`
- CallDynamicTool {"arguments": {"url": "https://raw.githubusercontent.com/ModernWoWTools/MapUpconverter/main/MapUpconverterGUI/MainWindow.xaml.cs"}, "namespace": "cursor", "tool…
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/map_index.cpp`
- Grep `mapupconverter|mapID|ingame_live` in `src/noggit/ui/windows/settingsPanel`

</details>

---

## 🧑 User

let's have it be that every time the map is saved and it detects a wow.exe or epsilon.exe that is open, it will send a refresh packet to the client after it saves it to the client.

### 🤖 Assistant

The refresh should go out only after a save, and only when `wow.exe` or `epsilon.exe` is running. I’ll check how saves reach the client so the packet is sent at the right moment.

<details><summary>22 tool call(s)</summary>

- Grep `RequestMap|Refresh|MapID|38415` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/c139fa3a-0ce4-45fc-b557-884b8dc61bb2.txt`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.hpp`
- Grep `map_id|MapID|export_map|saveChanged` in `src/noggit`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/agent-tools/c139fa3a-0ce4-45fc-b557-884b8dc61bb2.txt`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Grep `saveTile|unsavedTiles|struct TileIndex` in `src/noggit/map_index.hpp`
- Grep `FetchContent|find_package` in `CMakeLists.txt`
- Grep `_x_|filename|TileIndex` in `src/noggit/map_index.cpp`
- Grep `basename.*index|sprintf.*adt|tile_filename|file_key` in `src/noggit`
- Read `src/noggit/map_index.hpp`
- Grep `EpsilonPatchExporter|GLOB.*noggit|integrations` in `CMakeLists.txt`
- Read `src/noggit/TileIndex.hpp`
- Grep `unsavedTiles|existingTiles` in `src/noggit/map_index.hpp`
- Grep `file\(GLOB|noggit/integrations` in `.`
- Grep `EpsilonPatchExporter.cpp` in `.`
- Grep `add_executable\(noggit|GLOB_RECURSE.*src/noggit` in `.`
- Grep `add_executable\(noggit|src/noggit/integrations` in `.`
- Grep `noggit` in `.`
- Grep `add_executable|SOURCES` in `CMakeLists.txt`
- Grep `noggit` in `CMakeLists.txt`
- Read `CMakeLists.txt`

</details>

#### 📋 Plan: Client ADT refresh

After a map save writes into the Epsilon client patch, if Wow.exe or Epsilon.exe is running, publish the same ROM2 tile-refresh message MapUpconverter uses so the open client reloads those ADTs.

# Send client ADT refresh after save

MapUpconverter does not reload the game by itself. It connects a ZeroMQ publisher to `tcp://127.0.0.1:38415` (the Arbiter/Epsilon DLL already listening inside the client) and sends a two-frame message: topic `ROM2`, then a protobuf `RequestMapTileOperation` ([EpsilonConnection.cs](https://github.com/ModernWoWTools/MapUpconverter/blob/main/MapUpconverter.Epsilon/EpsilonConnection.cs), [General.proto](https://github.com/ModernWoWTools/MapUpconverter/blob/main/MapUpconverter.Epsilon/General.proto)).

Noggit will send that same packet, and only then. It will not inject a DLL or hook `Wow.exe`.

```mermaid
sequenceDiagram
  participant Noggit
  participant Patch as EpsilonPatch
  participant Client as WowOrEpsilon
  Noggit->>Noggit: MapView save writes project ADTs
  Noggit->>Patch: EpsilonPatchExporter.export_map
  Noggit->>Noggit: Wow.exe or Epsilon.exe running
  Noggit->>Client: ROM2 RequestMapTileOperation
```

## When it fires

In [src/noggit/MapView.cpp](src/noggit/MapView.cpp) `MapView::save` (current tile, changed tiles, and save-all):

- Snapshot the tiles about to be written before `changed` is cleared: `unsavedTiles()` for changed, the camera tile for current, `existingTiles()` for all.
- Keep the existing project save, then [EpsilonPatchExporter::export_map](src/noggit/integrations/EpsilonPatchExporter.cpp).
- Make `export_map` return whether the patch write succeeded. Only if it did, and `Wow.exe` or `Epsilon.exe` is running (case-insensitive process snapshot), publish the refresh for those tiles.
- An empty tile list, a skipped export (epsilon integration off, map name mismatch, write error), or no matching process does not send anything. A failed socket send is logged and does not fail the save.
- Semi-live preview stays as it is. It writes project ADTs only and does not save into the client patch.

## Packet

Match the convert-on-save encoding, not the manual full-map button (that one swaps X/Y and stops at 62).

- Map id: `World::getMapID()` (the teleport / Map.db2 id).
- Tile id: `tile.z * 64 + tile.x`, because files are `{map}_{x}_{z}.adt` and MapUpconverter uses `tileY * 64 + tileX`.
- Flags `0x7` on each tile: reload terrain, texture, and objects (`0x1 | 0x2 | 0x4`). LOD (`0x8`) is not sent.
- Protobuf is proto2 and small enough to encode by hand: field 1 `mapID`, then repeated field 2 tile ids, then repeated field 3 flags. No protobuf library.

## Transport

New [src/noggit/integrations/ClientTileRefresh.cpp](src/noggit/integrations/ClientTileRefresh.cpp) (picked up by the existing `collect_files` glob). Qt Network is already linked.

- Keep one publisher socket for the process, same as MapUpconverter’s static `PublisherSocket`. Connect to `127.0.0.1:38415` on first use, ZMTP 3.1 NULL handshake as `PUB`, then multipart frames `ROM2` + protobuf. Reconnect if a later send fails.
- Process check uses `CreateToolhelp32Snapshot` / `Process32NextW` for `Wow.exe` and `Epsilon.exe`.

Turn MapUpconverter’s own `clientRefresh` off when using this, or the client reloads twice.

Update the “Noggit does not implement RequestMapTileUpdate” note in [docs/retail_client_live_update.md](docs/retail_client_live_update.md) so it describes this save-time send.


---

## 🧑 User

Send client ADT refresh after save

Implement the plan as specified, it is attached for your reference. Do NOT edit the plan file itself.

To-do's from the plan have already been created. Do not create them again. Mark them as in_progress as you work, starting with the first one. Don't stop until you have completed all the to-dos.

### 🤖 Assistant

I'll start with the save path and the Epsilon export result, then add the client refresh sender that publishes after a successful patch write.

<details><summary>9 tool call(s)</summary>

- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/MapView.cpp`
- Read `src/noggit/MapView.cpp`
- Grep `export_map\(` in `.`
- CallDynamicTool {"namespace": "cursor", "toolName": "TodoWrite", "arguments": {"merge": true, "todos": [{"id": "snapshot-tiles", "content": "Snapshot saved tiles in MapView::sa…
- Read `docs/retail_client_live_update.md`
- Grep `export_map` in `src`
- Grep `return;` in `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/MapView.cpp`

</details>

The save already writes the Epsilon patch. I’ll make that export report success, then publish the same tile-refresh message MapUpconverter sends when the client is running.

<details><summary>37 tool call(s)</summary>

- StrReplace `src/noggit/integrations/EpsilonPatchExporter.hpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Write `src/noggit/integrations/ClientTileRefresh.hpp`
- Write `src/noggit/integrations/ClientTileRefresh.cpp`
- Grep `return|bool EpsilonPatchExporter::export_map|void EpsilonPatchExporter::export_map` in `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/integrations/EpsilonPatchExporter.cpp`
- Read `src/noggit/integrations/EpsilonPatchExporter.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `src/noggit/MapView.cpp`
- StrReplace `docs/retail_client_live_update.md`
- StrReplace `docs/retail_client_live_update.md`
- StrReplace `docs/retail_client_live_update.md`
- StrReplace `docs/retail_client_live_update.md`
- StrReplace `docs/retail_client_live_update.md`
- StrReplace `src/noggit/integrations/ClientTileRefresh.cpp`
- StrReplace `src/noggit/integrations/ClientTileRefresh.cpp`
- Read `src/noggit/MapView.cpp`
- Shell `cmake --build build --target noggit --config Release`
- CallDynamicTool {"arguments": {"block_until_ms": 180000, "pattern": "error C|error LNK|ClientTileRefresh|noggit.exe", "shell_id": "234509"}, "namespace": "cursor", "toolName": …
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/234509.txt`
- CallDynamicTool {"arguments": {"block_until_ms": 300000, "pattern": "error C[0-9]|error LNK|noggit.vcxproj ->", "shell_id": "234509"}, "namespace": "cursor", "toolName": "Await…
- Grep `error C|error LNK|ClientTileRefresh.cpp` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/234509.txt`
- Grep `ClientTileRefresh|noggit.vcxproj ->` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/234509.txt`
- Grep `function\(collect_files|macro\(collect_files|verify_globs` in `.`
- Grep `collect_files` in `.`
- Read `cmake/cmake_function.cmake`
- Grep `ClientTileRefresh` in `build/noggit.vcxproj`
- Read `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/234509.txt`
- Shell `cmake --build build --target noggit --config Release`
- CallDynamicTool {"arguments": {"block_until_ms": 180000, "pattern": "error C[0-9]|error LNK|noggit.vcxproj ->", "shell_id": "234510"}, "namespace": "cursor", "toolName": "Await…
- Grep `error C|error LNK|ClientTileRefresh.cpp` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/234510.txt`
- CallDynamicTool {"arguments": {"block_until_ms": 120000, "shell_id": "234510"}, "namespace": "cursor", "toolName": "AwaitShell"}
- Grep `ClientTileRefresh|EpsilonPatchExporter.cpp|warning C` in `C:/Users/donal/.cursor/projects/c-Users-donal-Desktop-noggit-red-upstream/terminals/234510.txt`
- CallDynamicTool {"arguments": {"merge": true, "todos": [{"id": "snapshot-tiles", "status": "completed"}, {"id": "refresh-sender", "status": "completed"}, {"id": "export-result"…

</details>

A full map save now asks a running client to reload the tiles that were just written into the Epsilon patch.

After **Ctrl+S** (current tile, changed tiles, or save all) successfully updates the patch, Noggit checks for **Wow.exe** or **Epsilon.exe**. If either is open, it publishes the same `ROM2` tile-refresh message MapUpconverter uses, to `127.0.0.1:38415`. Each saved tile is sent as `Y * 64 + X` with flags `0x7` (terrain, texture, and objects). If the patch write fails, the tile list is empty, or neither process is running, nothing is sent. A socket failure is logged and does not fail the save.

Semi-live preview is unchanged: it only writes project ADTs and does not refresh the client. Leave MapUpconverter’s own **clientRefresh** off, or the client reloads twice. The Release build completed successfully.

---

## 🧑 User

Briefly inform the user about the task result and perform any follow-up actions (if needed). If there's no follow-ups needed, don't explicitly say that.

### 🤖 Assistant

The first Release build failed because the new refresh source was added while that build was already running, so it never got linked. The rebuild after that completed successfully, and the save-time client refresh is in the current binary.
