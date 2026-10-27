# Retail client live update vs Noggit

Public-source notes only. This document does **not** reverse-engineer `Wow.exe`.
LiveUpdate protocol details are unpublished; the ceiling is Lua-exported CVars and
commands, wowdev wiki, and on-the-record Blizzard interviews.

People mix three different systems. They are not the same feature.

```
WoWEdit (internal app)
  └─ LiveUpdate (unpublished) ─?─► local game client
                                        │
Retail Wow.exe                          │
  └─ CVars / console commands           │
        ├─ hotReloadModels (M2, bin folder)
        ├─ GxRestart / RestartGx (graphics reset)
        └─ reloadUI (FrameXML / addons)
Noggit
  ├─ in-memory World mutation → MapView::invalidate
  ├─ Semi-live ADT auto-save → MapUpconverter convertOnSave
  └─ Ctrl+S Epsilon patch write → ROM2 tile refresh when Wow.exe or Epsilon.exe is open
```

## 1. `hotReloadModels` (engine CVar)

Still present in the current retail Lua dump
([Ketho `CVars.lua` live](https://github.com/Ketho/BlizzardInterfaceResources/blob/live/Resources/CVars.lua)):

| Field | Value |
| --- | --- |
| Default | `1` (on) |
| Category | Graphics |
| Help text (unchanged since at least 7.0.3 public dumps) | *Allow an active model to be reloaded when a new version is detected in the bin folder. If this is disabled, the model data will only be refreshed after all game objects using the model are deleted.* |

Related public CVar: `forceLODCheck` — skip DBC LOD count and scan the folder for M2 `.skin` profiles.

What the help text implies:

- Scope is **models** (M2), not ADT / WMO / lights / DB2.
- Detection is a **newer file in a “bin folder”** — Blizzard-internal layout language, not documented as a retail CASC overlay path.
- Disabled path is refcount-based: wait until every user of the model is gone, then reload. That matches a cached `Model*` with GPU buffers, not a live terrain editor.

What is **not** documented: poll vs mtime vs size, exact folder, whether WMO/BLP are included, interval, thread, or how CASC vs loose files interact on a player install.

In a shipped retail CASC install there is normally nothing writable in a “bin folder” of M2s, so this CVar is almost certainly a **dev-pipeline leftover** that still registers in retail. Public dumps do not prove it does useful work for players.

## 2. `GxRestart` / `RestartGx` (graphics reset, not asset authoring)

Still in the same Ketho dump as a **command** (`GxRestart`, empty help). Warcraft Wiki:
[`/console gxRestart`](https://warcraft.wiki.gg/wiki/MACRO_console) / Lua
[`RestartGx()`](https://warcraft.wiki.gg/wiki/API_RestartGx) restarts the **graphics engine**
without reloading UI.

wowdev [Terrain](https://wowdev.wiki/Terrain) notes that after ADT data in memory is
changed, you must leave tile range or `GXRestart` to see it. That is **streaming-cache
invalidation folklore**, not a documented LiveUpdate API and not a map editor.

Noggit’s closest analog is **File → Reload tile (Shift+J)** (`World::reload_tile`): drop the
in-memory ADT and load it again from disk. That **discards unsaved tile edits**, same class
of operation as “leave the tile / restart graphics,” not a live brush.

## 3. WoWEdit **LiveUpdate** (the real “see edits in the game”)

Gary Platner (Cataclysm-era interview,
[Hive reprint](https://www.hiveworkshop.com/threads/terraining-in-wow-interview-with-gary-platner.183261/)):
artists used to “level build” then run the game; **LiveUpdate** lets WoWEdit run
**alongside** a local client so terrain/doodad moves appear in-game because WoWEdit’s
viewport is close but not exact.

[wowdev WoWEdit](https://wowdev.wiki/WoWEdit) documents the **separate** editor UI
(terrain, water, textures, doodads, point/spot lights, “match in-game view”, climb viz,
cheezy vs game lights). It is **not shipped in retail**. No public protocol, port, packet,
or CVar named `LiveUpdate`.

Retail Lua `C_Console.GetAllCommands` dump has **no** LiveUpdate command.

Noggit is the editor viewport. On a full save it can also ask a running client to reload tiles (see below). It does not hook `Wow.exe`.

### Semi-live in-game preview (MapUpconverter)

Marlamin’s [MapUpconverter](https://github.com/ModernWoWTools/MapUpconverter) is the public analog of WoWEdit LiveUpdate for modern clients:

1. Noggit writes WotLK-style `.adt` files into the project (`inputDir`).
2. MapUpconverter `convertOnSave` watches `*.adt` `LastWrite` and converts to 7.3.5 / 8.3 / 9.2.7 split ADTs, then updates an Epsilon or Arctium patch.
3. Optional `clientRefresh` (experimental, **external Epsilon DLL**, not shipped in Noggit) asks the running client to reload those tiles. See MapUpconverter’s `clientRefresh` setting and [modern-map-making](https://marlamin.github.io/modern-map-making/). Turn that setting off if Noggit’s own save-time refresh is on, or the client reloads twice.

Noggit’s **File → Semi-live in-game preview** is step 1 only. Changed tiles are written as soon as an edit ends (mouse up, no current undo action), and every *Settings → MapUpconverter → Live preview interval while editing* (default 0.5 s) during a stroke. No save dialogs, no undo purge, no git commit.

That auto-save is a **thin** path: it encodes only dirty loaded ADTs, and writes `{map}_lights.json` / `_lgt.wdt` only when lights actually changed (lights-only edits bump those ADT mtimes so MapUpconverter still fires). It skips WDT, UID, horizon/minimap, git checkout, Epsilon export, and WDL. Tiles it wrote still count as unsaved, so **Ctrl+S** still does that work for them (WDT, UID, horizon, minimap regeneration, lights round-trip verify, git).

For live preview, use MapUpconverter’s `clientRefresh: true`. It reloads the tile after it has converted it into the patch. Noggit does not send a refresh from the live path, because the patch is not current yet at that moment.

After **Ctrl+S** (current tile, changed tiles, or save all) successfully writes the Epsilon patch, Noggit publishes the same `ROM2` `RequestMapTileOperation` MapUpconverter’s `EpsilonConnection.RequestMapTileUpdate` uses, when `Wow.exe` or `Epsilon.exe` is running. The publisher connects to `tcp://127.0.0.1:38415`. Tile id is `Y * 64 + X` from `{map}_{X}_{Y}.adt`, with flags `0x7` (terrain, texture, objects). Noggit does not inject a DLL or hook `Wow.exe`. Semi-live preview does not send this packet: it never writes the client patch. Keep MapUpconverter running with `convertOnSave: true` and `clientRefresh: true`. With Noggit’s Epsilon export also on, Ctrl+S then reloads twice: once from Noggit (possibly before conversion finishes) and once from MapUpconverter.

## 4. Other “reload” that is not world editing

- `/reload` / `reloadUI` — FrameXML / addons only
- Server **DB2 hotfixes** → `DBCache.bin` ([wowdev ADB](https://wowdev.wiki/ADB)) — not “edit a file and F5”
- UI DebugTools (`/fstack`, `/etrace`, `/dump`) — Lua only
- Edit Mode / housing decor — HUD / housing, not continent ADT

## Not documented (do not invent)

- LiveUpdate wire protocol, port, or packet format
- The retail path of the “bin folder” named in `hotReloadModels`
- Any CVar that hot-reloads ADT, WMO, lights, or DB2 from disk
- A player-facing in-client world editor equivalent to WoWEdit
- How (or whether) `hotReloadModels` interacts with CASC on a normal install

## Noggit live-edit (different architecture)

Noggit mutates in-memory `World` / `MapTile` / `Sky` state, then dirty-flags GPU buffers
on the next draw. Viewport refresh is `MapView::invalidate()` (`_needs_redraw`).

| Domain | Immediate path | Persist / reload |
| --- | --- | --- |
| Terrain, alphamap, MCCV, holes | `World::change*` → `MapChunk::registerChunkUpdate` → `TileRender` upload | `mapIndex.setChanged` for save |
| Water | `tagUpdate` → `LiquidRender` | same |
| M2 / WMO **instances** | mutate transform, `updateTiles*` | instance list is in-memory |
| Zone lights | `LightEditor` → `Skies::force_update()` | explicit DBC save |
| Point lights | `applyWorkingCopyToWorld` → UBO | `persistPointLightsToDisk` |
| Tile from disk | **Shift+J** `World::reload_tile` — destructive vs unsaved edits | — |
| Overlay M2 / WMO / BLP | `AssetHotReloader` mtime poll of **project overlay** files for **active** cache entries, then in-place GPU unload + `AsyncLoader` requeue (BLP reloads CPU on the GL thread via `blp_texture::unload`) | does **not** call `reload_tile` |
| Semi-live in-game preview | Editor menu toggle: idle auto-save of dirty ADTs | MapUpconverter `convertOnSave` (no client refresh from Noggit) |
| Save into the Epsilon patch | **Ctrl+S** `EpsilonPatchExporter` | `ROM2` tile refresh when `Wow.exe` or `Epsilon.exe` is running |

`AssetHotReloader` is an analog of the public `hotReloadModels` help text (reload an
**active** model when a newer overlay file appears), not a clone of unpublished client
code. Companion WMO group files listed in `GFID` are also polled so a group `.wmo` save
reloads the root.

## WoWEdit public toggles → Noggit View

Names on the left are from [wowdev WoWEdit](https://wowdev.wiki/WoWEdit) (status-bar /
tooltip text). Noggit wiring is `MapView` View menu plus
`ui/tools/ViewToolbar/Ui/ViewToolbar.cpp`.

| WoWEdit (public wiki) | Noggit |
| --- | --- |
| Toggle view settings to match in game view | Commented-out View → Game View (`_game_mode_camera`) |
| Turn Grids on/off | View → Lines (`F7`); hole grid is Hole lines (`Shift+F1`); minimap ADT borders |
| Show Area Share mappings | No direct toggle |
| Show the number of textures painted on terrain | View toolbar → Texture layer count per chunk (`_draw_texture_layer_count_overlay`) |
| Show terrain texture | View → Tileset (`Shift+F5`) |
| Show terrain vertex color | View → Vertex Color (`Shift+F3`) |
| Turn Distance Fog on/off | View → Draw fog (`F12`) |
| Turn Active Doodads on/off | No separate “active doodad” toggle; animations are View → Toggle Animation (`F11`) |
| Turn Doodads on/off | View → Doodads (`F1`) |
| Show / Hide WMO groups | View → WMOs (`F6`); toolbar also has WMO doodads (`F2`) and WMO exterior |
| Show / Hide WMO Invisible Collision | Debug → Occlusion boxes / WMO terrain cut planes (approximate) |
| Turn Compass display on/off | No compass overlay |
| Turn the display of Shadows on/off | View → Baked Shadows (`Shift+F4`); Realtime shadows (M2 / WMO) |
| Switch between real game lights and cheezy lights | No “cheezy lights” toggle; sky/point lights are the live lighting path |
| Show point/spot lights on/off | View toolbar → Point/Spot Lights |
| Show point/spot light markers on/off | View toolbar → Point/Spot Light Visualization |
| Show Volume Fog Scene Objects on/off | View → Draw volumetric fog |
| Turn on/off display of Water | View → Water (`F4`) |
| Turn on/off display of Ocean | No ocean-only draw toggle (ocean is a liquid type under Water) |
| View Sea Level | View → Sea level (y = 0) (`Shift+F8`) |
| View Deep-Water Level | No dedicated plane |
| View Death Plane | No dedicated plane |
| View impassable polygons based on angle | View → Climb (`Shift+F2`) |
| View Sky | View → Draw Sky |
| Toggle Wireframe Mode | View → Wireframe (`F10`) |
| Show all doodads in wireframe mode | No doodad-only wireframe |
| Show Animations | View → Toggle Animation (`F11`) |
| Turn on/off terrain | View → Terrain (`F3`) |
| Show All Terrain | No separate “show all terrain” (unloaded tiles stay unloaded) |
| View Terrain Normals | No dedicated overlay |
| View Pathing | Climb overlay is slope-based, not navmesh |
| View Detail Doodads | No ground-effect-only visibility toggle on the View menu |
| View Flight Bounds | View → Flight Bounds (`_draw_mfbo`) |
| Sound Points | View toolbar → Sound Emitters |

Noggit extras with no WoWEdit wiki name: hole lines, contours, water specular (client
`specular` cvar A/B), auto water opacity, WMO terrain cut, hidden models, models with box,
skybox, FPS camera, camera collision, detail infos (`F8`).
