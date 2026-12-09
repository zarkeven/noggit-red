// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/collab/PointLightCodec.hpp>
#include <noggit/collab/CollabProtocol.hpp>

#include <QDataStream>

namespace Noggit::Collab
{
  namespace
  {
    // Bump and keep reading the old layout when PointLight fields change (see CollabProtocol.hpp).
    constexpr quint32 LightsVersion = 1;
    constexpr quint32 MaxLights = 1u << 20;

    void writeVec3(QDataStream& s, glm::vec3 const& v) { s << v.x << v.y << v.z; }
    void readVec3(QDataStream& s, glm::vec3& v) { s >> v.x >> v.y >> v.z; }
  }

  QByteArray PointLightCodec::encode(std::vector<World::PointLight> const& lights)
  {
    QByteArray out;
    QDataStream s(&out, QIODevice::WriteOnly);
    configureStream(s);
    s << LightsVersion << static_cast<quint32>(lights.size());
    for (auto const& l : lights)
    {
      s << l.id;
      writeVec3(s, l.position);
      writeVec3(s, l.color);
      s << l.attenuation_start << l.attenuation_end << l.intensity << l.tile_x << l.tile_y
        << static_cast<quint8>(l.light_type);
      writeVec3(s, l.rotation_radians);
      s << l.spotlight_radius;
      writeVec3(s, l.spot_gizmo_scale);
      s << l.inner_angle << l.outer_angle << l.mlta_index << l.texture_index << l.cookie_file_data_id
        << l.mlta_active << l.mlta_amplitude << l.mlta_frequency << static_cast<qint32>(l.mlta_function)
        << l.mpl3_flags << l.mpl3_scale << l.flicker_mode << l.flicker_intensity << l.flicker_speed
        << l.flicker_seed;
    }
    return out;
  }

  std::optional<std::vector<World::PointLight>> PointLightCodec::decode(QByteArray const& bytes)
  {
    QDataStream s(bytes);
    configureStream(s);
    quint32 version = 0, n = 0;
    s >> version >> n;
    if (s.status() != QDataStream::Ok || version != LightsVersion || n > MaxLights)
      return std::nullopt;

    std::vector<World::PointLight> lights(n);
    for (auto& l : lights)
    {
      quint8 type = 0;
      qint32 mlta_function = 0;
      s >> l.id;
      readVec3(s, l.position);
      readVec3(s, l.color);
      s >> l.attenuation_start >> l.attenuation_end >> l.intensity >> l.tile_x >> l.tile_y >> type;
      readVec3(s, l.rotation_radians);
      s >> l.spotlight_radius;
      readVec3(s, l.spot_gizmo_scale);
      s >> l.inner_angle >> l.outer_angle >> l.mlta_index >> l.texture_index >> l.cookie_file_data_id
        >> l.mlta_active >> l.mlta_amplitude >> l.mlta_frequency >> mlta_function
        >> l.mpl3_flags >> l.mpl3_scale >> l.flicker_mode >> l.flicker_intensity >> l.flicker_speed
        >> l.flicker_seed;
      l.light_type = type == 1 ? World::MapLightType::Spot : World::MapLightType::Point;
      l.mlta_function = mlta_function;
    }
    if (s.status() != QDataStream::Ok)
      return std::nullopt;
    return lights;
  }
}
