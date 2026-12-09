// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/adt/SplitAdtWriter.hpp>

#include <noggit/adt/AdtCommon.hpp>
#include <noggit/adt/AdtTileReader.hpp>
#include <noggit/adt/LodAdt.hpp>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/Log.h>
#include <noggit/MapChunk.h>
#include <noggit/MapHeaders.h>
#include <noggit/MapTile.h>
#include <noggit/Misc.h>
#include <noggit/Model.h>
#include <noggit/ModelInstance.h>
#include <noggit/Selection.h>
#include <noggit/texture_set.hpp>
#include <noggit/TileWater.hpp>
#include <noggit/WMOInstance.h>
#include <noggit/World.h>
#include <noggit/rendering/WorldRender.hpp>

#include <ClientData.hpp>
#include <ClientFile.hpp>
#include <Listfile.hpp>

#include <util/sExtendableArray.hpp>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace noggit_split_adt_detail
{
  struct FilenameOffset
  {
    int nameID = 0;
    int filenamePosition = 0;
  };

  struct PendingFile
  {
    std::string path;
    std::vector<char> bytes;
  };

  void stage_adt_file (std::vector<PendingFile>& pending
                      , std::string const& path
                      , util::sExtendableArray& data
                      , int size)
  {
    pending.push_back ({path, data.take_up_to (static_cast<std::size_t> (size))});
  }

  void preserve_split_sibling (BlizzardArchive::ClientData* client_data, std::string const& path)
  {
    BlizzardArchive::Listfile::FileKey const key (path);
    if (client_data->existsOnDisk (key))
    {
      return;
    }
    if (!client_data->exists (key))
    {
      return;
    }

    try
    {
      BlizzardArchive::ClientFile in (key, client_data);
      if (in.isEof() || in.getSize() == 0)
      {
        return;
      }

      std::vector<char> blob (in.getBuffer(), in.getBuffer() + in.getSize());
      BlizzardArchive::ClientFile out (key, client_data, BlizzardArchive::ClientFile::NEW_FILE);
      out.setBuffer (blob);
      out.save();
    }
    catch (...)
    {
      LogError << "Failed to preserve split ADT sibling \"" << path << "\"." << std::endl;
    }
  }

  [[nodiscard]] std::string height_blp_path (std::string path)
  {
    if (path.size() > 6 && (path.ends_with ("_s.blp") || path.ends_with ("_S.blp")))
    {
      path.replace (path.size() - 6, 6, "_h.blp");
      return path;
    }
    auto const dot = path.rfind ('.');
    if (dot == std::string::npos)
    {
      return path + "_h";
    }
    return path.substr (0, dot) + "_h" + path.substr (dot);
  }

  [[nodiscard]] std::uint32_t listfile_fdid (BlizzardArchive::Listfile::Listfile const* listfile
                                            , std::string const& path)
  {
    if (!listfile || path.empty())
    {
      return 0;
    }

    std::string const normalized = BlizzardArchive::ClientData::normalizeFilenameInternal (path);
    if (std::uint32_t const id = listfile->getFileDataID (normalized))
    {
      return id;
    }

    if (normalized.size() > 4 && normalized.ends_with (".blp")
        && !(normalized.size() > 6 && normalized.ends_with ("_s.blp")))
    {
      std::string spec = normalized.substr (0, normalized.size() - 4) + "_s.blp";
      if (std::uint32_t const id = listfile->getFileDataID (spec))
      {
        return id;
      }
    }

    return 0;
  }

  void write_mver (util::sExtendableArray& file, int& pos)
  {
    file.Extend (8 + 4);
    SetChunkHeader (file, pos, 'MVER', 4);
    *file.GetPointer<int> (pos + 8) = 18;
    pos += 12;
  }
}

namespace Noggit::Adt
{
  bool save_split_tile (MapTile* tile, World* world, bool /*save_using_mclq_liquids*/, bool quiet)
  {
    using namespace noggit_split_adt_detail;
    if (!tile || !world)
    {
      return false;
    }

    auto* client_data = Noggit::Application::NoggitApplication::instance()->clientData();
    if (!client_data)
    {
      LogError << "Cannot save split ADT: no client data." << std::endl;
      return false;
    }

    std::vector<PendingFile> pending;

    std::string const root_path = tile->_file_key.filepath();
    if (!quiet)
      Log << "Saving split ADT \"" << tile->_file_key.stringRepr() << "\"." << std::endl;

    std::vector<WMOInstance*> object_instances;
    std::vector<ModelInstance*> model_instances;

    for (std::uint32_t const uid : tile->uids)
    {
      auto model = world->get_model (uid);
      if (!model)
      {
        LogError << "Could not find model with uid=" << uid << " when saving "
                 << tile->_file_key.stringRepr() << std::endl;
        continue;
      }

      if (model.value().index() != eEntry_Object)
      {
        continue;
      }

      auto* obj = std::get<selected_object_type> (model.value());
      auto const which = obj->which();
      if (which == eWMO)
      {
        object_instances.emplace_back (static_cast<WMOInstance*> (obj));
      }
      else if (which == eMODEL)
      {
        model_instances.emplace_back (static_cast<ModelInstance*> (obj));
      }
    }

    FilenameOffset const empty_name{};
    std::map<std::string, FilenameOffset> models;
    for (auto* model : model_instances)
    {
      model->ensureExtents();
      models.emplace (model->model->file_key().filepath(), empty_name);
    }
    int name_id = 0;
    for (auto& entry : models)
    {
      entry.second.nameID = name_id++;
    }

    std::map<std::string, FilenameOffset> objects;
    for (auto const* object : object_instances)
    {
      objects.emplace (object->wmo->file_key().filepath(), empty_name);
    }
    name_id = 0;
    for (auto& entry : objects)
    {
      entry.second.nameID = name_id++;
    }

    std::map<std::string, int> textures;
    for (int i = 0; i < 16; ++i)
    {
      for (int j = 0; j < 16; ++j)
      {
        MapChunk* chunk = tile->mChunks[i][j].get();
        if (!chunk || !chunk->texture_set)
        {
          continue;
        }
        for (size_t tex = 0; tex < chunk->texture_set->num(); ++tex)
        {
          textures.emplace (chunk->texture_set->filename (tex), -1);
        }
      }
    }
    int tex_id = 0;
    for (auto& texture : textures)
    {
      texture.second = tex_id++;
    }

    auto* listfile = client_data->listfile();
    bool use_mdid = !textures.empty();
    std::vector<std::uint32_t> mdid (textures.size(), 0);
    std::vector<std::uint32_t> mhid (textures.size(), 0);
    for (auto const& texture : textures)
    {
      std::uint32_t const fdid = listfile_fdid (listfile, texture.first);
      if (fdid == 0)
      {
        // MDID cannot mix with filenames, so one unlisted texture forces MTEX for the whole tile.
        // Retail clients resolve textures by FileDataID; MTEX-only tiles may show missing textures in-game.
        LogError << "Texture \"" << texture.first << "\" has no FileDataID in the listfile; "
                 << tile->_file_key.stringRepr() << "_tex0 falls back to MTEX filenames. "
                 << "Add the texture to listfile.csv to keep MDID." << std::endl;
        use_mdid = false;
        break;
      }
      mdid[static_cast<std::size_t> (texture.second)] = fdid;
      mhid[static_cast<std::size_t> (texture.second)] =
        listfile_fdid (listfile, height_blp_path (texture.first));
    }

    int dummy_mcin = 0;

    // --- root {stem}.adt ---
    {
      util::sExtendableArray file;
      file.Reserve (4u * 1024u * 1024u);
      int pos = 0;
      write_mver (file, pos);

      int mhdr_pos = pos;
      file.Extend (8 + 0x40);
      SetChunkHeader (file, pos, 'MHDR', 0x40);
      file.GetPointer<MHDR> (mhdr_pos + 8)->flags = tile->mFlags;
      pos += 8 + 0x40;

      tile->Water.saveToFile (file, mhdr_pos, pos);

      for (int y = 0; y < 16; ++y)
      {
        for (int x = 0; x < 16; ++x)
        {
          MapChunk* chunk = tile->mChunks[y][x].get();
          if (!chunk)
          {
            continue;
          }
          chunk->save (file
                      , pos
                      , dummy_mcin
                      , textures
                      , object_instances
                      , model_instances
                      , false
                      , AdtFileKind::root);
        }
      }

      if (tile->mFlags & 1)
      {
        std::size_t const chunk_size = sizeof (int16_t) * 9 * 2;
        file.Extend (static_cast<long> (8 + chunk_size));
        SetChunkHeader (file, pos, 'MFBO', static_cast<int> (chunk_size));
        file.GetPointer<MHDR> (mhdr_pos + 8)->mfbo = pos - 0x14;

        auto const mfbo = file.GetPointer<int16_t> (pos + 8);
        int id = 0;
        for (int i = 0; i < 9; ++i)
        {
          mfbo[id++] = static_cast<int16_t> (tile->mMaximumValues[i].y);
        }
        for (int i = 0; i < 9; ++i)
        {
          mfbo[id++] = static_cast<int16_t> (tile->mMinimumValues[i].y);
        }
        pos += static_cast<int> (8 + chunk_size);
      }

      if (tile->_adt_point_light_cap_enc != 0)
      {
        std::uint32_t const u = static_cast<std::uint32_t> (tile->_adt_point_light_cap_enc);
        file.Extend (8 + 4);
        SetChunkHeader (file, pos, 'NGPL', 4);
        *file.GetPointer<std::uint32_t> (pos + 8) = u;
        pos += 12;
      }

      stage_adt_file (pending, root_path, file, pos);
    }

    // --- {stem}_tex0.adt ---
    {
      util::sExtendableArray file;
      file.Reserve (4u * 1024u * 1024u);
      int pos = 0;
      write_mver (file, pos);

      file.Extend (8 + 4);
      SetChunkHeader (file, pos, 'MAMP', 4);
      *file.GetPointer<std::uint32_t> (pos + 8) = 0;
      pos += 12;

      if (!textures.empty())
      {
        if (use_mdid)
        {
          int const mdid_size = static_cast<int> (4 * mdid.size());
          file.Extend (8 + mdid_size);
          SetChunkHeader (file, pos, 'MDID', mdid_size);
          auto const mdid_ptr = file.GetPointer<std::uint32_t> (pos + 8);
          for (std::size_t i = 0; i < mdid.size(); ++i)
          {
            mdid_ptr[i] = mdid[i];
          }
          pos += 8 + mdid_size;

          int const mhid_size = static_cast<int> (4 * mhid.size());
          file.Extend (8 + mhid_size);
          SetChunkHeader (file, pos, 'MHID', mhid_size);
          auto const mhid_ptr = file.GetPointer<std::uint32_t> (pos + 8);
          for (std::size_t i = 0; i < mhid.size(); ++i)
          {
            mhid_ptr[i] = mhid[i];
          }
          pos += 8 + mhid_size;
        }
        else
        {
          int const mtex_pos = pos;
          file.Extend (8);
          SetChunkHeader (file, pos, 'MTEX', 0);
          pos += 8;
          for (auto const& texture : textures)
          {
            file.Append (static_cast<unsigned long> (texture.first.size() + 1)
                        , texture.first.c_str());
            pos += static_cast<int> (texture.first.size() + 1);
            file.GetPointer<sChunkHeader> (mtex_pos)->mSize
              += static_cast<int> (texture.first.size() + 1);
          }
        }
      }

      for (int y = 0; y < 16; ++y)
      {
        for (int x = 0; x < 16; ++x)
        {
          MapChunk* chunk = tile->mChunks[y][x].get();
          if (!chunk)
          {
            continue;
          }
          chunk->save (file
                      , pos
                      , dummy_mcin
                      , textures
                      , object_instances
                      , model_instances
                      , false
                      , AdtFileKind::tex0);
        }
      }

      bool emit_mtxp = false;
      std::vector<mtxp_entry> mtxp (textures.size());
      for (auto const& texture : textures)
      {
        auto const data = tile->GetTextureHeightMappingData (texture.first);
        mtxp_entry entry{};
        entry.flags = (data.uvScale & 0xFu) << 4;
        entry.height_scale = data.heightScale;
        entry.height_offset = data.heightOffset;
        mtxp[static_cast<std::size_t> (texture.second)] = entry;
        if (data.uvScale != 0 || data.heightScale != 0.f || data.heightOffset != 1.f)
        {
          emit_mtxp = true;
        }
      }

      if (emit_mtxp && !textures.empty())
      {
        int const mtxp_size = static_cast<int> (sizeof (mtxp_entry) * mtxp.size());
        file.Extend (8 + mtxp_size);
        SetChunkHeader (file, pos, 'MTXP', mtxp_size);
        std::memcpy (file.GetPointer<char> (pos + 8).get()
                    , mtxp.data()
                    , static_cast<std::size_t> (mtxp_size));
        pos += 8 + mtxp_size;
      }

      stage_adt_file (pending, split_adt_path (root_path, "_tex0"), file, pos);
    }

    // --- {stem}_obj0.adt ---
    {
      util::sExtendableArray file;
      file.Reserve (4u * 1024u * 1024u);
      int pos = 0;
      write_mver (file, pos);

      if (!models.empty())
      {
        int const mmdx_pos = pos;
        file.Extend (8);
        SetChunkHeader (file, pos, 'MMDX', 0);
        pos += 8;
        for (auto& model : models)
        {
          model.second.filenamePosition = file.GetPointer<sChunkHeader> (mmdx_pos)->mSize;
          std::string const name = misc::normalize_adt_filename (model.first);
          file.Append (static_cast<unsigned long> (name.size() + 1), name.c_str());
          pos += static_cast<int> (name.size() + 1);
          file.GetPointer<sChunkHeader> (mmdx_pos)->mSize += static_cast<int> (name.size() + 1);
        }

        int const mmid_size = static_cast<int> (4 * models.size());
        file.Extend (8 + mmid_size);
        SetChunkHeader (file, pos, 'MMID', mmid_size);
        auto const mmid = file.GetPointer<int> (pos + 8);
        int id = 0;
        for (auto const& model : models)
        {
          mmid[id++] = model.second.filenamePosition;
        }
        pos += 8 + mmid_size;
      }

      if (!objects.empty())
      {
        int const mwmo_pos = pos;
        file.Extend (8);
        SetChunkHeader (file, pos, 'MWMO', 0);
        pos += 8;
        for (auto& object : objects)
        {
          object.second.filenamePosition = file.GetPointer<sChunkHeader> (mwmo_pos)->mSize;
          std::string const name = misc::normalize_adt_filename (object.first);
          file.Append (static_cast<unsigned long> (name.size() + 1), name.c_str());
          pos += static_cast<int> (name.size() + 1);
          file.GetPointer<sChunkHeader> (mwmo_pos)->mSize += static_cast<int> (name.size() + 1);
        }

        int const mwid_size = static_cast<int> (4 * objects.size());
        file.Extend (8 + mwid_size);
        SetChunkHeader (file, pos, 'MWID', mwid_size);
        auto const mwid = file.GetPointer<int> (pos + 8);
        int id = 0;
        for (auto const& object : objects)
        {
          mwid[id++] = object.second.filenamePosition;
        }
        pos += 8 + mwid_size;
      }

      if (!model_instances.empty())
      {
        int const mddf_size = static_cast<int> (0x24 * model_instances.size());
        file.Extend (8 + mddf_size);
        SetChunkHeader (file, pos, 'MDDF', mddf_size);
        auto const mddf = file.GetPointer<ENTRY_MDDF> (pos + 8);

        if (world->mapIndex.sort_models_by_size_class())
        {
          std::sort (model_instances.begin(), model_instances.end()
                    , [] (ModelInstance* a, ModelInstance* b) { return a->size_cat > b->size_cat; });
        }

        int id = 0;
        for (auto const* model : model_instances)
        {
          auto found = models.find (model->model->file_key().filepath());
          if (found == models.end())
          {
            LogError << "Split ADT save lost an M2 name while writing MDDF; tile not written." << std::endl;
            return false;
          }
          mddf[id].nameID = found->second.nameID;
          mddf[id].uniqueID = model->uid;
          mddf[id].pos[0] = model->pos.x;
          mddf[id].pos[1] = model->pos.y;
          mddf[id].pos[2] = model->pos.z;
          mddf[id].rot[0] = model->dir.x;
          mddf[id].rot[1] = model->dir.y;
          mddf[id].rot[2] = model->dir.z;
          mddf[id].scale = static_cast<uint16_t> (model->scale * 1024);
          mddf[id].flags = 0;
          ++id;
        }
        pos += 8 + mddf_size;
      }

      if (!object_instances.empty())
      {
        int const modf_size = static_cast<int> (0x40 * object_instances.size());
        file.Extend (8 + modf_size);
        SetChunkHeader (file, pos, 'MODF', modf_size);
        auto const modf = file.GetPointer<ENTRY_MODF> (pos + 8);

        noggit::adt::AdtDoodadSetTables doodad_set_tables;
        int id = 0;
        for (auto* object : object_instances)
        {
          auto found = objects.find (object->wmo->file_key().filepath());
          if (found == objects.end())
          {
            LogError << "Split ADT save lost a WMO name while writing MODF; tile not written." << std::endl;
            return false;
          }
          auto const& extents = object->getExtents();
          auto const exclusive = object->exclusive_doodad_sets();
          bool const write_mwds = object->uses_mwds() || exclusive.size() > 1;

          modf[id].nameID = found->second.nameID;
          modf[id].uniqueID = object->uid;
          modf[id].pos[0] = object->pos.x;
          modf[id].pos[1] = object->pos.y;
          modf[id].pos[2] = object->pos.z;
          modf[id].rot[0] = object->dir.x;
          modf[id].rot[1] = object->dir.y;
          modf[id].rot[2] = object->dir.z;
          modf[id].extents[0][0] = extents[0].x;
          modf[id].extents[0][1] = extents[0].y;
          modf[id].extents[0][2] = extents[0].z;
          modf[id].extents[1][0] = extents[1].x;
          modf[id].extents[1][1] = extents[1].y;
          modf[id].extents[1][2] = extents[1].z;
          if (write_mwds)
          {
            modf[id].flags = static_cast<uint16_t>((object->mFlags & ~k_modf_entry_is_fdid) | k_modf_use_sets_from_mwds);
            modf[id].doodadSet = doodad_set_tables.append_range(exclusive);
          }
          else
          {
            modf[id].flags = static_cast<uint16_t>(object->mFlags & ~(k_modf_use_sets_from_mwds | k_modf_entry_is_fdid));
            modf[id].doodadSet = object->doodadset();
          }
          modf[id].nameSet = object->mNameset;
          modf[id].scale = static_cast<uint16_t> (object->scale * 1024);
          ++id;
        }
        pos += 8 + modf_size;

        if (!doodad_set_tables.mwdr.empty())
        {
          int const mwdr_size = static_cast<int>(8u * doodad_set_tables.mwdr.size());
          file.Extend (8 + mwdr_size);
          SetChunkHeader (file, pos, 'MWDR', mwdr_size);
          auto const mwdr = file.GetPointer<std::uint32_t> (pos + 8);
          for (std::size_t i = 0; i < doodad_set_tables.mwdr.size(); ++i)
          {
            mwdr[i * 2u] = doodad_set_tables.mwdr[i].begin;
            mwdr[i * 2u + 1u] = doodad_set_tables.mwdr[i].end;
          }
          pos += 8 + mwdr_size;

          int const mwds_size = static_cast<int>(2u * doodad_set_tables.mwds.size());
          file.Extend (8 + mwds_size);
          SetChunkHeader (file, pos, 'MWDS', mwds_size);
          if (mwds_size > 0)
          {
            auto const mwds = file.GetPointer<std::uint16_t> (pos + 8);
            for (std::size_t i = 0; i < doodad_set_tables.mwds.size(); ++i)
            {
              mwds[i] = doodad_set_tables.mwds[i];
            }
          }
          pos += 8 + mwds_size;
        }
      }

      for (int y = 0; y < 16; ++y)
      {
        for (int x = 0; x < 16; ++x)
        {
          MapChunk* chunk = tile->mChunks[y][x].get();
          if (!chunk)
          {
            continue;
          }
          chunk->save (file
                      , pos
                      , dummy_mcin
                      , textures
                      , object_instances
                      , model_instances
                      , false
                      , AdtFileKind::obj0);
        }
      }

      stage_adt_file (pending, split_adt_path (root_path, "_obj0"), file, pos);
    }

    // All three built; now write them. Stop at the first failure so the caller keeps the tile dirty.
    for (auto const& out : pending)
    {
      if (!Noggit::Adt::write_overlay_file (out.path, out.bytes.data(), out.bytes.size(), client_data, !quiet))
      {
        LogError << "Split ADT save failed writing \"" << out.path << "\"." << std::endl;
        return false;
      }
    }

    preserve_split_sibling (client_data, split_adt_path (root_path, "_obj1"));
    if (client_data->version() != BlizzardArchive::ClientVersion::WOTLK)
    {
      noggit::adt::write_lod_adt_file (tile, world->basename, client_data, !quiet);
      world->renderer()->invalidateLodTile (tile->index);
    }
    else
    {
      preserve_split_sibling (client_data, split_adt_path (root_path, "_lod"));
    }
    return true;
  }
}
