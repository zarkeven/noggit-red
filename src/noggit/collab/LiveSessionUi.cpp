// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/collab/LiveSessionUi.hpp>

#include <noggit/collab/CollabProtocol.hpp>
#include <noggit/collab/CollabSession.hpp>

#include <noggit/MapView.h>

#include <QDateTime>
#include <QDialog>
#include <QInputDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSettings>
#include <QCheckBox>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

#include <cstring>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dpapi.h>
#pragma comment(lib, "crypt32.lib")
#endif

namespace Noggit::Collab
{
  namespace
  {
    // Saved credentials live in Noggit's settings (Windows: the registry, HKEY_CURRENT_USER\
    // Software\Noggit\Noggit\collab). Passwords and keys are encrypted with DPAPI for the current
    // Windows user, so the registry (or an export of it) never holds them in plain text and
    // another account can't read them. Other platforms don't store them at all.
    constexpr char const* SecretEntropy = "noggit-live-session-v1";

    QByteArray protectSecret(QString const& secret)
    {
#ifdef _WIN32
      if (secret.isEmpty())
        return {};
      QByteArray const plain = secret.toUtf8();
      DATA_BLOB in { static_cast<DWORD>(plain.size()), reinterpret_cast<BYTE*>(const_cast<char*>(plain.constData())) };
      DATA_BLOB entropy { static_cast<DWORD>(std::strlen(SecretEntropy)),
                          reinterpret_cast<BYTE*>(const_cast<char*>(SecretEntropy)) };
      DATA_BLOB out {};
      if (!CryptProtectData(&in, L"Noggit Live Session", &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out))
        return {};
      QByteArray const result(reinterpret_cast<char const*>(out.pbData), static_cast<int>(out.cbData));
      LocalFree(out.pbData);
      return result;
#else
      Q_UNUSED(secret);
      return {};
#endif
    }

    QString unprotectSecret(QByteArray const& blob)
    {
#ifdef _WIN32
      if (blob.isEmpty())
        return {};
      DATA_BLOB in { static_cast<DWORD>(blob.size()), reinterpret_cast<BYTE*>(const_cast<char*>(blob.constData())) };
      DATA_BLOB entropy { static_cast<DWORD>(std::strlen(SecretEntropy)),
                          reinterpret_cast<BYTE*>(const_cast<char*>(SecretEntropy)) };
      DATA_BLOB out {};
      if (!CryptUnprotectData(&in, nullptr, &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out))
        return {};
      QString const result = QString::fromUtf8(reinterpret_cast<char const*>(out.pbData), static_cast<int>(out.cbData));
      SecureZeroMemory(out.pbData, out.cbData);
      LocalFree(out.pbData);
      return result;
#else
      Q_UNUSED(blob);
      return {};
#endif
    }

    QString loadSecret(QSettings& settings, QString const& key)
    {
      return unprotectSecret(settings.value(key).toByteArray());
    }

    void storeSecret(QSettings& settings, QString const& key, QString const& secret)
    {
      QByteArray const blob = protectSecret(secret);
      if (blob.isEmpty())
        settings.remove(key);
      else
        settings.setValue(key, blob);
    }

    std::optional<ConnectParams> askParams(QWidget* parent, bool host)
    {
      QSettings settings;
      QDialog dialog(parent);
      dialog.setWindowTitle(host ? "Host Live Session (peer to peer)" : "Join Live Session server");

      QString const password_key = host ? "collab/saved_host_password" : "collab/saved_join_password";
      QString const host_key_key = "collab/saved_host_key";
      bool const remember_default = settings.value("collab/remember_password", true).toBool();

      auto* form = new QFormLayout;
      auto* address = new QLineEdit(settings.value("collab/last_address", "").toString());
      address->setPlaceholderText("server name or IP, e.g. maps.example.com or 192.168.1.20");
      auto* port = new QSpinBox;
      port->setRange(1, 65535);
      port->setValue(settings.value("collab/port", DefaultPort).toInt());
      auto* password = new QLineEdit(remember_default ? loadSecret(settings, password_key) : QString());
      password->setEchoMode(QLineEdit::Password);
      auto* name = new QLineEdit(settings.value("collab/display_name", CollabSession::defaultDisplayName()).toString());

      if (!host)
        form->addRow("Server address", address);
      form->addRow("Port", port);
      form->addRow(host ? "Session password" : "Server password", password);
      form->addRow("Your name", name);
      auto* host_key = new QLineEdit(remember_default && !host ? loadSecret(settings, host_key_key) : QString());
      host_key->setEchoMode(QLineEdit::Password);
      host_key->setPlaceholderText("optional - only for server operators");
      host_key->setToolTip("Your operator passkey (from the server's Setup Server.bat), or the --host-key the "
                           "server was started with. Gives you Kick, Ban and force check-in.");
      if (!host)
        form->addRow("Host key / passkey", host_key);
      auto* remember = new QCheckBox(host ? "Remember password" : "Remember password and host key");
      remember->setChecked(remember_default);
      remember->setToolTip("Saved in the registry for your Windows user only, encrypted (DPAPI). "
                           "Untick and join to forget them.");
#ifdef _WIN32
      form->addRow("", remember);
#else
      remember->setChecked(false);
      remember->hide();
#endif

      QString hint_text;
      if (host)
      {
        QStringList const addresses = CollabSession::lanAddresses();
        hint_text = QString(
          "Starts noggit-server on this PC in its own command prompt window and joins it with "
          "this map. Others choose Join server... with one of these addresses and this port:\n"
          "  %1\n"
          "Over the internet, forward this TCP port on your router to this PC, or use a VPN such "
          "as Tailscale or ZeroTier. The session lasts while the server window is open; close it "
          "to end the session for everyone.")
          .arg(addresses.isEmpty() ? QString("(no network address found)") : addresses.join(", "));
      }
      else
      {
        hint_text = "Open the map you want to edit first. The server keeps its own copy of every map "
                    "edited through it; if it has none yet, you can upload yours. Servers are either "
                    "noggit-server on a VPS or another editor's Host session (see docs/live_session.md).";
      }
      auto* hint = new QLabel(hint_text);
      hint->setWordWrap(true);
      hint->setTextInteractionFlags(Qt::TextSelectableByMouse);

      auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
      buttons->button(QDialogButtonBox::Ok)->setText(host ? "Start server and join" : "Join");
      QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
      QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

      auto* layout = new QVBoxLayout(&dialog);
      layout->addLayout(form);
      layout->addWidget(hint);
      layout->addWidget(buttons);

      if (dialog.exec() != QDialog::Accepted)
        return std::nullopt;

      ConnectParams p;
      p.address = address->text().trimmed();
      p.port = static_cast<quint16>(port->value());
      p.password = password->text();
      p.display_name = name->text().trimmed();
      p.host_key = host ? QString() : host_key->text();
      if (p.display_name.isEmpty())
        p.display_name = CollabSession::defaultDisplayName();

      if (host)
      {
        p.address = "127.0.0.1";
      }
      else
      {
        if (p.address.isEmpty())
          return std::nullopt;
        settings.setValue("collab/last_address", p.address);
      }
      settings.setValue("collab/port", p.port);
      settings.setValue("collab/display_name", p.display_name);
      settings.setValue("collab/remember_password", remember->isChecked());
      if (remember->isChecked())
      {
        storeSecret(settings, password_key, p.password);
        if (!host)
          storeSecret(settings, host_key_key, p.host_key);
      }
      else
      {
        settings.remove("collab/saved_host_password");
        settings.remove("collab/saved_join_password");
        settings.remove(host_key_key);
      }
      return p;
    }

    QIcon swatch(quint32 argb)
    {
      QPixmap pm(12, 12);
      pm.fill(Qt::transparent);
      QPainter painter(&pm);
      painter.setRenderHint(QPainter::Antialiasing);
      painter.setBrush(QColor::fromRgba(argb));
      painter.setPen(Qt::black);
      painter.drawEllipse(1, 1, 10, 10);
      return QIcon(pm);
    }
  }

  std::optional<ConnectParams> askJoinParams(QWidget* parent)
  {
    return askParams(parent, false);
  }

  std::optional<ConnectParams> askHostParams(QWidget* parent)
  {
    return askParams(parent, true);
  }

  LiveSessionPanel::LiveSessionPanel(CollabSession* session, MapView* view, QWidget* parent)
    : QWidget(parent, Qt::Tool)
    , _session(session)
    , _view(view)
  {
    setWindowTitle("Live Session");
    setMinimumWidth(320);

    _status = new QLabel;
    _status->setWordWrap(true);
    _peers = new QListWidget;
    _go_to = new QPushButton("Go to peer");
    _push = new QPushButton("Send my unsaved tiles");
    _push->setToolTip("Send every unsaved tile you may edit to everyone. Use it after edits that "
                      "have no undo entry (imports, scripts) so others see them.");
    _get_files = new QPushButton("Get server's files");
    _get_files->setToolTip("Download the server's copy of every map file that differs from yours. Loaded "
                           "tiles without unsaved edits are reloaded; tiles you have unsaved edits on keep them.");
    _leave_button = new QPushButton("Leave");

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(_go_to);
    buttons->addWidget(_push);
    buttons->addWidget(_get_files);
    buttons->addWidget(_leave_button);

    // host-only row
    _kick = new QPushButton("Kick");
    _kick->setToolTip("Disconnect the selected editor. They can join again.");
    _ban = new QPushButton("Ban");
    _ban->setToolTip("Disconnect the selected editor and refuse their address and GitHub user from now on.");
    _bans = new QPushButton("Bans...");
    _bans->setToolTip("See and lift bans on this server.");
    _send_files = new QPushButton("Send server files");
    _send_files->setToolTip("Have the server send its copy of every map file to the selected editor, "
                            "or to everyone else when nobody is selected.");
    _host_row = new QWidget;
    auto* host_buttons = new QHBoxLayout(_host_row);
    host_buttons->setContentsMargins(0, 0, 0, 0);
    host_buttons->addWidget(new QLabel("Host:"));
    host_buttons->addWidget(_kick);
    host_buttons->addWidget(_ban);
    host_buttons->addWidget(_bans);
    host_buttons->addWidget(_send_files);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(_status);
    layout->addWidget(_peers, 1);
    layout->addLayout(buttons);
    layout->addWidget(_host_row);

    auto go_to = [this]
    {
      auto* item = _peers->currentItem();
      if (!item)
        return;
      quint32 const id = item->data(Qt::UserRole).toUInt();
      auto const& peers = _session->remotePeers();
      auto it = peers.constFind(id);
      if (it == peers.cend() || !it->has_presence)
        return;
      _view->_camera.position = glm::vec3(it->presence.camera[0], it->presence.camera[1], it->presence.camera[2]);
      _view->invalidate();
    };
    connect(_go_to, &QPushButton::clicked, this, go_to);
    connect(_peers, &QListWidget::itemDoubleClicked, this, go_to);
    connect(_push, &QPushButton::clicked, this, [this] { _session->pushUnsavedTiles(); });
    connect(_get_files, &QPushButton::clicked, this, [this] { _session->requestServerFiles(); });
    connect(_send_files, &QPushButton::clicked, this, [this]
    {
      auto* item = _peers->currentItem();
      quint32 const id = item ? item->data(Qt::UserRole).toUInt() : 0;
      _session->sendServerFilesTo(id ? id : PushToEveryone);
    });
    connect(_leave_button, &QPushButton::clicked, this, [this] { _session->leave(); });
    connect(_kick, &QPushButton::clicked, this, [this] { moderate(false); });
    connect(_ban, &QPushButton::clicked, this, [this] { moderate(true); });
    connect(_bans, &QPushButton::clicked, this, &LiveSessionPanel::showBans);
    // Only update the buttons here: refresh() rebuilds the list, which itself changes the
    // current item, so wiring this to refresh() recursed until the stack overflowed.
    connect(_peers, &QListWidget::currentItemChanged, this, &LiveSessionPanel::updateSelectionControls);

    connect(_session, &CollabSession::peersChanged, this, &LiveSessionPanel::refresh);
    connect(_session, &CollabSession::statusChanged, this, &LiveSessionPanel::refresh);

    _refresh_timer = new QTimer(this);
    _refresh_timer->setInterval(1000);
    connect(_refresh_timer, &QTimer::timeout, this, &LiveSessionPanel::refresh);
    _refresh_timer->start();

    refresh();
  }

  void LiveSessionPanel::refresh()
  {
    if (!isVisible())
      return;

    QString status = _session->statusText();
    if (_session->isJoined())
    {
      status += "\n" + _session->serverText();
      if (_session->pingMs() >= 0)
        status += QString(", ping %1 ms").arg(_session->pingMs());
      if (_session->startedLocalServer())
        status += QString("\nYou are hosting: others join %1 on port %2. Close the server window to end the session.")
                    .arg(CollabSession::lanAddresses().join(" / ")).arg(_session->hostedPort());
    }
    _status->setText(status);

    quint32 const selected = _peers->currentItem() ? _peers->currentItem()->data(Qt::UserRole).toUInt() : 0;
    int const scroll = _peers->verticalScrollBar() ? _peers->verticalScrollBar()->value() : 0;
    {
    // clear() and setCurrentItem() emit currentItemChanged (clear() with items that are
    // being deleted); keep those out of the handlers while the list is rebuilt.
    QSignalBlocker const block_list(_peers);
    QSignalBlocker const block_selection(_peers->selectionModel());
    _peers->clear();
    if (_session->isJoined())
    {
      auto* me = new QListWidgetItem(swatch(_session->myColor()), _session->isHost() ? "You (host)" : "You");
      me->setFlags(me->flags() & ~Qt::ItemIsSelectable);
      _peers->addItem(me);
    }
    for (auto const& peer : _session->remotePeers())
    {
      QString text = peer.info.display_name;
      if (!peer.info.github_user.isEmpty() && peer.info.github_user != peer.info.display_name)
        text += QString(" (@%1)").arg(peer.info.github_user);
      if (peer.info.build_number)
        text += QString(" [build %1]").arg(peer.info.build_number);
      if (peer.info.is_host)
        text += " (host)";
      if (peer.has_presence)
      {
        text += QString(" - ADT %1_%2").arg(peer.presence.tile_x).arg(peer.presence.tile_z);
        if (!peer.presence.tool.isEmpty())
          text += QString(", %1").arg(peer.presence.tool);
      }
      auto* item = new QListWidgetItem(swatch(peer.info.color), text);
      item->setData(Qt::UserRole, peer.info.id);
      _peers->addItem(item);
      if (selected && peer.info.id == selected)
        _peers->setCurrentItem(item);
    }
    }
    if (_peers->verticalScrollBar())
      _peers->verticalScrollBar()->setValue(scroll);
    // Signals were blocked during the rebuild, so the view may not have repainted the selection.
    _peers->viewport()->update();

    updateSelectionControls();
  }

  void LiveSessionPanel::updateSelectionControls()
  {
    bool const joined = _session->isJoined();
    _go_to->setEnabled(joined);
    _push->setEnabled(joined);
    _get_files->setEnabled(joined);
    _leave_button->setEnabled(joined || _session->isConnecting());

    bool const host = _session->isHost();
    _host_row->setVisible(host);
    bool can_moderate = false;
    if (auto* item = _peers->currentItem(); host && item)
    {
      auto it = _session->remotePeers().constFind(item->data(Qt::UserRole).toUInt());
      can_moderate = it != _session->remotePeers().cend() && !it->info.is_host;
    }
    _kick->setEnabled(can_moderate);
    _ban->setEnabled(can_moderate);
    _send_files->setText(_peers->currentItem() && _peers->currentItem()->data(Qt::UserRole).toUInt()
                           ? "Send server files to them" : "Send server files to all");
  }

  void LiveSessionPanel::moderate(bool ban)
  {
    auto* item = _peers->currentItem();
    if (!item || !_session->isHost())
      return;
    quint32 const id = item->data(Qt::UserRole).toUInt();
    auto it = _session->remotePeers().constFind(id);
    if (it == _session->remotePeers().cend())
      return;
    QString const name = it->info.display_name;

    bool ok = false;
    QString const reason = QInputDialog::getText(
      this, ban ? "Ban from server" : "Kick from session",
      ban ? QString("Ban %1? Their address and GitHub user can't join this server again until you lift the ban.\n\nReason (shown to them, optional):").arg(name)
          : QString("Kick %1? They can join again.\n\nReason (shown to them, optional):").arg(name),
      QLineEdit::Normal, {}, &ok);
    if (!ok)
      return;
    if (ban)
      _session->banPeer(id, reason.trimmed());
    else
      _session->kickPeer(id, reason.trimmed());
  }

  void LiveSessionPanel::showBans()
  {
    if (!_session->isHost())
      return;

    auto* dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle("Bans on this server");
    dialog->setMinimumWidth(420);
    auto* list = new QListWidget;
    auto* unban = new QPushButton("Lift ban");
    auto* close = new QPushButton("Close");
    auto* row = new QHBoxLayout;
    row->addStretch(1);
    row->addWidget(unban);
    row->addWidget(close);
    auto* layout = new QVBoxLayout(dialog);
    layout->addWidget(new QLabel("Banned editors can't join this server until the ban is lifted."));
    layout->addWidget(list, 1);
    layout->addLayout(row);

    connect(_session, &CollabSession::banListReceived, dialog, [list](BanListInfo info)
    {
      list->clear();
      for (auto const& b : info.bans)
      {
        QString text = b.display_name.isEmpty() ? QString("(unnamed)") : b.display_name;
        if (!b.github_user.isEmpty())
          text += QString(" (@%1)").arg(b.github_user);
        if (!b.ip.isEmpty())
          text += QString(" - %1").arg(b.ip);
        text += QString(" - by %1, %2").arg(b.banned_by, QDateTime::fromMSecsSinceEpoch(b.when_ms).toString("yyyy-MM-dd hh:mm"));
        if (!b.reason.isEmpty())
          text += QString(": %1").arg(b.reason);
        auto* item = new QListWidgetItem(text);
        item->setData(Qt::UserRole, b.id);
        list->addItem(item);
      }
      if (info.bans.isEmpty())
        list->addItem(new QListWidgetItem("No bans."));
    });
    connect(unban, &QPushButton::clicked, dialog, [this, list]
    {
      if (auto* item = list->currentItem(); item && !item->data(Qt::UserRole).toString().isEmpty())
        _session->unban(item->data(Qt::UserRole).toString());
    });
    connect(close, &QPushButton::clicked, dialog, &QDialog::close);

    dialog->show();
    _session->requestBanList();
  }
}
