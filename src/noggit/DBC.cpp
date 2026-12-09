// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/DBC.h>
#include <noggit/Log.h>
#include <noggit/MapHeaders.h>
#include <noggit/Misc.h>
#include <noggit/application/Utils.hpp>
#include <noggit/project/CurrentProject.hpp>
#include <blizzard-archive-library/include/ClientData.hpp>
#include <blizzard-database-library/include/BlizzardDatabase.h>
#include <blizzard-database-library/include/BlizzardDatabaseTable.h>
#include <Exception.hpp>

#include <cctype>
#include <string>
#include <unordered_map>

AreaDB gAreaDB;
AreaTriggerDB gAreaTriggerDB;
MapDB gMapDB;
LoadingScreensDB gLoadingScreensDB;
LightDB gLightDB;
LightParamsDB gLightParamsDB;
LightSkyboxDB gLightSkyboxDB;
LightIntBandDB gLightIntBandDB;
LightFloatBandDB gLightFloatBandDB;
GroundEffectDoodadDB gGroundEffectDoodadDB;
GroundEffectTextureDB gGroundEffectTextureDB;
TerrainTypeDB gTerrainTypeDB;
LiquidTypeDB gLiquidTypeDB;
LiquidMaterialDB gLiquidMaterialDB;
SoundProviderPreferencesDB gSoundProviderPreferencesDB;
SoundAmbienceDB gSoundAmbienceDB;
ZoneMusicDB gZoneMusicDB;
ZoneIntroMusicTableDB gZoneIntroMusicTableDB;
SoundEntriesDB gSoundEntriesDB;
SoundEntriesAdvancedDB gSoundEntriesAdvancedDB;
WMOAreaTableDB gWMOAreaTableDB;

void OpenDBs(std::shared_ptr<BlizzardArchive::ClientData> clientData)
{
  Log << "Opening client DBCs..." << std::endl;

  try
  {
    gAreaDB.open(clientData);
    gAreaTriggerDB.open(clientData);
    gMapDB.open(clientData);
    gLoadingScreensDB.open(clientData);
    gLightDB.open(clientData);
    gLightParamsDB.open(clientData);
    gLightSkyboxDB.open(clientData);
    gLightIntBandDB.open(clientData);
    gLightFloatBandDB.open(clientData);
    gGroundEffectDoodadDB.open(clientData);
    gGroundEffectTextureDB.open(clientData);
    gTerrainTypeDB.open(clientData);
    gLiquidTypeDB.open(clientData);
    gLiquidMaterialDB.open(clientData);
    gSoundProviderPreferencesDB.open(clientData);
    gSoundAmbienceDB.open(clientData);
    gZoneMusicDB.open(clientData);
    gZoneIntroMusicTableDB.open(clientData);
    gSoundEntriesDB.open(clientData);
    gSoundEntriesAdvancedDB.open(clientData);
    gWMOAreaTableDB.open(clientData);
  }
  catch (BlizzardArchive::Exceptions::FileReadFailedError const& e)
  {
      LogError << e.what() << std::endl;
  }
  catch (...)
  {
      LogError << "OpenDBs() : unhandled exception" << std::endl;
  }

}

std::optional<std::uint32_t> resolveSoundEntryId(std::uint32_t mcse_sound_id)
{
  if (mcse_sound_id == 0)
  {
    return std::nullopt;
  }

  try
  {
    SoundEntriesAdvancedDB::Record const advanced = gSoundEntriesAdvancedDB.getByID(mcse_sound_id);
    std::uint32_t const sound_entry_id = advanced.getUInt(SoundEntriesAdvancedDB::soundEntryID);
    if (sound_entry_id != 0)
    {
      return sound_entry_id;
    }
  }
  catch (SoundEntriesAdvancedDB::NotFound)
  {
  }

  try
  {
    gSoundEntriesDB.getByID(mcse_sound_id);
    return mcse_sound_id;
  }
  catch (SoundEntriesDB::NotFound)
  {
  }

  return std::nullopt;
}

std::optional<std::uint32_t> findSoundEntriesAdvancedId(std::uint32_t sound_entry_id)
{
  if (sound_entry_id == 0)
  {
    return std::nullopt;
  }

  for (auto& record : gSoundEntriesAdvancedDB)
  {
    if (record.getUInt(SoundEntriesAdvancedDB::soundEntryID) == sound_entry_id)
    {
      return record.getUInt(SoundEntriesAdvancedDB::ID);
    }
  }

  return std::nullopt;
}


// includes the parent zone name as a prefix
std::string AreaDB::getAreaFullName(int pAreaID)
{
  if (!pAreaID || pAreaID == -1)
  {
    return "Unknown location";
  }    

  unsigned int regionID = 0;
  std::string areaName = "";
  try
  {
    AreaDB::Record rec = gAreaDB.getByID(pAreaID);
    areaName = rec.getLocalizedString(AreaDB::Name);
    regionID = rec.getUInt(AreaDB::Region);
  }
  catch (AreaDB::NotFound)
  {
    areaName = "Unknown location";
  }
  if (regionID != 0)
  {
    try
    {
      AreaDB::Record rec = gAreaDB.getByID(regionID);
      areaName = std::string(rec.getLocalizedString(AreaDB::Name)) + std::string(": ") + areaName;
    }
    catch (AreaDB::NotFound)
    {
      areaName = "Unknown location";
    }
  }

  return areaName;
}

std::uint32_t AreaDB::get_area_parent(int area_id)
{
  // todo: differentiate between no parent and error ?
  if (!area_id || area_id == -1)
  {
    return 0;
  }

  try
  {
    AreaDB::Record rec = gAreaDB.getByID(area_id);
    return rec.getUInt(AreaDB::Region);
  }
  catch (AreaDB::NotFound)
  {
    return 0;
  }
}

std::uint32_t AreaDB::get_new_areabit()
{
    unsigned int areabit = 0;

    for (Iterator i = gAreaDB.begin(); i != gAreaDB.end(); ++i)
    {
        areabit = std::max(i->getUInt(AreaDB::AreaBit), areabit);
    }

    return static_cast<int>(++areabit);
}

std::string MapDB::getMapName(int pMapID)
{
  if (pMapID<0) return "Unknown map";
  std::string mapName = "";
  try
  {
    MapDB::Record rec = gMapDB.getByID(pMapID);
    mapName = std::string(rec.getLocalizedString(MapDB::Name));
  }
  catch (MapDB::NotFound)
  {
    mapName = "Unknown map";
  }

  return mapName;
}

int MapDB::findMapName(const std::string &map_name)
{
  for (Iterator i = gMapDB.begin(); i != gMapDB.end(); ++i)
  {
    if (i->getString(MapDB::InternalName) == map_name)
    {
      return static_cast<int>(i->getUInt(MapDB::MapID));
    }
  }

  return -1;
}

const char * getGroundEffectDoodad(unsigned int effectID, int DoodadNum)
{
  try
  {
    unsigned int doodadId = gGroundEffectTextureDB.getByID(effectID).getUInt(GroundEffectTextureDB::Doodads + DoodadNum);
    return gGroundEffectDoodadDB.getByID(doodadId).getString(GroundEffectDoodadDB::Filename);
  }
  catch (DBCFile::NotFound)
  {
    LogError << "Tried to get a not existing row in GroundEffectTextureDB or GroundEffectDoodadDB ( effectID = " << effectID << ", DoodadNum = " << DoodadNum << " )!" << std::endl;
    return 0;
  }
}

namespace
{
  int sound_bank_from_modern_liquid_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row)
  {
    auto sbit = row.Columns.find("SoundBank");
    if (sbit != row.Columns.end() && !sbit->second.Value.empty())
    {
      try
      {
        int const bank = std::stoi(sbit->second.Value);
        if (bank >= 0 && bank <= 3)
          return bank;
      }
      catch (...)
      {
      }
    }

    std::string name;
    auto nit = row.Columns.find("Name");
    if (nit != row.Columns.end())
    {
      name = nit->second.Value;
      for (auto& ch : name)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }

    if (name.find("ocean") != std::string::npos)
      return liquid_basic_types_ocean;
    if (name.find("magma") != std::string::npos || name.find("lava") != std::string::npos
        || name.find("feldeep") != std::string::npos || name.find("felshallow") != std::string::npos)
      return liquid_basic_types_magma;
    if (name.find("slime") != std::string::npos || name.find("ooze") != std::string::npos
        || name.find("plague") != std::string::npos)
      return liquid_basic_types_slime;
    return liquid_basic_types_water;
  }

  unsigned liquid_id_from_modern_liquid_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row)
  {
    if (row.RecordId > 0)
      return static_cast<unsigned>(row.RecordId);
    auto it = row.Columns.find("ID");
    if (it != row.Columns.end() && !it->second.Value.empty())
    {
      try { return static_cast<unsigned>(std::stoul(it->second.Value)); }
      catch (...) {}
    }
    return 0;
  }

  int sound_bank_from_modern_db2(int liquid_id)
  {
    static std::unordered_map<int, int> cache;
    static bool loaded = false;
    if (!loaded)
    {
      loaded = true;
      try
      {
        auto* project = Noggit::Project::CurrentProject::get();
        if (project && project->ClientDatabase)
        {
          auto& table = const_cast<BlizzardDatabaseLib::BlizzardDatabaseTable&>(
            project->ClientDatabase->LoadTable("LiquidType", readFileAsIMemStream));
          auto iterator = table.Records();
          while (iterator.HasRecords())
          {
            auto const& row = iterator.Next();
            unsigned const id = liquid_id_from_modern_liquid_row(row);
            if (id)
              cache[static_cast<int>(id)] = sound_bank_from_modern_liquid_row(row);
          }
          project->ClientDatabase->UnloadTable("LiquidType");
        }
      }
      catch (...)
      {
      }
    }

    if (auto it = cache.find(liquid_id); it != cache.end())
      return it->second;
    return liquid_basic_types_water;
  }
}

int LiquidTypeDB::getLiquidType(int pID)
{
  if (gLiquidTypeDB.getRecordCount() > 0)
  {
    try
    {
      LiquidTypeDB::Record rec = gLiquidTypeDB.getByID(pID);
      return static_cast<int>(rec.getUInt(LiquidTypeDB::Type));
    }
    catch (LiquidTypeDB::NotFound)
    {
      return liquid_basic_types_water;
    }
  }

  // Shadowlands: LiquidType.dbc is never opened. SoundBank lives on LiquidType.db2.
  return sound_bank_from_modern_db2(pID);
}

std::string  LiquidTypeDB::getLiquidName(int pID)
{
  std::string type = "";
  try
  {
    LiquidTypeDB::Record rec = gLiquidTypeDB.getByID(pID);
    type = std::string(rec.getString(LiquidTypeDB::Name));
  }
  catch (MapDB::NotFound)
  {
    type = "Unknown type";
  }

  return type;
}

std::string WMOAreaTableDB::getWMOAreaName(int WMOId, int namesetId)
{
    if (WMOId == -1)
    {
        return "Unknown location";
    }

    for (Iterator i = gWMOAreaTableDB.begin(); i != gWMOAreaTableDB.end(); ++i)
    {
        if (i->getUInt(WMOAreaTableDB::WmoId) == WMOId && i->getUInt(WMOAreaTableDB::NameSetId) == namesetId && i->getInt(WMOAreaTableDB::WMOGroupID) == -1)
        {
            // wmoareatableid = i->getUInt(WMOAreaTableDB::ID);
            std::string areaName = i->getLocalizedString(WMOAreaTableDB::Name);

            if (!areaName.empty())
                return areaName;
            else
            {   // get name from area instead
                int areatableid = i->getUInt(WMOAreaTableDB::AreaTableRefId);
                if (areatableid)
                {
                    // return AreaDB::getAreaFullName(areatableid); // full name with zone
                    std::string arena_name = "";
                    try
                    {
                        auto rec = gAreaDB.getByID(areatableid);
                        arena_name =  rec.getLocalizedString(AreaDB::Name);
                    }
                    catch (WMOAreaTableDB::NotFound)
                    {
                        arena_name = "Unknown location";
                    }
                    return areaName;
                }
                else
                {
                    // if no areaId is set in the WMOAreaTableDB record, client uses the local terrain area id.
                    return "-Local Terrain Area-";
                }

            }
        }
    }
    throw NotFound();
}

std::vector<std::string> WMOAreaTableDB::getWMOAreaNames(int WMOId)
{
    std::vector<std::string> areanamesvect;

    if (WMOId == -1)
    {
        return areanamesvect;
    }

    for (Iterator i = gWMOAreaTableDB.begin(); i != gWMOAreaTableDB.end(); ++i)
    {
        if (i->getUInt(WMOAreaTableDB::WmoId) == WMOId && i->getInt(WMOAreaTableDB::WMOGroupID) == -1)
        {
            // wmoareatableid = i->getUInt(WMOAreaTableDB::ID);
            std::string areaName = i->getLocalizedString(WMOAreaTableDB::Name);

            if (!areaName.empty())
                areanamesvect.push_back(areaName);
            else
            {   // get name from area instead
                int areatableid = i->getUInt(WMOAreaTableDB::AreaTableRefId);
                if (areatableid)
                {
                    try
                    {
                        auto rec = gAreaDB.getByID(areatableid);
                        areanamesvect.push_back(rec.getLocalizedString(AreaDB::Name));
                    }
                    catch (WMOAreaTableDB::NotFound)
                    {
                        areanamesvect.push_back("Unknown location");
                    }

                }
                else
                    areanamesvect.push_back("-Local Terrain Area-"); // nullptr? need to get it from terrain
            }
        }
        // could optimise and break when iterator WmoId is higher than the Wmodid, but this wouldn't support unordered DBCs. Client does this.
    }
    return areanamesvect;
}
