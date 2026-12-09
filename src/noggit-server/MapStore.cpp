// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "MapStore.hpp"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

#include <algorithm>

namespace Noggit::Server
{
  using namespace Noggit::Collab;

  namespace
  {
    // 2 = adds map-level blobs (lights); version 1 files still load
    constexpr quint32 LiveFileVersion = 2;
    constexpr int ChunksPerFrame = 48;
    constexpr int ObjectsPerFrame = 256;

    QString folderName(qint32 map_id, QString const& basename)
    {
      QString safe;
      for (QChar c : basename)
        safe += (c.isLetterOrNumber() || c == '_' || c == '-') ? c : QChar('_');
      return QString("%1_%2").arg(safe.isEmpty() ? QString("map") : safe).arg(map_id);
    }
  }

  MapStore::MapStore(QString const& data_root, qint32 map_id, QString const& basename)
    : _dir(QDir(data_root).filePath(folderName(map_id, basename)))
    , _map_id(map_id)
    , _basename(basename)
  {
  }

  bool MapStore::load(QString* error)
  {
    if (!_dir.mkpath("files"))
    {
      if (error)
        *error = QString("Cannot create %1").arg(_dir.absolutePath());
      return false;
    }

    QFile meta(_dir.filePath("meta.json"));
    if (meta.open(QIODevice::ReadOnly))
    {
      QJsonObject const o = QJsonDocument::fromJson(meta.readAll()).object();
      _data_format = static_cast<quint32>(o.value("data_format").toInt(0));
      _next_uid = static_cast<quint32>(o.value("next_uid").toDouble(0));
      _last_saved_by = o.value("last_saved_by").toString();
      _last_saved_ms = static_cast<qint64>(o.value("last_saved_ms").toDouble(0));
    }
    else
    {
      _meta_dirty = true;
    }

    QDir const files(_dir.filePath("files"));
    QDirIterator it(files.absolutePath(), QDir::Files, QDirIterator::Subdirectories);
    int skipped_nested = 0;
    while (it.hasNext())
    {
      it.next();
      QString const rel = files.relativeFilePath(it.filePath());
      // Older builds stored everything under the map folder, Noggit's backups/ included (tens of
      // GB). Those are not map files: never read or serve them again.
      if (!isDirectMapFilePath(rel))
      {
        ++skipped_nested;
        continue;
      }
      QFile f(it.filePath());
      if (!f.open(QIODevice::ReadOnly))
        continue;
      QByteArray const bytes = f.readAll();
      // stores written by older builds may hold other file types: never serve those again
      if (!isAllowedMapFile(rel, bytes))
        continue;
      _files.insert(rel.toLower(), FileEntry{ rel, QCryptographicHash::hash(bytes, QCryptographicHash::Sha1) });
    }
    _ignored_nested = skipped_nested;

    loadLive();
    flush();
    return true;
  }

  void MapStore::setDataFormat(quint32 format)
  {
    _data_format = format;
    _meta_dirty = true;
  }

  void MapStore::setNextUid(quint32 uid)
  {
    if (uid != _next_uid)
    {
      _next_uid = uid;
      _meta_dirty = true;
    }
  }

  int MapStore::pendingEdits() const
  {
    return static_cast<int>(_chunks.size() + _objects.size() + _tile_objects.size() + _map_blobs.size());
  }

  quint64 MapStore::maxSeq() const
  {
    quint64 m = 0;
    for (auto const& c : _chunks) m = std::max(m, c.second.seq);
    for (auto const& o : _objects) m = std::max(m, o.second.seq);
    for (auto const& t : _tile_objects) m = std::max(m, t.second.seq);
    for (auto const& b : _map_blobs) m = std::max(m, b.second.seq);
    return m;
  }

  bool MapStore::pathBelongsToMap(QString const& relative) const
  {
    if (!isSafeRelativePath(relative))
      return false;
    QString const prefix = QString("world/maps/%1/").arg(_basename);
    return relative.startsWith(prefix, Qt::CaseInsensitive);
  }

  std::optional<std::pair<int, int>> MapStore::tileOfFile(QString const& relative) const
  {
    static QRegularExpression const re(R"(([^/]+)_(\d+)_(\d+)(?:_(?:tex\d|obj\d|lod))?\.adt$)",
                                       QRegularExpression::CaseInsensitiveOption);
    auto const m = re.match(relative);
    if (!m.hasMatch() || m.captured(1).compare(_basename, Qt::CaseInsensitive) != 0)
      return std::nullopt;
    return std::make_pair(m.captured(2).toInt(), m.captured(3).toInt());
  }

  QVector<SaveFileEntry> MapStore::filesDifferingFrom(QHash<QString, QByteArray> const& theirs) const
  {
    QVector<SaveFileEntry> out;
    QDir const files(_dir.filePath("files"));
    for (auto const& entry : _files)
    {
      auto const their = theirs.constFind(entry.relative_path.toLower());
      if (their != theirs.cend() && their.value() == entry.sha1)
        continue;
      QFile f(files.filePath(entry.relative_path));
      if (!f.open(QIODevice::ReadOnly))
        continue;
      out.push_back(SaveFileEntry{ entry.relative_path, f.readAll() });
    }
    return out;
  }

  QVector<SaveFileEntry> MapStore::readFiles(QStringList const& paths, QHash<QString, QByteArray> const& skip,
                                             QStringList* missing) const
  {
    QVector<SaveFileEntry> out;
    QDir const files(_dir.filePath("files"));
    auto add = [&](FileEntry const& entry)
    {
      auto const their = skip.constFind(entry.relative_path.toLower());
      if (their != skip.cend() && their.value() == entry.sha1)
        return;
      QFile f(files.filePath(entry.relative_path));
      if (!f.open(QIODevice::ReadOnly))
      {
        if (missing)
          *missing << entry.relative_path;
        return;
      }
      out.push_back(SaveFileEntry{ entry.relative_path, f.readAll() });
    };

    if (paths.isEmpty())
    {
      for (auto const& entry : _files)
        add(entry);
      return out;
    }
    QSet<QString> seen;
    for (QString const& p : paths)
    {
      QString const key = p.toLower();
      if (seen.contains(key))
        continue;
      seen.insert(key);
      auto const it = _files.constFind(key);
      if (it == _files.cend())
      {
        if (missing)
          *missing << p;
        continue;
      }
      add(it.value());
    }
    return out;
  }

  int MapStore::writeFiles(QVector<SaveFileEntry> const& files, QString const& saved_by, quint64 seq,
                           bool only_missing, QVector<SaveFileEntry>* accepted, QStringList* refused)
  {
    QDir const root(_dir.filePath("files"));
    std::set<std::pair<int, int>> tiles;
    bool lights_saved = false;
    int written = 0;

    for (auto const& f : files)
    {
      QString why;
      if (!pathBelongsToMap(f.relative_path))
        why = "outside this map's folder";
      else
        isAllowedMapFile(f.relative_path, f.bytes, &why);
      if (!why.isEmpty())
      {
        if (refused)
          refused->push_back(QString("%1 (%2)").arg(f.relative_path, why));
        continue;
      }
      QString const key = f.relative_path.toLower();
      auto existing = _files.find(key);
      if (only_missing && existing != _files.end())
        continue;

      // keep the case already on disk so a file is never stored twice
      QString const rel = existing != _files.end() ? existing->relative_path : f.relative_path;
      QString const path = root.filePath(rel);
      QDir().mkpath(QFileInfo(path).absolutePath());
      QSaveFile out(path);
      if (!out.open(QIODevice::WriteOnly) || out.write(f.bytes) != f.bytes.size() || !out.commit())
        continue;

      _files.insert(key, FileEntry{ rel, QCryptographicHash::hash(f.bytes, QCryptographicHash::Sha1) });
      if (auto tile = tileOfFile(rel))
        tiles.insert(*tile);
      if (key.endsWith("_lgt.wdt"))
        lights_saved = true;
      if (accepted)
        accepted->push_back(f);
      ++written;
    }

    if (written && !only_missing)
    {
      clearSavedTiles(tiles, seq);
      auto lights = _map_blobs.find(static_cast<quint16>(MsgType::MapLights));
      if (lights_saved && lights != _map_blobs.end() && lights->second.seq < seq)
        _map_blobs.erase(lights);
      _last_saved_by = saved_by;
      _last_saved_ms = QDateTime::currentMSecsSinceEpoch();
      _meta_dirty = true;
    }
    flush();
    return written;
  }

  void MapStore::clearSavedTiles(std::set<std::pair<int, int>> const& tiles, quint64 before_seq)
  {
    for (auto it = _chunks.begin(); it != _chunks.end();)
    {
      if (it->second.seq < before_seq && tiles.count({ it->first.tile_x, it->first.tile_z }))
      {
        _chunk_base[it->first] = std::move(it->second.blob); // still the base of the next patch
        it = _chunks.erase(it);
      }
      else
        ++it;
    }
    for (auto it = _objects.begin(); it != _objects.end();)
    {
      bool const unknown_tile = it->second.tile_x < 0;
      if (it->second.seq < before_seq && (unknown_tile || tiles.count({ it->second.tile_x, it->second.tile_z })))
        it = _objects.erase(it);
      else
        ++it;
    }
    for (auto it = _tile_objects.begin(); it != _tile_objects.end();)
    {
      if (it->second.seq < before_seq && tiles.count(it->first))
        it = _tile_objects.erase(it);
      else
        ++it;
    }
    _live_dirty = true;
  }

  void MapStore::recordChunkStates(QByteArray const& payload, quint64 seq)
  {
    QDataStream s(payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      ChunkKey key;
      QByteArray state;
      s >> key >> state;
      if (s.status() == QDataStream::Ok)
      {
        _chunk_base.erase(key);
        _chunks[key] = Live{ seq, std::move(state) };
      }
    }
    _live_dirty = true;
  }

  std::optional<QByteArray> MapStore::chunkState(ChunkKey const& key) const
  {
    if (auto it = _chunks.find(key); it != _chunks.end())
      return it->second.blob;
    if (auto it = _chunk_base.find(key); it != _chunk_base.end())
      return it->second;
    return std::nullopt;
  }

  void MapStore::applyChunkPatches(QByteArray const& payload, quint64 seq, QByteArray& relay, QByteArray& as_states,
                                   QVector<ChunkKey>& need_full)
  {
    relay.clear();
    as_states.clear();
    QDataStream s(payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;

    struct Applied { ChunkKey key; quint64 base; QByteArray patch; QByteArray state; };
    std::vector<Applied> applied;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      ChunkKey key;
      quint64 base = 0;
      QByteArray patch;
      s >> key >> base >> patch;
      if (s.status() != QDataStream::Ok)
        break;
      auto const current = chunkState(key);
      QByteArray state;
      if (!current || Collab::blobHash(*current) != base || !Collab::applyBytePatch(*current, patch, state))
      {
        need_full.push_back(key);
        continue;
      }
      _chunk_base.erase(key);
      _chunks[key] = Live{ seq, state };
      applied.push_back(Applied{ key, base, std::move(patch), std::move(state) });
    }
    if (applied.empty())
      return;
    _live_dirty = true;

    QDataStream r(&relay, QIODevice::WriteOnly);
    configureStream(r);
    QDataStream w(&as_states, QIODevice::WriteOnly);
    configureStream(w);
    r << static_cast<quint32>(applied.size());
    w << static_cast<quint32>(applied.size());
    for (auto const& a : applied)
    {
      r << a.key << a.base << a.patch;
      w << a.key << a.state;
    }
  }

  void MapStore::recordObjectUpserts(QByteArray const& payload, quint64 seq)
  {
    QDataStream s(payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      LiveObject o;
      quint32 uid = 0;
      s >> uid >> o.tile_x >> o.tile_z >> o.blob;
      if (s.status() != QDataStream::Ok)
        break;
      o.seq = seq;
      _objects[uid] = std::move(o);
    }
    _live_dirty = true;
  }

  void MapStore::recordObjectDeletes(QByteArray const& payload, quint64 seq)
  {
    QDataStream s(payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      LiveObject o;
      quint32 uid = 0;
      s >> uid >> o.tile_x >> o.tile_z;
      if (s.status() != QDataStream::Ok)
        break;
      o.seq = seq;
      o.deleted = true;
      _objects[uid] = std::move(o);
    }
    _live_dirty = true;
  }

  void MapStore::recordTileObjects(QByteArray const& payload, quint64 seq)
  {
    QDataStream s(payload);
    configureStream(s);
    qint32 tx = 0, tz = 0;
    s >> tx >> tz;
    if (s.status() == QDataStream::Ok)
    {
      _tile_objects[{ tx, tz }] = Live{ seq, payload };
      _live_dirty = true;
    }
  }

  void MapStore::recordMapBlob(MsgType type, QByteArray const& payload, quint64 seq)
  {
    _map_blobs[static_cast<quint16>(type)] = Live{ seq, payload };
    _live_dirty = true;
  }

  QVector<Frame> MapStore::replayFrames() const
  {
    enum class Kind { Chunk, Upsert, Delete, Tile, Blob };
    struct Item
    {
      quint64 seq;
      Kind kind;
      ChunkKey chunk;
      quint32 uid;
      std::pair<int, int> tile;
      quint16 blob_type = 0;
    };

    std::vector<Item> items;
    for (auto const& c : _chunks)
      items.push_back(Item{ c.second.seq, Kind::Chunk, c.first, 0, {} });
    for (auto const& o : _objects)
      items.push_back(Item{ o.second.seq, o.second.deleted ? Kind::Delete : Kind::Upsert, {}, o.first, {} });
    for (auto const& t : _tile_objects)
      items.push_back(Item{ t.second.seq, Kind::Tile, {}, 0, t.first });
    for (auto const& b : _map_blobs)
      items.push_back(Item{ b.second.seq, Kind::Blob, {}, 0, {}, b.first });
    std::stable_sort(items.begin(), items.end(), [](Item const& a, Item const& b) { return a.seq < b.seq; });

    QVector<Frame> frames;
    std::size_t i = 0;
    while (i < items.size())
    {
      Kind const kind = items[i].kind;
      Frame f;
      if (kind == Kind::Blob)
      {
        f.type = static_cast<MsgType>(items[i].blob_type);
        f.payload = _map_blobs.at(items[i].blob_type).blob;
        frames.push_back(f);
        ++i;
        continue;
      }
      if (kind == Kind::Tile)
      {
        f.type = MsgType::TileObjects;
        f.payload = _tile_objects.at(items[i].tile).blob;
        frames.push_back(f);
        ++i;
        continue;
      }

      std::size_t const limit = kind == Kind::Chunk ? ChunksPerFrame : ObjectsPerFrame;
      std::size_t j = i;
      while (j < items.size() && items[j].kind == kind && j - i < limit)
        ++j;

      QByteArray payload;
      QDataStream s(&payload, QIODevice::WriteOnly);
      configureStream(s);
      s << static_cast<quint32>(j - i);
      for (std::size_t k = i; k < j; ++k)
      {
        if (kind == Kind::Chunk)
        {
          s << items[k].chunk << _chunks.at(items[k].chunk).blob;
        }
        else
        {
          auto const& o = _objects.at(items[k].uid);
          s << items[k].uid << o.tile_x << o.tile_z;
          if (kind == Kind::Upsert)
            s << o.blob;
        }
      }
      f.type = kind == Kind::Chunk ? MsgType::ChunkStates
             : kind == Kind::Upsert ? MsgType::ObjectUpserts : MsgType::ObjectDeletes;
      f.payload = payload;
      frames.push_back(f);
      i = j;
    }
    return frames;
  }

  void MapStore::flush()
  {
    if (_meta_dirty && saveMeta())
      _meta_dirty = false;
    if (_live_dirty && saveLive())
      _live_dirty = false;
  }

  bool MapStore::saveMeta()
  {
    QJsonObject o;
    o["map_id"] = _map_id;
    o["basename"] = _basename;
    o["data_format"] = static_cast<int>(_data_format);
    o["next_uid"] = static_cast<double>(_next_uid);
    o["last_saved_by"] = _last_saved_by;
    o["last_saved_ms"] = static_cast<double>(_last_saved_ms);
    QSaveFile f(_dir.filePath("meta.json"));
    if (!f.open(QIODevice::WriteOnly))
      return false;
    f.write(QJsonDocument(o).toJson());
    return f.commit();
  }

  bool MapStore::saveLive()
  {
    QSaveFile f(_dir.filePath("live.bin"));
    if (!f.open(QIODevice::WriteOnly))
      return false;
    QDataStream s(&f);
    configureStream(s);
    s << LiveFileVersion;
    s << static_cast<quint32>(_chunks.size());
    for (auto const& c : _chunks)
      s << c.first << c.second.seq << c.second.blob;
    s << static_cast<quint32>(_objects.size());
    for (auto const& o : _objects)
      s << o.first << o.second.seq << o.second.tile_x << o.second.tile_z << o.second.deleted << o.second.blob;
    s << static_cast<quint32>(_tile_objects.size());
    for (auto const& t : _tile_objects)
      s << static_cast<qint32>(t.first.first) << static_cast<qint32>(t.first.second) << t.second.seq << t.second.blob;
    s << static_cast<quint32>(_map_blobs.size());
    for (auto const& b : _map_blobs)
      s << b.first << b.second.seq << b.second.blob;
    return s.status() == QDataStream::Ok && f.commit();
  }

  bool MapStore::loadLive()
  {
    QFile f(_dir.filePath("live.bin"));
    if (!f.open(QIODevice::ReadOnly))
      return false;
    QDataStream s(&f);
    configureStream(s);
    quint32 version = 0, n = 0;
    s >> version;
    if (version < 1 || version > LiveFileVersion)
      return false;

    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      ChunkKey key;
      Live l;
      s >> key >> l.seq >> l.blob;
      _chunks[key] = std::move(l);
    }
    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      quint32 uid = 0;
      LiveObject o;
      s >> uid >> o.seq >> o.tile_x >> o.tile_z >> o.deleted >> o.blob;
      _objects[uid] = std::move(o);
    }
    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      qint32 tx = 0, tz = 0;
      Live l;
      s >> tx >> tz >> l.seq >> l.blob;
      _tile_objects[{ tx, tz }] = std::move(l);
    }
    if (version >= 2)
    {
      s >> n;
      for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
      {
        quint16 type = 0;
        Live l;
        s >> type >> l.seq >> l.blob;
        _map_blobs[type] = std::move(l);
      }
    }
    return s.status() == QDataStream::Ok;
  }
}
