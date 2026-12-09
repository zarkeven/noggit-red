// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/rendering/GroundEffects.hpp>

#include <math/frustum.hpp>
#include <noggit/DBC.h>
#include <noggit/Log.h>
#include <noggit/MapChunk.h>
#include <noggit/MapHeaders.h>
#include <noggit/MapTile.h>
#include <noggit/Model.h>
#include <noggit/World.h>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/application/Utils.hpp>
#include <noggit/project/CurrentProject.hpp>
#include <noggit/texture_set.hpp>

#include <blizzard-archive-library/include/ClientData.hpp>
#include <blizzard-database-library/include/BlizzardDatabase.h>
#include <blizzard-database-library/include/BlizzardDatabaseTable.h>

#include <glm/gtc/matrix_transform.hpp>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cmath>

namespace Noggit::Rendering
{
  namespace
  {
    //! Chunks not drawn for this many frames lose their cached placements.
    constexpr std::uint64_t ForgetAfterFrames = 600;

    // ------------------------------------------------------------------ hashing / randomness

    struct Fnv
    {
      std::uint64_t h = 1469598103934665603ull;
      void bytes(void const* data, std::size_t n)
      {
        auto const* p = static_cast<unsigned char const*>(data);
        for (std::size_t i = 0; i < n; ++i)
        {
          h ^= p[i];
          h *= 1099511628211ull;
        }
      }
      template<typename T> void value(T const& v) { bytes(&v, sizeof(T)); }
    };

    //! splitmix64: small, fast and good enough to scatter grass.
    struct Rng
    {
      std::uint64_t state;
      explicit Rng(std::uint64_t seed) : state(seed) {}
      std::uint64_t next()
      {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
      }
      //! [0, 1)
      float unit() { return static_cast<float>(next() >> 40) / static_cast<float>(1ull << 24); }
    };

    // ------------------------------------------------------------------ DB2 row access

    using Row = BlizzardDatabaseLib::Structures::BlizzardDatabaseRow;

    std::string const* columnValue(Row const& row, char const* name, std::size_t index = 0)
    {
      auto it = row.Columns.find(name);
      if (it == row.Columns.end())
        return nullptr;
      if (!it->second.Values.empty())
        return index < it->second.Values.size() ? &it->second.Values[index] : nullptr;
      return index == 0 ? &it->second.Value : nullptr;
    }

    long long intColumn(Row const& row, char const* name, std::size_t index = 0, long long fallback = 0)
    {
      if (auto const* v = columnValue(row, name, index); v && !v->empty())
      {
        try { return std::stoll(*v); } catch (...) {}
      }
      return fallback;
    }

    float floatColumn(Row const& row, char const* name, float fallback)
    {
      if (auto const* v = columnValue(row, name); v && !v->empty())
      {
        try { return std::stof(*v); } catch (...) {}
      }
      return fallback;
    }

    std::uint32_t recordId(Row const& row)
    {
      if (row.RecordId > 0)
        return static_cast<std::uint32_t>(row.RecordId);
      return static_cast<std::uint32_t>(intColumn(row, "ID"));
    }

    // ------------------------------------------------------------------ terrain surface

    //! Height of the chunk's terrain surface at (u, v) inside cell (cx, cz), u/v in [0, 1).
    //! A cell is split into four triangles around its centre vertex, as the terrain is drawn.
    float surfaceHeight(MapChunk const* chunk, int cx, int cz, float u, float v)
    {
      auto outer = [&](int row, int col) { return chunk->mVertices[row * 17 + col].y; };
      float const tl = outer(cz, cx);
      float const tr = outer(cz, cx + 1);
      float const bl = outer(cz + 1, cx);
      float const br = outer(cz + 1, cx + 1);
      float const c = chunk->mVertices[cz * 17 + 9 + cx].y;

      // Triangle (centre, a, b) with a/b two adjacent corners; p in cell space.
      auto interpolate = [&](glm::vec2 a, float ha, glm::vec2 b, float hb)
      {
        glm::vec2 const p(u, v);
        glm::vec2 const o(0.5f, 0.5f);
        glm::vec2 const e0 = a - o, e1 = b - o, e2 = p - o;
        float const det = e0.x * e1.y - e1.x * e0.y;
        if (std::abs(det) < 1e-6f)
          return c;
        float const wa = (e2.x * e1.y - e1.x * e2.y) / det;
        float const wb = (e0.x * e2.y - e2.x * e0.y) / det;
        return c + wa * (ha - c) + wb * (hb - c);
      };

      bool const above_main = v < u;        // above the tl-br diagonal
      bool const above_anti = v < 1.f - u;  // above the tr-bl diagonal
      if (above_main && above_anti)
        return interpolate({ 0.f, 0.f }, tl, { 1.f, 0.f }, tr); // top
      if (above_main)
        return interpolate({ 1.f, 0.f }, tr, { 1.f, 1.f }, br); // right
      if (!above_anti)
        return interpolate({ 1.f, 1.f }, br, { 0.f, 1.f }, bl); // bottom
      return interpolate({ 0.f, 1.f }, bl, { 0.f, 0.f }, tl);   // left
    }
  }

  // -------------------------------------------------------------------- tables

  void GroundEffects::loadTables()
  {
    if (_tables_loaded)
      return;
    _tables_loaded = true;

    auto* project = Noggit::Project::CurrentProject::get();
    bool from_db2 = false;
    if (project && project->ClientDatabase)
    {
      try
      {
        auto& textures = const_cast<BlizzardDatabaseLib::BlizzardDatabaseTable&>(
          project->ClientDatabase->LoadTable("GroundEffectTexture", readFileAsIMemStream));
        auto rows = textures.Records();
        while (rows.HasRecords())
        {
          Row const& row = rows.Next();
          Effect e;
          e.density = static_cast<std::uint32_t>(std::max<long long>(0, intColumn(row, "Density")));
          for (std::size_t i = 0; i < 4; ++i)
          {
            e.doodads[i] = static_cast<std::uint32_t>(std::max<long long>(0, intColumn(row, "DoodadID", i)));
            e.weights[i] = static_cast<std::uint32_t>(std::max<long long>(0, intColumn(row, "DoodadWeight", i)));
          }
          if (std::uint32_t const id = recordId(row))
            _effects[id] = e;
        }
        project->ClientDatabase->UnloadTable("GroundEffectTexture");

        auto& doodads = const_cast<BlizzardDatabaseLib::BlizzardDatabaseTable&>(
          project->ClientDatabase->LoadTable("GroundEffectDoodad", readFileAsIMemStream));
        rows = doodads.Records();
        while (rows.HasRecords())
        {
          Row const& row = rows.Next();
          EffectDoodad d;
          d.model_file_id = static_cast<std::uint32_t>(std::max<long long>(0, intColumn(row, "ModelFileID")));
          if (auto const* path = columnValue(row, "Doodadpath"))
            d.model_path = *path;
          d.size_min = floatColumn(row, "Size_variation_min", 1.f);
          d.size_max = floatColumn(row, "Size_variation_max", 1.f);
          if (std::uint32_t const id = recordId(row))
            _doodads[id] = d;
        }
        project->ClientDatabase->UnloadTable("GroundEffectDoodad");
        from_db2 = !_effects.empty();
      }
      catch (std::exception const& e)
      {
        LogDebug << "GroundEffects: no GroundEffect DB2 tables (" << e.what() << "), trying the DBC files" << std::endl;
      }
      catch (...)
      {
      }
    }

    if (!from_db2)
    {
      // older clients: GroundEffectTexture.dbc / GroundEffectDoodad.dbc (model by path)
      try
      {
        for (auto it = gGroundEffectTextureDB.begin(); it != gGroundEffectTextureDB.end(); ++it)
        {
          Effect e;
          e.density = it->getUInt(GroundEffectTextureDB::Amount);
          for (std::size_t i = 0; i < 4; ++i)
          {
            e.doodads[i] = it->getUInt(GroundEffectTextureDB::Doodads + i);
            e.weights[i] = it->getUInt(GroundEffectTextureDB::Weights + i);
          }
          _effects[it->getUInt(GroundEffectTextureDB::ID)] = e;
        }
        for (auto it = gGroundEffectDoodadDB.begin(); it != gGroundEffectDoodadDB.end(); ++it)
        {
          EffectDoodad d;
          if (char const* path = it->getString(GroundEffectDoodadDB::Filename))
            d.model_path = path;
          _doodads[it->getUInt(GroundEffectDoodadDB::ID)] = d;
        }
      }
      catch (...)
      {
      }
    }

    // GroundEffectDoodad stores .mdx paths on old clients; the files are .m2.
    for (auto& [id, d] : _doodads)
    {
      std::string& p = d.model_path;
      if (p.size() > 4)
      {
        std::string ext = p.substr(p.size() - 4);
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (ext == ".mdx" || ext == ".mdl")
          p = p.substr(0, p.size() - 4) + ".m2";
      }
      if (!p.empty() && p.find('/') == std::string::npos && p.find('\\') == std::string::npos)
        p = "World/NoDXT/Detail/" + p; // bare names live in the detail doodad folder
    }

    loadTextureFallback();
    Log << "GroundEffects: " << _effects.size() << " effects, " << _doodads.size() << " doodads, "
        << _effects_by_texture.size() << " textures with a default effect" << std::endl;
  }

  void GroundEffects::loadTextureFallback()
  {
    auto* app = Noggit::Application::NoggitApplication::instance();
    QString const base = QString::fromStdString(app ? app->getConfiguration()->ApplicationNoggitDefinitionsPath
                                                    : std::string("noggit-definitions"));
    QStringList candidates { QDir(base).filePath("GroundEffectIDsByTextureFileID.json"),
                             QDir(QCoreApplication::applicationDirPath()).filePath("noggit-definitions/GroundEffectIDsByTextureFileID.json") };
    for (QString const& path : candidates)
    {
      QFile f(path);
      if (!f.open(QIODevice::ReadOnly))
        continue;
      QJsonObject const root = QJsonDocument::fromJson(f.readAll()).object();
      for (auto it = root.begin(); it != root.end(); ++it)
      {
        bool ok = false;
        std::uint32_t const fdid = it.key().toUInt(&ok);
        if (!ok)
          continue;
        std::vector<std::uint32_t> ids;
        for (QJsonValue const v : it.value().toArray())
          if (v.toInt() > 0)
            ids.push_back(static_cast<std::uint32_t>(v.toInt()));
        if (!ids.empty())
          _effects_by_texture[fdid] = std::move(ids);
      }
      return;
    }
  }

  GroundEffects::Effect const* GroundEffects::effectFor(MapChunk* chunk, unsigned layer)
  {
    TextureSet* ts = chunk->getTextureSet();
    if (!ts || layer >= ts->num())
      return nullptr;

    std::uint32_t const effect_id = ts->getEffectForLayer(layer);
    if (effect_id != 0 && effect_id != 0xFFFFFFFFu)
    {
      auto it = _effects.find(effect_id);
      return it != _effects.end() ? &it->second : nullptr;
    }

    // No effect on the layer: the texture's usual ground effect, if it has one.
    if (_effects_by_texture.empty())
      return nullptr;
    std::string const& name = ts->filename(layer);
    auto cached = _texture_fdid_cache.find(name);
    if (cached == _texture_fdid_cache.end())
    {
      std::uint32_t fdid = 0;
      auto* project = Noggit::Project::CurrentProject::get();
      if (project && project->ClientData && project->ClientData->listfile())
        fdid = project->ClientData->listfile()->getFileDataID(name);
      cached = _texture_fdid_cache.emplace(name, fdid).first;
    }
    auto ids = _effects_by_texture.find(cached->second);
    if (ids == _effects_by_texture.end())
      return nullptr;
    for (std::uint32_t const id : ids->second)
      if (auto it = _effects.find(id); it != _effects.end())
        return &it->second;
    return nullptr;
  }

  Model* GroundEffects::modelFor(std::uint32_t doodad, World& world)
  {
    auto it = _models.find(doodad);
    if (it == _models.end())
    {
      auto d = _doodads.find(doodad);
      if (d == _doodads.end())
        return nullptr;
      auto* project = Noggit::Project::CurrentProject::get();
      BlizzardArchive::Listfile::FileKey key = d->second.model_file_id
        ? BlizzardArchive::Listfile::FileKey(d->second.model_file_id)
        : BlizzardArchive::Listfile::FileKey(d->second.model_path);
      if (project && project->ClientData && project->ClientData->listfile())
        key.deduceOtherComponent(project->ClientData->listfile());
      if (!d->second.model_file_id && d->second.model_path.empty())
        return nullptr;
      it = _models.emplace(doodad, scoped_model_reference(key, world.renderContext())).first;
    }
    Model* model = it->second.get();
    if (!model || model->loading_failed() || !model->finishedLoading())
      return nullptr;
    return model;
  }

  // -------------------------------------------------------------------- placement

  std::uint64_t GroundEffects::signatureOf(MapChunk* chunk, float density)
  {
    TextureSet* ts = chunk->getTextureSet();
    Fnv h;
    h.value(chunk->mt->index.x);
    h.value(chunk->mt->index.z);
    h.value(chunk->px);
    h.value(chunk->py);
    h.value(density);
    h.value(chunk->holes);
    h.value(chunk->_holes_high_res);
    for (int i = 0; i < 145; ++i)
      h.value(chunk->mVertices[i].y);
    if (ts)
    {
      auto const& mapping = ts->getDoodadMapping();
      h.bytes(mapping.data(), sizeof(mapping));
      h.bytes(ts->_doodadStencil.data(), ts->_doodadStencil.size());
      std::size_t const n = ts->num();
      h.value(n);
      for (std::size_t i = 0; i < n; ++i)
      {
        h.value(ts->getEffectForLayer(i));
        std::string const& name = ts->filename(i);
        h.bytes(name.data(), name.size());
      }
    }
    return h.h;
  }

  void GroundEffects::place(MapChunk* chunk, float density, std::vector<Placement>& out)
  {
    out.clear();
    TextureSet* ts = chunk->getTextureSet();
    if (!ts || ts->num() == 0)
      return;

    for (int cz = 0; cz < 8; ++cz)
    {
      for (int cx = 0; cx < 8; ++cx)
      {
        if (ts->getDoodadDisabledAt(cx, cz) || chunk->isHole(cx / 2, cz / 2))
          continue;
        Effect const* effect = effectFor(chunk, ts->getDoodadActiveLayerIdAt(static_cast<unsigned>(cx), static_cast<unsigned>(cz)));
        if (!effect || effect->density == 0)
          continue;

        std::uint32_t total_weight = 0;
        for (std::size_t i = 0; i < 4; ++i)
          if (effect->doodads[i] && _doodads.count(effect->doodads[i]))
            total_weight += std::max<std::uint32_t>(effect->weights[i], 1);
        if (total_weight == 0)
          continue;

        // Same seed for the same cell everywhere, so every editor (and every frame) shows the
        // same clutter.
        Fnv seed;
        seed.value(chunk->mt->index.x);
        seed.value(chunk->mt->index.z);
        seed.value(chunk->px);
        seed.value(chunk->py);
        seed.value(cx);
        seed.value(cz);
        Rng rng(seed.h);

        float const wanted = static_cast<float>(effect->density) * density;
        int count = static_cast<int>(wanted);
        if (rng.unit() < wanted - static_cast<float>(count))
          ++count;

        for (int n = 0; n < count; ++n)
        {
          // pick a doodad by weight
          std::uint32_t pick = static_cast<std::uint32_t>(rng.next() % total_weight);
          std::uint32_t doodad = 0;
          for (std::size_t i = 0; i < 4; ++i)
          {
            if (!effect->doodads[i] || !_doodads.count(effect->doodads[i]))
              continue;
            std::uint32_t const w = std::max<std::uint32_t>(effect->weights[i], 1);
            if (pick < w)
            {
              doodad = effect->doodads[i];
              break;
            }
            pick -= w;
          }
          if (!doodad)
            continue;

          float const u = rng.unit();
          float const v = rng.unit();
          float const heading = rng.unit() * 360.f;
          float const size_roll = rng.unit();

          EffectDoodad const& d = _doodads[doodad];
          float lo = d.size_min > 0.f ? d.size_min : 1.f;
          float hi = d.size_max > 0.f ? d.size_max : lo;
          if (hi < lo)
            std::swap(lo, hi);
          float const scale = lo + (hi - lo) * size_roll;

          glm::vec3 const pos(chunk->xbase + (static_cast<float>(cx) + u) * UNITSIZE,
                              surfaceHeight(chunk, cx, cz, u, v),
                              chunk->zbase + (static_cast<float>(cz) + v) * UNITSIZE);

          glm::mat4x4 m = glm::translate(glm::mat4x4(1.f), pos);
          m = glm::rotate(m, glm::radians(heading), glm::vec3(0.f, 1.f, 0.f));
          m = glm::scale(m, glm::vec3(scale));
          out.push_back(Placement { doodad, m, pos });
        }
      }
    }
  }

  // -------------------------------------------------------------------- per frame

  void GroundEffects::collect(World& world, glm::vec3 const& camera, math::frustum const& frustum, float distance,
                              float density, tsl::robin_map<Model*, std::vector<glm::mat4x4>>& models)
  {
    loadTables();
    ++_frame;
    if (_effects.empty() || distance <= 0.f || density <= 0.f)
      return;

    float const distance_sq = distance * distance;
    float const chunk_reach = CHUNKSIZE * 0.7072f; // centre to corner

    for (MapTile* tile : world.mapIndex.loaded_tiles())
    {
      if (!tile || !tile->finishedLoading())
        continue;
      for (unsigned z = 0; z < 16; ++z)
      {
        for (unsigned x = 0; x < 16; ++x)
        {
          MapChunk* chunk = tile->getChunk(x, z);
          if (!chunk)
            continue;

          glm::vec2 const centre(chunk->xbase + CHUNKSIZE * 0.5f, chunk->zbase + CHUNKSIZE * 0.5f);
          glm::vec2 const to_camera = centre - glm::vec2(camera.x, camera.z);
          float const reach = distance + chunk_reach;
          if (glm::dot(to_camera, to_camera) > reach * reach)
            continue;

          float min_y = chunk->mVertices[0].y, max_y = min_y;
          for (int i = 1; i < 145; ++i)
          {
            min_y = std::min(min_y, chunk->mVertices[i].y);
            max_y = std::max(max_y, chunk->mVertices[i].y);
          }
          // math::frustum::intersects takes (max, min), like every other caller. Passing
          // (min, max) turns it into a "fully inside" test, which drops the chunk under the
          // camera and every chunk crossing a screen edge.
          if (!frustum.intersects(glm::vec3(chunk->xbase + CHUNKSIZE, max_y + 6.f, chunk->zbase + CHUNKSIZE),
                                  glm::vec3(chunk->xbase, min_y - 2.f, chunk->zbase)))
            continue;

          if (TextureSet* ts = chunk->getTextureSet())
            ts->refreshLiveDoodadMapping(); // follows texture painting while a stroke is open

          ChunkPlacements& cache = _chunks[chunk];
          std::uint64_t const signature = signatureOf(chunk, density);
          if (cache.signature != signature || cache.last_used_frame == 0)
          {
            place(chunk, density, cache.placements);
            cache.signature = signature;
          }
          cache.last_used_frame = _frame;

          for (Placement const& p : cache.placements)
          {
            glm::vec3 const d = p.position - camera;
            if (d.x * d.x + d.z * d.z > distance_sq)
              continue;
            if (Model* model = modelFor(p.doodad, world))
              models[model].push_back(p.transform);
          }
        }
      }
    }

    // chunks no longer drawn (moved away, tile unloaded) drop their placements
    if (_frame % 120 == 0)
    {
      for (auto it = _chunks.begin(); it != _chunks.end();)
      {
        if (_frame - it->second.last_used_frame > ForgetAfterFrames)
          it = _chunks.erase(it);
        else
          ++it;
      }
    }
  }

  void GroundEffects::clear()
  {
    _chunks.clear();
    _models.clear();
  }
}
