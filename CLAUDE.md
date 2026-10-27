# noggit-red-upstream

Fork of Noggit Red, a World of Warcraft map editor (C++ / Qt / OpenGL), built with CMake/MSVC on Windows.

## Save tokens

- Start from `docs/CODE_MAP.md`: it says which file owns each subsystem. Don't explore the tree to find out.
- `MapView.cpp`, `World.cpp`, `WorldRender.cpp`, `MapChunk.cpp` and others are 2.5k–7.5k lines.
  Grep for the symbol, then Read only that line range (`offset`/`limit`), never the whole file.
- `.ignore` hides `src/external/`, `dist/`, `src/db2/*.csv` and `docs/cursor-history/` from repo-wide Grep/Glob.
  To search them, pass the folder as `path`. Never Read `dist/listfile/` or the DB2 CSVs whole (MBs each).
- Prefer Grep `output_mode: "files_with_matches"` or `count` first; ask for `content` once you know where to look.
- Let the Stop hook do routine builds; it prints only de-duplicated compiler errors. If you build mid-task,
  filter the output (e.g. `| Select-String ' error '`) instead of reading the full MSBuild log.

## Past work (from Cursor)

`docs/cursor-history/` holds every earlier Cursor agent conversation for this repo, converted to Markdown.
`docs/cursor-history/README.md` is the index (date, topic, size). Before starting on a feature or bug, grep
that folder (pass it as the Grep `path`; it is excluded from repo-wide searches) for related work (e.g. fog, liquid/MH2O, LOD, particles, point lights, doodad sets, split ADTs,
multi-user editing) to pick up earlier decisions, plans and dead ends instead of rediscovering them.
Note: Cursor did not save tool output, so those files show what was asked, planned and said, plus which
files were read or edited, but not command results.

## Build after every iteration (automatic, numbered)

A Stop hook (`.claude/settings.json` -> `tools/auto-build.ps1`) runs
`cmake --build build --target noggit --config Release` whenever a turn ends and files under
`src/`, `resources/`, `cmake/` or `CMakeLists.txt` changed since the last successful build.

- Each build gets a number. `build_number.txt` holds the number the **next** build will get (started at 4000);
  it only advances when a build succeeds, so failed builds do not use up numbers.
  The number shows in the window title, the About box and the log (`Noggit::BuildInfo` in `src/noggit/BuildInfo.*`).
- Do not edit `build_number.txt` by hand or bump it yourself; the hook owns it.
- If the build fails, the hook sends the errors back so you can fix them in the same turn.
- You can still build manually mid-task to check errors; the hook will do the numbered build at the end.
- If `build/` does not exist yet, configure first: `cmake -S . -B build` (the hook skips until it exists).

## wowlib is the format oracle

For everything about WoW client data layouts, decode/encode semantics, chunk structures and related
heuristics, treat the local wowlib clone as the authoritative reference:
`C:\Users\donal\Desktop\wowlib` ([skarndev/wowlib](https://github.com/skarndev/wowlib)).

1. Read wowlib first before changing ADT/WDT/WDL/WMO/M2/BLP/DB2/liquid/chunk readers, writers, or "compatibility" heuristics.
2. Port behavior into this tree; do not link wowlib (C++26 / different stack). Match its documented semantics (field meaning, scales, resolve rules).
3. Do not paper over decode bugs with shaders, texture fallbacks, or visual hacks when the root cause is wrong binary interpretation.
4. When wowlib and existing Noggit disagree, prefer wowlib unless there is a clear Noggit-specific editor need (then document why).

High-signal liquid facts:
- MH2O `UVMapEntry`: stored `u16` values are divided by 8 in shaders (not 255).
- LiquidObject LVF resolve: exact bytes-per-vertex `1 / 5 / 8 / 9` only; use vertex-block size from MH2O offset gaps (`block_end`), not "rest of ADT file".
- MCLQ ocean "foam" is a flow byte, not the main albedo.

Prefer `docs/sl_927_client_data.md` for project notes, but wowlib headers under `src/wowlib/formats/` win on binary layout questions.
