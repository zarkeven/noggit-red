// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/roads/RoadStyleCatalog.hpp>

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace Noggit::Roads
{
  struct AreaSnap
  {
    std::uint32_t parent = 0;
    std::string name;
  };

  struct MapJob
  {
    std::uint32_t id = 0;
    int expansion = 0;
    std::string label;
    std::string internal_name;
    std::string localized_name;
  };

  struct MineResult
  {
    std::vector<RoadStyle> styles;
    std::vector<std::string> notes;
    bool cancelled = false;
  };

  //! Copy AreaTable parent ids and names. Call this on the UI thread.
  [[nodiscard]] std::unordered_map<std::uint32_t, AreaSnap> snapshot_areas();

  //! Map.dbc, then Map.db2, names for every training continent. Call this on the UI thread.
  [[nodiscard]] std::vector<MapJob> training_maps();

  //! Stream root + _tex0 ADTs. \p progress may be called from a worker thread.
  //! Return false from \p progress to cancel.
  [[nodiscard]] MineResult mine_road_styles(
      std::vector<MapJob> const& maps
    , std::unordered_map<std::uint32_t, AreaSnap> const& areas
    , std::function<bool(int done, int total, std::string const& status)> const& progress);
}
