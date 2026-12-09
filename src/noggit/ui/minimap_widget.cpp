// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/Camera.hpp>
#include <noggit/MapHeaders.h>
#include <noggit/Sky.h>
#include <noggit/TileIndex.hpp>
#include <noggit/ui/minimap_widget.hpp>
#include <noggit/World.h>

#include <glm/trigonometric.hpp>
#include <math/trig.hpp>

#include <QApplication>
#include <QLineF>
#include <QPainter>
#include <QPaintEvent>
#include <QToolTip>

#include <algorithm>
#include <cstring>

namespace Noggit
{
  namespace Ui
  {
    minimap_widget::minimap_widget (QWidget* parent)
      : QWidget (parent)
      , _world (nullptr)
      , _camera (nullptr)
      , _draw_skies (false)
      , _selected_tiles(nullptr)
      , _resizeable(false)
    {
      setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Preferred);
      setMouseTracking(true);
      setMaximumSize(QSize(1024, 1024));
      setMinimumSize(QSize(128, 128));



      connect(this, &minimap_widget::tile_clicked
        , [this](QPoint tile)
        {
          if (!_selected_tiles)
            return;

          if (_fixed_sel_w > 0 && _fixed_sel_h > 0)
          {
            place_fixed_selection(tile);
            return;
          }

          if (QApplication::keyboardModifiers().testFlag(Qt::ShiftModifier))
          {
            int x = tile.x() - 1;
            int y = tile.y() - 1;

            for (int i = 0; i < 3; ++i)
            {
              for (int j = 0; j < 3; ++j)
              {
                if (_world->mapIndex.hasTile(TileIndex(x + i, y + j)))
                {
                  (*_selected_tiles)[64 * (x + i) + (y + j)]
                    = !QApplication::keyboardModifiers().testFlag(Qt::ControlModifier);
                }

              }
            }
          }
          else
          {
            if (_world->mapIndex.hasTile(TileIndex(tile.x(), tile.y())))
            {
              (*_selected_tiles)[64 * tile.x() + tile.y()]
                = !QApplication::keyboardModifiers().testFlag(Qt::ControlModifier);
            }
          }

          update();
        }
      );

      connect(this, &minimap_widget::reset_selection
        , [this]()
        {
          if (!_selected_tiles)
            return;

          std::memset(_selected_tiles->data(), false, _selected_tiles->size());
        }
      );
    }


    void minimap_widget::wheelEvent(QWheelEvent* event)
    {
      if (!_resizeable)
        return;

      if (QApplication::keyboardModifiers().testFlag(Qt::ControlModifier))
      {
        const int degrees = event->angleDelta().y() / 8;
        int steps = degrees / 15;

        auto base_size = width();

        if (steps > 0)
        {
          auto new_size = std::min(std::max(128, base_size + 64), 4096);
          setFixedSize(new_size, new_size);
        }
        else
        {
          auto new_size = std::max(std::min(4096, base_size - 64), 128);
          setFixedSize(new_size, new_size);
        }

        event->ignore();
      }

    }

    QSize minimap_widget::sizeHint() const
    {
      return QSize (512, 512);
    }

    const World* minimap_widget::world(World* const world_)
    {
      _world = world_;
      update();
      return _world;
    }

    const World* minimap_widget::world() const
    {
      return _world;
    }

    const bool& minimap_widget::draw_skies(const bool& draw_skies_)
    {
      _draw_skies = draw_skies_;
      update();
      return _draw_skies;
    }

    const bool& minimap_widget::draw_skies() const
    {
      return _draw_skies;
    }

    const bool& minimap_widget::draw_boundaries(const bool& draw_boundaries_)
    {
      _draw_boundaries = draw_boundaries_;
      update();
      return _draw_boundaries;
    }

    const bool& minimap_widget::draw_boundaries() const
    {
      return _draw_boundaries;
    }

    const std::vector<char>* minimap_widget::use_selection(std::vector<char>* selection_)
    {
      _use_selection = selection_;
      _selected_tiles = selection_;
      update();
      return _selected_tiles;
    }

    const std::vector<char>* minimap_widget::selection() const
    {
      return _selected_tiles;
    }

    void minimap_widget::set_peer_markers(std::vector<peer_marker> markers)
    {
      _peer_markers = std::move(markers);
      update();
    }

    void minimap_widget::set_checkout_overlays(std::vector<checkout_overlay_entry> overlays)
    {
      _checkout_overlays = std::move(overlays);
      update();
    }

    void minimap_widget::clear_checkout_overlays()
    {
      _checkout_overlays.clear();
      update();
    }

    bool minimap_widget::use_orange_selection_overlay() const
    {
      return _orange_selection_overlay;
    }

    void minimap_widget::set_use_orange_selection_overlay(bool state)
    {
      _orange_selection_overlay = state;
      update();
    }

    void minimap_widget::camera(Noggit::Camera* camera)
    {
      _camera = camera;
    }

    void minimap_widget::set_resizeable(bool state)
    {
      _resizeable = state;
      if (state)
      {
        setMaximumSize(QSize(4096, 4096));
      }
    }

    void minimap_widget::set_fit_to_existing_tiles(bool state)
    {
      _fit_existing_tiles = state;
      update();
    }

    bool minimap_widget::fit_to_existing_tiles() const
    {
      return _fit_existing_tiles;
    }

    void minimap_widget::set_fixed_selection_size(int tiles_x, int tiles_z)
    {
      _fixed_sel_w = std::max(0, tiles_x);
      _fixed_sel_h = std::max(0, tiles_z);
    }

    void minimap_widget::place_fixed_selection(QPoint origin)
    {
      if (!_selected_tiles || _fixed_sel_w <= 0 || _fixed_sel_h <= 0)
      {
        return;
      }

      std::memset(_selected_tiles->data(), 0, _selected_tiles->size());

      int const w = std::min(_fixed_sel_w, 64);
      int const h = std::min(_fixed_sel_h, 64);
      int const ox = std::clamp(origin.x(), 0, 64 - w);
      int const oz = std::clamp(origin.y(), 0, 64 - h);

      for (int z = 0; z < h; ++z)
      {
        for (int x = 0; x < w; ++x)
        {
          (*_selected_tiles)[64 * (ox + x) + (oz + z)] = 1;
        }
      }

      update();
    }

    minimap_widget::view_layout minimap_widget::current_view_layout() const
    {
      view_layout layout;
      layout.min_x = 0;
      layout.min_z = 0;
      layout.cols = 64;
      layout.rows = 64;

      if (_fit_existing_tiles && _world)
      {
        int x0 = 64;
        int z0 = 64;
        int x1 = -1;
        int z1 = -1;

        for (int z = 0; z < 64; ++z)
        {
          for (int x = 0; x < 64; ++x)
          {
            if (_world->mapIndex.hasTile(TileIndex(x, z)))
            {
              x0 = std::min(x0, x);
              z0 = std::min(z0, z);
              x1 = std::max(x1, x);
              z1 = std::max(z1, z);
            }
          }
        }

        if (x1 >= 0)
        {
          x0 = std::max(0, x0 - 1);
          z0 = std::max(0, z0 - 1);
          x1 = std::min(63, x1 + 1);
          z1 = std::min(63, z1 + 1);
          layout.min_x = x0;
          layout.min_z = z0;
          layout.cols = x1 - x0 + 1;
          layout.rows = z1 - z0 + 1;
        }
      }

      int const span = std::max(1, std::max(layout.cols, layout.rows));
      int const smaller_side = std::max(span, (qMin(rect().width(), rect().height()) / span) * span);
      layout.tile_size = std::max(1, smaller_side / span);
      layout.drawing_rect = QRect(0, 0, layout.cols * layout.tile_size, layout.rows * layout.tile_size);
      layout.scale_factor = layout.tile_size / static_cast<qreal>(TILESIZE);
      layout.origin_x = layout.min_x * layout.tile_size;
      layout.origin_z = layout.min_z * layout.tile_size;
      return layout;
    }

    //! \todo Only redraw stuff as told in event.
    // called by _minimap->update()
    // \todo : massive performance drop after clicking the minimap once until moving cursor out of frame, paintEvent gets called repeatidly
    void minimap_widget::paintEvent (QPaintEvent* paint_event)
    {
      Q_UNUSED(paint_event);

      view_layout const view = current_view_layout();
      QRect const drawing_rect = view.drawing_rect;
      int const tile_size = view.tile_size;

      QPainter painter (this);
      painter.setRenderHints ( QPainter::Antialiasing
                             | QPainter::TextAntialiasing
                             | QPainter::SmoothPixmapTransform
                             );

      if (world())
      {
        QImage const& minimap = world()->horizon._qt_minimap;
        int const src_tile = std::max(1, minimap.width() / 64);
        QRect const src(view.min_x * src_tile
                      , view.min_z * src_tile
                      , view.cols * src_tile
                      , view.rows * src_tile);
        painter.drawImage(drawing_rect, minimap, src);

        if (draw_boundaries())
        {
          painter.setBrush (QColor (255, 255, 255, 30));
          for (int col = 0; col < view.cols; ++col)
          {
            for (int row = 0; row < view.rows; ++row)
            {
              int const i = view.min_x + col;
              int const j = view.min_z + row;
              TileIndex const tile (i, j);
              bool changed = false;

              if (world()->mapIndex.hasTile (tile))
              {
                if (world()->mapIndex.tileLoaded (tile))
                {
                  if (world()->mapIndex.has_unsaved_changes(tile))
                  {
                    changed = true;
                  }

                  painter.setPen(QColor::fromRgbF(0.f, 0.f, 0.f, 0.6f));
                }
                else if (world()->mapIndex.isTileExternal(tile))
                {
                  painter.setPen(QColor::fromRgbF(1.0f, 0.7f, 0.5f, 0.6f));
                }
                else
                {
                  painter.setPen (QColor::fromRgbF (0.8f, 0.8f, 0.8f, 0.4f));
                }
              }
              else
              {
                painter.setPen (QColor::fromRgbF (1.0f, 1.0f, 1.0f, 0.05f));
              }

              painter.drawRect ( QRect ( tile_size * col
                                       , tile_size * row
                                       , tile_size
                                       , tile_size
                                       )
                               );

              if (changed)
              {
                painter.setPen(QColor::fromRgbF(1.0f, 1.0f, 0.0f, 1.f));
                painter.drawRect ( QRect ( tile_size * col + 1
                                         , tile_size * row + 1
                                         , tile_size - 2
                                         , tile_size - 2
                                         )
                                 );
              }
              
              if (_use_selection && _selected_tiles->at(64 * i + j))
              {
                if (_orange_selection_overlay)
                {
                  painter.fillRect(QRect(tile_size * col, tile_size * row, tile_size, tile_size)
                                  , QColor(255, 255, 255, 128));
                }
                else
                {
                  painter.setPen(QColor::fromRgbF(1.0f, 0.0f, 0.0f, 1.f));
                  painter.drawRect ( QRect ( tile_size * col + 1
                      , tile_size * row + 1
                      , tile_size - 2
                      , tile_size - 2
                      )
                  );
                }
              }
            }
          }

          for (checkout_overlay_entry const& overlay : _checkout_overlays)
          {
            int const col = static_cast<int>(overlay.x) - view.min_x;
            int const row = static_cast<int>(overlay.z) - view.min_z;
            if (col < 0 || row < 0 || col >= view.cols || row >= view.rows)
            {
              continue;
            }

            painter.fillRect(QRect(tile_size * col
                                , tile_size * row
                                , tile_size
                                , tile_size)
                            , QColor(255, 0, 0, 128));
          }
        }

        if (draw_skies() && _world->renderer()->skies())
        {
          foreach (Sky sky, _world->renderer()->skies()->skies)
          {
            painter.setPen (Qt::blue);

            painter.drawEllipse ( view.worldToWidget(sky.pos.x, sky.pos.z)
                                , 10.0
                                , 10.0
                                );
          }
        }

        if (_camera)
        {
          painter.setPen (Qt::red);

          auto yaw = _camera->yaw();
          yaw._ -= 90.0f;

          while (yaw._ < -180.0f)
              yaw._ += 360.0f;

          QPointF const camera_pos = view.worldToWidget(_camera->position.x, _camera->position.z);

          QLineF camera_vector ( camera_pos
                               , camera_pos
                               + QPointF ( glm::cos(math::radians(yaw)._) * view.scale_factor
                                         , -glm::sin(math::radians(yaw)._) * view.scale_factor
                                         )
                               );
          camera_vector.setLength (15.0);

          painter.drawLine (camera_vector);
        }

        for (auto const& peer : _peer_markers)
        {
          QPointF const p = view.worldToWidget(peer.x, peer.z);
          painter.setPen(QPen(Qt::black, 1.0));
          painter.setBrush(peer.color);
          painter.drawEllipse(p, 5.0, 5.0);
          painter.setPen(peer.color);
          painter.drawText(p + QPointF(7.0, 4.0), peer.name);
        }
        painter.setBrush(Qt::NoBrush);

        if (_world->mapIndex.hasAGlobalWMO())
        {
            painter.setPen(QColor::fromRgbF(1.0f, 0.0f, 0.0f, 1.f));

            auto extents = _world->mWmoEntry.extents;

            float pos = tile_size * 64 / 2.f;

            float min_point_x = pos + (extents[0][0] / TILESIZE * tile_size) - view.origin_x;
            float min_point_y = pos + (extents[0][1] / TILESIZE * tile_size) - view.origin_z;
            float max_point_x = pos + (extents[1][0] / TILESIZE * tile_size) - view.origin_x;
            float max_point_y = pos + (extents[1][1] / TILESIZE * tile_size) - view.origin_z;

            float width = max_point_x - min_point_x;
            float height = max_point_y - min_point_y;
            painter.drawRect(QRectF(min_point_x
                , min_point_y
                , width
                , height
            )
            );
        }
      }
      else
      {
        painter.setPen (palette().color(QPalette::WindowText));
        painter.setFont (QFont ("Arial", 30));
        painter.drawText ( drawing_rect
                         , Qt::AlignCenter
                         , tr ("Select a map")
                         );
      }
    }

    QPoint minimap_widget::locateTile(QMouseEvent* event)
    {
      view_layout const view = current_view_layout();
      const QPoint tile ( view.min_x + event->pos().x() / float(view.tile_size)
          , view.min_z + event->pos().y() / float(view.tile_size)
      );

      return tile;
    }

    void minimap_widget::mouseDoubleClickEvent (QMouseEvent* event)
    {
      if (event->button() != Qt::LeftButton || !_world)
      {
        event->ignore();
        return;
      }

      QPoint tile = locateTile(event);

      if (!world()->mapIndex.hasTile (TileIndex (tile.x(), tile.y())) && !_world->mapIndex.hasAGlobalWMO())
      {
        event->ignore();
        return;
      }

      event->accept();

      emit map_clicked(::glm::vec3 ( tile.x() * TILESIZE + TILESIZE / 2
                                         , 0.0f, tile.y() * TILESIZE + TILESIZE / 2));
    }

    void minimap_widget::mousePressEvent(QMouseEvent* event)
    {
      if (!_world)
      {
        event->ignore();
        return;
      }


      if (event->button() == Qt::RightButton)
      {
        _is_selecting = false;
        emit reset_selection();

        return;
      }

      QPoint tile = locateTile(event);
      emit tile_clicked(tile);
      _is_selecting = true;

      update();
    }

    void minimap_widget::mouseReleaseEvent(QMouseEvent* event)
    {

      if (!_world)
      {
        event->ignore();
        return;
      }

      _is_selecting = false;
      update();
    }

    void minimap_widget::mouseMoveEvent(QMouseEvent* event)
    {
      if (!_world)
      {
        event->ignore();
        return;
      }

      QPoint tile = locateTile(event);

      std::string str("ADT: " + std::to_string(tile.x()) + "_" + std::to_string(tile.y()));

      for (checkout_overlay_entry const& overlay : _checkout_overlays)
      {
        if (static_cast<int>(overlay.x) == tile.x() && static_cast<int>(overlay.z) == tile.y())
        {
          str += " — checked out by " + overlay.owner;
          break;
        }
      }

      QToolTip::showText(mapToGlobal(QPoint(event->pos().x(), event->pos().y() + 5)), QString::fromStdString(str));

      if (_is_selecting)
      {
        emit tile_clicked(tile);
      }

      // update();
    }
  }
}
