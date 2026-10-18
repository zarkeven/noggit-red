// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/ui/ImportMapWindow.hpp>

#include <noggit/Action.hpp>
#include <noggit/ActionManager.hpp>
#include <noggit/MapView.h>
#include <noggit/TileIndex.hpp>
#include <noggit/ui/ImportMapWindow.hpp>
#include <noggit/ui/minimap_widget.hpp>
#include <noggit/World.h>
#include <opengl/context.hpp>
#include <opengl/scoped.hpp>

#include <QtWidgets/QButtonGroup>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QVBoxLayout>

#include <QShowEvent>

#include <algorithm>
#include <limits>

namespace
{
  int constexpr kMinHeight = std::numeric_limits<short>::min();
  int constexpr kMaxHeight = std::numeric_limits<short>::max();
  int constexpr kDefaultMinHeight = -2000;
  int constexpr kDefaultMaxHeight = 3000;
}

namespace Noggit::Ui
{
  ImportMapWindow::ImportMapWindow(MapView* map_view, QWidget* parent)
    : QWidget(parent, Qt::Window)
    , _map_view(map_view)
    , _selection(4096, 0)
  {
    resize(960, 640);

    auto* root = new QHBoxLayout(this);

    auto* left = new QVBoxLayout();
    root->addLayout(left, 0);

    _map_label = new QLabel(this);
    left->addWidget(_map_label);

    _selection_size_label = new QLabel(this);
    _selection_size_label->setWordWrap(true);
    left->addWidget(_selection_size_label);

    left->addSpacing(12);

    auto* type_label = new QLabel(tr("Map Type:"), this);
    left->addWidget(type_label);

    _vertex_radio = new QRadioButton(tr("Vertex Map"), this);
    _alpha_radio = new QRadioButton(tr("Alpha Map"), this);
    _height_radio = new QRadioButton(tr("Height Map"), this);
    _vertex_radio->setChecked(true);

    _type_group = new QButtonGroup(this);
    _type_group->addButton(_vertex_radio, static_cast<int>(World::ImportMapKind::VertexColor));
    _type_group->addButton(_alpha_radio, static_cast<int>(World::ImportMapKind::Alphamap));
    _type_group->addButton(_height_radio, static_cast<int>(World::ImportMapKind::Height));

    left->addWidget(_vertex_radio);
    left->addWidget(_alpha_radio);
    left->addWidget(_height_radio);

    _height_box = new QGroupBox(tr("Height"), this);
    auto* height_layout = new QVBoxLayout(_height_box);
    height_layout->addWidget(new QLabel(tr("Min Height:"), _height_box));
    _height_min = new QDoubleSpinBox(_height_box);
    _height_min->setRange(kMinHeight, kMaxHeight);
    _height_min->setValue(kDefaultMinHeight);
    height_layout->addWidget(_height_min);
    height_layout->addWidget(new QLabel(tr("Max Height:"), _height_box));
    _height_max = new QDoubleSpinBox(_height_box);
    _height_max->setRange(kMinHeight, kMaxHeight);
    _height_max->setValue(kDefaultMaxHeight);
    height_layout->addWidget(_height_max);
    height_layout->addWidget(new QLabel(tr("Mode:"), _height_box));
    _height_mode = new QComboBox(_height_box);
    _height_mode->addItems({tr("Set"), tr("Add"), tr("Subtract"), tr("Multiply")});
    height_layout->addWidget(_height_mode);
    left->addWidget(_height_box);

    _vertex_box = new QGroupBox(tr("Vertex Color"), this);
    auto* vertex_layout = new QVBoxLayout(_vertex_box);
    vertex_layout->addWidget(new QLabel(tr("Mode:"), _vertex_box));
    _vertex_mode = new QComboBox(_vertex_box);
    _vertex_mode->addItems({tr("Set"), tr("Add"), tr("Subtract"), tr("Multiply")});
    vertex_layout->addWidget(_vertex_mode);
    left->addWidget(_vertex_box);

    _alpha_box = new QGroupBox(tr("Alpha"), this);
    auto* alpha_layout = new QVBoxLayout(_alpha_box);
    alpha_layout->addWidget(new QLabel(tr("Layer:"), _alpha_box));
    _alpha_layer = new QSpinBox(_alpha_box);
    _alpha_layer->setRange(1, 3);
    alpha_layout->addWidget(_alpha_layer);
    _alpha_cleanup = new QCheckBox(tr("Cleanup unused chunk layers"), _alpha_box);
    alpha_layout->addWidget(_alpha_cleanup);
    left->addWidget(_alpha_box);

    left->addStretch(1);

    _select_new = new QPushButton(tr("Select New Map"), this);
    _paste = new QPushButton(tr("Paste at Selection"), this);
    _cancel = new QPushButton(tr("Cancel"), this);
    left->addWidget(_select_new);
    left->addWidget(_paste);
    left->addWidget(_cancel);

    _paste->setEnabled(false);

    _minimap = new minimap_widget(this);
    _minimap->draw_boundaries(true);
    _minimap->set_use_orange_selection_overlay(true);
    _minimap->set_fit_to_existing_tiles(false);
    _minimap->use_selection(&_selection);
    _minimap->setMinimumSize(512, 512);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(_minimap);
    root->addWidget(scroll, 1);

    connect(_type_group, QOverload<int>::of(&QButtonGroup::buttonClicked), this, [this](int)
    {
      updateTypeUi();
      updateTitle();
    });
    connect(_select_new, &QPushButton::clicked, this, &ImportMapWindow::onSelectNewMap);
    connect(_paste, &QPushButton::clicked, this, &ImportMapWindow::onPaste);
    connect(_cancel, &QPushButton::clicked, this, &QWidget::close);
    connect(_minimap, &minimap_widget::tile_clicked, this, [this](QPoint const&)
    {
      _paste->setEnabled(selectionOrigin().has_value());
    });
    connect(_minimap, &minimap_widget::reset_selection, this, [this]()
    {
      _paste->setEnabled(false);
    });

    updateTypeUi();
    updateTitle();
    updateSelectionSizeLabel();
  }

  void ImportMapWindow::showEvent(QShowEvent* event)
  {
    QWidget::showEvent(event);
    refreshWorld();
  }

  void ImportMapWindow::setImage(ImportImageLoadResult loaded)
  {
    _loaded = std::move(loaded);
    if (!_loaded.image.isNull())
    {
      _loaded.tiles_x = std::max(1, (_loaded.image.width() + 127) / 128);
      _loaded.tiles_z = std::max(1, (_loaded.image.height() + 127) / 128);
    }
    _minimap->set_fixed_selection_size(_loaded.tiles_x, _loaded.tiles_z);
    updateSelectionSizeLabel();
    updateTitle();
    refreshWorld();
    placeAtCameraTile();
    _paste->setEnabled(selectionOrigin().has_value());
  }

  void ImportMapWindow::refreshWorld()
  {
    if (!_map_view || !_map_view->_world)
    {
      return;
    }

    World* world = _map_view->_world.get();
    _minimap->world(world);
    _map_label->setText(QStringLiteral("%1 - Map ID %2")
      .arg(QString::fromStdString(world->basename))
      .arg(world->getMapID()));
  }

  void ImportMapWindow::updateTypeUi()
  {
    int const id = _type_group->checkedId();
    _height_box->setVisible(id == static_cast<int>(World::ImportMapKind::Height));
    _vertex_box->setVisible(id == static_cast<int>(World::ImportMapKind::VertexColor));
    _alpha_box->setVisible(id == static_cast<int>(World::ImportMapKind::Alphamap));
  }

  void ImportMapWindow::updateTitle()
  {
    int const id = _type_group->checkedId();
    QString kind = tr("Vertex");
    if (id == static_cast<int>(World::ImportMapKind::Alphamap))
    {
      kind = tr("Alpha");
    }
    else if (id == static_cast<int>(World::ImportMapKind::Height))
    {
      kind = tr("Height");
    }
    setWindowTitle(tr("Import %1 Map — %2×%3 px, %4×%5 ADTs")
      .arg(kind)
      .arg(_loaded.image.width())
      .arg(_loaded.image.height())
      .arg(_loaded.tiles_x)
      .arg(_loaded.tiles_z));
  }

  void ImportMapWindow::updateSelectionSizeLabel()
  {
    _selection_size_label->setText(
      tr("%1 × %2 px → %3 × %4 ADTs (128 px per ADT). Transparent pixels are left unchanged.")
        .arg(_loaded.image.width())
        .arg(_loaded.image.height())
        .arg(_loaded.tiles_x)
        .arg(_loaded.tiles_z));
  }

  void ImportMapWindow::placeAtCameraTile()
  {
    if (!_map_view || _loaded.tiles_x <= 0 || _loaded.tiles_z <= 0)
    {
      return;
    }

    TileIndex const camera_tile(_map_view->_camera.position);
    int const ox = camera_tile.is_valid() ? static_cast<int>(camera_tile.x) : 0;
    int const oz = camera_tile.is_valid() ? static_cast<int>(camera_tile.z) : 0;
    _minimap->set_fixed_selection_size(_loaded.tiles_x, _loaded.tiles_z);
    _minimap->place_fixed_selection(QPoint(ox, oz));
  }

  std::optional<TileIndex> ImportMapWindow::selectionOrigin() const
  {
    int min_x = 64;
    int min_z = 64;
    bool any = false;

    for (int z = 0; z < 64; ++z)
    {
      for (int x = 0; x < 64; ++x)
      {
        if (_selection[64 * x + z])
        {
          min_x = std::min(min_x, x);
          min_z = std::min(min_z, z);
          any = true;
        }
      }
    }

    if (!any)
    {
      return std::nullopt;
    }

    return TileIndex(static_cast<std::size_t>(min_x), static_cast<std::size_t>(min_z));
  }

  void ImportMapWindow::promptForImage()
  {
    onSelectNewMap();
  }

  void ImportMapWindow::onSelectNewMap()
  {
    auto loaded = promptAndLoadImportMapImage(this);
    if (!loaded)
    {
      return;
    }

    auto origin = selectionOrigin();
    setImage(*loaded);
    if (origin)
    {
      _minimap->place_fixed_selection(QPoint(static_cast<int>(origin->x), static_cast<int>(origin->z)));
      _paste->setEnabled(true);
    }
  }

  void ImportMapWindow::onPaste()
  {
    if (!_map_view || !_map_view->_world)
    {
      return;
    }

    auto const origin = selectionOrigin();
    if (!origin)
    {
      QMessageBox::warning(this, tr("Import map"), tr("Click the minimap to place the image on ADT tiles."));
      return;
    }

    if (_loaded.image.isNull() || _loaded.tiles_x <= 0 || _loaded.tiles_z <= 0)
    {
      QMessageBox::warning(this, tr("Import map"), tr("No image loaded."));
      return;
    }

    {
      int const tile_count = _loaded.tiles_x * _loaded.tiles_z;
      auto const answer = QMessageBox::question(
        this
      , tr("Import map")
      , tr("This overwrites existing data on up to %1 ADT tile(s) starting at the selected tile.\n"
           "You can undo it (Ctrl+Z) until you save. Continue?").arg(tile_count)
      , QMessageBox::Yes | QMessageBox::Cancel
      , QMessageBox::Cancel);
      if (answer != QMessageBox::Yes)
      {
        return;
      }
    }

    auto const kind = static_cast<World::ImportMapKind>(_type_group->checkedId());
    Noggit::ActionFlags flags = Noggit::ActionFlags::eNO_FLAG;
    switch (kind)
    {
      case World::ImportMapKind::Height:
        flags = Noggit::ActionFlags::eCHUNKS_TERRAIN;
        break;
      case World::ImportMapKind::VertexColor:
        flags = Noggit::ActionFlags::eCHUNKS_VERTEX_COLOR;
        break;
      case World::ImportMapKind::Alphamap:
        flags = Noggit::ActionFlags::eCHUNKS_TEXTURE;
        break;
    }

    _map_view->makeCurrent();
    OpenGL::context::scoped_setter const _(::gl, _map_view->context());

    NOGGIT_ACTION_MGR->beginAction(_map_view, flags);
    auto const result = _map_view->_world->pasteImportImageOnTiles(
      *origin
    , _loaded.tiles_x
    , _loaded.tiles_z
    , _loaded.image
    , kind
    , static_cast<float>(_height_min->value())
    , static_cast<float>(_height_max->value())
    , (kind == World::ImportMapKind::Height) ? _height_mode->currentIndex() : _vertex_mode->currentIndex()
    , static_cast<unsigned>(_alpha_layer->value())
    , _alpha_cleanup->isChecked()
    );
    NOGGIT_ACTION_MGR->endAction();

    if (result.applied_tiles <= 0)
    {
      QMessageBox::warning(this
                         , tr("Import map")
                         , tr("No existing ADT tiles were in the selection. Missing tiles are not created."));
      return;
    }

    if (result.skipped_tiles > 0)
    {
      QMessageBox::information(this
                             , tr("Import map")
                             , tr("Pasted onto %1 ADT(s). Skipped %2 missing tile(s).")
                                 .arg(result.applied_tiles)
                                 .arg(result.skipped_tiles));
    }

    close();
  }
}
