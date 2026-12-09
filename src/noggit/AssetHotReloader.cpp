// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/AssetHotReloader.hpp>

#include <noggit/AsyncLoader.h>
#include <noggit/Log.h>
#include <noggit/Model.h>
#include <noggit/ModelManager.h>
#include <noggit/TextureManager.h>
#include <noggit/WMO.h>
#include <noggit/application/NoggitApplication.hpp>

#include <ClientData.hpp>
#include <Listfile.hpp>

#include <QSettings>

#include <exception>
#include <vector>

namespace Noggit
{
  namespace
  {
    constexpr auto k_poll_interval = std::chrono::milliseconds(750);
    constexpr int k_max_reloads_per_poll = 4;

    std::string overlay_disk_path(BlizzardArchive::ClientData* client
                                , BlizzardArchive::Listfile::FileKey const& key)
    {
      return client->getDiskPath(key);
    }
  }

  bool AssetHotReloader::note_mtime(std::string const& disk_path)
  {
    std::error_code ec;
    if (disk_path.empty() || !std::filesystem::exists(disk_path, ec) || ec)
    {
      return false;
    }

    auto const mtime = std::filesystem::last_write_time(disk_path, ec);
    if (ec)
    {
      return false;
    }

    auto const it = _seen_mtime.find(disk_path);
    if (it == _seen_mtime.end())
    {
      _seen_mtime.emplace(disk_path, mtime);
      return false;
    }

    if (it->second != mtime)
    {
      it->second = mtime;
      return true;
    }

    return false;
  }

  void AssetHotReloader::poll(NoggitRenderContext context)
  {
    auto const now = std::chrono::steady_clock::now();
    if (_last_poll.time_since_epoch().count() != 0 && now - _last_poll < k_poll_interval)
    {
      return;
    }
    _last_poll = now;

    // Opt-in (Settings > asset hot-reload): polling every overlay mtime is wasted work for most users,
    // and antivirus/tools touching overlay files would otherwise trigger reloads.
    if (!QSettings().value("asset_hot_reload", false).toBool())
    {
      return;
    }

    auto* app = Application::NoggitApplication::instance();
    if (!app || !app->hasClientData() || !AsyncLoader::instance)
    {
      return;
    }

    BlizzardArchive::ClientData* const client = app->clientData();
    int reloads = 0;

    auto consider_key = [&](BlizzardArchive::Listfile::FileKey const& key) -> bool
    {
      try
      {
        return note_mtime(overlay_disk_path(client, key));
      }
      catch (std::exception const&)
      {
        return false;
      }
    };

    ModelManager::visit(context
      , [&](BlizzardArchive::Listfile::FileKey const& key, Model& model)
      {
        if (reloads >= k_max_reloads_per_poll)
        {
          return;
        }
        if (!model.finishedLoading() && !model.loading_failed())
        {
          return;
        }
        if (!consider_key(key))
        {
          return;
        }

        LogDebug << "Overlay hot-reload M2: " << key.stringRepr() << std::endl;
        model.begin_overlay_reload();
        AsyncLoader::instance->queue_for_load(&model);
        ++reloads;
      });

    WMOManager::visit(context
      , [&](BlizzardArchive::Listfile::FileKey const& key, WMO& wmo)
      {
        if (reloads >= k_max_reloads_per_poll)
        {
          return;
        }
        if (!wmo.finishedLoading() && !wmo.loading_failed())
        {
          return;
        }

        bool changed = consider_key(key);
        for (std::uint32_t const fdid : wmo.group_file_data_ids)
        {
          if (fdid == 0)
          {
            continue;
          }
          BlizzardArchive::Listfile::FileKey group_key(fdid);
          group_key.deduceOtherComponent(client->listfile());
          changed = consider_key(group_key) || changed;
        }

        if (!changed)
        {
          return;
        }

        LogDebug << "Overlay hot-reload WMO: " << key.stringRepr() << std::endl;
        wmo.begin_overlay_reload();
        AsyncLoader::instance->queue_for_load(&wmo);
        ++reloads;
      });

    std::vector<blp_texture*> textures_to_reload;
    TextureManager::visit(context
      , [&](BlizzardArchive::Listfile::FileKey const& key, blp_texture& tex)
      {
        if (reloads >= k_max_reloads_per_poll)
        {
          return;
        }
        if (!tex.finishedLoading() && !tex.loading_failed())
        {
          return;
        }
        if (!consider_key(key))
        {
          return;
        }

        LogDebug << "Overlay hot-reload BLP: " << key.stringRepr() << std::endl;
        textures_to_reload.push_back(&tex);
        ++reloads;
      });

    // Decode outside TextureManager::visit so the manager lock is not held during disk reads.
    for (blp_texture* tex : textures_to_reload)
    {
      tex->unload();
    }
  }
}
