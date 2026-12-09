// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// Live Session wire protocol. Shared by the editor (CollabClient / CollabSession) and the
// noggit-server executable (src/noggit-server). Qt Core only: no editor headers here.
//
// Frame layout (little endian). This layout never changes between versions:
//   u32 body_length  (bytes after this field)
//   u16 type
//   u32 sender       (peer id, set by the server; 0 = server itself)
//   u32 target       (peer id; 0 = everyone in the room except the sender)
//   u64 seq          (server-assigned order; 0 = unsequenced)
//   u8  compressed   (1 = payload is qCompress'ed)
//   ... payload
//
// Compatibility (builds of different ages can share a session):
//  - Wire version: message set and handshake. Each side sends its [min, max]; they work
//    together when the ranges overlap. Handshake structs only ever grow at the end, and
//    readers ignore trailing fields they don't know, so add fields instead of changing them.
//  - Data format: how chunk/object state blobs are encoded. The server never decodes them;
//    it stores and forwards opaque blobs keyed by tile/chunk/uid. Each map room has one
//    data format (fixed when its store is created). An editor may join when the room's
//    format is inside [DataFormatMin, DataFormat] of that build.
//  - Unknown message types are relayed by the server and ignored by editors.
//  When you change ChunkStateCodec/ObjectStateCodec output, bump DataFormat and keep
//  encoding/decoding the old format(s) down to DataFormatMin.

#pragma once

#include <QByteArray>
#include <QDataStream>
#include <QIODevice>
#include <QString>
#include <QStringList>
#include <QVector>

#include <cstddef>
#include <cstdint>

namespace Noggit::Collab
{
  //! v3: ChunkPatches (byte diffs instead of whole chunk states), EditAck (the server confirms
  //! the order of each editor's own edits) and ChunkRequest. A v3 server still talks to v2
  //! editors: they get whole chunk states and no acks.
  constexpr quint32 WireVersion = 3;
  constexpr quint32 WireVersionMin = 2;
  //! First wire version with ChunkPatches / EditAck / ChunkRequest.
  constexpr quint32 WireOrderedEdits = 3;
  constexpr quint32 DataFormat = 1;
  constexpr quint32 DataFormatMin = 1;

  constexpr quint16 DefaultPort = 4810;
  //! Largest frame after login (SaveFiles parts stay below MaxFilesPerFrameBytes + overhead).
  constexpr quint32 MaxFrameBytes = 96u * 1024u * 1024u;
  //! Before the password is accepted only a Hello may arrive: anything bigger is cut off.
  constexpr quint32 PreAuthMaxFrameBytes = 64u * 1024u;
  //! SaveFiles payloads are split so one frame stays well below MaxFrameBytes.
  constexpr qint64 MaxFilesPerFrameBytes = 48ll * 1024 * 1024;
  constexpr quint32 UidBlockSize = 50000;

  enum class MsgType : quint16
  {
    // handshake / membership (server <-> editor)
    Hello = 1,          // editor -> server: HelloInfo
    Welcome,            // server -> editor: WelcomeInfo
    Reject,             // server -> editor: QString reason
    PeerJoined,         // server -> room: PeerInfo
    PeerLeft,           // server -> room: quint32 peer id
    UidBlockRequest,    // editor -> server: (empty)
    UidBlockGrant,      // server -> editor: quint32 first, quint32 count
    Ping,               // either way: qint64 ms
    Pong,               // either way: qint64 ms (echo)

    // editor data: stored by the server (until the next save of that tile) and relayed
    ChunkStates = 100,  // quint32 n, n x (ChunkKey, QByteArray state)
    ObjectUpserts,      // quint32 n, n x (quint32 uid, qint32 tile_x, qint32 tile_z, QByteArray state)
    ObjectDeletes,      // quint32 n, n x (quint32 uid, qint32 tile_x, qint32 tile_z)
    SaveFiles,          // SaveFilesInfo: written into the server's map store, then relayed
    ResyncRequest,      // editor -> server: ResyncRequestInfo (hashes of the editor's map files)
    TileObjects,        // qint32 tile_x, qint32 tile_z, QByteArray (quint32 n, n x ObjectState)
    ResyncDone,         // server -> editor: (empty)
    Presence,           // PresenceInfo (relayed only, unsequenced)
    CheckoutChanged,    // (empty), relayed only: run the Git checkout sync now
    SeedFiles,          // editor -> server: SaveFilesInfo, fills an empty map store
    // Whole map-level state, latest wins; stored until a save writes the matching files.
    // Added after wire v2 shipped: older servers relay it without storing, older editors ignore it.
    MapLights = 110,    // opaque PointLightCodec blob: every point/spot light of the map
    // Moderation, host only (the server checks): editor -> server.
    KickPeer = 111,     // ModerationInfo: disconnect a peer of the room
    BanPeer,            // ModerationInfo: disconnect and refuse their IP / GitHub user from now on
    BanListRequest,     // (empty) -> server answers BanList
    BanList,            // server -> host: BanListInfo
    Unban,              // QString ban id -> server answers BanList
    // Live Session map checkout (no Git): the server owns checkouts.json and enforces it.
    CheckoutTiles = 116,  // editor -> server: CheckoutRequestInfo
    CheckoutList,         // server -> room: CheckoutListInfo for the room's map (after every change)
    Notice,               // server -> editor: QString, shown in the status bar
    // Server -> editor file transfer (the reverse of SaveFiles), added after wire v2 shipped:
    // older servers relay FileRequest without answering, older editors ignore PushFiles.
    PushFiles = 119,      // server -> editor: PushFilesInfo, one part of a push (files from the map store)
    FileRequest,          // editor -> server: FileRequestInfo, answered with PushFiles
    // Wire v3 (only sent between v3 sides; the server turns patches into ChunkStates for v2 editors):
    //! quint32 n, n x (ChunkKey, quint64 base_hash, QByteArray patch): makeBytePatch() of the
    //! chunk's state against the state with blobHash() == base_hash. The server applies it to its
    //! own copy; when that copy has another hash it drops the patch and asks for the whole state
    //! (EditAckInfo::need_full). Receivers do the same check and ask with ChunkRequest.
    ChunkPatches = 121,
    EditAck,              // server -> editor: EditAckInfo, after each of the editor's edit messages
    ChunkRequest,         // editor -> server: quint32 n, n x ChunkKey; answered with ChunkStates (sender 0)
  };

  //! Edit messages the server sequences, stores and acknowledges (EditAck counts these).
  inline bool isEditMessage(MsgType type)
  {
    switch (type)
    {
    case MsgType::ChunkStates:
    case MsgType::ChunkPatches:
    case MsgType::ObjectUpserts:
    case MsgType::ObjectDeletes:
    case MsgType::TileObjects:
    case MsgType::MapLights:
      return true;
    default:
      return false;
    }
  }

  struct Frame
  {
    MsgType type = MsgType::Ping;
    quint32 sender = 0;
    quint32 target = 0;
    quint64 seq = 0;
    QByteArray payload;
  };

  QByteArray encodeFrame(Frame const& frame);

  //! Incremental frame parser for a TCP byte stream.
  class FrameReader
  {
  public:
    void append(QByteArray const& bytes);
    //! Returns true and fills `out` when a whole frame is buffered.
    bool next(Frame& out);
    bool failed() const { return _failed; }
    //! Largest frame (wire size and uncompressed size) accepted; anything bigger fails the
    //! reader as soon as its length is known, before the data is buffered or inflated.
    void setMaxFrameBytes(quint32 max) { _max_frame = max; }

  private:
    QByteArray _buffer;
    bool _failed = false;
    quint32 _max_frame = MaxFrameBytes;
  };

  struct PeerInfo
  {
    quint32 id = 0;
    QString display_name;
    QString github_user;
    quint32 color = 0xffffffff; // ARGB
    qint64 joined_ms = 0;
    qint32 build_number = 0;
    bool is_host = false; // may kick / ban
  };

  struct HelloInfo
  {
    quint32 wire_max = WireVersion;
    QString password;
    QString display_name;
    QString github_user;
    qint32 map_id = -1;
    QString map_basename;
    quint32 highest_uid = 0;
    // appended fields (absent from older builds: defaults apply)
    quint32 wire_min = WireVersionMin;
    quint32 data_format_min = DataFormatMin;
    quint32 data_format_max = DataFormat;
    qint32 build_number = 0;
    //! Host key: matches the server's (Host session passes it, VPS admins type it) => host rights.
    QString host_key;
  };

  struct WelcomeInfo
  {
    quint32 your_id = 0;
    quint32 your_color = 0xffffffff;
    QVector<PeerInfo> peers;     // everyone else already in this map's room
    quint32 wire_version = WireVersion; // negotiated
    quint32 data_format = DataFormat;   // the room's data format; encode with this
    qint32 server_build = 0;
    quint32 store_file_count = 0;       // 0 = the server has no copy of this map yet
    quint32 store_pending_edits = 0;    // unsaved edits held by the server
    bool you_are_host = false;
  };

  struct ModerationInfo
  {
    quint32 peer_id = 0;
    QString reason;
  };

  struct BanEntry
  {
    QString id;
    QString ip;            // empty for peers on the server's own machine (never IP-banned)
    QString display_name;
    QString github_user;
    QString reason;
    QString banned_by;
    qint64 when_ms = 0;
  };

  struct BanListInfo
  {
    QVector<BanEntry> bans;
  };

  struct CheckoutTile
  {
    qint32 x = 0;
    qint32 y = 0;
  };

  struct CheckoutRequestInfo
  {
    bool check_out = true; // false = check in (release)
    QVector<CheckoutTile> tiles;
  };

  struct CheckoutEntry
  {
    qint32 x = 0;
    qint32 y = 0;
    QString checked_out_by; // session display name
  };

  struct CheckoutListInfo
  {
    qint32 map_id = -1;
    QVector<CheckoutEntry> entries;
  };

  struct SaveFileEntry
  {
    QString relative_path; // relative to the project folder, '/' separated
    QByteArray bytes;
  };

  struct SaveFilesInfo
  {
    bool resync = false; // true: part of a join resync, the receiver reloads the affected tiles
    QVector<SaveFileEntry> files;
  };

  struct FileHashEntry
  {
    QString relative_path;
    QByteArray sha1;
  };

  struct ResyncRequestInfo
  {
    QVector<FileHashEntry> files; // what the joiner has on disk for this map
  };

  struct PushFileEntry
  {
    QString relative_path; // relative to the project folder, '/' separated
    QByteArray bytes;
    QByteArray sha1;       // of `bytes`; the receiver refuses the file when it does not match
  };

  //! One part of a server -> editor push. A push is split between files (never inside one), so
  //! each part can be written on its own; part / part_count only report progress.
  struct PushFilesInfo
  {
    quint32 transfer_id = 0;
    quint32 part = 0;          // 0-based
    quint32 part_count = 1;
    QString origin;            // who started it: "the server", an operator's name, the requester
    //! true: the server's copy replaces the editor's, so loaded tiles are reloaded even when they
    //! hold unsaved edits (the server dropped its own older unsaved edits for them). false: tiles
    //! with unsaved local edits keep them in memory; only the files on disk are replaced.
    bool replace_unsaved = false;
    QVector<PushFileEntry> files;
  };

  //! FileRequestInfo::to_peer value: push to everyone in the room except the requester.
  constexpr quint32 PushToEveryone = 0xffffffffu;
  //! Most paths one FileRequest may name.
  constexpr int MaxRequestedPaths = 4096;

  struct FileRequestInfo
  {
    //! Relative paths inside world/maps/<map>/; empty = every file the server stores for the map.
    QStringList paths;
    //! What the requester already has (only used when to_peer == 0): identical files are skipped.
    QVector<FileHashEntry> have;
    //! 0 = send to me; PushToEveryone = everyone else in the room; other = that peer.
    //! Pushing to others needs host / operator rights (the server checks).
    quint32 to_peer = 0;
  };

  struct PresenceInfo
  {
    float camera[3] {};
    float camera_dir[3] {};
    float cursor[3] {};
    qint32 tile_x = -1;
    qint32 tile_z = -1;
    QString tool;
  };

  //! Chunk address inside a map; the server keys stored chunk states by it.
  struct ChunkKey
  {
    qint32 tile_x = 0;
    qint32 tile_z = 0;
    qint32 px = 0;
    qint32 py = 0;

    bool operator==(ChunkKey const& o) const
    {
      return tile_x == o.tile_x && tile_z == o.tile_z && px == o.px && py == o.py;
    }
    bool operator<(ChunkKey const& o) const
    {
      if (tile_x != o.tile_x) return tile_x < o.tile_x;
      if (tile_z != o.tile_z) return tile_z < o.tile_z;
      if (px != o.px) return px < o.px;
      return py < o.py;
    }
  };

  struct ChunkKeyHash
  {
    std::size_t operator()(ChunkKey const& k) const noexcept
    {
      return (static_cast<std::size_t>(k.tile_x) << 24) ^ (static_cast<std::size_t>(k.tile_z) << 12)
           ^ (static_cast<std::size_t>(k.px) << 4) ^ static_cast<std::size_t>(k.py);
    }
  };

  //! Server -> editor after each of that editor's edit messages (isEditMessage), in order.
  struct EditAckInfo
  {
    //! How many edit messages from this editor the server has handled so far (all of them,
    //! including ones it dropped because of checkouts).
    quint32 edit_frames = 0;
    //! Chunks whose patch did not match the server's copy: the editor sends their whole state.
    QVector<ChunkKey> need_full;
  };

  //! 64-bit FNV-1a: identifies the base a ChunkPatches entry was made against.
  quint64 blobHash(QByteArray const& bytes);

  //! Byte diff turning `base` into `target`: quint32 target size, then runs of
  //! (varint skip, varint length, bytes). Bytes past the end of `base` count as 0.
  QByteArray makeBytePatch(QByteArray const& base, QByteArray const& target);
  //! Apply makeBytePatch() output. False on malformed input (out is then unspecified).
  bool applyBytePatch(QByteArray const& base, QByteArray const& patch, QByteArray& out);

  QDataStream& operator<<(QDataStream& s, ChunkKey const& k);
  QDataStream& operator>>(QDataStream& s, ChunkKey& k);
  QDataStream& operator<<(QDataStream& s, PeerInfo const& v);
  QDataStream& operator>>(QDataStream& s, PeerInfo& v);
  QDataStream& operator<<(QDataStream& s, HelloInfo const& v);
  QDataStream& operator>>(QDataStream& s, HelloInfo& v);
  QDataStream& operator<<(QDataStream& s, WelcomeInfo const& v);
  QDataStream& operator>>(QDataStream& s, WelcomeInfo& v);
  QDataStream& operator<<(QDataStream& s, SaveFilesInfo const& v);
  QDataStream& operator>>(QDataStream& s, SaveFilesInfo& v);
  QDataStream& operator<<(QDataStream& s, ResyncRequestInfo const& v);
  QDataStream& operator>>(QDataStream& s, ResyncRequestInfo& v);
  QDataStream& operator<<(QDataStream& s, PresenceInfo const& v);
  QDataStream& operator>>(QDataStream& s, PresenceInfo& v);
  QDataStream& operator<<(QDataStream& s, ModerationInfo const& v);
  QDataStream& operator>>(QDataStream& s, ModerationInfo& v);
  QDataStream& operator<<(QDataStream& s, BanEntry const& v);
  QDataStream& operator>>(QDataStream& s, BanEntry& v);
  QDataStream& operator<<(QDataStream& s, BanListInfo const& v);
  QDataStream& operator>>(QDataStream& s, BanListInfo& v);
  QDataStream& operator<<(QDataStream& s, CheckoutRequestInfo const& v);
  QDataStream& operator>>(QDataStream& s, CheckoutRequestInfo& v);
  QDataStream& operator<<(QDataStream& s, CheckoutListInfo const& v);
  QDataStream& operator>>(QDataStream& s, CheckoutListInfo& v);
  QDataStream& operator<<(QDataStream& s, PushFilesInfo const& v);
  QDataStream& operator>>(QDataStream& s, PushFilesInfo& v);
  QDataStream& operator<<(QDataStream& s, FileRequestInfo const& v);
  QDataStream& operator>>(QDataStream& s, FileRequestInfo& v);
  QDataStream& operator<<(QDataStream& s, EditAckInfo const& v);
  QDataStream& operator>>(QDataStream& s, EditAckInfo& v);

  //! Constant-time string comparison for passwords / keys.
  bool secretEquals(QString const& a, QString const& b);

  //! QDataStream configured the same way on every side (little endian, single-precision floats).
  void configureStream(QDataStream& s);

  template<typename T>
  QByteArray pack(T const& value)
  {
    QByteArray out;
    QDataStream s(&out, QIODevice::WriteOnly);
    configureStream(s);
    s << value;
    return out;
  }

  template<typename T>
  bool unpack(QByteArray const& bytes, T& value)
  {
    QDataStream s(bytes);
    configureStream(s);
    s >> value;
    return s.status() == QDataStream::Ok;
  }

  //! Split files into SaveFiles payloads of at most MaxFilesPerFrameBytes each.
  QVector<QByteArray> packSaveFiles(SaveFilesInfo const& info);

  //! SHA-1 of a file's bytes (the hash resync, FileRequest and PushFiles use).
  QByteArray fileSha1(QByteArray const& bytes);

  //! Split a push into PushFiles payloads of at most MaxFilesPerFrameBytes of file data each.
  //! Fills each entry's sha1 and every part's part / part_count; other fields come from `info`.
  QVector<QByteArray> packPushFiles(PushFilesInfo const& info);

  //! Safe relative path inside the project ('/' separated, no "..", not absolute, no drive).
  bool isSafeRelativePath(QString const& relative);

  //! Largest single map file Live Session transfers.
  constexpr qint64 MaxMapFileBytes = 64ll * 1024 * 1024;

  //! File types Live Session may send, store or write: Blizzard map formats (.adt incl.
  //! _tex0/_obj0/_obj1/_lod, .wdt incl. _lgt/_occ/_fogs/_mpv, .wdl) and .csv text.
  bool hasAllowedMapFileExtension(QString const& relative);

  //! world/maps/<map>/<file>: map files live directly in the map folder. Anything in a subfolder
  //! (Noggit's backups/, tool output...) is never scanned, sent, stored or written.
  bool isDirectMapFilePath(QString const& relative);

  //! Full check before sending, storing or writing a file: safe path, allowed extension, size,
  //! and content - ADT/WDT/WDL must start with the MVER chunk (bytes "REVM", wowlib), CSV must
  //! be plain text (no NUL or other control bytes besides tab/CR/LF). `why` gets the reason.
  bool isAllowedMapFile(QString const& relative, QByteArray const& bytes, QString* why = nullptr);

  //! Stable per-peer colour from the peer id.
  quint32 colorForPeer(quint32 id);
}
