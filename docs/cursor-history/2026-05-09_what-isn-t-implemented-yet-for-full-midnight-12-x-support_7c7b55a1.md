# what isn't implemented yet for full midnight (12.x) support?

- Cursor conversation `7c7b55a1-24fd-4a2f-befd-a3ec4e788ba5`
- Last activity: 2026-05-09 18:17

---

## 🧑 User

what isn't implemented yet for full midnight (12.x) support?

### 🤖 Assistant

Searching the codebase for Midnight / 12.x support and gaps.

<details><summary>38 tool call(s)</summary>

- SemanticSearch "Where is Midnight or 12.x client version supported or checked?"
- Grep `midnight|12\.x|VERSION_MIDNIGHT|ClientVersion.*12` in `.`
- Grep `ClientVersion|GameVersion|BUILD_|EXPANSION|12\.0|WDC4|wdc4` in `src`
- SemanticSearch "WoW client version enum or map format version"
- Read `src/external/blizzard-archive-library/include/ClientData.hpp`
- Read `src/noggit/project/ApplicationProject.h`
- Read `src/noggit/project/ApplicationProject.cpp`
- Grep `MIDNIGHT|midnight|Midnight` in `.`
- Read `src/noggit/adt/AdtTileReader.hpp`
- Read `src/noggit/MapHeaders.h`
- Grep `MIDNIGHT` in `src/noggit/project`
- Read `src/noggit/project/ApplicationProject.cpp`
- Read `src/external/blizzard-database-library/include/flags/TableFormatSignatures.h`
- Read `src/external/blizzard-database-library/src/readers/BlizzardTableReaderFactory.cpp`
- Read `src/noggit/MapTile.cpp`
- SemanticSearch "Where is split ADT merged or loaded for Legion retail?"
- Grep `merge_split_adt|split.?adt|MAID` in `src`
- Read `src/external/blizzard-database-library/src/readers/wdc3/WDC3TableReader.cpp`
- Grep `TODO|FIXME|not implemented|unsupported|NYI` in `src/noggit`
- Grep `saveTile|writeTile|save\(.*adt` in `src/noggit/MapTile.cpp`
- Read `src/noggit/application/Configuration/NoggitApplicationConfiguration.hpp`
- Read `src/noggit/ui/windows/projectCreation/NoggitProjectCreationDialog.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `fdid|FileDataID|modern_name|MTEX` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `writeFile|saveTo|split|maid` in `src/noggit/MapTile.cpp`
- Read `src/noggit/MapTile.cpp`
- Grep `MDDF_ENTRY_IS_FILEDATA_ID|mFlags|0x40` in `src/noggit`
- Read `src/noggit/MapTile.cpp`
- Read `src/noggit/map_index.cpp`
- Read `src/noggit/project/ApplicationProjectReader.cpp`
- Grep `WDC` in `src/external/blizzard-database-library`
- Grep `WDC` in `src/external/blizzard-database-library`
- Grep `WDC3|WDC5` in `.`
- Grep `WDC5` in `.`
- Grep `WDC5_FMT` in `.`

</details>

Here’s what the codebase indicates about **“Midnight” (12.x retail) vs full support**, based on how projects load and how ADTs/DB2 are handled.

## Midnight is mostly “SL retail path,” not its own archive stack

`ProjectVersion::MIDNIGHT` exists for projects/UI, but opening a Midnight project uses the **same** archive mode as Shadowlands (`ClientVersion::SL`). There is **no** separate `ClientVersion` for 12.x—only `WOTLK` and `SL`.

```70:80:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\project\ApplicationProject.cpp
    BlizzardDatabaseLib::Structures::Build client_build("3.3.5.12340");
    auto client_archive_version = BlizzardArchive::ClientVersion::WOTLK;
    auto client_archive_locale = BlizzardArchive::Locale::AUTO;
    if (project->projectVersion == ProjectVersion::SL
        || project->projectVersion == ProjectVersion::MIDNIGHT)
    {
      client_archive_version = BlizzardArchive::ClientVersion::SL;
      // Same DB build baseline as SL until definitions target newer builds; CASC/listfile path is what matters for maps.
      client_build = BlizzardDatabaseLib::Structures::Build("9.1.0.39584");
      client_archive_locale = BlizzardArchive::Locale::enUS;
    }
```

So “full Midnight support” is **not** implemented at the level of a dedicated client version or a **12.x-matching DB build**—the comment flags that DB definitions are still tied to an **SL-era build**.

## DB2 / WDC5: acknowledged shortcut

The DB library explicitly treats **WDC5** like **WDC3** for parsing. That may work for the small subset of columns Noggit reads today, but it is **not** a guarantee of correctness for all Midnight DB2 layouts or future header/section differences.

```6:12:c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-database-library\include\flags\TableFormatSignatures.h
        struct TableFormatSignatures
        {
            static const unsigned int WDC3_FMT_SIGNATURE = 0x33434457;
            // Retail DB2 variants; WDC5 is used by modern clients (e.g. Midnight).
            // Our current reader can treat WDC5 like WDC3 for the fields we use.
            static const unsigned int WDC5_FMT_SIGNATURE = 0x35434457;
```

```9:14:c:\Users\donal\Desktop\noggit-red-upstream\src\external\blizzard-database-library\src\readers\BlizzardTableReaderFactory.cpp
			if (Extension::String::Compare(formatSignature, std::string("WDC3")))
				return std::make_shared<WDC3TableReader>(streamReader, versionDefinition);
			if (Extension::String::Compare(formatSignature, std::string("WDC5")))
				return std::make_shared<WDC3TableReader>(streamReader, versionDefinition);
```

Anything beyond “works for our current DBD fields” for **true 12.x DB2** would still be **unfinished / unproven** here.

## ADT **loading** is fairly retail-aware; **saving** is not

**Load:** tiles can merge **split ADTs** (`root` / `tex0` / `obj0` / `obj1`) when MAID provides FDIDs, resolve **MTEX as FDID pairs**, and resolve models/WMOs via **FileDataID flags** when present.

**Save:** always builds **one** classic-style ADT:

- Forces **`MVER` = 18** (not “whatever the tile had on disk”).
- Writes **path-string** MTEX/MMDX/MWMO, not FDID-style MTEX or FDID name lists.
- Sets **MDDF `flags = 0`** (never sets the retail FileDataID flag), so saved tiles don’t round-trip the same encoding retail often uses.

```1158:1168:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.cpp
    lMDDF_Data[lID].nameID = filename_to_offset_and_name->second.nameID;
    lMDDF_Data[lID].uniqueID = model->uid;
    lMDDF_Data[lID].pos[0] = model->pos.x;
    lMDDF_Data[lID].pos[1] = model->pos.y;
    lMDDF_Data[lID].pos[2] = model->pos.z;
    lMDDF_Data[lID].rot[0] = model->dir.x;
    lMDDF_Data[lID].rot[1] = model->dir.y;
    lMDDF_Data[lID].rot[2] = model->dir.z;
    lMDDF_Data[lID].scale = (uint16_t)(model->scale * 1024);
    lMDDF_Data[lID].flags = 0;
```

- Writes **only** to `_file_key` as a single buffer—there is **no** implementation here that **re-splits** terrain/objects/textures or updates **MAID** to match. After a save on a MAID/split layout, **root vs `_tex0`/_obj*` streams can be inconsistent** with what the client expects.

```1290:1296:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.cpp
  {
    BlizzardArchive::ClientFile f(_file_key, Noggit::Application::NoggitApplication::instance()->clientData()
      , BlizzardArchive::ClientFile::NEW_FILE);
    // \todo This sounds wrong. There shouldn't *be* unused nulls to
    // begin with.
    f.setBuffer(lADTFile.data_up_to(lCurrentPosition)); // cleaning unused nulls at the end of file
    f.save();
```

So for **full Midnight (12.x) editing workflows**, the big missing piece is a **retail-faithful save path** (FDIDs, optional splits, MAID/WDT coherence, and whatever MVER/chunk rules 12.x expects).

## Other gaps called out in code

- **MTFX** saving is explicitly disabled behind `#if 0` with a `\todo`—texture-effect data isn’t saved through that path.

```1268:1288:c:\Users\donal\Desktop\noggit-red-upstream\src\noggit\MapTile.cpp
  //! \todo Do not do bullshit here in MTFX.
#if 0
  if (!mTextureEffects.empty()) {
    //! \todo check if nTexEffects == nTextures, correct order etc.
    ...
  }
#endif
```

- **Listfile / build**: FDID resolution depends on a good `listfile.csv` and optional wow.export URL + **build** config; wrong build → wrong paths for FDIDs (operational, but part of “works on real 12.x data”).

---

**Bottom line:** Midnight support today is mainly **“open retail CASC + read split/FDID ADTs like SL”**, while **full 12.x support** still needs **accurate DB build/definitions**, **verified WDC5 (and any newer DB2 formats)** where used, and especially a **save/export story** that matches retail ADT encoding (FDIDs, splits/MAID, MVER/chunk expectations)—none of which are fully implemented in the save pipeline as it stands.
