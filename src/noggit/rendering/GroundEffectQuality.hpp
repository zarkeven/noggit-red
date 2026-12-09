// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <iterator>

namespace Noggit::Rendering
{
  //! Settings > "Ground Clutter": how much of each ground effect's Density is placed, and how far
  //! from the camera (yards) it is drawn. Noggit's own presets.
  struct GroundEffectQuality
  {
    char const* name;
    float density;   // 0..1 of GroundEffectTexture Density per cell
    float distance;  // yards
  };

  inline constexpr GroundEffectQuality ground_effect_qualities[] =
  {
    {"Low", 0.25f, 60.f},
    {"Fair", 0.5f, 90.f},
    {"Good", 0.75f, 120.f},
    {"High", 1.0f, 160.f},
    {"Ultra", 1.0f, 220.f},
  };
  inline constexpr int default_ground_effect_quality = 2; // Good

  //! Settings value "ground_effect_quality" to its preset; out-of-range values fall back to Good.
  [[nodiscard]] inline GroundEffectQuality const& ground_effect_quality (int level)
  {
    constexpr int count = static_cast<int> (std::size (ground_effect_qualities));
    return ground_effect_qualities[level >= 0 && level < count ? level : default_ground_effect_quality];
  }
}
