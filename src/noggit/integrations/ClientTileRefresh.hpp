// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/TileIndex.hpp>

#include <vector>

namespace Noggit::Integrations
{
  //! True when Wow.exe or Epsilon.exe is running. The refresh socket lives in that process.
  bool client_process_running();

  //! Publish MapUpconverter's ROM2 RequestMapTileOperation for the saved tiles.
  //! No-op (false, no log) when the tile list is empty or neither client process is open.
  //! A socket failure is logged and does not throw.
  bool request_client_tile_refresh (int map_id, std::vector<TileIndex> const& tiles);
}
