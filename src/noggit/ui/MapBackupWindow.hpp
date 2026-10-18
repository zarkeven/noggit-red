// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <QtGui/QImage>
#include <QtWidgets/QWidget>

class MapView;
class QLabel;
class QListWidget;
class QPushButton;
class QResizeEvent;
class QShowEvent;

namespace Noggit::Ui
{
  class MapBackupWindow : public QWidget
  {
    Q_OBJECT

  public:
    explicit MapBackupWindow(MapView* map_view, QWidget* parent = nullptr);

    void refreshList();

  protected:
    void showEvent(QShowEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

  private:
    void updatePreview();
    void applyPreviewScale();
    void revertSelected();

    MapView* _map_view;
    QListWidget* _list = nullptr;
    QLabel* _minimap_label = nullptr;
    QPushButton* _revert_btn = nullptr;
    QImage _preview_image;
  };
}
