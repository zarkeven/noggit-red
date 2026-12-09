// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// Live Session glue between one MapView and the network:
//  - captures local edits (finished actions, open strokes every 100 ms, undo/redo) and sends
//    chunk + object state;
//  - applies remote state on the GUI thread (deferring chunks/objects the local stroke is
//    touching, and tiles that are not loaded yet);
//  - forwards saves (changed files in the map folder) and writes peers' saves to disk;
//  - on join, uploads the map to an empty server store, or gets the server's copy
//    (differing files + unsaved edits) from noggit-server;
//  - sends/receives presence (camera, cursor, tool) for the overlay and minimap;
//  - enforces Git ADT checkout ownership on both ends.

#pragma once

#include <noggit/collab/ChunkStateCodec.hpp>
#include <noggit/collab/CollabProtocol.hpp>
#include <noggit/collab/ObjectStateCodec.hpp>

#include <QHash>
#include <QObject>
#include <QPair>
#include <QSet>
#include <QString>
#include <QStringList>

#include <glm/vec3.hpp>

#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <unordered_map>
#include <vector>

class MapView;
class MapChunk;
class QTimer;

namespace Noggit
{
  class Action;
}

namespace Noggit::Collab
{
  class CollabClient;

  class CollabSession : public QObject
  {
    Q_OBJECT
  public:
    struct RemotePeer
    {
      PeerInfo info;
      PresenceInfo presence;
      bool has_presence = false;
    };

    explicit CollabSession(MapView* view);
    ~CollabSession() override;

    //! `host_key`: optional key matching the server's --host-key, for kick / ban rights.
    void join(QString const& address, quint16 port, QString const& password, QString const& display_name,
              QString const& host_key = {});

    //! Peer-to-peer: start noggit-server from Noggit's folder in its own console window
    //! (fresh store in the temp folder), wait until it listens, join it on 127.0.0.1 and
    //! upload this map. Others then join this PC's address. Returns false (with `error`) if
    //! the server could not be started.
    bool hostLocalServer(quint16 port, QString const& password, QString const& display_name, QString* error);
    //! True after hostLocalServer() started a server window from this editor.
    bool startedLocalServer() const { return _hosted_port != 0; }
    quint16 hostedPort() const { return _hosted_port; }
    //! IPv4 addresses others can use to reach this PC (LAN / VPN).
    static QStringList lanAddresses();
    void leave();

    //! Connecting, or waiting to reconnect after the connection dropped.
    bool isConnecting() const;
    bool isReconnecting() const { return _reconnect_attempt > 0; }
    bool isJoined() const;
    //! "Server build 4031 - map stored (812 files, 3 unsaved edits)"
    QString serverText() const;
    QString statusText() const { return _status; }
    quint32 myId() const;
    quint32 myColor() const;
    qint64 pingMs() const;
    QHash<quint32, RemotePeer> const& remotePeers() const { return _remote; }

    //! MapView::save calls this after writing files: send what changed in the map folder.
    void onLocalSaveFinished();
    //! Send every unsaved tile's chunks and objects to everyone (catch-all for edits made
    //! without undo history, e.g. imports).
    void pushUnsavedTiles();
    //! Ask the server for its copy of map files (project-relative or map-relative paths; empty =
    //! every file it stores). Files identical to ours are skipped; the rest arrive as PushFiles.
    void requestServerFiles(QStringList const& paths = {});
    //! Host / operator: have the server send its copy of `paths` (empty = every file) to one peer,
    //! or to everyone else with PushToEveryone.
    void sendServerFilesTo(quint32 peer_id, QStringList const& paths = {});

    static QString defaultDisplayName();

    // Moderation (only works when isHost(); the server checks too).
    bool isHost() const;
    void kickPeer(quint32 peer_id, QString const& reason);
    void banPeer(quint32 peer_id, QString const& reason);
    void requestBanList();
    void unban(QString const& ban_id);

  signals:
    void banListReceived(Noggit::Collab::BanListInfo list);
    void statusChanged(QString text);
    void peersChanged();
    void notify(QString text); // short user-facing notice (status bar)

  private:
    // Remote edits wait here until they can be applied (tile loaded, not in the open stroke).
    // `own_at_receipt`: our last own edit message touching the same key when this arrived. The
    // server orders everything; anything we send after receiving a remote edit is ordered after
    // it, so when we have sent a newer edit of that key by apply time, the remote one is dropped.
    struct PendingChunk
    {
      QByteArray state;
      quint32 author = 0;
      quint32 own_at_receipt = 0;
    };
    struct PendingObject
    {
      bool remove = false;
      ObjectState state;
      quint32 own_at_receipt = 0;
    };
    struct PendingTileObjects
    {
      std::vector<ObjectState> states;
      quint32 sent_at_receipt = 0;  // _edit_frames_sent when it arrived
      std::set<unsigned> keep_local; // uids with our own edits ordered after this message
    };
    //! Edits made while the connection was down, captured right before the reconnect resync
    //! (which reloads tiles) and re-applied + sent once it is done.
    struct OfflineStash
    {
      std::vector<std::pair<ChunkKey, QByteArray>> chunks;
      std::vector<ObjectState> objects;
      std::vector<unsigned> deleted;
      std::optional<QByteArray> lights;
    };

    void onJoined();
    void onDisconnected(QString reason);
    void onFrame(Frame const& frame);
    void setStatus(QString const& text);

    // outgoing
    void onActionEnd(Action* action);
    void onAboutToReplay(Action* action);
    void onReplayed(Action* action, bool redo);
    void tick();
    //! Send changed chunks: a byte patch against the state the session has (wire v3), else the
    //! whole state. `force`: whole state even when unchanged (and even on checked-out tiles).
    void sendChunks(std::vector<MapChunk*> const& chunks, bool force);
    //! Send these whole chunk states as they are (offline stash, server asked for whole states).
    void sendChunkStates(std::vector<std::pair<ChunkKey, QByteArray>> const& states);
    void sendObjects(std::vector<unsigned> const& uids, bool force);
    void sendObjectStates(std::vector<ObjectState> const& upserts, std::vector<unsigned> const& deletes);
    //! Send an edit message and return its number (the server acknowledges by number).
    quint32 sendEdit(MsgType type, QByteArray const& payload, quint32 target = 0);
    //! True when we sent an edit of this key the server has not acknowledged yet: a remote edit
    //! arriving now was ordered before ours and must not be applied.
    bool ownEditPending(quint32 own_frame) const { return _ordered && own_frame > _edit_frames_acked; }
    quint32 ownChunkFrame(ChunkKey const& key) const;
    quint32 ownObjectFrame(unsigned uid) const;
    void receiveChunkPatches(Frame const& frame);
    void receiveEditAck(Frame const& frame);
    void acceptRemoteChunk(ChunkKey const& key, QByteArray state, quint32 author);
    void requestChunks(std::vector<ChunkKey> const& keys);
    //! Drop known chunk states of tiles that are not loaded (they are asked for again if needed).
    void trimKnownChunks();
    // reconnect after a network drop
    void scheduleReconnect(QString const& reason);
    void reconnectNow();
    void stopReconnecting();
    void recordOfflineEdits(Action* action);
    void captureOfflineStash();
    void replayOfflineStash();
    // checkout enforcement in this editor
    bool tileLockedForMe(int tile_x, int tile_z) const;
    //! Tiles (x, z) a finished action changed that someone else has checked out.
    std::set<std::pair<int, int>> lockedTilesTouchedBy(Action* action) const;
    void undoLockedAction(Action* action, std::set<std::pair<int, int>> const& tiles);
    void installEditLock(bool on);
    void sendTileObjects(int tile_x, int tile_z, quint32 target);
    void sendPresence();
    void checkCheckoutChanges();
    //! Send the map's point/spot lights when they differ from what was last sent/applied.
    void sendLightsIfChanged(bool force = false);
    //! Host only: back up the world when the interval set in Preferences has passed.
    void autoBackupIfDue();

    // incoming
    void receiveChunkStates(Frame const& frame);
    void receiveObjectUpserts(Frame const& frame);
    void receiveObjectDeletes(Frame const& frame);
    void receiveTileObjects(Frame const& frame);
    void receiveSaveFiles(Frame const& frame);
    void receivePushFiles(Frame const& frame);
    //! Join resync: reload every tile in `extra` plus every tile still waiting in _resync_reload
    //! (once each), so loaded tiles show the session's copy instead of local unsaved edits.
    void reloadForResync(std::set<std::pair<int, int>> const& extra = {});
    enum class WriteResult { Written, Unchanged, Refused, Failed };
    //! Check an incoming file (inside this map's folder, allowed type/content, resolves inside the
    //! project) and write it atomically. Unchanged = the same bytes are already on disk.
    WriteResult writeIncomingFile(QString const& relative, QByteArray const& bytes, QString* why);
    //! The map's main WDT (not _lgt/_occ/_fogs/_mpv): changing it needs the map reopened.
    static bool isMainWdt(QString const& relative);
    void uploadMapToServer();
    void flushPending();
    void removeLingeringDeletedObjects();

    // checkout rules
    bool userMayEditTile(int tile_x, int tile_z, QString const& github_user) const;
    bool authorMayEditTile(quint32 sender, int tile_x, int tile_z) const;
    bool localMayEditTile(int tile_x, int tile_z);
    //! Session name of a peer: the identity used for map checkouts in a Live Session.
    QString nameOf(quint32 peer_id) const;

    // files
    std::filesystem::path projectRoot() const;
    std::filesystem::path mapFolder() const;
    QHash<QString, QPair<qint64, qint64>> scanMapFolder() const;
    QString relativeToProject(std::filesystem::path const& p) const;
    std::filesystem::path resolveProjectPath(QString const& relative) const;
    std::optional<std::pair<int, int>> tileOfFile(QString const& relative) const;
    void updateMinimapMarkers();

    MapView* _view;
    CollabClient* _client = nullptr;
    QTimer* _timer = nullptr;
    QString _status = "Not connected";
    QString _my_github;
    QString _my_name; // session display name = checkout identity
    bool _connecting = false;
    bool _resyncing = false;
    //! Tiles that were loaded when the join resync started: all are reloaded from disk once the
    //! server's files are written, before its unsaved edits are applied.
    std::set<std::pair<int, int>> _resync_reload;
    bool _auto_upload = false;      // hosting: upload the map without asking
    quint16 _hosted_port = 0;
    QTimer* _host_wait = nullptr;   // polls until the started server listens
    quint32 _data_format = DataFormat;

    QHash<quint32, RemotePeer> _remote;

    // How to get back in after a network drop.
    QString _join_address;
    quint16 _join_port = 0;
    QString _join_password;
    QString _join_host_key;
    bool _was_joined = false;     // the connection that just dropped had been joined
    bool _leaving = false;        // leave() in progress: no reconnect
    int _reconnect_attempt = 0;   // > 0 while reconnecting
    QTimer* _reconnect_timer = nullptr;
    std::set<ChunkKey> _offline_chunks;
    std::set<unsigned> _offline_uids;
    bool _offline_lights = false;
    std::optional<OfflineStash> _offline_stash;

    // Server order of our own edits (wire v3): we number every edit message we send, the server
    // acknowledges them by number.
    bool _ordered = false;
    quint32 _edit_frames_sent = 0;
    quint32 _edit_frames_acked = 0;
    std::unordered_map<ChunkKey, quint32, ChunkKeyHash> _own_chunk_frame;
    std::unordered_map<unsigned, quint32> _own_object_frame;
    quint32 _own_lights_frame = 0;
    quint32 _pending_lights_own = 0;
    //! The session's state of each chunk as far as we know (last sent or received): the base of
    //! the next patch we send, and of patches we receive.
    std::unordered_map<ChunkKey, QByteArray, ChunkKeyHash> _known;
    std::set<ChunkKey> _requested_chunks;

    std::unordered_map<unsigned, std::size_t> _object_hash;
    std::unordered_map<unsigned, std::pair<int, int>> _object_tile; // last known tile per uid
    std::vector<unsigned> _replay_uids_before;
    std::size_t _lights_hash = 0;
    qint64 _last_auto_backup_ms = 0;
    QHash<QString, QPair<qint64, qint64>> _last_auto_backup_files; // map folder at the last backup
    std::optional<QByteArray> _pending_lights;
    std::mutex _added_mutex;
    std::vector<unsigned> _added_uids; // from World's object-added listener

    std::unordered_map<ChunkKey, PendingChunk, ChunkKeyHash> _pending_chunks;
    std::map<quint32, PendingObject> _pending_objects;
    std::map<std::pair<int, int>, PendingTileObjects> _pending_tile_objects;
    std::set<std::pair<int, int>> _requested_tile_loads;
    std::set<unsigned> _deleted_uids;
    std::set<std::pair<int, int>> _blocked_tiles_notified;

    QHash<QString, QPair<qint64, qint64>> _baseline;
    //! SHA-1 of map files by project-relative path, valid while size and modification time match.
    struct HashCacheEntry
    {
      qint64 size = 0;
      qint64 mtime = 0;
      QByteArray sha1;
    };
    QHash<QString, HashCacheEntry> _hash_cache;
    //! Bumped on every join / disconnect: a join's background hashing is dropped when it is stale.
    quint64 _join_generation = 0;
    std::set<std::pair<std::size_t, std::size_t>> _my_checkouts;

    PresenceInfo _last_presence;
    int _tick_count = 0;
  };
}
