// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// The server's copy of one map:
//   <data>/<basename>_<map id>/
//     meta.json   map id, basename, data format, next uid, last save
//     files/...   the map's files as editors last saved them (paths relative to a project folder,
//                 e.g. world/maps/Foo/Foo_32_31.adt)
//     live.bin    edits not saved yet: latest chunk state per chunk, latest state per object,
//                 latest full object list per tile, each with its sequence number
// The server never decodes chunk/object blobs, so it works with any data format.

#pragma once

#include <noggit/collab/CollabProtocol.hpp>

#include <QByteArray>
#include <QDir>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

#include <map>
#include <optional>
#include <set>
#include <utility>

namespace Noggit::Server
{
  using Collab::ChunkKey;
  using Collab::Frame;
  using Collab::SaveFileEntry;

  class MapStore
  {
  public:
    MapStore(QString const& data_root, qint32 map_id, QString const& basename);

    bool load(QString* error);
    QString directory() const { return _dir.absolutePath(); }

    bool hasDataFormat() const { return _data_format != 0; }
    quint32 dataFormat() const { return _data_format; }
    void setDataFormat(quint32 format);

    quint32 nextUid() const { return _next_uid; }
    void setNextUid(quint32 uid);

    int fileCount() const { return _files.size(); }
    //! Files found in subfolders of the stored map folder (e.g. backups/ uploaded by older builds),
    //! ignored since they are not map files. They stay on disk; delete them by hand.
    int ignoredNestedFiles() const { return _ignored_nested; }
    int pendingEdits() const;
    //! Highest sequence number among stored edits (the server continues above it after a restart).
    quint64 maxSeq() const;

    //! Files whose content differs from (or is missing in) `theirs` (keys: lower-case paths).
    QVector<SaveFileEntry> filesDifferingFrom(QHash<QString, QByteArray> const& theirs) const;

    //! Stored files by relative path (any case); empty `paths` = every stored file. Files whose
    //! hash matches `skip` (keys: lower-case paths) are left out; names not stored go to `missing`.
    QVector<SaveFileEntry> readFiles(QStringList const& paths, QHash<QString, QByteArray> const& skip = {},
                                     QStringList* missing = nullptr) const;

    //! Store saved files. Returns how many were written. Refuses paths outside this map and
    //! anything Collab::isAllowedMapFile rejects (other file types, bad headers); `accepted`
    //! gets the files written (to forward), `refused` a line per refused file.
    int writeFiles(QVector<SaveFileEntry> const& files, QString const& saved_by, quint64 seq,
                   bool only_missing, QVector<SaveFileEntry>* accepted = nullptr,
                   QStringList* refused = nullptr);

    void recordChunkStates(QByteArray const& payload, quint64 seq);
    //! Apply a ChunkPatches payload (wire v3). Entries whose base hash matches the server's copy of
    //! the chunk are stored as whole states; `relay` gets those entries as a ChunkPatches payload,
    //! `as_states` the resulting whole states as a ChunkStates payload (for v2 editors). Entries
    //! whose base does not match (or with no copy here) go to `need_full`. Empty payloads when
    //! nothing applied.
    void applyChunkPatches(QByteArray const& payload, quint64 seq, QByteArray& relay, QByteArray& as_states,
                           QVector<ChunkKey>& need_full);
    //! The server's current state of a chunk: an unsaved edit, else the last state it saw before
    //! that tile was saved (kept in memory so patches still apply after a save).
    std::optional<QByteArray> chunkState(ChunkKey const& key) const;
    void recordObjectUpserts(QByteArray const& payload, quint64 seq);
    void recordObjectDeletes(QByteArray const& payload, quint64 seq);
    void recordTileObjects(QByteArray const& payload, quint64 seq);
    //! Map-level state sent whole (e.g. MapLights): only the latest of each type is kept.
    void recordMapBlob(Collab::MsgType type, QByteArray const& payload, quint64 seq);

    //! Unsaved edits as frames to send a joining editor, in the order they happened.
    QVector<Frame> replayFrames() const;

    //! Persist live.bin / meta.json if they changed.
    void flush();

    //! Tile (x, y) of an ADT path of this map (<map>_x_y[_tex0|_obj0|_obj1|_lod].adt).
    std::optional<std::pair<int, int>> tileOfFile(QString const& relative) const;

  private:
    struct Live
    {
      quint64 seq = 0;
      QByteArray blob;
    };
    struct LiveObject
    {
      quint64 seq = 0;
      qint32 tile_x = -1;
      qint32 tile_z = -1;
      bool deleted = false;
      QByteArray blob;
    };

    bool pathBelongsToMap(QString const& relative) const;
    void clearSavedTiles(std::set<std::pair<int, int>> const& tiles, quint64 before_seq);
    bool saveMeta();
    bool saveLive();
    bool loadLive();

    QDir _dir;
    qint32 _map_id;
    QString _basename;
    quint32 _data_format = 0;
    quint32 _next_uid = 0;
    QString _last_saved_by;
    qint64 _last_saved_ms = 0;

    struct FileEntry
    {
      QString relative_path;
      QByteArray sha1;
    };
    QHash<QString, FileEntry> _files; // key: lower-case relative path

    std::map<ChunkKey, Live> _chunks;
    //! Chunk states dropped from _chunks by a save: patch bases only, never replayed or persisted.
    std::map<ChunkKey, QByteArray> _chunk_base;
    std::map<quint32, LiveObject> _objects;
    std::map<std::pair<int, int>, Live> _tile_objects;
    std::map<quint16, Live> _map_blobs; // key: MsgType
    int _ignored_nested = 0;
    bool _live_dirty = false;
    bool _meta_dirty = false;
  };
}
