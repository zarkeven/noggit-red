// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/ui/ImportImageFile.hpp>
#include <noggit/TileIndex.hpp>

#include <QtWidgets/QWidget>

#include <optional>
#include <vector>

class MapView;
class QButtonGroup;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QGroupBox;
class QLabel;
class QPushButton;
class QRadioButton;
class QSpinBox;

namespace Noggit::Ui
{
  class minimap_widget;

  class ImportMapWindow : public QWidget
  {
    Q_OBJECT

  public:
    explicit ImportMapWindow(MapView* map_view, QWidget* parent = nullptr);

    void setImage(ImportImageLoadResult loaded);
    void promptForImage();

  protected:
    void showEvent(QShowEvent* event) override;

  private:
    void refreshWorld();
    void updateTypeUi();
    void updateTitle();
    void updateSelectionSizeLabel();
    void placeAtCameraTile();
    std::optional<TileIndex> selectionOrigin() const;
    void onSelectNewMap();
    void onPaste();

    MapView* _map_view;
    minimap_widget* _minimap = nullptr;
    std::vector<char> _selection;
    ImportImageLoadResult _loaded;

    QLabel* _map_label = nullptr;
    QLabel* _selection_size_label = nullptr;
    QRadioButton* _vertex_radio = nullptr;
    QRadioButton* _alpha_radio = nullptr;
    QRadioButton* _height_radio = nullptr;
    QButtonGroup* _type_group = nullptr;

    QGroupBox* _height_box = nullptr;
    QDoubleSpinBox* _height_min = nullptr;
    QDoubleSpinBox* _height_max = nullptr;
    QComboBox* _height_mode = nullptr;

    QGroupBox* _vertex_box = nullptr;
    QComboBox* _vertex_mode = nullptr;

    QGroupBox* _alpha_box = nullptr;
    QSpinBox* _alpha_layer = nullptr;
    QCheckBox* _alpha_cleanup = nullptr;

    QPushButton* _select_new = nullptr;
    QPushButton* _paste = nullptr;
    QPushButton* _cancel = nullptr;
  };
}
