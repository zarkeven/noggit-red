// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// Live Session client: one TCP connection to a noggit-server.
// Lives on the GUI thread; every received frame is emitted through frameReceived().

#pragma once

#include <noggit/collab/CollabProtocol.hpp>

#include <QHash>
#include <QObject>
#include <QString>

class QTcpSocket;
class QTimer;

namespace Noggit::Collab
{
  class CollabClient : public QObject
  {
    Q_OBJECT
  public:
    explicit CollabClient(QObject* parent = nullptr);
    ~CollabClient() override;

    void connectToHub(QString const& host, quint16 port, HelloInfo const& hello);
    void disconnectFromHub();

    bool isJoined() const { return _joined; }
    quint32 myId() const { return _my_id; }
    quint32 myColor() const { return _my_color; }
    WelcomeInfo const& welcome() const { return _welcome; }
    QHash<quint32, PeerInfo> const& peers() const { return _peers; }
    qint64 pingMs() const { return _ping_ms; }
    //! The last disconnect came with a Reject from the server (wrong password, kicked, banned,
    //! name taken...), as opposed to a network drop.
    bool wasRejected() const { return _rejected; }
    //! Negotiated wire version (0 when not joined).
    quint32 wireVersion() const { return _joined ? _welcome.wire_version : 0; }

    //! target 0 = everyone else.
    void send(MsgType type, QByteArray const& payload, quint32 target = 0);

  signals:
    void joined();
    void disconnected(QString reason);
    void peerJoined(PeerInfo info);
    void peerLeft(quint32 id, QString name);
    void uidBlockGranted(quint32 first, quint32 count);
    void frameReceived(Frame frame);

  private:
    void onReadyRead();
    void onSocketDisconnected();
    void handleFrame(Frame& frame);

    QTcpSocket* _socket = nullptr;
    QTimer* _ping_timer = nullptr;
    FrameReader _reader;
    HelloInfo _hello;
    bool _joined = false;
    quint32 _my_id = 0;
    quint32 _my_color = 0xffffffff;
    WelcomeInfo _welcome;
    QHash<quint32, PeerInfo> _peers;
    QString _reject_reason;
    bool _rejected = false;
    qint64 _ping_ms = -1;
    qint64 _last_rx_ms = 0;
    qint64 _last_ping_tick_ms = 0;
  };
}
