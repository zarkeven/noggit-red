// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/ui/MapBackupWindow.hpp>

#include <noggit/MapView.h>
#include <noggit/World.h>
#include <noggit/integrations/MapBackupManager.hpp>
#include <noggit/ui/windows/noggitWindow/NoggitWindow.hpp>

#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QVBoxLayout>

#include <QDir>
#include <QFile>
#include <QPixmap>
#include <QResizeEvent>
#include <QShowEvent>

#include <filesystem>

namespace Noggit::Ui
{
  MapBackupWindow::MapBackupWindow(MapView* map_view, QWidget* parent)
    : QWidget(parent, Qt::Window)
    , _map_view(map_view)
  {
    setWindowTitle(tr("Revert to Backup"));
    resize(960, 640);

    auto* root = new QHBoxLayout(this);

    auto* left = new QVBoxLayout();
    root->addLayout(left, 0);

    left->addWidget(new QLabel(tr("Backup List"), this));
    _list = new QListWidget(this);
    _list->setMinimumWidth(260);
    left->addWidget(_list, 1);

    _revert_btn = new QPushButton(tr("Revert to Backup"), this);
    auto* cancel_btn = new QPushButton(tr("Cancel"), this);
    left->addWidget(_revert_btn);
    left->addWidget(cancel_btn);

    auto* right = new QVBoxLayout();
    root->addLayout(right, 1);

    right->addWidget(new QLabel(tr("Minimap"), this));

    _minimap_label = new QLabel(this);
    _minimap_label->setAlignment(Qt::AlignCenter);
    _minimap_label->setMinimumSize(512, 512);
    _minimap_label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    _minimap_label->setWordWrap(true);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(_minimap_label);
    right->addWidget(scroll, 1);

    connect(_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem*, QListWidgetItem*) {
      updatePreview();
    });

    connect(_revert_btn, &QPushButton::clicked, this, &MapBackupWindow::revertSelected);
    connect(cancel_btn, &QPushButton::clicked, this, &QWidget::close);

    refreshList();
  }

  void MapBackupWindow::showEvent(QShowEvent* event)
  {
    QWidget::showEvent(event);
    refreshList();
  }

  void MapBackupWindow::resizeEvent(QResizeEvent* event)
  {
    QWidget::resizeEvent(event);
    applyPreviewScale();
  }

  void MapBackupWindow::refreshList()
  {
    _list->clear();
    _preview_image = QImage();
    _minimap_label->setPixmap(QPixmap());

    if (!_map_view || !_map_view->_world)
    {
      _minimap_label->setText(tr("No map loaded."));
      _revert_btn->setEnabled(false);
      return;
    }

    auto const backups = Noggit::Integrations::MapBackupManager::listBackups(_map_view->_world->basename);
    for (auto const& backup : backups)
    {
      auto* item = new QListWidgetItem(backup.display_label, _list);
      item->setData(Qt::UserRole, QString::fromStdString(backup.path.string()));
      item->setToolTip(backup.folder_name);
    }

    if (_list->count() == 0)
    {
      _minimap_label->setText(tr("No backups for this map."));
      _revert_btn->setEnabled(false);
      return;
    }

    _list->setCurrentRow(0);
    _revert_btn->setEnabled(true);
  }

  void MapBackupWindow::updatePreview()
  {
    auto* item = _list->currentItem();
    _revert_btn->setEnabled(item != nullptr);

    if (!item)
    {
      _preview_image = QImage();
      _minimap_label->setPixmap(QPixmap());
      _minimap_label->setText(tr("Select a backup to preview."));
      return;
    }

    QString const png = QDir(item->data(Qt::UserRole).toString()).filePath(QStringLiteral("minimap.png"));
    if (!QFile::exists(png) || !_preview_image.load(png))
    {
      _preview_image = QImage();
      _minimap_label->setPixmap(QPixmap());
      _minimap_label->setText(tr("No minimap snapshot in this backup."));
      return;
    }

    _minimap_label->setText(QString());
    applyPreviewScale();
  }

  void MapBackupWindow::applyPreviewScale()
  {
    if (_preview_image.isNull() || !_minimap_label)
    {
      return;
    }

    QSize target = _minimap_label->size();
    if (target.width() < 32 || target.height() < 32)
    {
      target = QSize(512, 512);
    }

    _minimap_label->setPixmap(QPixmap::fromImage(_preview_image).scaled(
      target, Qt::KeepAspectRatio, Qt::SmoothTransformation));
  }

  void MapBackupWindow::revertSelected()
  {
    auto* item = _list->currentItem();
    if (!item || !_map_view || !_map_view->_world)
    {
      return;
    }

    auto const reply = QMessageBox::question(
      this
      , tr("Revert to Backup")
      , tr("Are you sure you want to revert to this backup? Unsaved editor changes and current map files will be overwritten.")
      , QMessageBox::Yes | QMessageBox::No
      , QMessageBox::No);

    if (reply != QMessageBox::Yes)
    {
      return;
    }

    std::filesystem::path const backup_dir(item->data(Qt::UserRole).toString().toStdString());
    auto const result = Noggit::Integrations::MapBackupManager::restoreBackup(
      _map_view->_world.get(), backup_dir, this);

    if (!result.success)
    {
      QMessageBox::warning(this, tr("Revert to Backup"), result.message);
      return;
    }

    if (auto* main_window = _map_view->mainWindow())
    {
      main_window->statusBar()->showMessage(result.message, 5000);
    }

    close();
  }
}
