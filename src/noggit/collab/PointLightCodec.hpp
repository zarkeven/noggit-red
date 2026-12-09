// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// The map's point and spot lights (World::pointLights) <-> bytes, for Live Session sync.
// Lights are map-level (_lgt.wdt + lights JSON), so the whole list travels as one blob.

#pragma once

#include <noggit/World.h>

#include <QByteArray>

#include <optional>
#include <vector>

namespace Noggit::Collab
{
  class PointLightCodec
  {
  public:
    static QByteArray encode(std::vector<World::PointLight> const& lights);
    static std::optional<std::vector<World::PointLight>> decode(QByteArray const& bytes);
  };
}
