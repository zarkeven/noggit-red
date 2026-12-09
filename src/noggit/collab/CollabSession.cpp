// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/collab/CollabSession.hpp>

#include <noggit/collab/CollabClient.hpp>
#include <noggit/collab/PointLightCodec.hpp>

#include <noggit/Action.hpp>
#include <noggit/BuildInfo.hpp>
#include <noggit/ActionManager.hpp>
#include <noggit/Log.h>
#include <noggit/MapChunk.h>
#include <noggit/MapTile.h>
#include <noggit/MapView.h>
#include <noggit/SceneObject.hpp>
#include <noggit/Tool.hpp>
#include <noggit/World.h>
#include <noggit/integrations/MapBackupManager.hpp>
#include <noggit/integrations/MapCheckoutManager.hpp>
#include <noggit/project/CurrentProject.hpp>
#include <noggit/ui/minimap_widget.hpp>
#include <opengl/context.hpp>

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QOpenGLContext>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTimer>
#include <QSettings>
#include <QUuid>
#include <QCoreApplication>
#include <QDateTime>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QTcpSocket>

#include <QPointer>

#include <functional>
#include <iterator>
#include <memory>
#include <mutex>
#include <string_view>
#include <thread>

namespace Noggit::Collab
{
  namespace
  {
    constexpr int TickMs = 100;
    constexpr int ChunksPerFrame = 48;

    std::size_t hashBytes(QByteArray const& b)
    {
      return std::hash<std::string_view>{}(std::string_view(b.constData(), static_cast<std::size_t>(b.size())));
    }

    std::size_t hashObject(ObjectState const& o)
    {
      return hashBytes(pack(o));
    }

    //! Find `name` inside `dir` ignoring case (project folders mix "World/Maps" and "world/maps").
    std::filesystem::path childCaseInsensitive(std::filesystem::path const& dir, std::string const& name)
    {
      std::filesystem::path exact = dir / name;
      std::error_code ec;
      if (std::filesystem::exists(exact, ec))
        return exact;
      if (std::filesystem::is_directory(dir, ec))
      {
        QString const wanted = QString::fromStdString(name);
        for (auto const& entry : std::filesystem::directory_iterator(dir, ec))
        {
          if (QString::fromStdWString(entry.path().filename().wstring()).compare(wanted, Qt::CaseInsensitive) == 0)
            return entry.path();
        }
      }
      return exact;
    }

    //! makeCurrent() then point ::gl at the view's context (same order as MapView::save).
    struct GlScope
    {
      explicit GlScope(MapView* view)
        : _made_current((view->makeCurrent(), true))
        , _setter(::gl, view->context())
      {
      }
      bool _made_current;
      OpenGL::context::scoped_setter _setter;
    };
  }

  CollabSession::CollabSession(MapView* view)
    : QObject(nullptr) // owned by MapView through a unique_ptr, destroyed before its World
    , _view(view)
  {
    _client = new CollabClient(this);
    connect(_client, &CollabClient::joined, this, &CollabSession::onJoined);
    connect(_client, &CollabClient::disconnected, this, &CollabSession::onDisconnected);
    connect(_client, &CollabClient::frameReceived, this, &CollabSession::onFrame);
    connect(_client, &CollabClient::uidBlockGranted, this, [this](quint32 first, quint32 count)
    {
      _view->getWorld()->mapIndex.addSessionUidBlock(first, count);
    });
    connect(_client, &CollabClient::peerJoined, this, [this](PeerInfo info)
    {
      _remote[info.id].info = info;
      emit notify(QString("%1 joined the Live Session").arg(info.display_name));
      emit peersChanged();
    });
    connect(_client, &CollabClient::peerLeft, this, [this](quint32 id, QString name)
    {
      _remote.remove(id);
      emit notify(QString("%1 left the Live Session").arg(name));
      updateMinimapMarkers();
      _view->invalidate();
      emit peersChanged();
    });

    auto* mgr = NOGGIT_ACTION_MGR;
    connect(mgr, &ActionManager::onActionEnd, this, &CollabSession::onActionEnd);
    connect(mgr, &ActionManager::aboutToReplayAction, this, &CollabSession::onAboutToReplay);
    connect(mgr, &ActionManager::actionReplayed, this, &CollabSession::onReplayed);

    // Every model placed in this editor (paste, duplicate, scripts, node editor, ...), including
    // ones that never enter undo history; sent on the next tick.
    _view->getWorld()->setObjectAddedListener([this](std::uint32_t uid)
    {
      // Offline edits reach others through Send my unsaved tiles / saving; while reconnecting
      // they are kept and sent once back in.
      if (!isJoined() && _reconnect_attempt == 0)
        return;
      std::lock_guard<std::mutex> const lock(_added_mutex);
      _added_uids.push_back(uid);
    });

    _timer = new QTimer(this);
    _timer->setInterval(TickMs);
    connect(_timer, &QTimer::timeout, this, &CollabSession::tick);

    _reconnect_timer = new QTimer(this);
    _reconnect_timer->setSingleShot(true);
    connect(_reconnect_timer, &QTimer::timeout, this, &CollabSession::reconnectNow);
  }

  CollabSession::~CollabSession()
  {
    if (_view && _view->getWorld())
      _view->getWorld()->setObjectAddedListener({});
    leave();
    installEditLock(false);
  }

  QString CollabSession::defaultDisplayName()
  {
    auto const cfg = Integrations::MapCheckoutManager::loadConfigFromSettings();
    if (!cfg.github_username.isEmpty())
      return cfg.github_username;
    QString const user = qEnvironmentVariable("USERNAME", qEnvironmentVariable("USER"));
    return user.isEmpty() ? QString("Mapper") : user;
  }

  void CollabSession::join(QString const& address, quint16 port, QString const& password, QString const& display_name,
                           QString const& host_key)
  {
    if (_client->isJoined() || _connecting)
    {
      _leaving = true; // not a network drop: no reconnect
      _client->disconnectFromHub();
      _leaving = false;
    }

    World* world = _view->getWorld();
    _my_github = Integrations::MapCheckoutManager::loadConfigFromSettings().github_username;
    _my_name = display_name.trimmed();
    _join_address = address;
    _join_port = port;
    _join_password = password;
    _join_host_key = host_key;

    HelloInfo hello;
    hello.password = password;
    hello.display_name = display_name;
    hello.github_user = _my_github;
    hello.map_id = world->mapIndex._map_id;
    hello.map_basename = QString::fromStdString(world->mapIndex.getBasename());
    hello.highest_uid = world->mapIndex.highestKnownUid();
    hello.build_number = Noggit::BuildInfo::number();
    hello.host_key = host_key;

    _connecting = true;
    setStatus(QString("Connecting to %1:%2...").arg(address).arg(port));
    _client->connectToHub(address, port, hello);
  }

  void CollabSession::leave()
  {
    _leaving = true;
    bool const was_reconnecting = _reconnect_attempt > 0;
    stopReconnecting();
    installEditLock(false);
    Integrations::MapCheckoutManager::instance().detachLiveSession();
    bool const was_active = _client && (_client->isJoined() || _connecting || _host_wait || was_reconnecting);
    _connecting = false;
    _auto_upload = false;
    _hosted_port = 0; // the server window keeps running until its user closes it
    if (_host_wait)
    {
      _host_wait->stop();
      _host_wait->deleteLater();
      _host_wait = nullptr;
    }
    if (_timer)
      _timer->stop();
    if (_client)
      _client->disconnectFromHub();
    if (_view && _view->getWorld())
      _view->getWorld()->mapIndex.endSessionUids();
    _remote.clear();
    _pending_chunks.clear();
    _pending_objects.clear();
    _pending_tile_objects.clear();
    _requested_tile_loads.clear();
    _known.clear();
    _requested_chunks.clear();
    _own_chunk_frame.clear();
    _own_object_frame.clear();
    _object_hash.clear();
    _object_tile.clear();
    _offline_chunks.clear();
    _offline_uids.clear();
    _offline_lights = false;
    _offline_stash.reset();
    _leaving = false;
    if (was_active)
    {
      updateMinimapMarkers();
      setStatus("Not connected");
      emit peersChanged();
    }
  }

  QStringList CollabSession::lanAddresses()
  {
    QStringList out;
    for (QHostAddress const& a : QNetworkInterface::allAddresses())
    {
      if (a.isLoopback() || a.protocol() != QAbstractSocket::IPv4Protocol || a.isLinkLocal())
        continue;
      out << a.toString();
    }
    return out;
  }

  bool CollabSession::hostLocalServer(quint16 port, QString const& password, QString const& display_name,
                                      QString* error)
  {
    leave();

    // Something already listening there (e.g. a server window left open from earlier):
    // just join it instead of starting a second one.
    {
      QTcpSocket probe;
      probe.connectToHost(QHostAddress::LocalHost, port);
      if (probe.waitForConnected(300))
      {
        probe.abort();
        emit notify(QString("Live Session: a server is already running on port %1, joining it").arg(port));
        join("127.0.0.1", port, password, display_name,
             QSettings().value(QString("collab/hosted_key_%1").arg(port)).toString());
        return true;
      }
    }

#ifdef Q_OS_WIN
    QString const exe_name = "noggit-server.exe";
#else
    QString const exe_name = "noggit-server";
#endif
    QString const server_dir = QDir(QCoreApplication::applicationDirPath()).filePath("Server");
    QString const exe = QDir(server_dir).filePath(exe_name);
    if (!QFileInfo::exists(exe))
    {
      if (error)
        *error = QString("%1 was not found in %2. Rebuild Noggit; it builds the server too.")
                   .arg(exe_name, QDir::toNativeSeparators(server_dir));
      return false;
    }

    QDir const temp(QStandardPaths::writableLocation(QStandardPaths::TempLocation));

    // A hosted session starts from this editor's files, so it gets a fresh store each time.
    QString const data = temp.filePath(QString("noggit-hosted-server-%1").arg(port));
    QDir(data).removeRecursively();

    // Run a copy, not the exe in Noggit's folder: a session left open would otherwise lock
    // noggit-server.exe and make the next build fail to link it. The copy finds Qt's DLLs
    // through PATH (Noggit's folder is put first).
    QString run_exe = exe;
    {
      QString const bin_dir = temp.filePath(QString("noggit-hosted-server-bin-%1-%2")
                                              .arg(port).arg(QDateTime::currentMSecsSinceEpoch()));
      QString const copy = QDir(bin_dir).filePath(exe_name);
      if (QDir().mkpath(bin_dir) && QFile::copy(exe, copy))
        run_exe = copy;
      // older copies whose server windows are closed by now
      for (QFileInfo const& old : temp.entryInfoList({ QString("noggit-hosted-server-bin-%1-*").arg(port) }, QDir::Dirs))
        if (old.absoluteFilePath() != QFileInfo(bin_dir).absoluteFilePath())
          QDir(old.absoluteFilePath()).removeRecursively(); // fails harmlessly while still running
    }

    QProcess process;
    process.setProgram(run_exe);
    // Config files (checkouts.json, bans.json, ops.json) live in Server/ServerConfig, so they
    // survive restarts; the data folder above is a fresh temp folder each time.
    QString const config_dir = QDir(server_dir).filePath("ServerConfig");
    QDir().mkpath(config_dir);
    {
      QString const old_checkouts = QString::fromStdWString((projectRoot() / "checkouts.json").wstring());
      QString const new_checkouts = QDir(config_dir).filePath("checkouts.json");
      if (QFile::exists(old_checkouts) && !QFile::exists(new_checkouts))
        QFile::rename(old_checkouts, new_checkouts);
    }
    process.setArguments({ "--port", QString::number(port), "--data", data, "--config", config_dir, "--pause-on-error",
                           "--title", QString("Noggit Live Session server - port %1").arg(port) });
    process.setWorkingDirectory(server_dir);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("NOGGIT_SERVER_PASSWORD", password); // not on the command line
    // Host rights (kick / ban) for this editor only: a fresh secret the server window gets
    // privately; remembered per port so a restarted Noggit is still host of an open window.
    QString const host_key = QUuid::createUuid().toString(QUuid::WithoutBraces);
    env.insert("NOGGIT_SERVER_HOST_KEY", host_key);
    QSettings().setValue(QString("collab/hosted_key_%1").arg(port), host_key);
    env.insert("PATH", QDir::toNativeSeparators(server_dir) + QDir::listSeparator()
                       + QDir::toNativeSeparators(QCoreApplication::applicationDirPath())
                       + QDir::listSeparator() + env.value("PATH"));
    process.setProcessEnvironment(env);
#ifdef Q_OS_WIN
    process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* args)
    {
      constexpr unsigned long create_new_console = 0x00000010;
      constexpr unsigned long create_no_window = 0x08000000;
      args->flags = (args->flags & ~create_no_window) | create_new_console;
    });
#endif
    qint64 pid = 0;
    if (!process.startDetached(&pid))
    {
      if (error)
        *error = QString("Could not start %1: %2").arg(exe, process.errorString());
      return false;
    }

    _hosted_port = port;
    _auto_upload = true;
    _connecting = true;
    setStatus(QString("Starting the server window on port %1...").arg(port));

    // Join as soon as the server listens (it normally takes well under a second).
    _host_wait = new QTimer(this);
    _host_wait->setInterval(250);
    auto const started = QDateTime::currentMSecsSinceEpoch();
    connect(_host_wait, &QTimer::timeout, this, [this, port, password, display_name, host_key, started]
    {
      QTcpSocket probe;
      probe.connectToHost(QHostAddress::LocalHost, port);
      bool const up = probe.waitForConnected(150);
      probe.abort();
      if (!up && QDateTime::currentMSecsSinceEpoch() - started < 15000)
        return;

      _host_wait->stop();
      _host_wait->deleteLater();
      _host_wait = nullptr;
      if (!up)
      {
        _connecting = false;
        _auto_upload = false;
        _hosted_port = 0;
        setStatus("The server window did not start listening - see that window for the reason");
        emit notify("Live Session: the server did not start; check its window");
        emit peersChanged();
        return;
      }
      join("127.0.0.1", port, password, display_name, host_key);
    });
    _host_wait->start();
    emit peersChanged();
    return true;
  }

  bool CollabSession::isHost() const
  {
    return isJoined() && _client->welcome().you_are_host;
  }

  void CollabSession::kickPeer(quint32 peer_id, QString const& reason)
  {
    if (isHost())
      _client->send(MsgType::KickPeer, pack(ModerationInfo{ peer_id, reason }));
  }

  void CollabSession::banPeer(quint32 peer_id, QString const& reason)
  {
    if (isHost())
      _client->send(MsgType::BanPeer, pack(ModerationInfo{ peer_id, reason }));
  }

  void CollabSession::requestBanList()
  {
    if (isHost())
      _client->send(MsgType::BanListRequest, {});
  }

  void CollabSession::unban(QString const& ban_id)
  {
    if (isHost())
      _client->send(MsgType::Unban, pack(ban_id));
  }

  bool CollabSession::isConnecting() const { return _connecting || _reconnect_attempt > 0; }
  bool CollabSession::isJoined() const { return _client && _client->isJoined(); }
  QString CollabSession::serverText() const
  {
    if (!isJoined())
      return {};
    auto const& w = _client->welcome();
    QString text = QString("Server build %1").arg(w.server_build);
    if (w.server_build != Noggit::BuildInfo::number())
      text += QString(" (you: %1)").arg(Noggit::BuildInfo::number());
    text += QString(", edit data v%1").arg(_data_format);
    return text;
  }
  quint32 CollabSession::myId() const { return _client ? _client->myId() : 0; }
  quint32 CollabSession::myColor() const { return _client ? _client->myColor() : 0xffffffff; }
  qint64 CollabSession::pingMs() const { return _client ? _client->pingMs() : -1; }

  void CollabSession::setStatus(QString const& text)
  {
    if (text != _status)
      Log << "Live Session: " << text.toStdString() << std::endl;
    _status = text;
    emit statusChanged(text);
  }

  // ---------------------------------------------------------------- membership

  void CollabSession::onJoined()
  {
    _connecting = false;
    _was_joined = true;
    bool const reconnected = _reconnect_attempt > 0;
    _reconnect_attempt = 0;
    _reconnect_timer->stop();
    _remote.clear();
    for (auto const& p : _client->peers())
      _remote[p.id].info = p;

    // The server numbers this connection's edits from zero; the session's chunk states come with
    // the resync (or are asked for when a patch needs them).
    _ordered = _client->wireVersion() >= WireOrderedEdits;
    _edit_frames_sent = 0;
    _edit_frames_acked = 0;
    _own_chunk_frame.clear();
    _own_object_frame.clear();
    _own_lights_frame = 0;
    _pending_lights_own = 0;
    _known.clear();
    _requested_chunks.clear();
    if (reconnected)
      captureOfflineStash(); // before the resync reloads the tiles they are on

    // Map checkout runs through the session server (checkouts.json) instead of Git.
    Integrations::MapCheckoutManager::instance().attachLiveSession(
      _my_name, [this](std::vector<TileIndex> const& tiles, bool check_out)
      {
        CheckoutRequestInfo req;
        req.check_out = check_out;
        for (TileIndex const& t : tiles)
          req.tiles.push_back(CheckoutTile { static_cast<qint32>(t.x), static_cast<qint32>(t.z) });
        _client->send(MsgType::CheckoutTiles, pack(req));
      });

    World* world = _view->getWorld();
    world->mapIndex.setSessionUidLowCallback([this]
    {
      QMetaObject::invokeMethod(this, [this] { _client->send(MsgType::UidBlockRequest, {}); }, Qt::QueuedConnection);
    });

    _my_checkouts.clear();
    for (auto const& e : Integrations::MapCheckoutManager::instance().checkoutsForCurrentUser())
      _my_checkouts.emplace(e.x, e.z);
    _blocked_tiles_notified.clear();
    installEditLock(true);

    _baseline = scanMapFolder();
    // the session's lights arrive with the resync; ours are only sent once we change them
    _lights_hash = hashBytes(PointLightCodec::encode(world->pointLights()));
    _pending_lights.reset();
    _timer->start();

    auto const& welcome = _client->welcome();
    _data_format = welcome.data_format;
    if (_data_format < DataFormatMin || _data_format > DataFormat)
    {
      // the server should have refused us already; never write blobs peers can't read
      QString const reason = QString("map uses edit data format %1, this build supports %2-%3")
                               .arg(_data_format).arg(DataFormatMin).arg(DataFormat);
      _client->disconnectFromHub();
      onDisconnected(reason);
      return;
    }

    if (welcome.store_file_count == 0 && (_auto_upload || reconnected))
    {
      // our own freshly started server, or the server lost its copy while we were away
      _offline_stash.reset(); // uploadMapToServer sends every unsaved tile anyway
      _auto_upload = false;
      uploadMapToServer();
      setStatus(reconnected ? QString("Reconnected - the server had no copy of the map, uploaded ours")
                            : QString("Hosting on port %1 - others join %2")
                                .arg(_hosted_port).arg(lanAddresses().join(" / ")));
    }
    else if (welcome.store_file_count == 0)
    {
      setStatus("Joined - the server has no copy of this map yet");
      auto const answer = QMessageBox::question(
        _view, "Live Session",
        QString("The server does not have map \"%1\" yet.\n\n"
                "Upload your copy of the map folder (%2 files) so the server stores it and everyone "
                "who joins later starts from it? Your unsaved edits are sent too.")
          .arg(QString::fromStdString(world->mapIndex.getBasename())).arg(_baseline.size()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
      if (answer == QMessageBox::Yes && isJoined())
        uploadMapToServer();
    }
    else
    {
      // Hash our copy of the map files on a worker thread (a map folder can be a few GB), then ask
      // the server for what differs. Hashes of files whose size and time did not change since an
      // earlier join are reused.
      _resyncing = true;
      quint64 const generation = ++_join_generation;
      QString const verb = reconnected ? QString("Reconnected") : QString("Joined");
      quint32 const pending_edits = welcome.store_pending_edits;
      setStatus(QString("%1 - checking %2 map file(s) against the server...").arg(verb).arg(_baseline.size()));

      struct Job { QString rel; QString path; qint64 size; qint64 mtime; QByteArray sha1; };
      auto jobs = std::make_shared<std::vector<Job>>();
      for (auto it = _baseline.cbegin(); it != _baseline.cend(); ++it)
      {
        Job job { it.key(), QString::fromStdWString(resolveProjectPath(it.key()).wstring()),
                  it.value().first, it.value().second, {} };
        auto cached = _hash_cache.constFind(it.key());
        if (cached != _hash_cache.cend() && cached->size == job.size && cached->mtime == job.mtime)
          job.sha1 = cached->sha1;
        jobs->push_back(std::move(job));
      }

      QPointer<CollabSession> self(this);
      std::thread([self, jobs, generation, verb, pending_edits]
      {
        for (Job& job : *jobs)
        {
          if (!job.sha1.isEmpty())
            continue;
          QFile f(job.path);
          if (!f.open(QIODevice::ReadOnly))
            continue;
          QCryptographicHash h(QCryptographicHash::Sha1);
          h.addData(&f);
          job.sha1 = h.result();
        }
        QMetaObject::invokeMethod(qApp, [self, jobs, generation, verb, pending_edits]
        {
          if (!self || self->_join_generation != generation || !self->isJoined())
            return; // left, dropped or joined again meanwhile
          ResyncRequestInfo req;
          for (Job const& job : *jobs)
          {
            if (job.sha1.isEmpty())
              continue;
            req.files.push_back(FileHashEntry{ job.rel, job.sha1 });
            self->_hash_cache.insert(job.rel, HashCacheEntry{ job.size, job.mtime, job.sha1 });
          }
          // Force a reload of everything loaded: local unsaved edits are dropped for the session's
          // copy, even on tiles whose files already match the server's.
          self->_resync_reload.clear();
          for (MapTile* tile : self->_view->getWorld()->mapIndex.loaded_tiles())
            if (tile && tile->finishedLoading())
              self->_resync_reload.emplace(static_cast<int>(tile->index.x), static_cast<int>(tile->index.z));
          self->setStatus(QString("%1 - getting the map from the server (%2 unsaved edits)...")
                            .arg(verb).arg(pending_edits));
          self->_client->send(MsgType::ResyncRequest, pack(req));
        }, Qt::QueuedConnection);
      }).detach();
    }
    emit peersChanged();
  }

  void CollabSession::uploadMapToServer()
  {
    SaveFilesInfo info;
    for (auto it = _baseline.cbegin(); it != _baseline.cend(); ++it)
    {
      QFile f(QString::fromStdWString(resolveProjectPath(it.key()).wstring()));
      if (!f.open(QIODevice::ReadOnly))
        continue;
      QByteArray bytes = f.readAll();
      QString why;
      if (isAllowedMapFile(it.key(), bytes, &why))
        info.files.push_back(SaveFileEntry{ it.key(), std::move(bytes) });
      else
        LogError << "Live Session: not uploading " << it.key().toStdString() << ": " << why.toStdString() << std::endl;
    }
    for (QByteArray const& part : packSaveFiles(info))
      _client->send(MsgType::SeedFiles, part);
    pushUnsavedTiles();
    setStatus("Joined - map uploaded to the server");
    emit notify(QString("Live Session: uploaded %1 file(s) to the server").arg(info.files.size()));
  }

  void CollabSession::onDisconnected(QString reason)
  {
    bool const was_joined = _was_joined;
    _was_joined = false;
    ++_join_generation; // a join's background hashing still running is stale now
    _connecting = false;
    _resyncing = false;
    _resync_reload.clear();
    _auto_upload = false;
    bool const hosted = _hosted_port != 0;
    if (hosted)
      reason += " (your server window was closed or stopped)";
    _hosted_port = 0;
    _timer->stop();
    _view->getWorld()->mapIndex.endSessionUids();
    _remote.clear();
    _pending_chunks.clear();
    _pending_objects.clear();
    _pending_tile_objects.clear();
    _pending_lights.reset();
    _requested_chunks.clear();
    updateMinimapMarkers();
    _view->invalidate();

    // A network drop (not leave(), not a rejection by the server, not our own server window
    // closing): keep the checkout rules and try to get back in, then resend what was edited meanwhile.
    bool const name_taken = _client->wasRejected() && reason.contains("already used");
    bool const retry = !_leaving && !hosted && !_join_address.isEmpty()
                    && (was_joined || _reconnect_attempt > 0)
                    && (!_client->wasRejected() || (name_taken && _reconnect_attempt > 0));
    if (retry)
    {
      scheduleReconnect(reason);
      emit peersChanged();
      return;
    }

    stopReconnecting();
    installEditLock(false);
    Integrations::MapCheckoutManager::instance().detachLiveSession();
    setStatus(QString("Disconnected: %1").arg(reason));
    emit notify(QString("Live Session: %1").arg(reason));
    emit peersChanged();
  }

  void CollabSession::scheduleReconnect(QString const& reason)
  {
    static constexpr int DelaysS[] = { 2, 4, 8, 15, 30 };
    constexpr int MaxAttempts = 20; // about 8 minutes
    if (_reconnect_attempt >= MaxAttempts)
    {
      _reconnect_attempt = 0;
      _offline_chunks.clear();
      _offline_uids.clear();
      _offline_lights = false;
      installEditLock(false);
      Integrations::MapCheckoutManager::instance().detachLiveSession();
      setStatus(QString("Disconnected: %1 (gave up reconnecting)").arg(reason));
      emit notify(QString("Live Session: could not reconnect (%1). Join again when the server is back.").arg(reason));
      return;
    }
    int const delay = DelaysS[std::min<int>(_reconnect_attempt, static_cast<int>(std::size(DelaysS)) - 1)];
    ++_reconnect_attempt;
    _reconnect_timer->start(delay * 1000);
    setStatus(QString("Connection lost (%1) - reconnecting in %2 s (attempt %3)...")
                .arg(reason).arg(delay).arg(_reconnect_attempt));
    if (_reconnect_attempt == 1)
      emit notify(QString("Live Session: connection lost (%1), reconnecting. Keep working; your edits are sent once back in.").arg(reason));
  }

  void CollabSession::reconnectNow()
  {
    if (_reconnect_attempt == 0 || _join_address.isEmpty())
      return;
    int const attempt = _reconnect_attempt;
    join(_join_address, _join_port, _join_password, _my_name, _join_host_key);
    _reconnect_attempt = attempt; // join() is not a fresh start: keep counting
  }

  void CollabSession::stopReconnecting()
  {
    _reconnect_attempt = 0;
    if (_reconnect_timer)
      _reconnect_timer->stop();
  }

  QString CollabSession::nameOf(quint32 peer_id) const
  {
    return _remote.value(peer_id).info.display_name;
  }

  // ---------------------------------------------------------------- checkout rules

  bool CollabSession::userMayEditTile(int tile_x, int tile_z, QString const& github_user) const
  {
    auto& checkout = Integrations::MapCheckoutManager::instance();
    if (!checkout.isEnabled())
      return true;
    auto const owner = checkout.ownerOf(TileIndex(static_cast<std::size_t>(tile_x), static_cast<std::size_t>(tile_z)));
    if (!owner || owner->empty())
      return true;
    return QString::fromStdString(*owner).compare(github_user, Qt::CaseInsensitive) == 0;
  }

  bool CollabSession::localMayEditTile(int tile_x, int tile_z)
  {
    if (userMayEditTile(tile_x, tile_z, _my_name))
      return true;
    if (_blocked_tiles_notified.emplace(tile_x, tile_z).second)
    {
      auto const owner = Integrations::MapCheckoutManager::instance().ownerOf(
        TileIndex(static_cast<std::size_t>(tile_x), static_cast<std::size_t>(tile_z)));
      emit notify(QString("ADT %1_%2 is checked out by %3 - your edits there stay local")
                    .arg(tile_x).arg(tile_z).arg(QString::fromStdString(owner.value_or("someone"))));
    }
    return false;
  }

  // ---------------------------------------------------------------- outgoing

  bool CollabSession::tileLockedForMe(int tile_x, int tile_z) const
  {
    if (!Integrations::MapCheckoutManager::instance().usesLiveSession())
      return false;
    return !userMayEditTile(tile_x, tile_z, _my_name);
  }

  void CollabSession::installEditLock(bool on)
  {
    World* world = _view ? _view->getWorld() : nullptr;
    if (!world)
      return;
    if (on)
    {
      // Brushes skip tiles someone else has checked out (World::for_all_chunks_in_*).
      world->mapIndex.setEditLock([this](TileIndex const& t)
      {
        return !localMayEditTile(static_cast<int>(t.x), static_cast<int>(t.z));
      });
    }
    else
    {
      world->mapIndex.setEditLock({});
    }
  }

  std::set<std::pair<int, int>> CollabSession::lockedTilesTouchedBy(Action* action) const
  {
    std::set<std::pair<int, int>> out;
    if (!action || !Integrations::MapCheckoutManager::instance().usesLiveSession())
      return out;
    for (MapChunk* chunk : action->registeredChunks())
    {
      if (!chunk || !chunk->mt)
        continue;
      int const x = static_cast<int>(chunk->mt->index.x);
      int const z = static_cast<int>(chunk->mt->index.z);
      if (tileLockedForMe(x, z))
        out.emplace(x, z);
    }
    World* world = _view->getWorld();
    for (unsigned uid : action->touchedObjectUids())
    {
      if (SceneObject* obj = world->getObjectInstance(uid))
      {
        TileIndex const t(ObjectState::capture(obj).pos);
        if (tileLockedForMe(static_cast<int>(t.x), static_cast<int>(t.z)))
          out.emplace(static_cast<int>(t.x), static_cast<int>(t.z));
      }
      if (auto it = _object_tile.find(uid); it != _object_tile.end() && it->second.first >= 0
          && tileLockedForMe(it->second.first, it->second.second))
        out.insert(it->second);
    }
    return out;
  }

  void CollabSession::undoLockedAction(Action* action, std::set<std::pair<int, int>> const& tiles)
  {
    auto& checkout = Integrations::MapCheckoutManager::instance();
    QStringList names;
    for (auto const& t : tiles)
    {
      auto const owner = checkout.ownerOf(TileIndex(static_cast<std::size_t>(t.first), static_cast<std::size_t>(t.second)));
      names << QString("%1_%2 (%3)").arg(t.first).arg(t.second).arg(QString::fromStdString(owner.value_or("someone")));
    }
    emit notify(QString("Live Session: ADT %1 is checked out by someone else - that edit was undone")
                  .arg(names.join(", ")));
    // After endAction() has returned: undo the action if it is still the newest one.
    QTimer::singleShot(0, this, [action]
    {
      auto* mgr = NOGGIT_ACTION_MGR;
      auto* stack = mgr->getActionStack();
      if (mgr->getCurrentAction() || stack->empty() || stack->back() != action)
        return;
      mgr->undo();
    });
  }

  void CollabSession::recordOfflineEdits(Action* action)
  {
    if (_reconnect_attempt == 0 || !action)
      return;
    for (MapChunk* chunk : action->registeredChunks())
      if (chunk && chunk->mt)
        _offline_chunks.insert(chunkKeyOf(chunk));
    for (unsigned uid : action->touchedObjectUids())
      if (uid != static_cast<unsigned>(-1))
        _offline_uids.insert(uid);
    if (action->getFlags() & ActionFlags::ePOINT_LIGHTS_CHANGED)
      _offline_lights = true;
  }

  void CollabSession::onActionEnd(Action* action)
  {
    if (!action)
      return;
    auto const locked = lockedTilesTouchedBy(action);
    if (!locked.empty())
      undoLockedAction(action, locked);
    if (!isJoined())
    {
      recordOfflineEdits(action);
      return;
    }
    sendChunks(action->registeredChunks(), false);
    sendObjects(action->touchedObjectUids(), false);
    flushPending();
  }

  void CollabSession::onAboutToReplay(Action* action)
  {
    _replay_uids_before = action ? action->touchedObjectUids() : std::vector<unsigned>{};
  }

  void CollabSession::onReplayed(Action* action, bool redo)
  {
    if (!action)
      return;
    if (redo)
    {
      auto const locked = lockedTilesTouchedBy(action);
      if (!locked.empty())
        undoLockedAction(action, locked);
    }
    if (!isJoined())
    {
      recordOfflineEdits(action);
      for (unsigned uid : _replay_uids_before)
        if (_reconnect_attempt > 0)
          _offline_uids.insert(uid);
      _replay_uids_before.clear();
      return;
    }
    sendChunks(action->registeredChunks(), false);
    std::vector<unsigned> uids = _replay_uids_before;
    for (unsigned uid : action->touchedObjectUids())
      uids.push_back(uid);
    sendObjects(uids, false);
    _replay_uids_before.clear();
  }

  quint32 CollabSession::sendEdit(MsgType type, QByteArray const& payload, quint32 target)
  {
    _client->send(type, payload, target);
    return ++_edit_frames_sent;
  }

  quint32 CollabSession::ownChunkFrame(ChunkKey const& key) const
  {
    auto it = _own_chunk_frame.find(key);
    return it == _own_chunk_frame.end() ? 0u : it->second;
  }

  quint32 CollabSession::ownObjectFrame(unsigned uid) const
  {
    auto it = _own_object_frame.find(uid);
    return it == _own_object_frame.end() ? 0u : it->second;
  }

  void CollabSession::sendChunks(std::vector<MapChunk*> const& chunks, bool force)
  {
    struct Patch
    {
      ChunkKey key;
      quint64 base;
      QByteArray bytes;
    };
    std::vector<Patch> patches;
    std::vector<std::pair<ChunkKey, QByteArray>> full;
    std::set<MapChunk*> seen;

    for (MapChunk* chunk : chunks)
    {
      if (!chunk || !chunk->mt || !seen.insert(chunk).second)
        continue;
      ChunkKey const key = chunkKeyOf(chunk);
      if (!force && !localMayEditTile(key.tile_x, key.tile_z))
        continue;
      QByteArray state = ChunkStateCodec::encode(chunk, _data_format);
      auto known = _known.find(key);
      if (!force && known != _known.end() && known->second == state)
        continue;
      // Only the bytes that changed since the state the session has: a brush stroke touches a few
      // hundred bytes of a ~24 KB chunk state per tick.
      if (!force && _ordered && known != _known.end())
      {
        QByteArray patch = makeBytePatch(known->second, state);
        if (patch.size() < state.size() / 2)
        {
          patches.push_back(Patch{ key, blobHash(known->second), std::move(patch) });
          known->second = std::move(state);
          continue;
        }
      }
      full.emplace_back(key, std::move(state));
    }

    constexpr std::size_t PatchesPerFrame = 128;
    for (std::size_t first = 0; first < patches.size(); first += PatchesPerFrame)
    {
      std::size_t const last = std::min(first + PatchesPerFrame, patches.size());
      QByteArray payload;
      QDataStream s(&payload, QIODevice::WriteOnly);
      configureStream(s);
      s << static_cast<quint32>(last - first);
      for (std::size_t i = first; i < last; ++i)
        s << patches[i].key << patches[i].base << patches[i].bytes;
      quint32 const frame = sendEdit(MsgType::ChunkPatches, payload);
      for (std::size_t i = first; i < last; ++i)
        _own_chunk_frame[patches[i].key] = frame;
    }
    sendChunkStates(full);
  }

  void CollabSession::sendChunkStates(std::vector<std::pair<ChunkKey, QByteArray>> const& states)
  {
    for (std::size_t first = 0; first < states.size(); first += ChunksPerFrame)
    {
      std::size_t const last = std::min<std::size_t>(first + ChunksPerFrame, states.size());
      QByteArray payload;
      QDataStream s(&payload, QIODevice::WriteOnly);
      configureStream(s);
      s << static_cast<quint32>(last - first);
      for (std::size_t i = first; i < last; ++i)
        s << states[i].first << states[i].second;
      quint32 const frame = sendEdit(MsgType::ChunkStates, payload);
      for (std::size_t i = first; i < last; ++i)
      {
        _known[states[i].first] = states[i].second;
        _own_chunk_frame[states[i].first] = frame;
      }
    }
  }

  void CollabSession::sendObjects(std::vector<unsigned> const& uids, bool force)
  {
    World* world = _view->getWorld();
    std::vector<ObjectState> upserts;
    std::vector<unsigned> deletes;
    std::set<unsigned> seen;

    for (unsigned uid : uids)
    {
      if (uid == static_cast<unsigned>(-1) || !seen.insert(uid).second)
        continue;
      if (SceneObject* obj = world->getObjectInstance(uid))
      {
        ObjectState state = ObjectState::capture(obj);
        TileIndex const tile(state.pos);
        if (!force && !localMayEditTile(static_cast<int>(tile.x), static_cast<int>(tile.z)))
          continue;
        std::size_t const h = hashObject(state);
        auto it = _object_hash.find(uid);
        if (!force && it != _object_hash.end() && it->second == h)
          continue;
        _object_hash[uid] = h;
        _object_tile[uid] = { static_cast<int>(tile.x), static_cast<int>(tile.z) };
        upserts.push_back(std::move(state));
      }
      else
      {
        // gone locally: tell everyone, it may be an object they still have from disk
        _object_hash.erase(uid);
        _deleted_uids.insert(uid);
        deletes.push_back(uid);
      }
    }
    sendObjectStates(upserts, deletes);
  }

  void CollabSession::sendObjectStates(std::vector<ObjectState> const& upserts, std::vector<unsigned> const& deletes)
  {
    if (!upserts.empty())
    {
      QByteArray payload;
      QDataStream s(&payload, QIODevice::WriteOnly);
      configureStream(s);
      s << static_cast<quint32>(upserts.size());
      for (auto const& o : upserts)
      {
        TileIndex const t(o.pos);
        std::pair<int, int> const tile { static_cast<int>(t.x), static_cast<int>(t.z) };
        _object_tile[o.uid] = tile;
        _object_hash[o.uid] = hashObject(o);
        // key + opaque blob: the server stores it per uid/tile without decoding it
        s << static_cast<quint32>(o.uid) << static_cast<qint32>(tile.first) << static_cast<qint32>(tile.second) << pack(o);
      }
      quint32 const frame = sendEdit(MsgType::ObjectUpserts, payload);
      for (auto const& o : upserts)
        _own_object_frame[o.uid] = frame;
    }
    if (!deletes.empty())
    {
      QByteArray payload;
      QDataStream s(&payload, QIODevice::WriteOnly);
      configureStream(s);
      s << static_cast<quint32>(deletes.size());
      for (unsigned uid : deletes)
      {
        auto it = _object_tile.find(uid);
        std::pair<int, int> const tile = it != _object_tile.end() ? it->second : std::make_pair(-1, -1);
        s << static_cast<quint32>(uid) << static_cast<qint32>(tile.first) << static_cast<qint32>(tile.second);
      }
      quint32 const frame = sendEdit(MsgType::ObjectDeletes, payload);
      for (unsigned uid : deletes)
        _own_object_frame[uid] = frame;
    }
  }

  void CollabSession::sendTileObjects(int tile_x, int tile_z, quint32 target)
  {
    World* world = _view->getWorld();
    MapTile* tile = world->mapIndex.getTile(TileIndex(static_cast<std::size_t>(tile_x), static_cast<std::size_t>(tile_z)));
    if (!tile)
      return;

    std::set<unsigned> seen;
    std::vector<ObjectState> states;
    for (auto const& entry : tile->getObjectInstances())
    {
      for (SceneObject* obj : entry.second)
      {
        if (obj && seen.insert(obj->uid).second)
          states.push_back(ObjectState::capture(obj));
      }
    }

    QByteArray list;
    {
      QDataStream l(&list, QIODevice::WriteOnly);
      configureStream(l);
      l << static_cast<quint32>(states.size());
      for (auto const& o : states)
        l << o;
    }
    QByteArray payload;
    QDataStream s(&payload, QIODevice::WriteOnly);
    configureStream(s);
    s << static_cast<qint32>(tile_x) << static_cast<qint32>(tile_z) << list;
    quint32 const frame = sendEdit(MsgType::TileObjects, payload, target);
    for (auto const& o : states)
      _own_object_frame[o.uid] = frame;
  }

  void CollabSession::pushUnsavedTiles()
  {
    if (!isJoined())
      return;
    World* world = _view->getWorld();
    int tiles = 0;
    for (MapTile* tile : world->mapIndex.loaded_tiles())
    {
      if (!tile || !tile->finishedLoading() || !tile->changed.load())
        continue;
      int const tx = static_cast<int>(tile->index.x);
      int const tz = static_cast<int>(tile->index.z);
      if (!localMayEditTile(tx, tz))
        continue;
      std::vector<MapChunk*> chunks;
      for (unsigned z = 0; z < 16; ++z)
        for (unsigned x = 0; x < 16; ++x)
          chunks.push_back(tile->getChunk(x, z));
      sendChunks(chunks, true);
      sendTileObjects(tx, tz, 0);
      ++tiles;
    }
    sendLightsIfChanged(true);
    emit notify(QString("Live Session: sent %1 unsaved tile(s) and the map's lights to everyone").arg(tiles));
  }

  void CollabSession::sendPresence()
  {
    PresenceInfo p;
    glm::vec3 const cam = _view->_camera.position;
    glm::vec3 const dir = _view->_camera.direction();
    glm::vec3 const cursor = _view->_cursor_pos;
    p.camera[0] = cam.x; p.camera[1] = cam.y; p.camera[2] = cam.z;
    p.camera_dir[0] = dir.x; p.camera_dir[1] = dir.y; p.camera_dir[2] = dir.z;
    p.cursor[0] = cursor.x; p.cursor[1] = cursor.y; p.cursor[2] = cursor.z;
    TileIndex const tile(cam);
    p.tile_x = static_cast<qint32>(tile.x);
    p.tile_z = static_cast<qint32>(tile.z);
    if (auto& tool = _view->activeTool())
      p.tool = QString::fromUtf8(tool->name());

    bool const same = std::equal(std::begin(p.camera), std::end(p.camera), std::begin(_last_presence.camera))
                   && std::equal(std::begin(p.camera_dir), std::end(p.camera_dir), std::begin(_last_presence.camera_dir))
                   && std::equal(std::begin(p.cursor), std::end(p.cursor), std::begin(_last_presence.cursor))
                   && p.tool == _last_presence.tool;
    // resend every 2 s anyway so late joiners see everyone
    if (same && (_tick_count % 20) != 0)
      return;
    _last_presence = p;
    _client->send(MsgType::Presence, pack(p));
  }

  void CollabSession::checkCheckoutChanges()
  {
    if (Integrations::MapCheckoutManager::instance().usesLiveSession())
      return; // the server pushes CheckoutList itself
    std::set<std::pair<std::size_t, std::size_t>> now;
    for (auto const& e : Integrations::MapCheckoutManager::instance().checkoutsForCurrentUser())
      now.emplace(e.x, e.z);
    if (now != _my_checkouts)
    {
      _my_checkouts = std::move(now);
      _blocked_tiles_notified.clear();
      _client->send(MsgType::CheckoutChanged, {});
    }
  }

  void CollabSession::tick()
  {
    if (!isJoined())
      return;
    ++_tick_count;

    std::vector<unsigned> added;
    {
      std::lock_guard<std::mutex> const lock(_added_mutex);
      added.swap(_added_uids);
    }
    if (!added.empty())
      sendObjects(added, false);

    if (Action* cur = NOGGIT_CUR_ACTION)
    {
      sendChunks(cur->registeredChunks(), false);
      sendObjects(cur->touchedObjectUids(), false);
    }

    flushPending();
    sendLightsIfChanged();
    sendPresence();

    if (_tick_count % 10 == 0)
    {
      removeLingeringDeletedObjects();
      checkCheckoutChanges();
      autoBackupIfDue();
    }
    if (_tick_count % 100 == 0)
      trimKnownChunks();
  }

  void CollabSession::trimKnownChunks()
  {
    MapIndex& index = _view->getWorld()->mapIndex;
    for (auto it = _known.begin(); it != _known.end();)
    {
      TileIndex const t(static_cast<std::size_t>(it->first.tile_x), static_cast<std::size_t>(it->first.tile_z));
      if (!index.tileLoaded(t) && !_pending_chunks.count(it->first))
        it = _known.erase(it);
      else
        ++it;
    }
  }

  // ---------------------------------------------------------------- incoming

  void CollabSession::onFrame(Frame const& frame)
  {
    // Join resync sends files first, then the unsaved edits: reload before any edit is applied.
    if (!_resync_reload.empty() && frame.type != MsgType::SaveFiles)
      reloadForResync();

    switch (frame.type)
    {
    case MsgType::ChunkStates:     receiveChunkStates(frame); break;
    case MsgType::ChunkPatches:    receiveChunkPatches(frame); break;
    case MsgType::EditAck:         receiveEditAck(frame); break;
    case MsgType::ObjectUpserts:   receiveObjectUpserts(frame); break;
    case MsgType::ObjectDeletes:   receiveObjectDeletes(frame); break;
    case MsgType::TileObjects:     receiveTileObjects(frame); break;
    case MsgType::SaveFiles:       receiveSaveFiles(frame); break;
    case MsgType::PushFiles:       receivePushFiles(frame); break;
    case MsgType::ResyncDone:
      _resyncing = false;
      _baseline = scanMapFolder();
      setStatus("Joined Live Session (in sync with the server)");
      replayOfflineStash();
      break;
    case MsgType::CheckoutList:
    {
      CheckoutListInfo list;
      if (unpack(frame.payload, list) && list.map_id == _view->getWorld()->mapIndex._map_id)
      {
        std::vector<Integrations::MapCheckoutEntry> entries;
        for (auto const& e : list.entries)
        {
          Integrations::MapCheckoutEntry entry;
          entry.x = static_cast<std::size_t>(e.x);
          entry.z = static_cast<std::size_t>(e.y);
          entry.user = e.checked_out_by.toStdString();
          entries.push_back(entry);
        }
        Integrations::MapCheckoutManager::instance().setLiveSessionCheckouts(std::move(entries));
        _blocked_tiles_notified.clear();
      }
      break;
    }
    case MsgType::Notice:
    {
      QString text;
      if (unpack(frame.payload, text))
        emit notify(QString("Live Session: %1").arg(text));
      break;
    }
    case MsgType::BanList:
    {
      BanListInfo list;
      if (unpack(frame.payload, list))
        emit banListReceived(list);
      break;
    }
    case MsgType::MapLights:
      if (ownEditPending(_own_lights_frame))
        break; // our own light list is ordered after this one
      _pending_lights = frame.payload; // applied by flushPending (latest wins)
      _pending_lights_own = _own_lights_frame;
      break;
    case MsgType::CheckoutChanged:
      Integrations::MapCheckoutManager::instance().requestSyncNow();
      break;
    case MsgType::Presence:
    {
      PresenceInfo p;
      if (unpack(frame.payload, p) && _remote.contains(frame.sender))
      {
        auto& peer = _remote[frame.sender];
        peer.presence = p;
        peer.has_presence = true;
        updateMinimapMarkers();
        _view->invalidate();
      }
      break;
    }
    default:
      break;
    }
    flushPending();
  }

  bool CollabSession::authorMayEditTile(quint32 sender, int tile_x, int tile_z) const
  {
    // sender 0 = the server replaying stored edits; they were checked when first received
    return sender == 0 || userMayEditTile(tile_x, tile_z, nameOf(sender));
  }

  void CollabSession::receiveChunkStates(Frame const& frame)
  {
    QDataStream s(frame.payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      ChunkKey key;
      QByteArray state;
      s >> key >> state;
      if (s.status() != QDataStream::Ok)
        break;
      if (!authorMayEditTile(frame.sender, key.tile_x, key.tile_z))
        continue;
      if (frame.sender == 0)
        _requested_chunks.erase(key);
      acceptRemoteChunk(key, std::move(state), frame.sender);
    }
  }

  void CollabSession::acceptRemoteChunk(ChunkKey const& key, QByteArray state, quint32 author)
  {
    quint32 const own = ownChunkFrame(key);
    if (ownEditPending(own))
      return; // our own edit of this chunk reaches the server after this one and replaces it
    _known[key] = state;
    _pending_chunks[key] = PendingChunk{ std::move(state), author, own };
  }

  void CollabSession::receiveChunkPatches(Frame const& frame)
  {
    QDataStream s(frame.payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;
    std::vector<ChunkKey> missing;
    MapIndex& index = _view->getWorld()->mapIndex;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      ChunkKey key;
      quint64 base = 0;
      QByteArray patch;
      s >> key >> base >> patch;
      if (s.status() != QDataStream::Ok)
        break;
      if (!authorMayEditTile(frame.sender, key.tile_x, key.tile_z))
        continue;
      if (ownEditPending(ownChunkFrame(key)))
        continue;

      QByteArray state;
      bool ok = false;
      if (auto it = _known.find(key); it != _known.end() && blobHash(it->second) == base)
        ok = applyBytePatch(it->second, patch, state);
      if (!ok && key.tile_x >= 0 && key.tile_z >= 0 && key.tile_x < 64 && key.tile_z < 64)
      {
        // We may hold that base ourselves (e.g. both loaded the same saved file).
        TileIndex const t(static_cast<std::size_t>(key.tile_x), static_cast<std::size_t>(key.tile_z));
        if (index.tileLoaded(t))
          if (MapTile* tile = index.getTile(t); tile && tile->finishedLoading())
            if (MapChunk* chunk = tile->getChunk(static_cast<unsigned>(key.px), static_cast<unsigned>(key.py)))
            {
              QByteArray const local = ChunkStateCodec::encode(chunk, _data_format);
              if (blobHash(local) == base)
                ok = applyBytePatch(local, patch, state);
            }
      }
      if (!ok)
      {
        missing.push_back(key); // ask the server for its whole state
        continue;
      }
      acceptRemoteChunk(key, std::move(state), frame.sender);
    }
    requestChunks(missing);
  }

  void CollabSession::requestChunks(std::vector<ChunkKey> const& keys)
  {
    std::vector<ChunkKey> ask;
    for (ChunkKey const& k : keys)
      if (_requested_chunks.insert(k).second)
        ask.push_back(k);
    if (ask.empty() || !isJoined())
      return;
    QByteArray payload;
    QDataStream s(&payload, QIODevice::WriteOnly);
    configureStream(s);
    s << static_cast<quint32>(ask.size());
    for (ChunkKey const& k : ask)
      s << k;
    _client->send(MsgType::ChunkRequest, payload);
  }

  void CollabSession::receiveEditAck(Frame const& frame)
  {
    if (frame.sender != 0)
      return;
    EditAckInfo ack;
    if (!unpack(frame.payload, ack))
      return;
    _edit_frames_acked = ack.edit_frames;
    if (ack.need_full.isEmpty())
      return;

    // Someone else's edit reached the server between our last state and this patch: send the whole
    // state (ours is ordered after theirs, so it wins everywhere).
    MapIndex& index = _view->getWorld()->mapIndex;
    std::vector<MapChunk*> chunks;
    for (ChunkKey const& key : ack.need_full)
    {
      _known.erase(key);
      if (key.tile_x < 0 || key.tile_z < 0 || key.tile_x > 63 || key.tile_z > 63)
        continue;
      TileIndex const t(static_cast<std::size_t>(key.tile_x), static_cast<std::size_t>(key.tile_z));
      if (!index.tileLoaded(t))
        continue;
      if (MapTile* tile = index.getTile(t); tile && tile->finishedLoading())
        if (MapChunk* chunk = tile->getChunk(static_cast<unsigned>(key.px), static_cast<unsigned>(key.py)))
          chunks.push_back(chunk);
    }
    sendChunks(chunks, true);
  }

  void CollabSession::receiveObjectUpserts(Frame const& frame)
  {
    QDataStream s(frame.payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      quint32 uid = 0;
      qint32 tx = -1, tz = -1;
      QByteArray blob;
      s >> uid >> tx >> tz >> blob;
      if (s.status() != QDataStream::Ok)
        break;
      ObjectState o;
      if (!unpack(blob, o) || o.uid != uid)
        continue;
      TileIndex const tile(o.pos);
      if (!authorMayEditTile(frame.sender, static_cast<int>(tile.x), static_cast<int>(tile.z)))
        continue;
      quint32 const own = ownObjectFrame(uid);
      if (ownEditPending(own))
        continue; // our own edit of this object is ordered after this one
      _object_tile[uid] = { static_cast<int>(tile.x), static_cast<int>(tile.z) };
      _deleted_uids.erase(uid);
      _pending_objects[uid] = PendingObject{ false, std::move(o), own };
    }
  }

  void CollabSession::receiveObjectDeletes(Frame const& frame)
  {
    QDataStream s(frame.payload);
    configureStream(s);
    quint32 n = 0;
    s >> n;
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      quint32 uid = 0;
      qint32 tx = -1, tz = -1;
      s >> uid >> tx >> tz;
      if (s.status() != QDataStream::Ok)
        break;
      if (tx >= 0 && !authorMayEditTile(frame.sender, tx, tz))
        continue;
      quint32 const own = ownObjectFrame(uid);
      if (ownEditPending(own))
        continue;
      PendingObject p;
      p.remove = true;
      p.state.uid = uid;
      p.own_at_receipt = own;
      _pending_objects[uid] = p;
      _deleted_uids.insert(uid);
      _object_tile.erase(uid);
    }
  }

  void CollabSession::receiveTileObjects(Frame const& frame)
  {
    QDataStream s(frame.payload);
    configureStream(s);
    qint32 tx = 0, tz = 0;
    QByteArray list;
    s >> tx >> tz >> list;
    if (s.status() != QDataStream::Ok || !authorMayEditTile(frame.sender, tx, tz))
      return;

    QDataStream l(list);
    configureStream(l);
    quint32 n = 0;
    l >> n;
    PendingTileObjects pending;
    pending.sent_at_receipt = _edit_frames_sent;
    for (quint32 i = 0; i < n && l.status() == QDataStream::Ok; ++i)
    {
      ObjectState o;
      l >> o;
      pending.states.push_back(std::move(o));
    }
    if (l.status() != QDataStream::Ok)
      return;
    for (auto const& o : pending.states)
      if (ownEditPending(ownObjectFrame(o.uid)))
        pending.keep_local.insert(o.uid);
    for (auto const& [uid, frame_no] : _own_object_frame)
      if (ownEditPending(frame_no))
        pending.keep_local.insert(uid);
    _pending_tile_objects[{tx, tz}] = std::move(pending);
  }

  void CollabSession::flushPending()
  {
    if (_pending_chunks.empty() && _pending_objects.empty() && _pending_tile_objects.empty()
        && !_pending_lights)
      return;
    if (!_view->context() || !_view->context()->isValid())
      return;

    World* world = _view->getWorld();
    MapIndex& index = world->mapIndex;

    // Chunks/objects the open local stroke is editing wait until it ends, so its undo
    // snapshots stay consistent.
    std::set<MapChunk*> busy_chunks;
    std::set<unsigned> busy_uids;
    if (Action* cur = NOGGIT_CUR_ACTION)
    {
      for (MapChunk* c : cur->registeredChunks())
        busy_chunks.insert(c);
      for (unsigned uid : cur->touchedObjectUids())
        busy_uids.insert(uid);
    }

    // Returns the tile when it is loaded and ready; asks for it to load otherwise.
    auto readyTile = [&](int tx, int tz, bool& drop) -> MapTile*
    {
      drop = false;
      if (tx < 0 || tz < 0 || tx > 63 || tz > 63)
      {
        drop = true;
        return nullptr;
      }
      TileIndex const t(static_cast<std::size_t>(tx), static_cast<std::size_t>(tz));
      if (!index.hasTile(t))
      {
        drop = true; // tile not in the WDT here (created by a peer and not saved yet)
        return nullptr;
      }
      if (!index.tileLoaded(t))
      {
        // Wait until the tile is loaded anyway (the user flies there). Loading every tile some
        // remote edit touches - a join replays hundreds of edits all over the map - piled dozens
        // of far-away tiles with all their models onto the GPU at once and stalled the editor.
        return nullptr;
      }
      MapTile* tile = index.getTile(t);
      if (!tile || !tile->finishedLoading())
        return nullptr;
      return tile;
    };

    GlScope const gl_scope(_view);
    bool applied = false;
    std::vector<ChunkKey> applied_chunks;

    for (auto it = _pending_chunks.begin(); it != _pending_chunks.end();)
    {
      if (ownChunkFrame(it->first) > it->second.own_at_receipt)
      {
        it = _pending_chunks.erase(it); // we sent a newer state since: the server has ours last
        continue;
      }
      bool drop = false;
      MapTile* tile = readyTile(it->first.tile_x, it->first.tile_z, drop);
      if (drop)
      {
        it = _pending_chunks.erase(it);
        continue;
      }
      if (!tile)
      {
        ++it;
        continue;
      }
      MapChunk* chunk = tile->getChunk(static_cast<unsigned>(it->first.px), static_cast<unsigned>(it->first.py));
      if (!chunk)
      {
        it = _pending_chunks.erase(it);
        continue;
      }
      if (busy_chunks.count(chunk))
      {
        ++it;
        continue;
      }
      if (ChunkStateCodec::apply(it->second.state, chunk, world))
      {
        applied_chunks.push_back(it->first);
        applied = true;
      }
      else
      {
        LogError << "Live Session: could not decode chunk state for " << it->first.tile_x << "_"
                 << it->first.tile_z << " chunk " << it->first.px << "," << it->first.py << std::endl;
      }
      it = _pending_chunks.erase(it);
    }

    // Second pass, once every chunk of this batch has its new heights (the local brushes do the
    // same through for_all_chunks_in_range's post step): normals of the applied chunks and of
    // their 8 neighbours, across tile borders. Edge normals sample the neighbouring chunks, so a
    // per-chunk recalculation while neighbours still had old heights left lighting seams.
    if (!applied_chunks.empty())
    {
      std::set<MapChunk*> recalc;
      for (ChunkKey const& key : applied_chunks)
      {
        int const gx = key.tile_x * 16 + key.px;
        int const gz = key.tile_z * 16 + key.py;
        for (int dz = -1; dz <= 1; ++dz)
        {
          for (int dx = -1; dx <= 1; ++dx)
          {
            int const nx = gx + dx;
            int const nz = gz + dz;
            if (nx < 0 || nz < 0 || nx >= 64 * 16 || nz >= 64 * 16)
              continue;
            TileIndex const t(static_cast<std::size_t>(nx / 16), static_cast<std::size_t>(nz / 16));
            if (!index.tileLoaded(t))
              continue;
            MapTile* tile = index.getTile(t);
            if (!tile || !tile->finishedLoading())
              continue;
            if (MapChunk* c = tile->getChunk(static_cast<unsigned>(nx % 16), static_cast<unsigned>(nz % 16)))
              recalc.insert(c);
          }
        }
      }
      for (MapChunk* c : recalc)
        world->recalc_norms(c);
    }

    for (auto it = _pending_tile_objects.begin(); it != _pending_tile_objects.end();)
    {
      bool drop = false;
      MapTile* tile = readyTile(it->first.first, it->first.second, drop);
      if (drop)
      {
        it = _pending_tile_objects.erase(it);
        continue;
      }
      if (!tile)
      {
        ++it;
        continue;
      }
      PendingTileObjects const& p = it->second;
      // our own edits ordered after this list (unacknowledged at receipt, or sent since) stay
      auto keep_ours = [&](unsigned uid)
      {
        return p.keep_local.count(uid) || ownObjectFrame(uid) > p.sent_at_receipt;
      };
      std::set<unsigned> keep;
      for (auto const& o : p.states)
        keep.insert(o.uid);
      std::vector<unsigned> stale;
      for (auto const& entry : tile->getObjectInstances())
        for (SceneObject* obj : entry.second)
          if (obj && !keep.count(obj->uid) && !keep_ours(obj->uid))
            stale.push_back(obj->uid);
      for (unsigned uid : stale)
        ObjectStateCodec::remove(uid, world);
      for (auto const& o : p.states)
      {
        if (keep_ours(o.uid))
          continue;
        ObjectStateCodec::upsert(o, world);
        _object_hash[o.uid] = hashObject(o);
      }
      applied = true;
      it = _pending_tile_objects.erase(it);
    }

    for (auto it = _pending_objects.begin(); it != _pending_objects.end();)
    {
      if (ownObjectFrame(it->first) > it->second.own_at_receipt)
      {
        it = _pending_objects.erase(it); // we sent a newer state of it since
        continue;
      }
      if (busy_uids.count(it->first))
      {
        ++it;
        continue;
      }
      if (it->second.remove)
      {
        ObjectStateCodec::remove(it->first, world);
        _object_hash.erase(it->first);
        applied = true;
        it = _pending_objects.erase(it);
        continue;
      }
      TileIndex const t(it->second.state.pos);
      bool drop = false;
      MapTile* tile = readyTile(static_cast<int>(t.x), static_cast<int>(t.z), drop);
      if (!tile && !drop)
      {
        ++it;
        continue;
      }
      ObjectStateCodec::upsert(it->second.state, world);
      _object_hash[it->first] = hashObject(it->second.state);
      applied = true;
      it = _pending_objects.erase(it);
    }

    if (_pending_chunks.empty() && _pending_tile_objects.empty() && _pending_objects.empty())
      _requested_tile_loads.clear();

    // Point/spot lights: wait while the local user is editing lights in an open action
    // (gizmo drag), so the drag isn't yanked back; their next change wins anyway.
    Action* cur_action = NOGGIT_CUR_ACTION;
    if (_pending_lights && _own_lights_frame > _pending_lights_own)
      _pending_lights.reset(); // we sent a newer light list since
    if (_pending_lights && !(cur_action && (cur_action->getFlags() & ActionFlags::ePOINT_LIGHTS_CHANGED)))
    {
      if (auto lights = PointLightCodec::decode(*_pending_lights))
      {
        auto& mine = world->pointLights();
        mine = std::move(*lights);
        if (auto sel = world->selectedPointLightIndex(); sel && *sel >= mine.size())
          world->selectedPointLightIndex(std::nullopt);
        index.markPointLightsDirty();
        _lights_hash = hashBytes(PointLightCodec::encode(mine));
        applied = true;
      }
      else
      {
        LogError << "Live Session: could not decode the map's point/spot lights" << std::endl;
      }
      _pending_lights.reset();
    }

    if (applied)
      _view->invalidate();
  }

  void CollabSession::captureOfflineStash()
  {
    {
      std::lock_guard<std::mutex> const lock(_added_mutex);
      _offline_uids.insert(_added_uids.begin(), _added_uids.end());
      _added_uids.clear();
    }
    World* world = _view->getWorld();
    MapIndex& index = world->mapIndex;
    OfflineStash stash;
    for (ChunkKey const& key : _offline_chunks)
    {
      if (key.tile_x < 0 || key.tile_z < 0 || key.tile_x > 63 || key.tile_z > 63
          || !localMayEditTile(key.tile_x, key.tile_z))
        continue;
      TileIndex const t(static_cast<std::size_t>(key.tile_x), static_cast<std::size_t>(key.tile_z));
      if (!index.tileLoaded(t))
        continue;
      if (MapTile* tile = index.getTile(t); tile && tile->finishedLoading())
        if (MapChunk* chunk = tile->getChunk(static_cast<unsigned>(key.px), static_cast<unsigned>(key.py)))
          stash.chunks.emplace_back(key, ChunkStateCodec::encode(chunk, _data_format));
    }
    for (unsigned uid : _offline_uids)
    {
      if (SceneObject* obj = world->getObjectInstance(uid))
      {
        ObjectState state = ObjectState::capture(obj);
        TileIndex const t(state.pos);
        if (localMayEditTile(static_cast<int>(t.x), static_cast<int>(t.z)))
          stash.objects.push_back(std::move(state));
      }
      else
      {
        stash.deleted.push_back(uid);
      }
    }
    if (_offline_lights)
      stash.lights = PointLightCodec::encode(world->pointLights());
    _offline_chunks.clear();
    _offline_uids.clear();
    _offline_lights = false;
    if (!stash.chunks.empty() || !stash.objects.empty() || !stash.deleted.empty() || stash.lights)
      _offline_stash = std::move(stash);
  }

  void CollabSession::replayOfflineStash()
  {
    if (!_offline_stash || !isJoined())
      return;
    OfflineStash stash = std::move(*_offline_stash);
    _offline_stash.reset();

    // Put our offline edits back on top of the session's copy the resync just loaded, then send
    // them: they reach the server after everything it replayed, so everyone ends up with them.
    constexpr quint32 Never = 0xffffffffu; // never superseded by an older own frame
    for (auto const& [key, state] : stash.chunks)
      _pending_chunks[key] = PendingChunk{ state, myId(), Never };
    for (auto const& o : stash.objects)
      _pending_objects[o.uid] = PendingObject{ false, o, Never };
    for (unsigned uid : stash.deleted)
    {
      PendingObject p;
      p.remove = true;
      p.state.uid = uid;
      p.own_at_receipt = Never;
      _pending_objects[uid] = p;
      _deleted_uids.insert(uid);
    }
    if (stash.lights)
    {
      _pending_lights = stash.lights;
      _pending_lights_own = Never;
    }
    flushPending();

    sendChunkStates(stash.chunks);
    sendObjectStates(stash.objects, stash.deleted);
    if (stash.lights)
    {
      _own_lights_frame = sendEdit(MsgType::MapLights, *stash.lights);
      _lights_hash = hashBytes(*stash.lights);
    }
    emit notify(QString("Live Session: sent %1 chunk(s) and %2 object change(s) made while disconnected")
                  .arg(stash.chunks.size()).arg(stash.objects.size() + stash.deleted.size()));
  }

  void CollabSession::autoBackupIfDue()
  {
    if (!isHost())
    {
      _last_auto_backup_ms = 0;
      return;
    }
    QSettings settings;
    if (!settings.value("collab/auto_backup_enabled", true).toBool())
      return;

    qint64 const now = QDateTime::currentMSecsSinceEpoch();
    if (_last_auto_backup_ms == 0)
    {
      _last_auto_backup_ms = now; // first backup one interval after becoming host
      return;
    }
    int const minutes = std::clamp(settings.value("collab/auto_backup_minutes", 30).toInt(), 1, 180);
    if (now - _last_auto_backup_ms < static_cast<qint64>(minutes) * 60 * 1000)
      return;
    _last_auto_backup_ms = now;

    World* world = _view->getWorld();
    if (settings.value("collab/auto_backup_save_first", false).toBool() && !world->mapIndex.unsavedTiles().empty())
      _view->save(save_mode::changed); // also goes to the server and everyone, like any save

    auto const files = scanMapFolder();
    if (files.isEmpty() || files == _last_auto_backup_files)
    {
      Log << "Live Session: automatic backup skipped, nothing changed on disk" << std::endl;
      return;
    }

    auto const result = Integrations::MapBackupManager::createBackup(world, nullptr, true);
    if (!result.success)
    {
      LogError << "Live Session: automatic backup failed: " << result.message.toStdString() << std::endl;
      emit notify(QString("Live Session: automatic backup failed - %1").arg(result.message));
      return;
    }
    _last_auto_backup_files = files;

    QFile marker(QString::fromStdWString((result.backup_path / Integrations::MapBackupManager::AutoBackupMarker).wstring()));
    if (marker.open(QIODevice::WriteOnly))
      marker.write("automatic backup while hosting a Live Session\n");
    marker.close();

    int const keep = std::clamp(settings.value("collab/auto_backup_keep", 50).toInt(), 1, 500);
    int const pruned = Integrations::MapBackupManager::pruneAutomaticBackups(world->basename, keep);
    Log << "Live Session: automatic backup " << result.backup_path.filename().string()
        << (pruned ? " (removed " + std::to_string(pruned) + " old automatic backups)" : std::string()) << std::endl;
    emit notify(QString("Live Session: automatic backup %1").arg(QString::fromStdWString(result.backup_path.filename().wstring())));
  }

  void CollabSession::sendLightsIfChanged(bool force)
  {
    if (!isJoined() || (_resyncing && !force))
      return;
    QByteArray const blob = PointLightCodec::encode(_view->getWorld()->pointLights());
    std::size_t const h = hashBytes(blob);
    if (h == _lights_hash && !force)
      return;
    _lights_hash = h;
    _pending_lights.reset(); // ours is newer than anything still waiting to be applied
    _own_lights_frame = sendEdit(MsgType::MapLights, blob);
  }

  void CollabSession::removeLingeringDeletedObjects()
  {
    if (_deleted_uids.empty())
      return;
    World* world = _view->getWorld();
    std::vector<unsigned> found;
    for (unsigned uid : _deleted_uids)
      if (world->getObjectInstance(uid) && !_pending_objects.count(uid))
        found.push_back(uid);
    if (found.empty())
      return;
    GlScope const gl_scope(_view);
    for (unsigned uid : found)
      ObjectStateCodec::remove(uid, world); // came back from disk when its tile loaded
    _view->invalidate();
  }

  // ---------------------------------------------------------------- saves and resync

  std::filesystem::path CollabSession::projectRoot() const
  {
    auto* project = Noggit::Project::CurrentProject::get();
    return project ? std::filesystem::path(project->ProjectPath) : std::filesystem::path();
  }

  std::filesystem::path CollabSession::mapFolder() const
  {
    std::filesystem::path p = projectRoot();
    if (p.empty())
      return p;
    p = childCaseInsensitive(p, "world");
    p = childCaseInsensitive(p, "maps");
    return childCaseInsensitive(p, _view->getWorld()->mapIndex.getBasename());
  }

  QString CollabSession::relativeToProject(std::filesystem::path const& p) const
  {
    std::error_code ec;
    auto rel = std::filesystem::relative(p, projectRoot(), ec);
    return QString::fromStdWString(rel.generic_wstring());
  }

  std::filesystem::path CollabSession::resolveProjectPath(QString const& relative) const
  {
    std::filesystem::path p = projectRoot();
    for (QString const& part : relative.split('/', Qt::SkipEmptyParts))
    {
      if (part == ".." || part == ".")
        return {}; // never write outside the project
      p = childCaseInsensitive(p, part.toStdString());
    }
    return p;
  }

  QHash<QString, QPair<qint64, qint64>> CollabSession::scanMapFolder() const
  {
    QHash<QString, QPair<qint64, qint64>> out;
    std::filesystem::path const folder = mapFolder();
    std::error_code ec;
    if (folder.empty() || !std::filesystem::is_directory(folder, ec))
      return out;

    // Only the map folder itself: map files never live in subfolders, and backups/ alone can hold
    // 100 000+ files (tens of GB) that must never be hashed, sent or written.
    QDirIterator it(QString::fromStdWString(folder.wstring()), QDir::Files);
    while (it.hasNext())
    {
      it.next();
      QFileInfo const info = it.fileInfo();
      if (info.fileName().endsWith(".noggit_tmp", Qt::CaseInsensitive))
        continue;
      QString const rel = relativeToProject(std::filesystem::path(info.absoluteFilePath().toStdWString()));
      if (!hasAllowedMapFileExtension(rel) || !isDirectMapFilePath(rel))
        continue; // only Blizzard map formats and .csv ever travel (CollabProtocol::isAllowedMapFile)
      out.insert(rel, qMakePair(info.size(), info.lastModified().toMSecsSinceEpoch()));
    }
    return out;
  }

  std::optional<std::pair<int, int>> CollabSession::tileOfFile(QString const& relative) const
  {
    static QRegularExpression const re(R"(([^/]+)_(\d+)_(\d+)(?:_(?:tex\d|obj\d|lod))?\.adt$)",
                                       QRegularExpression::CaseInsensitiveOption);
    auto const m = re.match(relative);
    if (!m.hasMatch())
      return std::nullopt;
    if (m.captured(1).compare(QString::fromStdString(_view->getWorld()->mapIndex.getBasename()), Qt::CaseInsensitive) != 0)
      return std::nullopt;
    return std::make_pair(m.captured(2).toInt(), m.captured(3).toInt());
  }

  void CollabSession::onLocalSaveFinished()
  {
    if (!isJoined())
      return;

    auto const now = scanMapFolder();
    SaveFilesInfo info;
    for (auto it = now.cbegin(); it != now.cend(); ++it)
    {
      auto const old = _baseline.constFind(it.key());
      if (old != _baseline.cend() && old.value() == it.value())
        continue;
      QFile f(QString::fromStdWString(resolveProjectPath(it.key()).wstring()));
      if (!f.open(QIODevice::ReadOnly))
        continue;
      QByteArray bytes = f.readAll();
      QString why;
      if (!isAllowedMapFile(it.key(), bytes, &why))
      {
        LogError << "Live Session: not sending " << it.key().toStdString() << ": " << why.toStdString() << std::endl;
        continue;
      }
      info.files.push_back(SaveFileEntry{ it.key(), std::move(bytes) });
    }
    _baseline = now;
    _deleted_uids.clear();

    if (info.files.isEmpty())
      return;
    for (QByteArray const& part : packSaveFiles(info))
      _client->send(MsgType::SaveFiles, part); // the server stores them, then forwards to the room
    emit notify(QString("Live Session: sent %1 saved file(s) to %2 peer(s)").arg(info.files.size()).arg(_remote.size()));
  }

  bool CollabSession::isMainWdt(QString const& relative)
  {
    return relative.endsWith(".wdt", Qt::CaseInsensitive)
        && !relative.contains("_lgt", Qt::CaseInsensitive)
        && !relative.contains("_occ", Qt::CaseInsensitive)
        && !relative.contains("_fogs", Qt::CaseInsensitive)
        && !relative.contains("_mpv", Qt::CaseInsensitive);
  }

  CollabSession::WriteResult CollabSession::writeIncomingFile(QString const& relative, QByteArray const& bytes,
                                                              QString* why)
  {
    // Same rule the server applies, checked again here so a modified server can't plant files.
    QString const map_prefix =
      QString("world/maps/%1/").arg(QString::fromStdString(_view->getWorld()->mapIndex.getBasename()));
    if (!relative.startsWith(map_prefix, Qt::CaseInsensitive))
    {
      *why = "outside this map's folder";
      return WriteResult::Refused;
    }
    if (!isAllowedMapFile(relative, bytes, why))
      return WriteResult::Refused;

    std::filesystem::path const root = projectRoot();
    std::filesystem::path const target = resolveProjectPath(relative);
    if (root.empty() || target.empty())
    {
      *why = "no project folder";
      return WriteResult::Refused;
    }
    // A folder link inside the project must not lead the write somewhere else.
    std::error_code ec;
    auto const canon_root = std::filesystem::weakly_canonical(root, ec);
    auto const canon_parent = std::filesystem::weakly_canonical(target.parent_path(), ec);
    auto const rel = std::filesystem::relative(canon_parent, canon_root, ec);
    if (ec || rel.empty() || *rel.begin() == "..")
    {
      *why = "resolves outside the project folder";
      return WriteResult::Refused;
    }

    QString const target_path = QString::fromStdWString(target.wstring());
    {
      QFile existing(target_path);
      if (existing.exists() && existing.size() == bytes.size() && existing.open(QIODevice::ReadOnly) && existing.readAll() == bytes)
        return WriteResult::Unchanged;
    }

    std::filesystem::create_directories(target.parent_path(), ec);
    QSaveFile out(target_path);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit())
    {
      *why = "could not write the file";
      return WriteResult::Failed;
    }
    return WriteResult::Written;
  }

  void CollabSession::receiveSaveFiles(Frame const& frame)
  {
    SaveFilesInfo info;
    if (!unpack(frame.payload, info))
      return;

    World* world = _view->getWorld();
    QString const author = _remote.value(frame.sender).info.display_name;
    std::set<std::pair<int, int>> tiles;
    bool wdt_changed = false;
    int written = 0;
    int refused = 0;

    for (auto const& f : info.files)
    {
      QString why;
      WriteResult const result = writeIncomingFile(f.relative_path, f.bytes, &why);
      if (result == WriteResult::Refused || result == WriteResult::Failed)
      {
        LogError << "Live Session: " << (result == WriteResult::Refused ? "refused " : "could not write ")
                 << f.relative_path.toStdString() << " from "
                 << (author.isEmpty() ? std::string("the server") : author.toStdString()) << ": "
                 << why.toStdString() << std::endl;
        refused += result == WriteResult::Refused;
        continue;
      }
      ++written;
      if (auto tile = tileOfFile(f.relative_path))
        tiles.insert(*tile);
      else if (isMainWdt(f.relative_path))
        wdt_changed = true;
    }

    if (refused)
      emit notify(QString("Live Session: refused %1 file(s) that are not allowed map files (see log)").arg(refused));

    if (info.resync)
    {
      // Our files were older than the session's: reload the affected tiles from disk, together
      // with every tile that was loaded at join (forced, see onJoined).
      reloadForResync(tiles);
      if (wdt_changed)
        emit notify("Live Session: the map's WDT differs from the session. Reopen the map to see new or removed tiles.");
    }
    else
    {
      for (auto const& t : tiles)
      {
        TileIndex const ti(static_cast<std::size_t>(t.first), static_cast<std::size_t>(t.second));
        if (MapTile* tile = world->mapIndex.getTile(ti); tile && world->mapIndex.tileLoaded(ti))
          tile->changed = false; // what is in memory is what was just written
      }
      _deleted_uids.clear();
      emit notify(QString("Live Session: %1 saved - wrote %2 file(s)").arg(author).arg(written));
    }

    // remember these files as current so our next save only sends what we changed
    for (auto const& f : info.files)
    {
      QFileInfo const fi(QString::fromStdWString(resolveProjectPath(f.relative_path).wstring()));
      if (fi.exists())
        _baseline.insert(f.relative_path, qMakePair(fi.size(), fi.lastModified().toMSecsSinceEpoch()));
    }
  }

  void CollabSession::reloadForResync(std::set<std::pair<int, int>> const& extra)
  {
    std::set<std::pair<int, int>> all = extra;
    all.insert(_resync_reload.begin(), _resync_reload.end());
    _resync_reload.clear();

    World* world = _view->getWorld();
    std::vector<TileIndex> reload;
    for (auto const& t : all)
    {
      TileIndex const ti(static_cast<std::size_t>(t.first), static_cast<std::size_t>(t.second));
      if (world->mapIndex.tileLoaded(ti))
        reload.push_back(ti);
    }
    if (reload.empty())
      return;
    NOGGIT_ACTION_MGR->purge(); // undo entries point at chunks that are about to be replaced
    GlScope const gl_scope(_view);
    for (auto const& ti : reload)
      world->reload_tile(ti);
  }

  void CollabSession::receivePushFiles(Frame const& frame)
  {
    if (frame.sender != 0)
      return; // only the server pushes files; an older server relaying an editor's frame is ignored
    PushFilesInfo info;
    if (!unpack(frame.payload, info))
      return;

    World* world = _view->getWorld();
    std::set<std::pair<int, int>> tiles;
    bool wdt_changed = false;
    int written = 0;
    int unchanged = 0;
    int refused = 0;

    for (auto const& f : info.files)
    {
      QString why;
      WriteResult result = WriteResult::Refused;
      if (fileSha1(f.bytes) != f.sha1)
        why = "damaged in transfer (SHA-1 does not match)";
      else
        result = writeIncomingFile(f.relative_path, f.bytes, &why);

      switch (result)
      {
      case WriteResult::Refused:
      case WriteResult::Failed:
        LogError << "Live Session: " << (result == WriteResult::Refused ? "refused " : "could not write ")
                 << f.relative_path.toStdString() << " sent by " << info.origin.toStdString() << ": "
                 << why.toStdString() << std::endl;
        ++refused;
        continue;
      case WriteResult::Unchanged:
        ++unchanged;
        break;
      case WriteResult::Written:
        ++written;
        if (auto tile = tileOfFile(f.relative_path))
          tiles.insert(*tile);
        else if (isMainWdt(f.relative_path))
          wdt_changed = true;
        break;
      }

      QFileInfo const fi(QString::fromStdWString(resolveProjectPath(f.relative_path).wstring()));
      if (fi.exists())
        _baseline.insert(f.relative_path, qMakePair(fi.size(), fi.lastModified().toMSecsSinceEpoch()));
    }

    // Reload loaded tiles whose files changed. Tiles with unsaved local edits keep them unless the
    // server's copy replaces them (it dropped its own unsaved edits of those tiles).
    std::vector<TileIndex> reload;
    QStringList kept;
    for (auto const& t : tiles)
    {
      TileIndex const ti(static_cast<std::size_t>(t.first), static_cast<std::size_t>(t.second));
      if (!world->mapIndex.tileLoaded(ti))
        continue;
      MapTile* tile = world->mapIndex.getTile(ti);
      if (!tile || !tile->finishedLoading())
        continue;
      if (tile->changed.load() && !info.replace_unsaved)
      {
        kept << QString("%1_%2").arg(t.first).arg(t.second);
        continue;
      }
      reload.push_back(ti);
    }
    if (!reload.empty())
    {
      NOGGIT_ACTION_MGR->purge(); // undo entries point at chunks that are about to be replaced
      GlScope const gl_scope(_view);
      for (auto const& ti : reload)
        world->reload_tile(ti);
    }

    QString text = QString("Live Session: %1 sent %2 file(s)").arg(info.origin).arg(info.files.size());
    if (info.part_count > 1)
      text += QString(" (part %1 of %2)").arg(info.part + 1).arg(info.part_count);
    text += QString(": wrote %1").arg(written);
    if (unchanged)
      text += QString(", %1 already up to date").arg(unchanged);
    if (refused)
      text += QString(", refused %1 (see log)").arg(refused);
    if (!reload.empty())
      text += QString(", reloaded %1 tile(s)").arg(reload.size());
    if (!kept.isEmpty())
      text += QString(". Kept your unsaved edits on %1; saving them overwrites the server's copy").arg(kept.join(", "));
    emit notify(text);
    if (wdt_changed)
      emit notify("Live Session: the map's WDT changed. Reopen the map to see new or removed tiles.");
  }

  void CollabSession::requestServerFiles(QStringList const& paths)
  {
    if (!isJoined())
      return;
    FileRequestInfo req;
    req.paths = paths;
    // tell the server what we have, so it only sends what differs
    QStringList have = paths;
    if (have.isEmpty())
    {
      auto const local = scanMapFolder();
      for (auto it = local.cbegin(); it != local.cend(); ++it)
        have << it.key();
    }
    QString const map_prefix =
      QString("world/maps/%1/").arg(QString::fromStdString(_view->getWorld()->mapIndex.getBasename()));
    for (QString path : have)
    {
      if (!path.startsWith("world/", Qt::CaseInsensitive))
        path = map_prefix + path;
      if (!isDirectMapFilePath(path))
        continue;
      QFileInfo const fi(QString::fromStdWString(resolveProjectPath(path).wstring()));
      if (!fi.isFile())
        continue;
      qint64 const size = fi.size();
      qint64 const mtime = fi.lastModified().toMSecsSinceEpoch();
      auto cached = _hash_cache.constFind(path);
      if (cached != _hash_cache.cend() && cached->size == size && cached->mtime == mtime)
      {
        req.have.push_back(FileHashEntry{ path, cached->sha1 });
        continue;
      }
      QFile f(fi.absoluteFilePath());
      if (!f.open(QIODevice::ReadOnly))
        continue;
      QByteArray const sha1 = fileSha1(f.readAll());
      _hash_cache.insert(path, HashCacheEntry{ size, mtime, sha1 });
      req.have.push_back(FileHashEntry{ path, sha1 });
    }
    _client->send(MsgType::FileRequest, pack(req));
    setStatus("Asked the server for its copy of the map files...");
  }

  void CollabSession::sendServerFilesTo(quint32 peer_id, QStringList const& paths)
  {
    if (!isJoined() || !isHost() || peer_id == 0)
      return;
    FileRequestInfo req;
    req.paths = paths;
    req.to_peer = peer_id;
    _client->send(MsgType::FileRequest, pack(req));
  }

  // ---------------------------------------------------------------- presence

  void CollabSession::updateMinimapMarkers()
  {
    auto* minimap = _view->getMinimapWidget();
    if (!minimap)
      return;
    std::vector<Ui::minimap_widget::peer_marker> markers;
    for (auto const& peer : _remote)
    {
      if (!peer.has_presence)
        continue;
      Ui::minimap_widget::peer_marker m;
      m.x = peer.presence.camera[0];
      m.z = peer.presence.camera[2];
      m.color = QColor::fromRgba(peer.info.color);
      m.name = peer.info.display_name;
      markers.push_back(m);
    }
    minimap->set_peer_markers(std::move(markers));
  }
}
