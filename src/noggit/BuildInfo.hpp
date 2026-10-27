// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <string>

namespace Noggit::BuildInfo
{
  // Sequential build number stamped by the auto-build hook (0 = unnumbered local build).
  int number();

  // "Build 4000", or "Dev build" when unnumbered.
  std::string label();
  // Window title: "Noggit Slop - Build 4000 - Data 9.2.7.45745".
  std::string window_title(std::string const& data_version);
}
