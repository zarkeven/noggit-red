// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// Live Session join / host dialogs and the peer panel.

#pragma once

#include <QString>
#include <QWidget>

#include <optional>

class MapView;
class QLabel;
class QListWidget;
class QPushButton;
class QTimer;

namespace Noggit::Collab
{
  class CollabSession;

  struct ConnectParams
  {
    QString address;
    quint16 port = 0;
    QString password;
    QString display_name;
    QString host_key; // join only, optional: kick / ban rights on servers started with --host-key
  };

  std::optional<ConnectParams> askJoinParams(QWidget* parent);
  //! Peer to peer: port/password/name for a server window started on this PC.
  std::optional<ConnectParams> askHostParams(QWidget* parent);

  class LiveSessionPanel : public QWidget
  {
    Q_OBJECT
  public:
    LiveSessionPanel(CollabSession* session, MapView* view, QWidget* parent = nullptr);

    void refresh();

  private:
    CollabSession* _session;
    MapView* _view;
    QLabel* _status;
    QListWidget* _peers;
    QPushButton* _go_to;
    QPushButton* _push;
    QPushButton* _get_files;
    QPushButton* _leave_button;
    QPushButton* _kick;
    QPushButton* _ban;
    QPushButton* _bans;
    QPushButton* _send_files;
    QWidget* _host_row;

    // Enables/labels the buttons for the current selection. Never touches the list,
    // so it is safe to call from QListWidget::currentItemChanged.
    void updateSelectionControls();
    void moderate(bool ban);
    void showBans();
    QTimer* _refresh_timer;
  };
}
