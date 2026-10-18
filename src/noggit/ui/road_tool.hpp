// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <QtWidgets/QWidget>

class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;

namespace Noggit::Ui
{
  class road_tool : public QWidget
  {
    Q_OBJECT

  public:
    explicit road_tool(QWidget* parent = nullptr);

    [[nodiscard]] float radius() const;
    void changeRadius(float change);

    [[nodiscard]] QString prompt() const;

    void setStrokeStatus(QString const& text);
    void setMatchStatus(QString const& text);
    void setLearnStatus(QString const& text);
    void setBusy(bool busy);

  public slots:
    void onLearnProgress(int done, int total, QString text);

  signals:
    void learnRequested();
    void clearRequested();
    void generateRequested();
    void promptChanged();
    void radiusChanged();

  private:
    QSlider* _radius_slider = nullptr;
    QDoubleSpinBox* _radius_spin = nullptr;
    QLineEdit* _prompt = nullptr;
    QLabel* _stroke = nullptr;
    QLabel* _match = nullptr;
    QLabel* _learn = nullptr;
    QPushButton* _learn_button = nullptr;
    QPushButton* _clear_button = nullptr;
    QPushButton* _generate_button = nullptr;
    float _radius = 6.f;
  };
}
