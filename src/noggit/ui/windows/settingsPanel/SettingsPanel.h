// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <QMainWindow>

namespace Ui
{
  class SettingsPanel;
}

class QCheckBox;
class QComboBox;
class QLabel;
class QSlider;
class QSpinBox;
class QSettings;

namespace Noggit
{
  namespace Ui
  {
    class settings : public QMainWindow
    {
      Q_OBJECT
      QSettings* _settings;
      ::Ui::SettingsPanel* ui;
      QCheckBox* _asset_hot_reload = nullptr;
      QComboBox* _ground_effect_quality = nullptr;
      // Live Session: automatic backups while hosting
      QCheckBox* _auto_backup_enabled = nullptr;
      QSlider* _auto_backup_minutes = nullptr;
      QLabel* _auto_backup_label = nullptr;
      QSpinBox* _auto_backup_keep = nullptr;
      QCheckBox* _auto_backup_save_first = nullptr;
    public:
      settings(QWidget* parent = nullptr);
      void discard_changes();
      void save_changes();

    signals:
      void saved();
    };
  }
}
