// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/ContextObject.hpp>

#include <chrono>
#include <filesystem>
#include <string>
#include <unordered_map>

namespace Noggit
{
  //! Polls project-overlay mtimes for cached M2 / WMO / BLP and reloads in place.
  //! Analog of the public hotReloadModels CVar help text, not a client clone.
  class AssetHotReloader
  {
  public:
    //! Call with the map GL context current (MapView::tick).
    void poll(NoggitRenderContext context);

  private:
    bool note_mtime(std::string const& disk_path);

    std::unordered_map<std::string, std::filesystem::file_time_type> _seen_mtime;
    std::chrono::steady_clock::time_point _last_poll{};
  };
}
