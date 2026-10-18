// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/BuildInfo.hpp>

// Generated into the build tree; this is the only file that includes it,
// so a new build number only recompiles this translation unit.
#include <noggit_build_number.h>

namespace Noggit::BuildInfo
{
  int number()
  {
    return NOGGIT_BUILD_NUMBER;
  }

  std::string label()
  {
    int const n = number();
    return n > 0 ? "Build " + std::to_string(n) : std::string("Dev build");
  }
}
