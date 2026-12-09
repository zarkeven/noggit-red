// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// One placed M2/WMO instance <-> bytes, keyed by uid, for Live Session sync.

#pragma once

#include <QByteArray>
#include <QDataStream>
#include <QString>

#include <glm/vec3.hpp>

#include <cstdint>
#include <vector>

class SceneObject;
class World;

namespace Noggit::Collab
{
  struct ObjectState
  {
    quint32 uid = 0;
    bool is_wmo = false;
    quint32 file_data_id = 0;
    QString file_path;
    glm::vec3 pos {};
    glm::vec3 dir {};
    float scale = 1.f;
    quint16 doodadset = 0;
    quint16 wmo_flags = 0;
    std::vector<std::uint16_t> mwds_sets;

    static ObjectState capture(SceneObject* obj);
  };

  QDataStream& operator<<(QDataStream& s, ObjectState const& o);
  QDataStream& operator>>(QDataStream& s, ObjectState& o);

  class ObjectStateCodec
  {
  public:
    //! Create or update the instance with exactly `state.uid`. Never enters undo history.
    static bool upsert(ObjectState const& state, World* world);
    static void remove(quint32 uid, World* world);
  };
}
