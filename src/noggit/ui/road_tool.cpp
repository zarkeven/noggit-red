// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/ui/road_tool.hpp>

#include <algorithm>

#include <QtCore/QSignalBlocker>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>

namespace Noggit::Ui
{
  road_tool::road_tool(QWidget* parent)
    : QWidget(parent)
  {
    auto* layout = new QFormLayout(this);
    setMinimumWidth(280);

    auto* hint = new QLabel(tr(
      "Drag to mark where the road goes. The radius is the half-width. "
      "Nothing is written until Generate. Learn scans each expansion continent "
      "into road_styles.json in the project folder."), this);
    hint->setWordWrap(true);
    layout->addRow(hint);

    _radius_spin = new QDoubleSpinBox(this);
    _radius_spin->setRange(1.0, 80.0);
    _radius_spin->setDecimals(2);
    _radius_spin->setValue(_radius);
    layout->addRow(tr("Half-width:"), _radius_spin);

    _radius_slider = new QSlider(Qt::Horizontal, this);
    _radius_slider->setRange(10, 800);
    _radius_slider->setValue(static_cast<int>(_radius * 10.f));
    layout->addRow(_radius_slider);

    _prompt = new QLineEdit(this);
    _prompt->setPlaceholderText(tr("drustvar cobble, dustwallow dirt, suramar stone"));
    layout->addRow(tr("Prompt:"), _prompt);

    _match = new QLabel(tr("No style selected."), this);
    _match->setWordWrap(true);
    layout->addRow(_match);

    _stroke = new QLabel(tr("Stroke: empty"), this);
    _stroke->setWordWrap(true);
    layout->addRow(_stroke);

    _learn = new QLabel(this);
    _learn->setWordWrap(true);
    layout->addRow(_learn);

    _learn_button = new QPushButton(tr("Learn road styles"), this);
    _clear_button = new QPushButton(tr("Clear stroke"), this);
    _generate_button = new QPushButton(tr("Generate"), this);
    layout->addRow(_learn_button);
    layout->addRow(_clear_button);
    layout->addRow(_generate_button);

    connect(_radius_spin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double value) {
      _radius = static_cast<float>(value);
      QSignalBlocker blocker(_radius_slider);
      _radius_slider->setValue(static_cast<int>(_radius * 10.f));
      emit radiusChanged();
    });
    connect(_radius_slider, &QSlider::valueChanged, this, [this](int value) {
      _radius = static_cast<float>(value) / 10.f;
      QSignalBlocker blocker(_radius_spin);
      _radius_spin->setValue(_radius);
      emit radiusChanged();
    });
    connect(_prompt, &QLineEdit::textChanged, this, [this] { emit promptChanged(); });
    connect(_learn_button, &QPushButton::clicked, this, [this] { emit learnRequested(); });
    connect(_clear_button, &QPushButton::clicked, this, [this] { emit clearRequested(); });
    connect(_generate_button, &QPushButton::clicked, this, [this] { emit generateRequested(); });
  }

  float road_tool::radius() const
  {
    return _radius;
  }

  void road_tool::changeRadius(float change)
  {
    _radius_spin->setValue(std::clamp(_radius + change, 1.f, 80.f));
  }

  QString road_tool::prompt() const
  {
    return _prompt->text();
  }

  void road_tool::setStrokeStatus(QString const& text)
  {
    _stroke->setText(text);
  }

  void road_tool::setMatchStatus(QString const& text)
  {
    _match->setText(text);
  }

  void road_tool::setLearnStatus(QString const& text)
  {
    _learn->setText(text);
  }

  void road_tool::setBusy(bool busy)
  {
    _learn_button->setEnabled(!busy);
    _generate_button->setEnabled(!busy);
    _clear_button->setEnabled(!busy);
  }

  void road_tool::onLearnProgress(int done, int total, QString text)
  {
    setLearnStatus(QStringLiteral("%1 (%2/%3)").arg(text).arg(done).arg(total));
  }
}
