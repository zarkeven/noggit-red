// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "SessionServer.hpp"

#include <QDateTime>
#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSaveFile>
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

namespace Noggit::Server
{
  using namespace Noggit::Collab;

  namespace
  {
    //! sha256(salt + secret) as lower-case hex: how server.json passwords and operator
    //! passkeys are stored (Setup Server.bat writes the same).
    QString hashSecret(QString const& salt, QString const& secret)
    {
      return QString::fromLatin1(
        QCryptographicHash::hash((salt + secret).toUtf8(), QCryptographicHash::Sha256).toHex());
    }

    QString newSalt()
    {
      QByteArray bytes(16, 0);
      for (char& b : bytes)
        b = static_cast<char>(QRandomGenerator::system()->bounded(256));
      return QString::fromLatin1(bytes.toHex());
    }

    // Hardening against anyone who only knows the server's address.
    constexpr qint64 HandshakeTimeoutMs = 10000;       // must send a valid Hello within this
    constexpr int MaxPendingPerIp = 8;                 // simultaneous not-yet-joined connections
    constexpr int MaxAuthFailures = 5;                 // wrong passwords per IP ...
    constexpr qint64 AuthFailureWindowMs = 10 * 60 * 1000;   // ... within this window
    constexpr qint64 AuthBlockMs = 15 * 60 * 1000;           // then the IP is refused this long
    // Editors ping every 2 s. A joined connection silent this long is gone (network drop, sleep,
    // killed process) and is closed, so it no longer holds its name or receives edits.
    // Generous: an editor's GUI thread (which sends the pings) can be busy for a minute or more
    // with a join resync of a big map or a large save.
    constexpr qint64 SilentDropMs = 180000;
    // A new join may take over the name of a connection silent this long (the same editor
    // reconnecting before its old connection timed out).
    constexpr qint64 TakeOverSilentMs = 6000;

    QString clientIp(QTcpSocket* socket)
    {
      QHostAddress a = socket->peerAddress();
      bool v4 = false;
      quint32 const ip4 = a.toIPv4Address(&v4); // "::ffff:1.2.3.4" -> "1.2.3.4"
      return v4 ? QHostAddress(ip4).toString() : a.toString();
    }

    //! Console arguments: split on spaces, "double quotes" keep spaces (Windows paths).
    QStringList splitArgs(QString const& line)
    {
      QStringList out;
      QString cur;
      bool quoted = false, any = false;
      for (QChar const ch : line)
      {
        if (ch == '"')
        {
          quoted = !quoted;
          any = true;
        }
        else if (ch.isSpace() && !quoted)
        {
          if (any)
            out << cur;
          cur.clear();
          any = false;
        }
        else
        {
          cur += ch;
          any = true;
        }
      }
      if (any)
        out << cur;
      return out;
    }

    bool isLoopback(QString const& ip)
    {
      return QHostAddress(ip).isLoopback();
    }
  }

  SessionServer::SessionServer(ServerConfig config, QObject* parent)
    : QObject(parent)
    , _config(std::move(config))
  {
  }

  SessionServer::~SessionServer()
  {
    stop();
  }

  bool SessionServer::start(QString* error)
  {
    _server = new QTcpServer(this);
    if (!_server->listen(QHostAddress::Any, _config.port))
    {
      if (error)
        *error = _server->errorString();
      delete _server;
      _server = nullptr;
      return false;
    }
    connect(_server, &QTcpServer::newConnection, this, &SessionServer::onNewConnection);
    loadBans();
    loadOps();
    for (QString const& name : _config.ops)
      if (!name.trimmed().isEmpty() && !findOp(name))
        _ops.push_back(OpEntry{ name.trimmed(), {}, {} });
    if (!_config.ops.isEmpty())
      saveOps();

    _checkouts = std::make_unique<CheckoutStore>(
      _config.checkouts_path.isEmpty() ? configFile("checkouts.json") : _config.checkouts_path);
    QString checkout_error;
    if (!_checkouts->load(&checkout_error))
      emit log(QString("Could not read %1: %2").arg(_checkouts->path(), checkout_error));

    _handshake_timer = new QTimer(this);
    _handshake_timer->setInterval(1000);
    connect(_handshake_timer, &QTimer::timeout, this, &SessionServer::dropStaleHandshakes);
    _handshake_timer->start();

    // unsaved edits reach disk within a few seconds even if the server is killed
    _flush_timer = new QTimer(this);
    _flush_timer->setInterval(3000);
    connect(_flush_timer, &QTimer::timeout, this, [this]
    {
      for (Room* room : _rooms)
        room->store->flush();
      if (_checkouts && _checkouts->reloadIfChangedOnDisk())
      {
        emit log(QString("%1 changed on disk, reloaded").arg(_checkouts->path()));
        QSet<qint32> maps;
        for (Room* room : _rooms)
          maps.insert(room->map_id);
        for (qint32 map_id : maps)
          broadcastCheckouts(map_id);
      }
    });
    _flush_timer->start();

    emit log(QString("Map checkouts: %1, operators: %2")
               .arg(_checkouts->path(), _ops.isEmpty() ? QString("none") : opNames()));
    emit log(QString("noggit-server build %1 listening on port %2 (wire v%3-%4, data v%5-%6), maps stored in %7")
               .arg(_config.build_number).arg(_server->serverPort())
               .arg(WireVersionMin).arg(WireVersion).arg(DataFormatMin).arg(DataFormat)
               .arg(_config.data_dir));
    return true;
  }

  void SessionServer::stop()
  {
    for (auto* c : _connections)
    {
      c->socket->disconnect(this);
      c->socket->abort();
      c->socket->deleteLater();
      delete c;
    }
    _connections.clear();
    for (Room* room : _rooms)
    {
      room->store->flush();
      delete room;
    }
    _rooms.clear();
    if (_server)
    {
      _server->close();
      _server->deleteLater();
      _server = nullptr;
    }
  }

  void SessionServer::handleModeration(Connection& c, Frame const& frame, bool ban)
  {
    ModerationInfo m;
    if (!unpack(frame.payload, m))
      return;
    if (!isAdmin(c))
    {
      emit log(QString("%1 tried to %2 someone without host rights")
                 .arg(c.info.display_name, ban ? QString("ban") : QString("kick")));
      return;
    }

    Connection* target = nullptr;
    for (auto* other : c.room->members)
      if (other->info.id == m.peer_id)
        target = other;
    if (!target || target == &c || isAdmin(*target))
      return; // gone already, yourself, or another host / operator

    QString const who = target->info.display_name;
    if (ban)
    {
      BanEntry b;
      b.id = QString::number(QDateTime::currentMSecsSinceEpoch()) + "-" + QString::number(target->info.id);
      b.ip = isLoopback(target->ip) ? QString() : target->ip; // never ban this machine's own address
      b.display_name = who;
      b.github_user = target->info.github_user;
      b.reason = m.reason;
      b.banned_by = c.info.display_name;
      b.when_ms = QDateTime::currentMSecsSinceEpoch();
      _bans.push_back(b);
      saveBans();
    }

    QString const reason_suffix = m.reason.isEmpty() ? QString() : QString(": %1").arg(m.reason);
    QString const text = QString("%1 by %2%3")
                           .arg(ban ? QString("Banned") : QString("Kicked"), c.info.display_name, reason_suffix);
    emit log(QString("%1 %2 %3%4").arg(c.info.display_name, ban ? QString("banned") : QString("kicked"), who,
                                      m.reason.isEmpty() ? QString() : QString(" (%1)").arg(m.reason)));

    // everyone the ban covers goes, e.g. a second editor from the same address
    QVector<Connection*> out { target };
    if (ban)
      for (auto* other : _connections)
        if (other != target && !other->info.is_host && other->joined
            && banFor(other->ip, other->info.github_user, other->info.display_name))
          out.push_back(other);
    for (Connection* x : out)
      reject(*x, text);

    if (ban)
      sendBanList(c);
  }

  void SessionServer::sendBanList(Connection& c)
  {
    BanListInfo list;
    list.bans = _bans;
    Frame f;
    f.type = MsgType::BanList;
    f.payload = pack(list);
    send(c, f);
  }

  std::optional<BanEntry> SessionServer::banFor(QString const& ip, QString const& github_user,
                                                QString const& display_name) const
  {
    bool const local = isLoopback(ip);
    for (BanEntry const& b : _bans)
    {
      if (!local && !b.ip.isEmpty() && b.ip == ip)
        return b;
      if (!github_user.isEmpty() && !b.github_user.isEmpty()
          && github_user.compare(b.github_user, Qt::CaseInsensitive) == 0)
        return b;
      // same machine as the server: the address says nothing, go by name
      if (local && b.ip.isEmpty() && !display_name.isEmpty()
          && display_name.compare(b.display_name, Qt::CaseInsensitive) == 0)
        return b;
    }
    return std::nullopt;
  }

  QString SessionServer::configFile(QString const& name) const
  {
    QDir const dir(_config.config_dir.isEmpty() ? QDir(_config.data_dir).filePath("ServerConfig") : _config.config_dir);
    QDir().mkpath(dir.absolutePath());
    QString const path = dir.absoluteFilePath(name);
    QString const legacy = QDir(_config.data_dir).absoluteFilePath(name);
    if (!QFile::exists(path) && QFile::exists(legacy))
      QFile::rename(legacy, path);
    return path;
  }

  void SessionServer::loadBans()
  {
    QFile f(configFile("bans.json"));
    if (!f.open(QIODevice::ReadOnly))
      return;
    for (QJsonValue const v : QJsonDocument::fromJson(f.readAll()).array())
    {
      QJsonObject const o = v.toObject();
      BanEntry b;
      b.id = o.value("id").toString();
      b.ip = o.value("ip").toString();
      b.display_name = o.value("display_name").toString();
      b.github_user = o.value("github_user").toString();
      b.reason = o.value("reason").toString();
      b.banned_by = o.value("banned_by").toString();
      b.when_ms = static_cast<qint64>(o.value("when_ms").toDouble());
      if (!b.id.isEmpty())
        _bans.push_back(b);
    }
    if (!_bans.isEmpty())
      emit log(QString("%1 ban(s) loaded").arg(_bans.size()));
  }

  void SessionServer::saveBans() const
  {
    QJsonArray a;
    for (BanEntry const& b : _bans)
    {
      QJsonObject o;
      o["id"] = b.id;
      o["ip"] = b.ip;
      o["display_name"] = b.display_name;
      o["github_user"] = b.github_user;
      o["reason"] = b.reason;
      o["banned_by"] = b.banned_by;
      o["when_ms"] = static_cast<double>(b.when_ms);
      a.push_back(o);
    }
    QSaveFile f(configFile("bans.json"));
    if (f.open(QIODevice::WriteOnly))
    {
      f.write(QJsonDocument(a).toJson());
      f.commit();
    }
  }

  // ----------------------------------------------------------------- map checkout

  void SessionServer::sendNotice(Connection& c, QString const& text)
  {
    Frame f;
    f.type = MsgType::Notice;
    f.payload = pack(text);
    send(c, f);
  }

  void SessionServer::sendCheckouts(Connection& c)
  {
    CheckoutListInfo list;
    list.map_id = c.room->map_id;
    list.entries = _checkouts->entriesFor(c.room->map_id);
    Frame f;
    f.type = MsgType::CheckoutList;
    f.payload = pack(list);
    send(c, f);
  }

  void SessionServer::broadcastCheckouts(qint32 map_id)
  {
    for (Room* room : _rooms)
      if (room->map_id == map_id)
        for (auto* member : room->members)
          sendCheckouts(*member);
  }

  void SessionServer::handleCheckout(Connection& c, Frame const& frame)
  {
    CheckoutRequestInfo req;
    if (!unpack(frame.payload, req) || req.tiles.isEmpty())
      return;

    bool changed = false;
    qint32 const map_id = c.room->map_id;
    bool const force = isAdmin(c);
    QStringList const refused = req.check_out
      ? _checkouts->checkOut(map_id, req.tiles, c.info.display_name, &changed)
      : _checkouts->checkIn(map_id, req.tiles, c.info.display_name, force, &changed);

    if (changed)
    {
      _checkouts->save();
      broadcastCheckouts(map_id);
      emit log(QString("%1 checked %2 %3 tile(s) of map %4")
                 .arg(c.info.display_name, req.check_out ? QString("out") : QString("in"))
                 .arg(req.tiles.size() - refused.size()).arg(map_id));
    }
    if (!refused.isEmpty())
    {
      sendNotice(c, req.check_out
        ? QString("Could not check out: %1").arg(refused.join(", "))
        : QString("Could not check in: %1. Only the owner, the host or an operator can.").arg(refused.join(", ")));
    }
  }

  bool SessionServer::filterByCheckouts(Connection& c, Frame& frame)
  {
    if (!_checkouts)
      return true;
    qint32 const map_id = c.room->map_id;
    QString const& user = c.info.display_name;
    auto allowed = [&](qint32 x, qint32 y) { return x < 0 || _checkouts->mayEdit(map_id, x, y, user); };

    int dropped = 0;
    QByteArray out;
    QDataStream w(&out, QIODevice::WriteOnly);
    configureStream(w);
    QDataStream r(frame.payload);
    configureStream(r);

    switch (frame.type)
    {
    case MsgType::ChunkStates:
    {
      quint32 n = 0;
      r >> n;
      QVector<QPair<ChunkKey, QByteArray>> keep;
      for (quint32 i = 0; i < n && r.status() == QDataStream::Ok; ++i)
      {
        ChunkKey key;
        QByteArray blob;
        r >> key >> blob;
        if (allowed(key.tile_x, key.tile_z))
          keep.push_back({ key, blob });
        else
          ++dropped;
      }
      if (!dropped)
        return true;
      w << static_cast<quint32>(keep.size());
      for (auto const& k : keep)
        w << k.first << k.second;
      break;
    }
    case MsgType::ChunkPatches:
    {
      quint32 n = 0;
      r >> n;
      struct Item { ChunkKey key; quint64 base; QByteArray patch; };
      QVector<Item> keep;
      for (quint32 i = 0; i < n && r.status() == QDataStream::Ok; ++i)
      {
        Item it {};
        r >> it.key >> it.base >> it.patch;
        if (allowed(it.key.tile_x, it.key.tile_z))
          keep.push_back(it);
        else
          ++dropped;
      }
      if (!dropped)
        return true;
      w << static_cast<quint32>(keep.size());
      for (auto const& it : keep)
        w << it.key << it.base << it.patch;
      break;
    }
    case MsgType::ObjectUpserts:
    case MsgType::ObjectDeletes:
    {
      bool const upsert = frame.type == MsgType::ObjectUpserts;
      quint32 n = 0;
      r >> n;
      struct Item { quint32 uid; qint32 x; qint32 y; QByteArray blob; };
      QVector<Item> keep;
      for (quint32 i = 0; i < n && r.status() == QDataStream::Ok; ++i)
      {
        Item it {};
        r >> it.uid >> it.x >> it.y;
        if (upsert)
          r >> it.blob;
        if (allowed(it.x, it.y))
          keep.push_back(it);
        else
          ++dropped;
      }
      if (!dropped)
        return true;
      w << static_cast<quint32>(keep.size());
      for (auto const& it : keep)
      {
        w << it.uid << it.x << it.y;
        if (upsert)
          w << it.blob;
      }
      break;
    }
    case MsgType::TileObjects:
    {
      qint32 x = -1, y = -1;
      r >> x >> y;
      if (allowed(x, y))
        return true;
      dropped = 1;
      out.clear(); // nothing left
      break;
    }
    default:
      return true;
    }

    qint64 const now = QDateTime::currentMSecsSinceEpoch();
    if (now - c.last_checkout_notice_ms > 10000)
    {
      c.last_checkout_notice_ms = now;
      sendNotice(c, "Some of your edits are on tiles someone else has checked out; those edits stay on your PC.");
    }
    if (out.isEmpty() || (frame.type != MsgType::TileObjects && out.size() <= 4))
      return false;
    frame.payload = out;
    return true;
  }

  // ----------------------------------------------------------------- operators

  SessionServer::OpEntry* SessionServer::findOp(QString const& name)
  {
    for (OpEntry& op : _ops)
      if (op.name.compare(name.trimmed(), Qt::CaseInsensitive) == 0)
        return &op;
    return nullptr;
  }

  SessionServer::OpEntry const* SessionServer::findOp(QString const& name) const
  {
    return const_cast<SessionServer*>(this)->findOp(name);
  }

  bool SessionServer::isOp(Connection const& c) const
  {
    OpEntry const* op = findOp(c.info.display_name);
    if (!op)
      return false;
    return op->passkey_sha256.isEmpty()
        || secretEquals(hashSecret(op->salt, c.presented_key), op->passkey_sha256);
  }

  QString SessionServer::opNames() const
  {
    QStringList names;
    for (OpEntry const& op : _ops)
      names << (op.passkey_sha256.isEmpty() ? op.name : QString("%1 (passkey)").arg(op.name));
    return names.join(", ");
  }

  bool SessionServer::passwordOk(QString const& given) const
  {
    if (!_config.password_sha256.isEmpty())
      return secretEquals(hashSecret(_config.password_salt, given), _config.password_sha256.toLower());
    return _config.password.isEmpty() || secretEquals(given, _config.password);
  }

  void SessionServer::loadOps()
  {
    QFile f(configFile("ops.json"));
    if (!f.open(QIODevice::ReadOnly))
      return;
    bool rewrite = false;
    for (QJsonValue const v : QJsonDocument::fromJson(f.readAll()).array())
    {
      // "Alice" (name only), {"name", "salt", "passkey_sha256"}, or {"name", "passkey"} written
      // by hand: the plain passkey is hashed and the file rewritten without it.
      OpEntry op;
      if (v.isString())
        op.name = v.toString().trimmed();
      else
      {
        QJsonObject const o = v.toObject();
        op.name = o.value("name").toString().trimmed();
        op.salt = o.value("salt").toString().trimmed();
        op.passkey_sha256 = o.value("passkey_sha256").toString().trimmed().toLower();
        QString const plain = o.value("passkey").toString();
        if (!plain.isEmpty())
        {
          op.salt = newSalt();
          op.passkey_sha256 = hashSecret(op.salt, plain);
          rewrite = true;
        }
      }
      if (!op.name.isEmpty() && !findOp(op.name))
        _ops.push_back(op);
    }
    f.close();
    if (rewrite)
      saveOps();
  }

  void SessionServer::saveOps() const
  {
    QJsonArray a;
    for (OpEntry const& op : _ops)
    {
      QJsonObject o;
      o["name"] = op.name;
      if (!op.passkey_sha256.isEmpty())
      {
        o["salt"] = op.salt;
        o["passkey_sha256"] = op.passkey_sha256;
      }
      a.push_back(o);
    }
    QSaveFile f(configFile("ops.json"));
    if (f.open(QIODevice::WriteOnly))
    {
      f.write(QJsonDocument(a).toJson());
      f.commit();
    }
  }

  QVector<SessionServer::Connection*> SessionServer::connectionsByName(QString const& name) const
  {
    QVector<Connection*> out;
    for (auto* c : _connections)
      if (c->joined && c->info.display_name.compare(name.trimmed(), Qt::CaseInsensitive) == 0)
        out.push_back(c);
    return out;
  }

  QString SessionServer::runCommand(QString const& line)
  {
    QString const trimmed = line.trimmed();
    if (trimmed.isEmpty())
      return {};
    int const space = trimmed.indexOf(' ');
    QString const cmd = (space < 0 ? trimmed : trimmed.left(space)).toLower();
    QString const arg = space < 0 ? QString() : trimmed.mid(space + 1).trimmed();

    if (cmd == "help" || cmd == "?")
    {
      return "Commands:\n"
             "  op <name>                 make <name> an operator (kick, ban, force check-in)\n"
             "  opkey <passkey> <name>    make <name> an operator who must also type <passkey>\n"
             "  deop <name>               remove an operator\n"
             "  ops                       list operators\n"
             "  list                      who is connected\n"
             "  checkouts [map id]        list checked-out tiles\n"
             "  release <map id> <x>,<y>  force check-in of a tile (nothing is saved)\n"
             "  kick <name> [reason]      disconnect an editor\n"
             "  push <map> <file|all> [name]\n"
             "                            send the server's copy of a map file (or all of them) to\n"
             "                            one editor or everyone on that map; <map> = id or name\n"
             "  put <map> <local file> [path in map]\n"
             "                            store a file from this machine as the map's copy and send\n"
             "                            it to everyone on that map (replaces their unsaved edits of it)\n"
             "  stop                      save everything and quit";
    }
    if (cmd == "op" || cmd == "deop")
    {
      if (arg.isEmpty())
        return QString("Usage: %1 <name>").arg(cmd);
      bool const add = cmd == "op";
      if (add == (findOp(arg) != nullptr))
        return add ? QString("%1 is already an operator").arg(arg) : QString("%1 is not an operator").arg(arg);
      if (add)
        _ops.push_back(OpEntry{ arg, {}, {} });
      else
        _ops.erase(std::remove_if(_ops.begin(), _ops.end(),
                                  [&](OpEntry const& o) { return o.name.compare(arg, Qt::CaseInsensitive) == 0; }),
                   _ops.end());
      saveOps();
      for (Connection* c : connectionsByName(arg))
        sendNotice(*c, add ? QString("You are now a server operator. Rejoin to get the Kick / Ban buttons; "
                                     "force check-in works right away.")
                           : QString("You are no longer a server operator."));
      return add ? QString("Made %1 an operator").arg(arg) : QString("%1 is no longer an operator").arg(arg);
    }
    if (cmd == "opkey")
    {
      int const split = arg.indexOf(' ');
      QString const key = split < 0 ? QString() : arg.left(split);
      QString const name = split < 0 ? QString() : arg.mid(split + 1).trimmed();
      if (key.isEmpty() || name.isEmpty())
        return "Usage: opkey <passkey> <name>";
      OpEntry* op = findOp(name);
      if (!op)
      {
        _ops.push_back(OpEntry{ name, {}, {} });
        op = &_ops.back();
      }
      op->salt = newSalt();
      op->passkey_sha256 = hashSecret(op->salt, key);
      saveOps();
      return QString("%1 is an operator with a passkey. They type it in Join > Host key / passkey, then rejoin.")
               .arg(op->name);
    }
    if (cmd == "ops")
      return _ops.isEmpty() ? QString("No operators.") : QString("Operators: %1").arg(opNames());
    if (cmd == "list")
    {
      QStringList lines;
      for (Room* room : _rooms)
        for (auto* m : room->members)
          lines << QString("  %1 (%2) on %3%4%5").arg(m->info.display_name, m->ip, room->basename,
                                                     m->info.is_host ? QString(", host") : QString(),
                                                     isOp(*m) ? QString(", op") : QString());
      return lines.isEmpty() ? QString("Nobody is connected.") : QString("Connected:\n%1").arg(lines.join("\n"));
    }
    if (cmd == "checkouts")
    {
      QStringList lines;
      QSet<qint32> maps;
      bool ok = false;
      qint32 const only = arg.toInt(&ok);
      if (ok)
        maps.insert(only);
      else
        for (Room* room : _rooms)
          maps.insert(room->map_id);
      for (qint32 map_id : maps)
        for (auto const& e : _checkouts->entriesFor(map_id))
          lines << QString("  map %1 tile %2, %3: %4").arg(map_id).arg(e.x).arg(e.y).arg(e.checked_out_by);
      return lines.isEmpty() ? QString("No checked-out tiles%1.").arg(ok ? QString(" on map %1").arg(only) : QString(" on open maps"))
                             : lines.join("\n");
    }
    if (cmd == "release")
    {
      QStringList const parts = arg.split(QRegularExpression("[,_\\s]+"), Qt::SkipEmptyParts);
      bool ok_map = false, ok_x = false, ok_y = false;
      qint32 const map_id = parts.size() == 3 ? parts[0].toInt(&ok_map) : 0;
      qint32 const x = parts.size() == 3 ? parts[1].toInt(&ok_x) : 0;
      qint32 const y = parts.size() == 3 ? parts[2].toInt(&ok_y) : 0;
      if (!ok_map || !ok_x || !ok_y)
        return "Usage: release <map id> <x>,<y>";
      QString const owner = _checkouts->ownerOf(map_id, x, y);
      if (owner.isEmpty())
        return QString("Tile %1_%2 of map %3 is not checked out").arg(x).arg(y).arg(map_id);
      bool changed = false;
      _checkouts->checkIn(map_id, { CheckoutTile { x, y } }, QString(), true, &changed);
      _checkouts->save();
      broadcastCheckouts(map_id);
      return QString("Released tile %1_%2 of map %3 (was %4)").arg(x).arg(y).arg(map_id).arg(owner);
    }
    if (cmd == "kick")
    {
      int const sp = arg.indexOf(' ');
      QString const name = sp < 0 ? arg : arg.left(sp);
      QString const reason = sp < 0 ? QString() : arg.mid(sp + 1).trimmed();
      QVector<Connection*> const targets = connectionsByName(name);
      if (targets.isEmpty())
        return QString("%1 is not connected").arg(name);
      for (Connection* c : targets)
        reject(*c, QString("Kicked by the server%1").arg(reason.isEmpty() ? QString() : QString(": %1").arg(reason)));
      return QString("Kicked %1 (%2 connection(s))").arg(name).arg(targets.size());
    }
    if (cmd == "push")
    {
      QStringList const args = splitArgs(arg);
      if (args.size() < 2 || args.size() > 3)
        return "Usage: push <map id|name> <file|all> [editor name]";
      Room* room = roomByArg(args[0]);
      if (!room)
        return QString("No open map \"%1\" (a map opens when someone joins it)").arg(args[0]);
      QStringList paths;
      if (args[1] != "all" && args[1] != "*")
      {
        QString const rel = mapRelativePath(*room, args[1]);
        if (rel.isEmpty())
          return QString("%1 is not inside world/maps/%2/").arg(args[1], room->basename);
        paths << rel;
      }
      QVector<Connection*> targets;
      for (Connection* m : room->members)
        if (args.size() < 3 || m->info.display_name.compare(args[2], Qt::CaseInsensitive) == 0)
          targets << m;
      if (targets.isEmpty())
        return args.size() < 3 ? QString("Nobody is on %1").arg(room->basename)
                               : QString("%1 is not on %2").arg(args[2], room->basename);
      QStringList missing;
      QVector<SaveFileEntry> const files = room->store->readFiles(paths, {}, &missing);
      if (files.isEmpty())
        return QString("The server has no copy of %1")
                 .arg(missing.isEmpty() ? QString("any file of %1").arg(room->basename) : missing.join(", "));
      int const sent = pushFiles(*room, files, targets, "the server", false);
      return QString("Sent %1 file(s) to %2 editor(s)").arg(sent).arg(targets.size());
    }
    if (cmd == "put")
    {
      QStringList const args = splitArgs(arg);
      if (args.size() < 2 || args.size() > 3)
        return "Usage: put <map id|name> <local file> [path in map]";
      Room* room = roomByArg(args[0]);
      if (!room)
        return QString("No open map \"%1\" (a map opens when someone joins it)").arg(args[0]);
      QFileInfo const fi(args[1]);
      if (!fi.isFile())
        return QString("No such file: %1").arg(args[1]);
      if (fi.size() > MaxMapFileBytes)
        return QString("%1 is larger than %2 MB").arg(args[1]).arg(MaxMapFileBytes / (1024 * 1024));
      QString const rel = mapRelativePath(*room, args.size() == 3 ? args[2] : fi.fileName());
      if (rel.isEmpty())
        return QString("The path must stay inside world/maps/%1/").arg(room->basename);
      QFile f(fi.absoluteFilePath());
      if (!f.open(QIODevice::ReadOnly))
        return QString("Cannot read %1").arg(args[1]);
      QByteArray const bytes = f.readAll();
      QString why;
      if (!isAllowedMapFile(rel, bytes, &why))
        return QString("Refused %1: %2").arg(rel, why);

      QVector<SaveFileEntry> accepted;
      QStringList refused;
      room->store->writeFiles({ SaveFileEntry{ rel, bytes } }, "server console", _next_seq++, false, &accepted, &refused);
      room->store->flush();
      if (accepted.isEmpty())
        return QString("Refused %1").arg(refused.join("; "));
      QVector<Connection*> targets;
      for (Connection* m : room->members)
        targets << m;
      pushFiles(*room, accepted, targets, "the server", true);
      return QString("Stored %1 and sent it to %2 editor(s)").arg(rel).arg(targets.size());
    }
    return QString("Unknown command \"%1\". Type help.").arg(cmd);
  }

  void SessionServer::recordAuthFailure(QString const& ip)
  {
    qint64 const now = QDateTime::currentMSecsSinceEpoch();
    AuthFailures& f = _auth_failures[ip];
    if (now - f.first_ms > AuthFailureWindowMs)
    {
      f.count = 0;
      f.first_ms = now;
    }
    if (++f.count >= MaxAuthFailures)
    {
      f.blocked_until_ms = now + AuthBlockMs;
      f.count = 0;
      emit log(QString("Blocking %1 for %2 minutes after %3 wrong passwords")
                 .arg(ip).arg(AuthBlockMs / 60000).arg(MaxAuthFailures));
    }
  }

  void SessionServer::dropStaleHandshakes()
  {
    qint64 const now = QDateTime::currentMSecsSinceEpoch();
    QVector<QTcpSocket*> stale;
    QVector<QTcpSocket*> silent;
    for (auto* c : _connections)
    {
      if (!c->joined && now - c->connected_ms > HandshakeTimeoutMs)
        stale.push_back(c->socket);
      else if (c->joined && now - c->last_heard_ms > SilentDropMs && c->socket->bytesAvailable() == 0)
        silent.push_back(c->socket);
    }
    for (QTcpSocket* socket : stale)
    {
      emit log(QString("Dropping %1: no valid Hello within %2 s").arg(clientIp(socket)).arg(HandshakeTimeoutMs / 1000));
      socket->abort();
    }
    for (QTcpSocket* socket : silent)
    {
      auto it = _connections.find(socket);
      if (it == _connections.end())
        continue;
      emit log(QString("Dropping %1: nothing heard for %2 s").arg((*it)->info.display_name).arg(SilentDropMs / 1000));
      socket->abort();
    }

    // forget old failure records
    for (auto it = _auth_failures.begin(); it != _auth_failures.end();)
    {
      if (it->blocked_until_ms < now && now - it->first_ms > AuthFailureWindowMs)
        it = _auth_failures.erase(it);
      else
        ++it;
    }
  }

  quint16 SessionServer::port() const
  {
    return _server ? _server->serverPort() : 0;
  }

  SessionServer::Room* SessionServer::roomFor(qint32 map_id, QString const& basename, QString* error)
  {
    QString const key = QString("%1#%2").arg(basename.toLower()).arg(map_id);
    if (Room* room = _rooms.value(key))
      return room;

    auto* room = new Room;
    room->key = key;
    room->map_id = map_id;
    room->basename = basename;
    room->store = std::make_unique<MapStore>(_config.data_dir, map_id, basename);
    if (!room->store->load(error))
    {
      delete room;
      return nullptr;
    }
    _next_seq = std::max(_next_seq, room->store->maxSeq() + 1);
    _rooms.insert(key, room);
    emit log(QString("Opened map %1 (%2): %3 stored file(s), %4 unsaved edit(s), data format %5")
               .arg(basename).arg(map_id).arg(room->store->fileCount()).arg(room->store->pendingEdits())
               .arg(room->store->hasDataFormat() ? QString::number(room->store->dataFormat()) : QString("new")));
    if (int const nested = room->store->ignoredNestedFiles())
      emit log(QString("  ignoring %1 file(s) in subfolders of %2/files (e.g. backups/ uploaded by an older build); "
                       "they are not map files and can be deleted").arg(nested).arg(room->store->directory()));
    return room;
  }

  void SessionServer::onNewConnection()
  {
    while (_server && _server->hasPendingConnections())
    {
      QTcpSocket* socket = _server->nextPendingConnection();
      QString const ip = clientIp(socket);
      qint64 const now = QDateTime::currentMSecsSinceEpoch();

      if (!isLoopback(ip) && banFor(ip, {}, {}))
      {
        socket->abort();
        socket->deleteLater();
        continue; // banned address
      }

      auto const failures = _auth_failures.constFind(ip);
      if (failures != _auth_failures.cend() && failures->blocked_until_ms > now)
      {
        socket->abort();
        socket->deleteLater();
        continue; // blocked after too many wrong passwords (logged when the block started)
      }
      int pending = 0;
      for (auto* other : _connections)
        if (!other->joined && other->ip == ip)
          ++pending;
      if (pending >= MaxPendingPerIp)
      {
        emit log(QString("Refused connection from %1: too many unauthenticated connections").arg(ip));
        socket->abort();
        socket->deleteLater();
        continue;
      }

      socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
      auto* c = new Connection;
      c->socket = socket;
      c->ip = ip;
      c->connected_ms = now;
      c->last_heard_ms = now;
      // until the password is accepted only a small Hello may arrive; no files, no edits
      c->reader.setMaxFrameBytes(PreAuthMaxFrameBytes);
      _connections.insert(socket, c);
      connect(socket, &QTcpSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
      connect(socket, &QTcpSocket::disconnected, this, [this, socket] { onDisconnected(socket); });
      emit log(QString("Connection from %1").arg(socket->peerAddress().toString()));
    }
  }

  void SessionServer::onReadyRead(QTcpSocket* socket)
  {
    auto it = _connections.find(socket);
    if (it == _connections.end())
      return;
    Connection& c = **it;

    c.last_heard_ms = QDateTime::currentMSecsSinceEpoch();
    c.reader.append(socket->readAll());
    Frame frame;
    while (c.reader.next(frame))
    {
      handleFrame(c, frame);
      if (!_connections.contains(socket))
        return;
    }
    if (c.reader.failed())
    {
      emit log("Malformed data from an editor, disconnecting it");
      socket->abort();
    }
  }

  void SessionServer::onDisconnected(QTcpSocket* socket)
  {
    auto it = _connections.find(socket);
    if (it == _connections.end())
      return;
    Connection* c = *it;
    _connections.erase(it);

    if (c->joined && c->room)
    {
      c->room->members.remove(c);
      emit log(QString("%1 left %2").arg(c->info.display_name, c->room->basename));
      Frame left;
      left.type = MsgType::PeerLeft;
      left.payload = pack(c->info.id);
      for (auto* other : c->room->members)
        send(*other, left);
      c->room->store->flush();
    }

    socket->deleteLater();
    delete c;
  }

  void SessionServer::send(Connection& c, Frame const& frame)
  {
    c.socket->write(encodeFrame(frame));
  }

  void SessionServer::reject(Connection& c, QString const& reason)
  {
    Frame f;
    f.type = MsgType::Reject;
    f.payload = pack(reason);
    send(c, f);
    c.socket->flush();
    c.socket->disconnectFromHost();
    emit log(QString("Rejected editor: %1").arg(reason));
  }

  void SessionServer::handleFrame(Connection& c, Frame& frame)
  {
    if (!c.joined)
    {
      if (frame.type == MsgType::Hello)
        handleHello(c, frame);
      else
        reject(c, "Expected Hello");
      return;
    }

    switch (frame.type)
    {
    case MsgType::Hello:
    case MsgType::Pong:
      return;
    case MsgType::UidBlockRequest:
      grantUidBlock(c);
      return;
    case MsgType::Ping:
    {
      Frame pong;
      pong.type = MsgType::Pong;
      pong.payload = frame.payload;
      send(c, pong);
      return;
    }
    case MsgType::ResyncRequest:
      handleResync(c, frame);
      return;
    case MsgType::SeedFiles:
      handleSave(c, frame, true);
      return;
    case MsgType::SaveFiles:
      handleSave(c, frame, false);
      return;
    case MsgType::KickPeer:
      handleModeration(c, frame, false);
      return;
    case MsgType::BanPeer:
      handleModeration(c, frame, true);
      return;
    case MsgType::BanListRequest:
      if (isAdmin(c))
        sendBanList(c);
      return;
    case MsgType::Unban:
    {
      QString id;
      if (!isAdmin(c) || !unpack(frame.payload, id))
        return;
      auto const before = _bans.size();
      _bans.erase(std::remove_if(_bans.begin(), _bans.end(), [&](BanEntry const& b) { return b.id == id; }), _bans.end());
      if (_bans.size() != before)
      {
        saveBans();
        emit log(QString("%1 lifted a ban").arg(c.info.display_name));
      }
      sendBanList(c);
      return;
    }
    case MsgType::FileRequest:
      handleFileRequest(c, frame);
      return;
    case MsgType::BanList:
    case MsgType::CheckoutList:
    case MsgType::Notice:
    case MsgType::PushFiles:
      return; // server -> editor only
    case MsgType::CheckoutTiles:
      handleCheckout(c, frame);
      return;
    case MsgType::ChunkRequest:
      handleChunkRequest(c, frame);
      return;
    case MsgType::EditAck:
      return; // server -> editor only
    default:
      break;
    }

    // Every edit message is acknowledged (v3 editors), even when checkouts drop all of it: the
    // editor counts its own edits and uses the acks to tell which remote edits came after them.
    bool const is_edit = isEditMessage(frame.type);
    if (is_edit)
      ++c.edit_frames;

    // tiles checked out by someone else are read-only for everyone else
    if (!filterByCheckouts(c, frame))
    {
      if (is_edit)
        sendEditAck(c);
      return;
    }

    // stored (until saved) and relayed
    frame.seq = frame.type == MsgType::Presence ? 0 : _next_seq++;
    MapStore& store = *c.room->store;

    if (frame.type == MsgType::ChunkPatches)
    {
      QByteArray patches, states;
      QVector<ChunkKey> need_full;
      store.applyChunkPatches(frame.payload, frame.seq, patches, states, need_full);
      if (!patches.isEmpty())
        relayChunkPatches(c, frame, patches, states);
      sendEditAck(c, need_full);
      return;
    }

    if (frame.target == 0)
    {
      switch (frame.type)
      {
      case MsgType::ChunkStates:   store.recordChunkStates(frame.payload, frame.seq); break;
      case MsgType::ObjectUpserts: store.recordObjectUpserts(frame.payload, frame.seq); break;
      case MsgType::ObjectDeletes: store.recordObjectDeletes(frame.payload, frame.seq); break;
      case MsgType::TileObjects:   store.recordTileObjects(frame.payload, frame.seq); break;
      case MsgType::MapLights:     store.recordMapBlob(frame.type, frame.payload, frame.seq); break;
      default: break; // presence, checkout notices and message types newer than this server
      }
    }
    relay(c, frame);
    if (is_edit)
      sendEditAck(c);
  }

  void SessionServer::sendEditAck(Connection& c, QVector<ChunkKey> const& need_full)
  {
    if (c.wire < WireOrderedEdits)
      return;
    EditAckInfo ack;
    ack.edit_frames = c.edit_frames;
    ack.need_full = need_full;
    Frame f;
    f.type = MsgType::EditAck;
    f.payload = pack(ack);
    send(c, f);
  }

  void SessionServer::relayChunkPatches(Connection const& from, Frame const& frame, QByteArray const& patches,
                                        QByteArray const& states)
  {
    Frame as_patch = frame;
    as_patch.sender = from.info.id;
    as_patch.payload = patches;
    Frame as_states = as_patch;
    as_states.type = MsgType::ChunkStates;
    as_states.payload = states;
    QByteArray encoded_patch, encoded_states;

    for (auto* other : from.room->members)
    {
      if (other == &from)
        continue;
      if (frame.target != 0 && other->info.id != frame.target)
        continue;
      bool const v3 = other->wire >= WireOrderedEdits;
      QByteArray& encoded = v3 ? encoded_patch : encoded_states;
      if (encoded.isEmpty())
        encoded = encodeFrame(v3 ? as_patch : as_states);
      other->socket->write(encoded);
    }
  }

  void SessionServer::handleChunkRequest(Connection& c, Frame const& frame)
  {
    QDataStream s(frame.payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;
    QVector<QPair<ChunkKey, QByteArray>> states;
    for (quint32 i = 0; i < n && i < 64u * 64u * 256u && s.status() == QDataStream::Ok; ++i)
    {
      ChunkKey key;
      s >> key;
      if (s.status() != QDataStream::Ok)
        break;
      if (auto state = c.room->store->chunkState(key))
        states.push_back({ key, *state });
    }

    constexpr int PerFrame = 48;
    for (int first = 0; first < states.size(); first += PerFrame)
    {
      int const last = std::min<int>(first + PerFrame, states.size());
      QByteArray payload;
      QDataStream w(&payload, QIODevice::WriteOnly);
      configureStream(w);
      w << static_cast<quint32>(last - first);
      for (int i = first; i < last; ++i)
        w << states[i].first << states[i].second;
      Frame f;
      f.type = MsgType::ChunkStates;
      f.target = c.info.id;
      f.payload = payload;
      send(c, f);
    }
  }

  void SessionServer::handleHello(Connection& c, Frame const& frame)
  {
    HelloInfo hello;
    if (!unpack(frame.payload, hello))
    {
      reject(c, "Malformed Hello");
      return;
    }

    quint32 const wire_low = std::max(WireVersionMin, hello.wire_min);
    quint32 const wire_high = std::min(WireVersion, hello.wire_max);
    if (wire_low > wire_high)
    {
      reject(c, QString("This Noggit build (%1, protocol %2-%3) cannot talk to this server "
                        "(build %4, protocol %5-%6). Update the %7.")
                  .arg(hello.build_number).arg(hello.wire_min).arg(hello.wire_max)
                  .arg(_config.build_number).arg(WireVersionMin).arg(WireVersion)
                  .arg(QString(hello.wire_max < WireVersionMin ? "editor" : "server")));
      return;
    }
    if (!passwordOk(hello.password))
    {
      recordAuthFailure(c.ip);
      reject(c, "Wrong server password");
      return;
    }
    if (auto ban = banFor(c.ip, hello.github_user, hello.display_name))
    {
      reject(c, QString("You are banned from this server%1")
                  .arg(ban->reason.isEmpty() ? QString() : QString(": %1").arg(ban->reason)));
      return;
    }
    if (hello.map_basename.isEmpty() || hello.map_id < 0)
    {
      reject(c, "No map open");
      return;
    }

    QString error;
    Room* room = roomFor(hello.map_id, hello.map_basename, &error);
    if (!room)
    {
      reject(c, QString("Server cannot open its copy of the map: %1").arg(error));
      return;
    }

    MapStore& store = *room->store;
    if (!store.hasDataFormat())
    {
      store.setDataFormat(hello.data_format_max);
      store.flush();
    }
    if (store.dataFormat() < hello.data_format_min || store.dataFormat() > hello.data_format_max)
    {
      reject(c, QString("Map %1 on this server uses edit data format %2, this Noggit build reads %3-%4. "
                        "Use a build that reads format %2.")
                  .arg(room->basename).arg(store.dataFormat()).arg(hello.data_format_min)
                  .arg(hello.data_format_max));
      return;
    }

    // Names identify who holds a checkout, so they must be unique within a map. A connection with
    // that name that has gone silent is the same editor reconnecting after a network drop: it is
    // closed and the new one takes its place.
    QString const wanted_name = hello.display_name.trimmed();
    QVector<QTcpSocket*> taken_over;
    qint64 const now = QDateTime::currentMSecsSinceEpoch();
    for (auto* other : room->members)
    {
      if (wanted_name.isEmpty() || other->info.display_name.compare(wanted_name, Qt::CaseInsensitive) != 0)
        continue;
      if (now - other->last_heard_ms >= TakeOverSilentMs)
      {
        taken_over.push_back(other->socket);
        continue;
      }
      reject(c, QString("The name \"%1\" is already used in this session. Pick another name.").arg(wanted_name));
      return;
    }
    for (QTcpSocket* old : taken_over)
    {
      emit log(QString("%1 reconnected; closing their old connection").arg(wanted_name));
      old->abort(); // onDisconnected tells the room they left
    }

    store.setNextUid(std::max(store.nextUid(), hello.highest_uid + 1));

    c.joined = true;
    c.reader.setMaxFrameBytes(MaxFrameBytes);
    _auth_failures.remove(c.ip);
    c.room = room;
    c.info.id = _next_peer_id++;
    c.wire = wire_high;
    c.edit_frames = 0;
    c.info.display_name = wanted_name.isEmpty() ? QString("Editor %1").arg(c.info.id) : wanted_name;
    c.info.github_user = hello.github_user;
    c.info.color = colorForPeer(c.info.id);
    c.info.joined_ms = QDateTime::currentMSecsSinceEpoch();
    c.info.build_number = hello.build_number;
    c.presented_key = hello.host_key;
    c.info.is_host = (!_config.host_key.isEmpty() && secretEquals(hello.host_key, _config.host_key))
                  || isOp(c);

    WelcomeInfo welcome;
    welcome.your_id = c.info.id;
    welcome.your_color = c.info.color;
    for (auto* other : room->members)
      welcome.peers.push_back(other->info);
    welcome.wire_version = wire_high;
    welcome.data_format = store.dataFormat();
    welcome.server_build = _config.build_number;
    welcome.store_file_count = static_cast<quint32>(store.fileCount());
    welcome.store_pending_edits = static_cast<quint32>(store.pendingEdits());
    welcome.you_are_host = c.info.is_host;

    Frame w;
    w.type = MsgType::Welcome;
    w.payload = pack(welcome);
    send(c, w);

    Frame joined;
    joined.type = MsgType::PeerJoined;
    joined.payload = pack(c.info);
    for (auto* other : room->members)
      send(*other, joined);
    room->members.insert(&c);

    grantUidBlock(c);
    sendCheckouts(c);

    emit log(QString("%1 (build %2) joined %3, %4 editor(s) in the room")
               .arg(c.info.display_name).arg(hello.build_number).arg(room->basename).arg(room->members.size()));
  }

  void SessionServer::grantUidBlock(Connection& c)
  {
    MapStore& store = *c.room->store;
    quint32 const first = store.nextUid();
    store.setNextUid(first + UidBlockSize);
    store.flush();

    QByteArray payload;
    QDataStream s(&payload, QIODevice::WriteOnly);
    configureStream(s);
    s << first << UidBlockSize;

    Frame f;
    f.type = MsgType::UidBlockGrant;
    f.payload = payload;
    send(c, f);
  }

  void SessionServer::handleResync(Connection& c, Frame const& frame)
  {
    ResyncRequestInfo req;
    if (!unpack(frame.payload, req))
      return;

    QHash<QString, QByteArray> theirs;
    for (auto const& f : req.files)
      theirs.insert(f.relative_path.toLower(), f.sha1);

    MapStore& store = *c.room->store;
    SaveFilesInfo files;
    files.resync = true;
    files.files = store.filesDifferingFrom(theirs);
    for (QByteArray const& part : packSaveFiles(files))
    {
      Frame f;
      f.type = MsgType::SaveFiles;
      f.payload = part;
      send(c, f);
    }

    QVector<Frame> const edits = store.replayFrames();
    for (Frame const& f : edits)
      send(c, f);

    Frame done;
    done.type = MsgType::ResyncDone;
    send(c, done);

    emit log(QString("Synced %1: %2 file(s), %3 edit message(s)")
               .arg(c.info.display_name).arg(files.files.size()).arg(edits.size()));
  }

  void SessionServer::handleSave(Connection& c, Frame& frame, bool seed)
  {
    SaveFilesInfo info;
    if (!unpack(frame.payload, info))
      return;

    frame.seq = _next_seq++;
    QVector<SaveFileEntry> accepted;
    QStringList refused;
    if (!seed)
    {
      QVector<SaveFileEntry> allowed;
      for (auto& f : info.files)
      {
        auto const tile = c.room->store->tileOfFile(f.relative_path);
        QString const owner = tile ? _checkouts->ownerOf(c.room->map_id, tile->first, tile->second) : QString();
        if (!owner.isEmpty() && owner.compare(c.info.display_name, Qt::CaseInsensitive) != 0)
          refused << QString("%1 (tile checked out by %2)").arg(f.relative_path, owner);
        else
          allowed.push_back(std::move(f));
      }
      info.files = std::move(allowed);
    }
    int const written = c.room->store->writeFiles(info.files, c.info.display_name, frame.seq, seed,
                                                  &accepted, &refused);
    emit log(QString("%1 %2 %3: stored %4 of %5 file(s)")
               .arg(c.info.display_name, seed ? QString("uploaded") : QString("saved"), c.room->basename)
               .arg(written).arg(info.files.size()));
    for (QString const& line : refused)
      emit log(QString("  refused %1").arg(line));

    // Forward only what passed the file-type/content checks, never the sender's payload as is.
    if (!seed && !accepted.isEmpty())
    {
      SaveFilesInfo forward;
      forward.files = std::move(accepted);
      frame.payload = pack(forward);
      relay(c, frame);
    }
  }

  QString SessionServer::mapRelativePath(Room const& room, QString path)
  {
    path = path.trimmed();
    path.replace('\\', '/');
    QString const prefix = QString("world/maps/%1/").arg(room.basename);
    if (!path.startsWith("world/", Qt::CaseInsensitive))
      path = prefix + path;
    if (!isSafeRelativePath(path) || !path.startsWith(prefix, Qt::CaseInsensitive))
      return {};
    return path;
  }

  SessionServer::Room* SessionServer::roomByArg(QString const& arg) const
  {
    bool numeric = false;
    qint32 const id = arg.toInt(&numeric);
    Room* found = nullptr;
    for (Room* room : _rooms)
    {
      if (numeric ? room->map_id == id : room->basename.compare(arg, Qt::CaseInsensitive) == 0)
      {
        // several rooms may share a basename / id: prefer one with editors in it
        if (!found || (found->members.isEmpty() && !room->members.isEmpty()))
          found = room;
      }
    }
    return found;
  }

  int SessionServer::pushFiles(Room& room, QVector<SaveFileEntry> const& files, QVector<Connection*> const& targets,
                               QString const& origin, bool replace_unsaved)
  {
    PushFilesInfo info;
    info.transfer_id = _next_transfer_id++;
    info.origin = origin;
    info.replace_unsaved = replace_unsaved;
    QString const prefix = QString("world/maps/%1/").arg(room.basename);
    for (auto const& f : files)
    {
      // The store only holds files that passed these checks, but never send anything that doesn't.
      QString why;
      if (!f.relative_path.startsWith(prefix, Qt::CaseInsensitive))
        why = "outside this map's folder";
      else
        isAllowedMapFile(f.relative_path, f.bytes, &why);
      if (!why.isEmpty())
      {
        emit log(QString("  not pushing %1: %2").arg(f.relative_path, why));
        continue;
      }
      info.files.push_back(PushFileEntry{ f.relative_path, f.bytes, {} });
    }
    if (info.files.isEmpty() || targets.isEmpty())
      return 0;

    for (QByteArray const& part : packPushFiles(info))
    {
      Frame frame;
      frame.type = MsgType::PushFiles;
      frame.seq = _next_seq++;
      frame.payload = part;
      QByteArray const encoded = encodeFrame(frame);
      for (Connection* t : targets)
        if (t->joined && t->room == &room)
          t->socket->write(encoded);
    }

    QStringList names;
    for (Connection* t : targets)
      names << t->info.display_name;
    emit log(QString("Pushed %1 file(s) of %2 to %3 (from %4)")
               .arg(info.files.size()).arg(room.basename, names.join(", "), origin));
    return info.files.size();
  }

  void SessionServer::handleFileRequest(Connection& c, Frame const& frame)
  {
    FileRequestInfo req;
    if (!unpack(frame.payload, req))
      return;
    if (req.paths.size() > MaxRequestedPaths || req.have.size() > MaxRequestedPaths * 16)
    {
      sendNotice(c, "File request refused: too many files named.");
      return;
    }

    QStringList paths;
    for (QString const& p : req.paths)
    {
      QString const rel = mapRelativePath(*c.room, p);
      if (rel.isEmpty())
      {
        sendNotice(c, QString("File request refused: %1 is not inside this map's folder.").arg(p));
        return;
      }
      paths << rel;
    }

    QVector<Connection*> targets;
    QHash<QString, QByteArray> skip;
    if (req.to_peer == 0)
    {
      targets << &c;
      for (auto const& h : req.have)
        skip.insert(h.relative_path.toLower(), h.sha1);
    }
    else
    {
      if (!isAdmin(c))
      {
        sendNotice(c, "Only hosts and operators can send the server's files to other editors.");
        return;
      }
      for (Connection* m : c.room->members)
        if (m != &c && (req.to_peer == PushToEveryone || m->info.id == req.to_peer))
          targets << m;
      if (targets.isEmpty())
      {
        sendNotice(c, req.to_peer == PushToEveryone ? QString("Nobody else is on this map.")
                                                    : QString("That editor is no longer connected."));
        return;
      }
    }

    QStringList missing;
    QVector<SaveFileEntry> const files = c.room->store->readFiles(paths, skip, &missing);
    if (!missing.isEmpty())
      sendNotice(c, QString("The server has no copy of %1%2").arg(missing.mid(0, 5).join(", "))
                      .arg(missing.size() > 5 ? QString(" and %1 more").arg(missing.size() - 5) : QString()));
    int const sent = pushFiles(*c.room, files, targets,
                               req.to_peer == 0 ? QString("the server") : c.info.display_name, false);
    if (req.to_peer != 0)
      sendNotice(c, QString("Sent %1 file(s) from the server to %2 editor(s).").arg(sent).arg(targets.size()));
    else if (files.isEmpty() && missing.isEmpty())
      sendNotice(c, "You already have the server's copy of every requested file.");
  }

  void SessionServer::relay(Connection const& from, Frame& frame)
  {
    frame.sender = from.info.id;
    QByteArray const encoded = encodeFrame(frame);

    for (auto* other : from.room->members)
    {
      if (other == &from)
        continue;
      if (frame.target != 0 && other->info.id != frame.target)
        continue;
      other->socket->write(encoded);
    }
  }
}
