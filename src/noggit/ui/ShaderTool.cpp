// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/MapView.h>
#include <noggit/project/ApplicationProject.h>
#include <noggit/project/VertexColorPalettePersistence.hpp>
#include <noggit/ui/ShaderTool.hpp>
#include <noggit/ui/tools/UiCommon/expanderwidget.h>
#include <noggit/ui/tools/UiCommon/ExtendedSlider.hpp>
#include <noggit/ui/tools/UiCommon/ImageMaskSelector.hpp>
#include <noggit/World.h>
#include <noggit/ActionManager.hpp>

#include <qt-color-widgets/color_list_widget.hpp>
#include <qt-color-widgets/color_selector.hpp>
#include <qt-color-widgets/color_wheel.hpp>
#include <qt-color-widgets/gradient_slider.hpp>
#include <qt-color-widgets/hue_slider.hpp>

#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDial>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpinBox>

#include <QSignalBlocker>
#include <QColor>

#define _USE_MATH_DEFINES
#include <math.h>

namespace Noggit
{
  namespace Ui
  {
    ShaderTool::ShaderTool(MapView* map_view, QWidget* parent, bool persist_vertex_color_palette)
      : QWidget(parent)
      , _map_view(map_view)
      , _color(1.f, 1.f, 1.f, 1.f)
      , _persist_vertex_color_palette(persist_vertex_color_palette)
    {

      auto layout (new QFormLayout(this));

      _radius_slider = new Noggit::Ui::Tools::UiCommon::ExtendedSlider (this);
      _radius_slider->setPrefix("Radius:");
      _radius_slider->setRange(0, 10000);
      _radius_slider->setDecimals(2);
      _radius_slider->setValue (15.0f);

      layout->addRow (_radius_slider);

      _speed_slider = new Noggit::Ui::Tools::UiCommon::ExtendedSlider (this);
      _speed_slider->setPrefix("Speed:");
      _speed_slider->setRange (0, 10);
      _speed_slider->setSingleStep (1);
      _speed_slider->setDecimals(2);
      _speed_slider->setValue (1.0f);

      layout->addRow(_speed_slider);

      color_picker = new color_widgets::ColorSelector (this);
      color_picker->setDisplayMode (color_widgets::ColorSelector::NoAlpha);
      color_picker->setColor (QColor::fromRgbF (_color.x, _color.y, _color.z, _color.w));
      color_picker->setMinimumHeight(25);

      layout->addRow("Color:", color_picker);

      color_wheel = new color_widgets::ColorWheel(this);
      color_wheel->setColor (QColor::fromRgbF (_color.x, _color.y, _color.z, _color.w));
      color_wheel->setMinimumSize(QSize(200, 200));
      layout->addRow(color_wheel);

      _spin_hue = new QSpinBox(this);
      _spin_hue->setRange(0, 359);
      layout->addRow("Hue:", _spin_hue);

      _slide_hue = new color_widgets::HueSlider(this);
      layout->addRow(_slide_hue);

      _spin_saturation = new QSpinBox(this);
      _spin_saturation->setRange(0, 255);
      layout->addRow("Saturation:", _spin_saturation);

      _slide_saturation = new color_widgets::GradientSlider(this);
      _slide_saturation->setRange(0, 255);
      layout->addRow(_slide_saturation);


      _spin_value = new QSpinBox(this);
      _spin_value->setRange(0, 255);
      layout->addRow("Value:", _spin_value);

      _slide_value = new color_widgets::GradientSlider(this);
      _slide_value->setRange(0, 255);
      layout->addRow(_slide_value);

      _use_image_colors = new QCheckBox(this);
      _use_image_colors->setChecked(true);
      layout->addRow("Use image colors", _use_image_colors);

      _instant_replace_cb = new QCheckBox(QStringLiteral("Instant replace (no blending)"), this);
      _instant_replace_cb->setToolTip(QStringLiteral("When enabled, painting will set vertex shading directly instead of blending toward it."));
      layout->addRow(QStringLiteral("Mode:"), _instant_replace_cb);

      _color_palette = new color_widgets::ColorListWidget(this);
      _color_palette->setSizePolicy(QSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred));
      layout->addRow(_color_palette);

      auto info_label (new QLabel("Drag&Drop colors to select.", this));
      info_label->setAlignment(Qt::AlignCenter | Qt::AlignTop);

      layout->addRow(info_label);

      _image_mask_group = new Noggit::Ui::Tools::ImageMaskSelector(map_view, this);
      _image_mask_group->setContinuousActionName("Paint");
      _image_mask_group->setBrushModeVisible(parent == map_view);
      _image_mask_group->setSizePolicy(QSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum));
      _mask_image = _image_mask_group->getPixmap()->toImage();
      // layout->addRow(_image_mask_group);

      auto* customBrushBox = new ExpanderWidget(this);
      customBrushBox->setExpanderTitle("Custom Brush");
      customBrushBox->addPage(_image_mask_group);
      customBrushBox->setExpanded(false);
      layout->addRow(customBrushBox);

      QObject::connect(_slide_saturation, &color_widgets::GradientSlider::valueChanged, this, &ShaderTool::set_hsv);
      QObject::connect(_slide_value, &color_widgets::GradientSlider::valueChanged, this, &ShaderTool::set_hsv);
      QObject::connect(_slide_hue, &color_widgets::HueSlider::valueChanged, this, &ShaderTool::set_hsv);

      QObject::connect(_slide_saturation, SIGNAL(valueChanged(int)), _spin_saturation, SLOT(setValue(int)));
      QObject::connect(_slide_value, SIGNAL(valueChanged(int)), _spin_value, SLOT(setValue(int)));
      QObject::connect(_slide_hue, SIGNAL(valueChanged(int)), _spin_hue, SLOT(setValue(int)));

      QObject::connect(_spin_saturation, SIGNAL(valueChanged(int)), _slide_saturation, SLOT(setValue(int)));
      QObject::connect(_spin_hue, SIGNAL(valueChanged(int)), _slide_hue, SLOT(setValue(int)));
      QObject::connect(_spin_value, SIGNAL(valueChanged(int)), _slide_value, SLOT(setValue(int)));

      QObject::connect(color_wheel, &color_widgets::ColorWheel::colorSelected, this, &ShaderTool::update_color_widgets);
      QObject::connect(color_picker, &color_widgets::ColorSelector::colorChanged, this, &ShaderTool::update_color_widgets);


      connect ( _color_palette, &color_widgets::ColorListWidget::color_added
              , [&] ()
                {
                  _color_palette->setColorAt(_color_palette->colors().length() - 1, color_wheel->color());
                }
              );

      connect ( color_picker, &color_widgets::ColorSelector::colorChanged
              , [this] (QColor new_color)
                {
                  QSignalBlocker const blocker (color_wheel);
                  color_wheel->setColor(new_color);
                  _color.x = new_color.redF();
                  _color.y = new_color.greenF();
                  _color.z = new_color.blueF();
                  _color.w = 1.0f;
                }
              );


      connect (color_wheel, &color_widgets::ColorWheel::colorChanged,
               [this](QColor color)
               {
                color_picker->setColor(color);

               });


      connect (_image_mask_group, &Noggit::Ui::Tools::ImageMaskSelector::rotationUpdated, this, &ShaderTool::updateMaskImage);
      connect (_radius_slider, &Noggit::Ui::Tools::UiCommon::ExtendedSlider::valueChanged, this, &ShaderTool::updateMaskImage);
      connect(_image_mask_group, &Noggit::Ui::Tools::ImageMaskSelector::pixmapUpdated, this, &ShaderTool::updateMaskImage);

      if (_persist_vertex_color_palette)
      {
        auto persist_if_ready = [this]()
        {
          if (_vertex_palette_io_guard)
          {
            return;
          }
          persistVertexPaletteToDiskForKey(_vertex_palette_map_key);
        };

        QObject::connect(_color_palette, &color_widgets::ColorListWidget::colorsChanged,
                         this, [persist_if_ready](QList<QColor> const&) { persist_if_ready(); });
        QObject::connect(_color_palette, &color_widgets::ColorListWidget::color_added,
                         this, [persist_if_ready]() { persist_if_ready(); });
      }

      setMinimumWidth(250);
      setMaximumWidth(250);

      if (_persist_vertex_color_palette)
      {
        syncVertexColorPaletteWithMap();
      }
    }

    ShaderTool::~ShaderTool()
    {
      if (_persist_vertex_color_palette && !_vertex_palette_map_key.isEmpty() && !_vertex_palette_io_guard)
      {
        persistVertexPaletteToDiskForKey(_vertex_palette_map_key);
      }
    }

    void ShaderTool::syncVertexColorPaletteWithMap()
    {
      if (!_persist_vertex_color_palette || !_map_view || !_map_view->getWorld())
      {
        return;
      }

      QString const map = QString::fromStdString(_map_view->getWorld()->basename);
      if (map.isEmpty())
      {
        return;
      }

      if (map == _vertex_palette_map_key)
      {
        return;
      }

      if (!_vertex_palette_map_key.isEmpty())
      {
        persistVertexPaletteToDiskForKey(_vertex_palette_map_key);
      }

      _vertex_palette_map_key = map;
      loadVertexPaletteForMap(map);
    }

    void ShaderTool::persistVertexPaletteToDiskForKey(QString const& map_key)
    {
      if (!_persist_vertex_color_palette || _vertex_palette_io_guard || map_key.isEmpty() || !_map_view)
      {
        return;
      }

      auto proj = _map_view->project();
      if (!proj || proj->ProjectPath.empty())
      {
        return;
      }

      Noggit::Project::saveVertexColorPaletteForMap(QString::fromStdString(proj->ProjectPath),
                                                   map_key,
                                                   _color_palette->colors());
    }

    void ShaderTool::loadVertexPaletteForMap(QString const& map_key)
    {
      _vertex_palette_io_guard = true;

      QList<QColor> loaded;
      if (_map_view)
      {
        auto proj = _map_view->project();
        if (proj && !proj->ProjectPath.empty())
        {
          loaded = Noggit::Project::loadVertexColorPaletteForMap(QString::fromStdString(proj->ProjectPath), map_key);
        }
      }

      {
        QSignalBlocker const palette_block(_color_palette);
        _color_palette->setColors(loaded);
      }

      if (!loaded.isEmpty())
      {
        QColor const c = loaded.front();
        QSignalBlocker const picker_block(color_picker);
        QSignalBlocker const wheel_block(color_wheel);
        color_picker->setColor(c);
        color_wheel->setColor(c);
        _color.x = c.redF();
        _color.y = c.greenF();
        _color.z = c.blueF();
        _color.w = 1.f;
      }

      update_color_widgets();
      _vertex_palette_io_guard = false;
    }

    void ShaderTool::changeShader
      (World* world, glm::vec3 const& pos, float dt, bool add)
    {
      if (_instant_replace_cb && _instant_replace_cb->isChecked())
      {
        bool const use_mask = _image_mask_group && _image_mask_group->isEnabled();
        if (add)
        {
          world->replaceShader(pos, _color, _radius_slider->value(), &_mask_image, use_mask, _use_image_colors->isChecked());
        }
        else
        {
          // Ctrl: instant remove vertex shading back to default (1,1,1).
          world->replaceShader(pos, glm::vec4(0.5f, 0.5f, 0.5f, 1.0f), _radius_slider->value(), &_mask_image, use_mask, false);
        }
        return;
      }

      if (!_image_mask_group->isEnabled())
      {
        world->changeShader (pos, _color, 2.0f*dt*_speed_slider->value(), _radius_slider->value(), add);
      }
      else
      {
        world->stampShader (pos, _color, 2.0f*dt*_speed_slider->value(), _radius_slider->value(), add, &_mask_image, _image_mask_group->getBrushMode(), _use_image_colors->isChecked());
      }

    }

    void ShaderTool::changeRadius(float change)
    {
      _radius_slider->setValue (_radius_slider->value() + change);
    }

    void ShaderTool::setRadius(float radius)
    {
      _radius_slider->setValue(radius);
    }

    void ShaderTool::changeSpeed(float change)
    {
      _speed_slider->setValue(_speed_slider->value() + change);
    }

    void ShaderTool::setSpeed(float speed)
    {
      _speed_slider->setValue(speed);
    }

    float ShaderTool::brushRadius() const
    {
      return _radius_slider->value();
    }

    void ShaderTool::pickColor(World* world, glm::vec3 const& pos, float nearest_in_radius)
    {
      glm::vec3 color = nearest_in_radius > 0.f
        ? world->pickNearestShaderColor(pos, nearest_in_radius)
        : world->pickShaderColor(pos);

      QColor new_color;
      new_color.setRgbF(color.x * 0.5, color.y * 0.5, color.z * 0.5);
      color_wheel->setColor(new_color);

    }

    void ShaderTool::addColorToPalette()
    {
      _color_palette->append();
    }

    void ShaderTool::set_hsv()
    {
      if (!signalsBlocked())
      {
        color_wheel->setColor(QColor::fromHsv(
          _slide_hue->value(),
          _slide_saturation->value(),
          _slide_value->value()
        ));
        update_color_widgets();
      }
    }

    void ShaderTool::update_color_widgets()
    {
      bool blocked = signalsBlocked();
      blockSignals(true);
      Q_FOREACH(QWidget * w, findChildren<QWidget*>())
        w->blockSignals(true);

      _slide_hue->setValue(qRound(color_wheel->hue() * 360.0));
      _slide_hue->setColorSaturation(color_wheel->saturation());
      _slide_hue->setColorValue(color_wheel->value());
      _spin_hue->setValue(_slide_hue->value());

      _slide_saturation->setValue(qRound(color_wheel->saturation() * 255.0));
      _spin_saturation->setValue(_slide_saturation->value());
      _slide_saturation->setFirstColor(QColor::fromHsvF(color_wheel->hue(), 0, color_wheel->value()));
      _slide_saturation->setLastColor(QColor::fromHsvF(color_wheel->hue(), 1, color_wheel->value()));

      _slide_value->setValue(qRound(color_wheel->value() * 255.0));
      _spin_value->setValue(_slide_value->value());
      _slide_value->setFirstColor(QColor::fromHsvF(color_wheel->hue(), color_wheel->saturation(), 0));
      _slide_value->setLastColor(QColor::fromHsvF(color_wheel->hue(), color_wheel->saturation(), 1));


      blockSignals(blocked);
      for (QWidget* w : findChildren<QWidget*>())
        w->blockSignals(false);


    }

    QSize ShaderTool::sizeHint() const
    {
      return QSize(215, height());
    }

    Noggit::Ui::Tools::ImageMaskSelector* ShaderTool::getImageMaskSelector()
    {
      return _image_mask_group;
    }

    QImage* ShaderTool::getMaskImage()
    {
      return &_mask_image;
    }

    void ShaderTool::updateMaskImage()
    {

      QPixmap* pixmap = _image_mask_group->getPixmap();
      QTransform matrix;
      matrix.rotateRadians(_image_mask_group->getRotation() / 360.0f * 2.0f * M_PI);
      _mask_image = pixmap->toImage().transformed(matrix, Qt::SmoothTransformation);

      emit _map_view->trySetBrushTexture(&_mask_image, this);
    }

    glm::vec4& ShaderTool::shaderColor()
    {
      return _color;
    }

    Noggit::Ui::Tools::UiCommon::ExtendedSlider* ShaderTool::getRadiusSlider()
    {
      return _radius_slider;
    }

    Noggit::Ui::Tools::UiCommon::ExtendedSlider* ShaderTool::getSpeedSlider()
    {
      return _speed_slider;
    }

    QDial* ShaderTool::getMaskOrientationDial()
    {
      return _image_mask_group->getMaskOrientationDial();
    }

    QJsonObject ShaderTool::toJSON()
    {
      QJsonObject json;

      json["brush_action_type"] = "SHADER";

      json["radius"] = _radius_slider->rawValue();
      json["speed"] = _speed_slider->rawValue();
      json["color_r"] = color_picker->color().redF();
      json["color_g"] = color_picker->color().greenF();
      json["color_b"] = color_picker->color().blueF();

      json["mask_enabled"] = _image_mask_group->isEnabled();
      json["brush_mode"] = _image_mask_group->getBrushMode();
      json["randomize_rot"] = _image_mask_group->getRandomizeRotation();
      json["mask_rot"] = _image_mask_group->getRotation();
      json["mask_image"] = _image_mask_group->getImageMaskPath();

      json["use_image_colors"] = _use_image_colors->isChecked();
      json["instant_replace"] = _instant_replace_cb ? _instant_replace_cb->isChecked() : false;

      return json;
    }

    void ShaderTool::fromJSON(QJsonObject const& json)
    {
      _radius_slider->setValue(json["radius"].toDouble());
      _speed_slider->setValue(json["speed"].toDouble());
      color_picker->setColor(QColor(color_picker->color().redF(), color_picker->color().greenF(), color_picker->color().blueF()));

      _image_mask_group->setEnabled(json["mask_enabled"].toBool());
      _image_mask_group->setBrushMode(json["brush_mode"].toInt());
      _image_mask_group->setRandomizeRotation(json["randomize_rot"].toBool());
      _image_mask_group->setRotationRaw(json["mask_rot"].toInt());
      _image_mask_group->setImageMask(json["mask_image"].toString());

      _use_image_colors->setChecked(json["use_image_colors"].toBool());
      if (_instant_replace_cb)
        _instant_replace_cb->setChecked(json["instant_replace"].toBool());
    }

  }

}
