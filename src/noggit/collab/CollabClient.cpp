// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/collab/CollabClient.hpp>

#include <QDateTime>
#include <QTcpSocket>
#include <QTimer>

namespace Noggit::Collab
{
  CollabClient::CollabClient(QObject* parent)
    : QObject(parent)
  {
  }

  CollabClient::~CollabClient()
  {
    if (_socket)
    {
      _socket->disconnect(this);
      _socket->abort();
    }
  }

  void CollabClient::connectToHub(QString const& host, quint16 port, HelloInfo const& hello)
  {
    disconnectFromHub();

    _hello = hello;
    _reader = FrameReader{};
    _reject_reason.clear();
    _rejected = false;
    _socket = new QTcpSocket(this);
    _socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);

    connect(_socket, &QTcpSocket::connected, this, [this]
    {
      Frame f;
      f.type = MsgType::Hello;
      f.payload = pack(_hello);
      _socket->write(encodeFrame(f));
    });
    connect(_socket, &QTcpSocket::readyRead, this, &CollabClient::onReadyRead);
    connect(_socket, &QTcpSocket::disconnected, this, &CollabClient::onSocketDisconnected);
    connect(_socket, &QAbstractSocket::errorOccurred, this, [this](QAbstractSocket::SocketError)
    {
      if (_reject_reason.isEmpty() && _socket)
        _reject_reason = _socket->errorString();
      if (_socket && _socket->state() == QAbstractSocket::UnconnectedState)
        onSocketDisconnected();
    });

    _ping_timer = new QTimer(this);
    _ping_timer->setInterval(2000);
    connect(_ping_timer, &QTimer::timeout, this, [this]
    {
      if (!_joined || !_socket)
        return;
      // The server answers every ping; total silence means the connection is dead even if
      // TCP has not noticed yet (Wi-Fi drop, sleep, VPN reconnect).
      constexpr qint64 SilentServerMs = 30000;
      qint64 const now = QDateTime::currentMSecsSinceEpoch();
      // Silence only counts while this editor was free to read: a join resync (tile reloads,
      // thousands of edits) or a big save can block the GUI thread for longer than the limit, and
      // this timer then fires before the readyRead that is already waiting.
      bool const we_were_blocked = _last_ping_tick_ms && now - _last_ping_tick_ms > 10000;
      _last_ping_tick_ms = now;
      if (we_were_blocked || _socket->bytesAvailable() > 0)
        _last_rx_ms = now;
      if (now - _last_rx_ms > SilentServerMs)
      {
        _reject_reason = "No answer from the server for 30 s";
        _socket->abort();
        if (_socket)
          onSocketDisconnected();
        return;
      }
      send(MsgType::Ping, pack(now), 0xffffffffu);
    });

    _socket->connectToHost(host, port);
  }

  void CollabClient::disconnectFromHub()
  {
    if (_ping_timer)
    {
      _ping_timer->stop();
      _ping_timer->deleteLater();
      _ping_timer = nullptr;
    }
    if (_socket)
    {
      QTcpSocket* s = _socket;
      _socket = nullptr;
      s->disconnect(this);
      s->abort();
      s->deleteLater();
    }
    bool const was_joined = _joined;
    _joined = false;
    _peers.clear();
    _my_id = 0;
    _welcome = WelcomeInfo{};
    if (was_joined)
      emit disconnected("Left the session");
  }

  void CollabClient::send(MsgType type, QByteArray const& payload, quint32 target)
  {
    if (!_socket || !_joined)
      return;
    Frame f;
    f.type = type;
    f.target = target;
    f.payload = payload;
    _socket->write(encodeFrame(f));
  }

  void CollabClient::onReadyRead()
  {
    if (!_socket)
      return;
    _last_rx_ms = QDateTime::currentMSecsSinceEpoch();
    _reader.append(_socket->readAll());
    Frame frame;
    while (_socket && _reader.next(frame))
      handleFrame(frame);
    if (_socket && _reader.failed())
    {
      _reject_reason = "Malformed data from the hub";
      _socket->abort();
    }
  }

  void CollabClient::onSocketDisconnected()
  {
    if (!_socket)
      return;
    QString reason = _reject_reason.isEmpty() ? QString("Connection closed") : _reject_reason;
    QTcpSocket* s = _socket;
    _socket = nullptr;
    s->disconnect(this);
    s->deleteLater();
    if (_ping_timer)
    {
      _ping_timer->stop();
      _ping_timer->deleteLater();
      _ping_timer = nullptr;
    }
    _joined = false;
    _peers.clear();
    emit disconnected(reason);
  }

  void CollabClient::handleFrame(Frame& frame)
  {
    switch (frame.type)
    {
    case MsgType::Welcome:
    {
      WelcomeInfo w;
      if (!unpack(frame.payload, w))
        return;
      _my_id = w.your_id;
      _my_color = w.your_color;
      _welcome = w;
      _last_rx_ms = QDateTime::currentMSecsSinceEpoch();
      _last_ping_tick_ms = 0;
      _peers.clear();
      for (auto const& p : w.peers)
        _peers.insert(p.id, p);
      _joined = true;
      _ping_timer->start();
      emit joined();
      return;
    }
    case MsgType::Reject:
    {
      unpack(frame.payload, _reject_reason);
      _rejected = true;
      return; // the hub closes the connection next
    }
    case MsgType::PeerJoined:
    {
      PeerInfo p;
      if (unpack(frame.payload, p))
      {
        _peers.insert(p.id, p);
        emit peerJoined(p);
      }
      return;
    }
    case MsgType::PeerLeft:
    {
      quint32 id = 0;
      if (unpack(frame.payload, id))
      {
        QString const name = _peers.value(id).display_name;
        _peers.remove(id);
        emit peerLeft(id, name);
      }
      return;
    }
    case MsgType::UidBlockGrant:
    {
      QDataStream s(frame.payload);
      configureStream(s);
      quint32 first = 0, count = 0;
      s >> first >> count;
      if (s.status() == QDataStream::Ok)
        emit uidBlockGranted(first, count);
      return;
    }
    case MsgType::Pong:
    {
      qint64 sent = 0;
      if (unpack(frame.payload, sent))
        _ping_ms = QDateTime::currentMSecsSinceEpoch() - sent;
      return;
    }
    case MsgType::Ping:
      return;
    default:
      emit frameReceived(frame);
      return;
    }
  }
}
