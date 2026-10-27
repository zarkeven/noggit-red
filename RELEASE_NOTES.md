# Noggit Slop — release notes

Release of 2026-10-18 (branch `cursor/sl-927-client-sync`). Previous drop: 2026-09-21.
Supports WotLK 3.3.5 (monolithic ADT) and Shadowlands 9.2.7 (split ADT) projects.

## New since the last drop

- **LOD terrain**: loads and renders `_lod.adt` for distant tiles; Shadowlands saves write a fresh `_lod.adt`.
- **Road tool**: paints roads with per-zone/expansion texture suggestions.
- **Import map**: stamp a height map, vertex-color map or alpha map image across existing ADT tiles.
  Asks before overwriting and can be undone (Ctrl+Z) until you save.
- **Map backups**: World & Git → Backup World / Revert to Backup snapshots and restores a map's files.
- **Missing models**: M2s and WMOs whose files are not in the client show as a magenta box and can be
  selected, moved or deleted instead of silently vanishing.
- **Git**: closing a map no longer warns about projects outside a Git repository; use World & Git → Git Status.
- **Terrain**: the impassable-slope (climb angle) default is 47°.
- **New Shadowlands maps** get a global `Light.db2` row (cloned from Eastern Kingdoms), so they are not black.

## Fixes in this release

**Saving**
- A tile is only marked saved once its files are actually on disk. Saves blocked by a Git checkout, or
  that fail to write, stay dirty (Ctrl+S, Save All and the live preview auto-save).
- ADT files are written to a temp file and swapped in, so a failed write never truncates the old file.
- Shadowlands split saves build `.adt`, `_tex0` and `_obj0` first and write them together; a problem
  with one no longer leaves the others updated and `_obj0` stale.
- WDL: tiles without horizon data no longer corrupt the MAOF offset table.
- Maps with point/spot lights get a FileDataID for `_lgt.wdt` reserved in the project `listfile.csv`
  when none exists, so the client actually loads the lights.

- Saving only the current tile now clears its unsaved marker.
- DB2 overlays (Map.db2, Light.db2) are written to a temp file and swapped in.
- Re-downloading the community listfile keeps the project's own FileDataIDs (27000000+).

**Git and backups**
- Force Pull warns about any local work it would discard (unpushed commits, uncommitted files),
  not only tiles the remote also changed.
- Map backups include `_lgt.wdt`, `_occ.wdt`, `_fogs.wdt` and `_mpv.wdt`; Revert to Backup also
  reloads the WDL and point lights so the next save doesn't write the old state back.

**Format accuracy (checked against wowlib)**
- MH2O liquids keep their retail LiquidObject id on save; the vertex layout is always read from the
  real data size; exists masks are written at their exact size.
- WotLK saves write proper MCVT/MCNR offsets and 4×4 holes again (high-res holes are SL-only).
- MCSH shadow size field includes the chunk header.

**Stability**
- Asset hot-reload (watching edited M2/WMO/BLP files) is now **off by default** — turn it on in
  Settings. When on, it no longer races the renderer, stalls the texture manager or leaks texture layers.
- One broken particle emitter no longer stops the whole model from loading.

**UI**
- Unfinished buttons are hidden (Light editor delete/port, Point Light "port to light",
  Chunk Groups rotate/flip). Light editor "Duplicate selected" is marked experimental.
- Settings tooltip explains that the MCLQ export option only affects WotLK projects.

## Known limitations

- `_obj1.adt` is copied through on Shadowlands saves, not rebuilt; LOD doodads can show old objects.
- A texture missing from the listfile makes that tile's `_tex0` use filenames (MTEX) instead of
  FileDataIDs; the log names the texture. Add it to `listfile.csv` to fix.
- WotLK ocean foam (MCLQ) has no MH2O equivalent and is lost when saving as Shadowlands.
- WMO terrain cut is a preview only; it does not write terrain holes.
- Legion+ particle colour/alpha tables are not read yet (some retail effects look off).
- A WMO with a missing group file still loads, with that group absent.
- Light.db2 / LightParams editing for Shadowlands is not available yet (only the new-map seed).
- Old `_lgt.wdt` files in ambiguous coordinate spaces are placed by a best-guess heuristic; re-saving
  writes the standard server coordinates.

## Requirements

Windows 10/11 x64 with OpenGL 4.1. Everything else (Qt 5.15 DLLs including Qt5Svg, definitions) ships in the zip.
