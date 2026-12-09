// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// Full editable state of one MCNK chunk <-> bytes, for Live Session sync.
// Covers what the undo system snapshots: heights, vertex colours, textures + alpha + MCLY,
// holes, area id, MCNK flags, shadows, ground-effect exclusion, liquids and sound emitters.

#pragma once

#include <noggit/collab/CollabProtocol.hpp>

#include <QByteArray>
#include <QDataStream>

#include <cstddef>
#include <functional>

class MapChunk;
class World;

namespace Noggit::Collab
{
  ChunkKey chunkKeyOf(MapChunk const* chunk);

  class ChunkStateCodec
  {
  public:
    //! Serialize the live state of `chunk` (no key; callers send the key next to it) in
    //! data format `format` (see CollabProtocol.hpp).
    static QByteArray encode(MapChunk* chunk, quint32 format = DataFormat);

    //! Overwrite `chunk` with `state` and flag the GPU buffers / tile as changed.
    //! Needs the GL context current (like Action::undo). Does not recalculate normals:
    //! after applying a batch, call World::recalc_norms on the applied chunks and their
    //! neighbours, otherwise edge normals use stale neighbour heights (lighting seams).
    static bool apply(QByteArray const& state, MapChunk* chunk, World* world);
  };
}
