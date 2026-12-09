// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// noggit-server networking: accepts editors, negotiates wire/data versions, groups editors
// into one room per map, sequences and relays their edits, and keeps each map's store
// (saved files + unsaved edits) so editors who join later, or after everyone left, get the
// current map.

#pragma once

#include "CheckoutStore.hpp"
#include "MapStore.hpp"

#include <noggit/collab/CollabProtocol.hpp>

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>

#include <memory>
#include <optional>

class QTcpServer;
class QTcpSocket;
class QTimer;

namespace Noggit::Server
{
  struct ServerConfig
  {
    quint16 port = Collab::DefaultPort;
    QString password;
    //! Alternative to `password`: salted SHA-256 (hex) from ServerConfig/server.json, so the
    //! password itself is never stored. Checked as sha256(salt + given password).
    QString password_salt;
    QString password_sha256;
    //! Name editors use to reach the server (e.g. noggit.example.com), shown in the banner.
    QString public_address;
    QString data_dir;
    qint32 build_number = 0;
    //! Editors that present this key may kick / ban (empty: nobody can).
    QString host_key;
    //! Folder for the server's config files: checkouts.json, bans.json, ops.json
    //! (default <data>/ServerConfig).
    QString config_dir;
    //! Live Session map checkout file (default <config>/checkouts.json).
    QString checkouts_path;
    //! Operators from the command line (--op); added to <config>/ops.json.
    QStringList ops;
  };

  class SessionServer : public QObject
  {
    Q_OBJECT
  public:
    explicit SessionServer(ServerConfig config, QObject* parent = nullptr);
    ~SessionServer() override;

    bool start(QString* error);
    void stop();

    //! One server-console command line (op, deop, ops, list, checkouts, release, kick, push, put,
    //! help).
    //! Returns the text to print.
    QString runCommand(QString const& line);
    quint16 port() const;

  signals:
    void log(QString message);

  private:
    struct Room;

    //! Path of a config file in the ServerConfig folder (created on demand). A file of that name
    //! left directly in the data folder by an older server is moved there first.
    QString configFile(QString const& name) const;

    struct Connection
    {
      QTcpSocket* socket = nullptr;
      Collab::FrameReader reader;
      bool joined = false;
      Collab::PeerInfo info;
      Room* room = nullptr;
      QString ip;
      //! Host key / operator passkey the editor typed (kept to check operator rights later).
      QString presented_key;
      qint64 connected_ms = 0;
      qint64 last_checkout_notice_ms = 0;
      //! Last time any bytes arrived (editors ping every 2 s): silent connections are dropped.
      qint64 last_heard_ms = 0;
      //! Negotiated wire version (v3+: chunk patches and edit acks).
      quint32 wire = 2;
      //! Edit messages handled from this editor (EditAckInfo::edit_frames).
      quint32 edit_frames = 0;
    };

    //! Wrong-password tracking per IP (anyone who knows the host's address can connect).
    struct AuthFailures
    {
      int count = 0;
      qint64 first_ms = 0;
      qint64 blocked_until_ms = 0;
    };

    struct Room
    {
      QString key;
      qint32 map_id = -1;
      QString basename;
      std::unique_ptr<MapStore> store;
      QSet<Connection*> members;
    };

    void onNewConnection();
    void onReadyRead(QTcpSocket* socket);
    void onDisconnected(QTcpSocket* socket);
    void handleFrame(Connection& c, Collab::Frame& frame);
    void handleHello(Connection& c, Collab::Frame const& frame);
    void handleResync(Connection& c, Collab::Frame const& frame);
    void handleSave(Connection& c, Collab::Frame& frame, bool seed);
    //! FileRequest: send stored files to the requester, or (hosts / operators) push them to others.
    void handleFileRequest(Connection& c, Collab::Frame const& frame);
    //! Server -> editor transfer: send `files` (from the room's store) to `targets` as PushFiles
    //! parts, checking each file again first. Returns how many files went out.
    int pushFiles(Room& room, QVector<Collab::SaveFileEntry> const& files, QVector<Connection*> const& targets,
                  QString const& origin, bool replace_unsaved);
    //! Open room by map id or basename (console commands).
    Room* roomByArg(QString const& arg) const;
    //! `path` as a project-relative path inside world/maps/<basename>/ (a bare name or a path
    //! relative to the map folder is put there). Empty when it would leave the map folder.
    static QString mapRelativePath(Room const& room, QString path);
    void grantUidBlock(Connection& c);
    void send(Connection& c, Collab::Frame const& frame);
    void reject(Connection& c, QString const& reason);
    void relay(Connection const& from, Collab::Frame& frame);
    //! Chunk patches go as patches to v3 editors and as whole states to older ones.
    void relayChunkPatches(Connection const& from, Collab::Frame const& frame, QByteArray const& patches,
                           QByteArray const& states);
    //! ChunkRequest: answer with the server's whole states of those chunks (sender 0).
    void handleChunkRequest(Connection& c, Collab::Frame const& frame);
    void sendEditAck(Connection& c, QVector<Collab::ChunkKey> const& need_full = {});
    Room* roomFor(qint32 map_id, QString const& basename, QString* error);
    void dropStaleHandshakes();
    void recordAuthFailure(QString const& ip);
    void handleModeration(Connection& c, Collab::Frame const& frame, bool ban);
    void sendBanList(Connection& c);
    std::optional<Collab::BanEntry> banFor(QString const& ip, QString const& github_user,
                                           QString const& display_name) const;
    void loadBans();
    void saveBans() const;

    // map checkout (checkouts.json) and operators
    struct OpEntry
    {
      QString name;
      //! Empty: any editor with this name is an operator. Otherwise the editor must also type
      //! the operator's passkey (Join dialog, "Host key / passkey"); stored salted + hashed.
      QString salt;
      QString passkey_sha256;
    };
    OpEntry* findOp(QString const& name);
    OpEntry const* findOp(QString const& name) const;
    //! Operator rights: the name is an operator and, if that operator has a passkey, the
    //! connection presented it.
    bool isOp(Connection const& c) const;
    QString opNames() const;
    bool isAdmin(Connection const& c) const { return c.info.is_host || isOp(c); }
    bool passwordOk(QString const& given) const;
    void loadOps();
    void saveOps() const;
    void handleCheckout(Connection& c, Collab::Frame const& frame);
    void sendCheckouts(Connection& c);
    void broadcastCheckouts(qint32 map_id);
    //! Drop edits to tiles someone else has checked out. False when nothing is left to relay.
    bool filterByCheckouts(Connection& c, Collab::Frame& frame);
    void sendNotice(Connection& c, QString const& text);
    //! Every joined connection with this session name (names are unique per map, not per server).
    QVector<Connection*> connectionsByName(QString const& name) const;

    ServerConfig _config;
    QTcpServer* _server = nullptr;
    QTimer* _flush_timer = nullptr;
    QHash<QTcpSocket*, Connection*> _connections;
    QHash<QString, Room*> _rooms;
    QHash<QString, AuthFailures> _auth_failures;
    QTimer* _handshake_timer = nullptr;
    QVector<Collab::BanEntry> _bans; // persisted in <config>/bans.json
    std::unique_ptr<CheckoutStore> _checkouts;
    QVector<OpEntry> _ops; // persisted in <config>/ops.json (names compared case-insensitively)
    quint32 _next_peer_id = 1;
    quint64 _next_seq = 1;
    quint32 _next_transfer_id = 1;
  };
}
