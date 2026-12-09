// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/collab/ChunkStateCodec.hpp>
#include <noggit/collab/CollabProtocol.hpp>

#include <noggit/Alphamap.hpp>
#include <noggit/ChunkWater.hpp>
#include <noggit/ContextObject.hpp>
#include <noggit/MapChunk.h>
#include <noggit/MapTile.h>
#include <noggit/World.h>
#include <noggit/liquid_layer.hpp>
#include <noggit/texture_set.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace Noggit::Collab
{
  namespace
  {
    constexpr quint32 ChunkStateVersion = 1;
    constexpr int VertexCount = 145;

    std::uint8_t float_alpha_to_uint8(float a)
    {
      return static_cast<std::uint8_t>(std::max(0.f, std::min(255.f, std::round(a))));
    }

    void writeVec3s(QDataStream& s, glm::vec3 const* v, int n)
    {
      s.writeRawData(reinterpret_cast<char const*>(v), static_cast<int>(sizeof(glm::vec3) * n));
    }

    bool readVec3s(QDataStream& s, glm::vec3* v, int n)
    {
      int const bytes = static_cast<int>(sizeof(glm::vec3) * n);
      return s.readRawData(reinterpret_cast<char*>(v), bytes) == bytes;
    }
  }

  ChunkKey chunkKeyOf(MapChunk const* chunk)
  {
    ChunkKey k;
    k.tile_x = static_cast<qint32>(chunk->mt->index.x);
    k.tile_z = static_cast<qint32>(chunk->mt->index.z);
    k.px = chunk->px;
    k.py = chunk->py;
    return k;
  }

  QByteArray ChunkStateCodec::encode(MapChunk* chunk, quint32 format)
  {
    QByteArray out;
    QDataStream s(&out, QIODevice::WriteOnly);
    configureStream(s);

    // Only format 1 exists so far; a newer format adds a branch here and keeps this one.
    Q_UNUSED(format);
    s << ChunkStateVersion;

    // terrain + vertex colours
    writeVec3s(s, chunk->mVertices, VertexCount);
    s << chunk->hasColors();
    writeVec3s(s, chunk->mccv, VertexCount);

    // holes / area / flags
    s << static_cast<qint32>(chunk->holes) << static_cast<quint64>(chunk->_holes_high_res)
      << static_cast<quint32>(chunk->header_flags.value) << static_cast<quint32>(chunk->areaID);

    // shadows
    s.writeRawData(reinterpret_cast<char const*>(chunk->_shadow_map), 64 * 64);

    // textures
    TextureSet* ts = chunk->getTextureSet();
    s.writeRawData(reinterpret_cast<char const*>(ts->_doodadStencil.data()), 8);

    quint32 const n_textures = static_cast<quint32>(ts->num());
    s << n_textures;
    for (quint32 i = 0; i < n_textures; ++i)
      s << QString::fromStdString(ts->filename(i));

    layer_info const* layers = ts->getMCLYEntries();
    for (int i = 0; i < 4; ++i)
      s << layers[i].flags << layers[i].effectID;

    // Alpha: while a texture stroke is open the float temp maps are the truth; fold them to
    // 8 bit the same way TextureSet::apply_alpha_changes does, without touching the sender.
    auto const& tmp = ts->getTempAlphamaps();
    auto const& amaps = *ts->getAlphamaps();
    std::array<std::uint16_t, 64 * 64> totals{};
    for (int layer = 0; layer < MAX_ALPHAMAPS; ++layer)
    {
      bool const from_tmp = tmp && n_textures >= 2 && layer < static_cast<int>(n_textures) - 1;
      bool const present = from_tmp || amaps[layer] != nullptr;
      s << present;
      if (!present)
        continue;

      std::array<std::uint8_t, 64 * 64> values{};
      if (from_tmp)
      {
        auto const& src = (*tmp).map[layer + 1];
        for (int i = 0; i < 64 * 64; ++i)
        {
          values[i] = float_alpha_to_uint8(src[i]);
          totals[i] += values[i];
          if (totals[i] > 255)
            values[i] -= static_cast<std::uint8_t>(totals[i] - 255);
        }
      }
      else
      {
        for (int i = 0; i < 64 * 64; ++i)
          values[i] = amaps[layer]->getAlpha(i);
      }
      s.writeRawData(reinterpret_cast<char const*>(values.data()), 64 * 64);
    }

    // liquids
    ChunkWater* water = chunk->liquid_chunk();
    std::vector<liquid_layer> const* liquid_layers = water ? water->getLayers() : nullptr;
    quint32 const n_liquids = liquid_layers ? static_cast<quint32>(liquid_layers->size()) : 0u;
    s << n_liquids;
    for (quint32 i = 0; i < n_liquids; ++i)
    {
      liquid_layer const& l = (*liquid_layers)[i];
      s << static_cast<qint32>(l._liquid_id) << static_cast<qint32>(l._liquid_type)
        << static_cast<qint32>(l._liquid_vertex_format) << static_cast<quint16>(l._liquid_object)
        << static_cast<qint32>(l._mclq_liquid_type) << l._minimum << l._maximum
        << static_cast<quint64>(l._subchunks) << l._fatigue_enabled
        << l.pos.x << l.pos.y << l.pos.z;
      for (auto const& v : l._vertices)
        s << v.position.x << v.position.y << v.position.z << v.uv.x << v.uv.y << v.depth << v.foam;
    }

    // sound emitters
    s << static_cast<quint32>(chunk->sound_emitters.size());
    for (auto const& e : chunk->sound_emitters)
    {
      s << e.soundId;
      for (float f : e.pos) s << f;
      for (float f : e.size) s << f;
    }

    return out;
  }

  bool ChunkStateCodec::apply(QByteArray const& state, MapChunk* chunk, World* world)
  {
    QDataStream s(state);
    configureStream(s);

    quint32 version = 0;
    s >> version;
    if (version != ChunkStateVersion)
      return false;

    // Decode everything first so a truncated message never leaves a half-applied chunk.
    std::array<glm::vec3, VertexCount> vertices;
    std::array<glm::vec3, VertexCount> colors;
    bool has_colors = false;
    if (!readVec3s(s, vertices.data(), VertexCount))
      return false;
    s >> has_colors;
    if (!readVec3s(s, colors.data(), VertexCount))
      return false;

    qint32 holes = 0;
    quint64 holes_high = 0;
    quint32 flags = 0, area = 0;
    s >> holes >> holes_high >> flags >> area;

    std::array<std::uint8_t, 64 * 64> shadow{};
    if (s.readRawData(reinterpret_cast<char*>(shadow.data()), 64 * 64) != 64 * 64)
      return false;
    std::array<std::uint8_t, 8> stencil{};
    if (s.readRawData(reinterpret_cast<char*>(stencil.data()), 8) != 8)
      return false;

    quint32 n_textures = 0;
    s >> n_textures;
    if (n_textures > 4)
      return false;
    std::vector<std::string> textures;
    for (quint32 i = 0; i < n_textures; ++i)
    {
      QString name;
      s >> name;
      textures.push_back(name.toStdString());
    }
    layer_info layers[4];
    for (auto& l : layers)
      s >> l.flags >> l.effectID;

    std::array<std::unique_ptr<Alphamap>, MAX_ALPHAMAPS> alphamaps;
    for (int layer = 0; layer < MAX_ALPHAMAPS; ++layer)
    {
      bool present = false;
      s >> present;
      if (!present)
        continue;
      std::array<std::uint8_t, 64 * 64> values{};
      if (s.readRawData(reinterpret_cast<char*>(values.data()), 64 * 64) != 64 * 64)
        return false;
      alphamaps[layer] = std::make_unique<Alphamap>();
      alphamaps[layer]->setAlpha(values.data());
    }

    ChunkWater* water = chunk->liquid_chunk();
    quint32 n_liquids = 0;
    s >> n_liquids;
    if (n_liquids > 64)
      return false;
    std::vector<liquid_layer> liquids;
    liquids.reserve(n_liquids);
    for (quint32 i = 0; i < n_liquids; ++i)
    {
      qint32 id = 0, type = 0, lvf = 0, mclq_type = 0;
      quint16 object = 0;
      float mn = 0.f, mx = 0.f;
      quint64 subchunks = 0;
      bool fatigue = false;
      glm::vec3 pos;
      s >> id >> type >> lvf >> object >> mclq_type >> mn >> mx >> subchunks >> fatigue
        >> pos.x >> pos.y >> pos.z;

      liquid_layer l(water, pos, 0.f, id);
      l._liquid_id = id;
      l._liquid_type = type;
      l._liquid_vertex_format = lvf;
      l._liquid_object = object;
      l._mclq_liquid_type = mclq_type;
      l._minimum = mn;
      l._maximum = mx;
      l._subchunks = subchunks;
      l._fatigue_enabled = fatigue;
      l.pos = pos;
      for (auto& v : l._vertices)
        s >> v.position.x >> v.position.y >> v.position.z >> v.uv.x >> v.uv.y >> v.depth >> v.foam;
      liquids.push_back(std::move(l));
    }

    quint32 n_emitters = 0;
    s >> n_emitters;
    if (n_emitters > 4096)
      return false;
    std::vector<ENTRY_MCSE> emitters(n_emitters);
    for (auto& e : emitters)
    {
      s >> e.soundId;
      for (float& f : e.pos) s >> f;
      for (float& f : e.size) s >> f;
    }

    if (s.status() != QDataStream::Ok)
      return false;

    // --- apply (same steps as Action::undo) ---
    std::memcpy(chunk->mVertices, vertices.data(), sizeof(glm::vec3) * VertexCount);
    chunk->registerChunkUpdate(ChunkUpdateFlags::VERTEX);

    if (has_colors)
      chunk->initMCCV();
    std::memcpy(chunk->mccv, colors.data(), sizeof(glm::vec3) * VertexCount);
    chunk->registerChunkUpdate(ChunkUpdateFlags::MCCV);

    chunk->holes = holes;
    chunk->_holes_high_res = holes_high;
    chunk->header_flags.value = flags;
    chunk->areaID = area;
    chunk->registerChunkUpdate(ChunkUpdateFlags::HOLES | ChunkUpdateFlags::AREA_ID | ChunkUpdateFlags::FLAGS);

    std::memcpy(chunk->_shadow_map, shadow.data(), shadow.size());
    chunk->registerChunkUpdate(ChunkUpdateFlags::SHADOW);

    TextureSet* ts = chunk->getTextureSet();
    ts->setAlphamaps(alphamaps);
    ts->getTempAlphamaps().reset();
    std::memcpy(ts->getMCLYEntries(), layers, sizeof(layer_info) * 4);
    ts->setNTextures(n_textures);
    auto* tex = ts->getTextures();
    tex->clear();
    tex->reserve(n_textures);
    for (auto const& name : textures)
      tex->emplace_back(name, world ? world->renderContext() : Noggit::NoggitRenderContext::MAP_VIEW);
    std::memcpy(ts->_doodadStencil.data(), stencil.data(), stencil.size());
    ts->markDirty();
    ts->apply_alpha_changes();
    chunk->registerChunkUpdate(ChunkUpdateFlags::ALPHAMAP | ChunkUpdateFlags::GROUND_EFFECT
                               | ChunkUpdateFlags::DETAILDOODADS_EXCLUSION);

    if (water)
    {
      *water->getLayers() = std::move(liquids);
      water->update_layers();
      water->tagUpdate();
    }

    chunk->sound_emitters = std::move(emitters);

    // Normals are NOT recalculated here: edge normals read the neighbouring chunks' heights,
    // so the caller recalculates once every chunk of the batch has its new heights (like
    // World::for_all_chunks_in_range's post step) - see CollabSession::flushPending.
    if (world)
      world->markSoundEmitterChunkDirty(chunk);

    chunk->mt->changed = true;
    return true;
  }
}
