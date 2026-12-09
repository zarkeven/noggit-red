// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <QWidget>
#include <QColor>
#include <QString>
#include <QPoint>
#include <QPointF>
#include <QRect>
#include <glm/vec3.hpp>

#include <string>
#include <vector>

namespace math
{
  struct vector_3d;
}
class World;

//! \todo add adt coordinates/name on mouseover
namespace Noggit
{
  class Camera;

  namespace Ui
  {
    //! \todo Make this a fixed square somehow.
    class minimap_widget : public QWidget
    {
      Q_OBJECT

    public:
      minimap_widget (QWidget* parent = nullptr);

      virtual QSize sizeHint() const override;

      const World* world (World* const world_);
      const World* world() const;

      const bool& draw_skies (const bool& draw_skies_);
      const bool& draw_skies() const;

      const bool& draw_boundaries (const bool& draw_boundaries_);
      const bool& draw_boundaries() const;

      const std::vector<char>* use_selection (std::vector<char>* selection_);
      const std::vector<char>* selection() const;

      struct checkout_overlay_entry
      {
        std::size_t x = 0;
        std::size_t z = 0;
        std::string owner;
      };

      //! Live Session: other editors' camera positions.
      struct peer_marker
      {
        float x = 0.f;
        float z = 0.f;
        QColor color;
        QString name;
      };
      void set_peer_markers(std::vector<peer_marker> markers);

      void set_checkout_overlays(std::vector<checkout_overlay_entry> overlays);
      void clear_checkout_overlays();
      bool use_orange_selection_overlay() const;
      void set_use_orange_selection_overlay(bool state);

      void camera (Noggit::Camera* camera);
      void set_resizeable(bool state);
      void set_fit_to_existing_tiles(bool state);
      bool fit_to_existing_tiles() const;

      //! When both axes are > 0, click places a tiles_x × tiles_z rectangle instead of toggling tiles.
      void set_fixed_selection_size(int tiles_x, int tiles_z);
      void place_fixed_selection(QPoint origin);

    protected:
      virtual void paintEvent (QPaintEvent* paint_event) override;
      virtual void mouseDoubleClickEvent (QMouseEvent*) override;
      virtual void mouseMoveEvent(QMouseEvent*) override;
      virtual void mousePressEvent(QMouseEvent* event) override;
      virtual void mouseReleaseEvent(QMouseEvent* event) override;
      virtual void wheelEvent(QWheelEvent* event) override;

      QPoint locateTile(QMouseEvent* event);

      struct view_layout
      {
        int min_x = 0;
        int min_z = 0;
        int cols = 64;
        int rows = 64;
        int tile_size = 1;
        QRect drawing_rect;
        qreal scale_factor = 1.0;
        qreal origin_x = 0.0;
        qreal origin_z = 0.0;

        QPointF worldToWidget(float world_x, float world_z) const
        {
          return QPointF(world_x * scale_factor - origin_x, world_z * scale_factor - origin_z);
        }
      };

      view_layout current_view_layout() const;

    signals:
      void map_clicked(const glm::vec3&);
      void tile_clicked(const QPoint&);
      void reset_selection();

    private:
      World* _world;
      Noggit::Camera* _camera;
      std::vector<char>* _selected_tiles;

      bool _draw_skies;
      bool _draw_camera;
      bool _draw_boundaries;
      bool _resizeable;
      bool _fit_existing_tiles = false;

      bool _use_selection = false;
      bool _is_selecting = false;
      bool _orange_selection_overlay = false;
      int _fixed_sel_w = 0;
      int _fixed_sel_h = 0;
      std::vector<checkout_overlay_entry> _checkout_overlays;
      std::vector<peer_marker> _peer_markers;
    };
  }
}
