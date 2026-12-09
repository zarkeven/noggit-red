// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/Log.h>
#include <noggit/Branding.hpp>
#include <noggit/MapHeaders.h>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/rendering/GroundEffectQuality.hpp>
#include <noggit/ui/FramelessWindow.hpp>
#include <noggit/ui/windows/settingsPanel/SettingsPanel.h>

#include <ClientData.hpp>

#include <QDir>
#include <QtCore/QSettings>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QBoxLayout>
#include <QtWidgets/QSlider>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtCore/QSignalBlocker>

#ifdef USE_MYSQL_UID_STORAGE
#include <mysql/mysql.h>
#endif

#include <ui_SettingsPanel.h>

#include <filesystem>
#include <sstream>


namespace
{
  void populate_epsilon_export_map_combo (::Ui::SettingsPanel* ui, QSettings* settings)
  {
    QString const saved = settings->value ("integrations/epsilon_export_map").toString().trimmed();
    QStringList names;

    if (auto* app = Noggit::Application::NoggitApplication::instance();
        app && app->hasClientData())
    {
      BlizzardArchive::ClientData* const cd = app->clientData();
      std::filesystem::path const maps_dir = std::filesystem::path (cd->projectPath()) / "world" / "maps";
      std::error_code ec;
      if (std::filesystem::is_directory (maps_dir, ec) && !ec)
      {
        for (auto const& ent : std::filesystem::directory_iterator (maps_dir, ec))
        {
          if (ec || !ent.is_directory())
            continue;

          std::string const name = ent.path().filename().string();
          std::filesystem::path const wdt = ent.path() / (name + ".wdt");
          std::filesystem::path const lgt = ent.path() / (name + "_lgt.wdt");
          if (std::filesystem::is_regular_file (wdt, ec) || std::filesystem::is_regular_file (lgt, ec))
            names.append (QString::fromStdString (name));
        }
      }
    }

    names.sort (Qt::CaseInsensitive);
    names.removeDuplicates();
    if (!saved.isEmpty() && !names.contains (saved, Qt::CaseInsensitive))
      names.prepend (saved);

    QSignalBlocker const blocker (ui->_epsilon_export_map_combo);
    ui->_epsilon_export_map_combo->clear();
    ui->_epsilon_export_map_combo->addItems (names);
    if (!saved.isEmpty())
      ui->_epsilon_export_map_combo->setCurrentText (saved);
  }
}

namespace Noggit
{
  namespace Ui
  {
    settings::settings(QWidget *parent) : QMainWindow(parent, Qt::Window), _settings(new QSettings(this))
    {
      auto body = new QWidget(this);
      ui = new ::Ui::SettingsPanel;
      ui->setupUi(body);
      setCentralWidget(body);
      setWindowTitle("Settings");

      // dev QOL, selecting another tab when editing the UI file makes it the default
      ui->tabWidget->setCurrentWidget(ui->tab_appearance);

      // Live Session: automatic world backups while this editor is the session host.
      if (auto* prefs = qobject_cast<QBoxLayout*>(ui->tab_preferences->layout()))
      {
        auto* group = new QGroupBox(tr("Live Session"), ui->tab_preferences);
        auto* form = new QFormLayout(group);

        _auto_backup_enabled = new QCheckBox(tr("Back up the world automatically while I am the session host"), group);
        _auto_backup_enabled->setToolTip(tr("Copies the map's WDT, WDL and ADT files into the map's backups folder "
                                            "(World && Git > Revert to Backup lists them). Skipped when nothing "
                                            "on disk changed since the last backup."));
        form->addRow(_auto_backup_enabled);

        auto* slider_row = new QWidget(group);
        auto* slider_layout = new QHBoxLayout(slider_row);
        slider_layout->setContentsMargins(0, 0, 0, 0);
        _auto_backup_minutes = new QSlider(Qt::Horizontal, slider_row);
        _auto_backup_minutes->setRange(1, 180); // 1 minute .. 3 hours
        _auto_backup_minutes->setSingleStep(1);
        _auto_backup_minutes->setPageStep(15);
        _auto_backup_minutes->setTickInterval(30);
        _auto_backup_minutes->setTickPosition(QSlider::TicksBelow);
        _auto_backup_label = new QLabel(slider_row);
        _auto_backup_label->setMinimumWidth(110);
        slider_layout->addWidget(_auto_backup_minutes, 1);
        slider_layout->addWidget(_auto_backup_label);
        form->addRow(tr("Backup every"), slider_row);
        auto update_label = [this](int minutes)
        {
          int const h = minutes / 60;
          int const m = minutes % 60;
          QString text;
          if (h && m)
            text = tr("%1 h %2 min").arg(h).arg(m);
          else if (h)
            text = h == 1 ? tr("1 hour") : tr("%1 hours").arg(h);
          else
            text = m == 1 ? tr("1 minute") : tr("%1 minutes").arg(m);
          _auto_backup_label->setText(text);
        };
        connect(_auto_backup_minutes, &QSlider::valueChanged, this, update_label);

        _auto_backup_keep = new QSpinBox(group);
        _auto_backup_keep->setRange(1, 500);
        _auto_backup_keep->setToolTip(tr("Older automatic backups are deleted. Backups you make yourself are never deleted."));
        form->addRow(tr("Keep the last"), _auto_backup_keep);

        _auto_backup_save_first = new QCheckBox(tr("Save changed tiles first (sends the save to everyone)"), group);
        _auto_backup_save_first->setToolTip(tr("Without this, a backup holds the map as last saved; unsaved session "
                                               "edits stay on the server until someone saves."));
        form->addRow(_auto_backup_save_first);

        auto enable_rows = [this](bool on)
        {
          _auto_backup_minutes->setEnabled(on);
          _auto_backup_keep->setEnabled(on);
          _auto_backup_save_first->setEnabled(on);
        };
        connect(_auto_backup_enabled, &QCheckBox::toggled, this, enable_rows);

        // above the trailing spacer, if the tab has one
        int index = prefs->count();
        if (index > 0 && prefs->itemAt(index - 1)->spacerItem())
          --index;
        prefs->insertWidget(index, group);
      }

      // Asset hot-reload (off by default): inserted right under the MCLQ export row of the same form.
      {
        QWidget* const mclq = ui->_use_mclq_liquids_export;
        for (auto* form : mclq->parentWidget()->findChildren<QFormLayout*>())
        {
          int row = -1;
          QFormLayout::ItemRole role;
          form->getWidgetPosition(mclq, &row, &role);
          if (row < 0)
            continue;

          _asset_hot_reload = new QCheckBox(mclq->parentWidget());
          _asset_hot_reload->setToolTip(tr("Watch project overlay files and reload models/textures when they change on disk. "
                                           "Experimental; leave off unless you are iterating on assets."));
          form->insertRow(row + 1, new QLabel(tr("Hot-reload edited M2/WMO/BLP files"), mclq->parentWidget()), _asset_hot_reload);
          break;
        }
        if (!_asset_hot_reload)
          LogError << "Settings: could not place the asset hot-reload checkbox." << std::endl;
      }

      // Ground clutter quality: a label / stretch / combo row right under "View Distance",
      // laid out like the rows around it.
      {
        QWidget* const parent = ui->_view_distance->parentWidget();
        int const index = ui->verticalLayout_31->indexOf(ui->horizontalLayout_53);

        _ground_effect_quality = new QComboBox(parent);
        for (auto const& quality : Noggit::Rendering::ground_effect_qualities)
        {
          _ground_effect_quality->addItem(
            tr("%1 (%2% density, %3 yards)").arg(tr(quality.name))
              .arg(static_cast<int>(quality.density * 100.f + 0.5f)).arg(quality.distance));
        }
        _ground_effect_quality->setToolTip(tr("How dense ground effects (grass and other detail doodads) are and how far "
                                              "from the camera they are drawn."));

        auto* row = new QHBoxLayout;
        row->addWidget(new QLabel(tr("Ground Clutter"), parent));
        row->addStretch();
        row->addWidget(_ground_effect_quality);
        ui->verticalLayout_31->insertLayout(index >= 0 ? index + 1 : ui->verticalLayout_31->count(), row);
      }

      auto titlebar = new QWidget(this);
      setupFramelessWindow(titlebar, this, minimumSize(), maximumSize(), false);
      setMenuWidget(titlebar);

      setWindowFlags(windowFlags() | Qt::Tool | Qt::WindowStaysOnTopHint);

      connect(ui->importPathField, &QLineEdit::textChanged, [&](QString value)
              {
                _settings->setValue("project/import_file", value);
              }
      );


      connect(ui->importPathField_browse, &QPushButton::clicked, [=]
              {
                auto result(QFileDialog::getOpenFileName(
                    nullptr, "Import File Path", ui->importPathField->text()));

                if (!result.isNull())
                {
                  ui->importPathField->setText(result);
                }
              }
      );

      connect(ui->wmvLogPathField, &QLineEdit::textChanged, [&](QString value)
              {
                _settings->setValue("project/wmv_log_file", value);
              }
      );


      connect(ui->wmvLogPathField_browse, &QPushButton::clicked, [=]
              {
                auto result(QFileDialog::getOpenFileName(
                    nullptr, "WMV Log Path", ui->wmvLogPathField->text()));

                if (!result.isNull())
                {
                  ui->wmvLogPathField->setText(result);
                }
              }
      );

      connect(ui->_epsilon_patches_path_browse, &QPushButton::clicked, [=]
              {
                QString const start = ui->_epsilon_patches_path_field->text();
                auto result(QFileDialog::getExistingDirectory(
                    nullptr, "Epsilon Patches directory", start.isEmpty() ? QDir::homePath() : start));

                if (!result.isNull())
                  ui->_epsilon_patches_path_field->setText(result);
              }
      );

      connect(ui->_epsilon_patches_path_field, &QLineEdit::textChanged, [&](QString value)
              {
                _settings->setValue("integrations/epsilon_patches_path", value);
              }
      );

      connect(ui->_epsilon_patch_name_field, &QLineEdit::textChanged, [&](QString value)
              {
                _settings->setValue("integrations/epsilon_patch_name", value);
              }
      );

      connect(ui->_epsilon_export_map_combo, &QComboBox::currentTextChanged, [&](QString value)
              {
                _settings->setValue("integrations/epsilon_export_map", value.trimmed());
              }
      );

      connect(ui->_mapupconverter_path_field, &QLineEdit::textChanged, [&](QString value)
              {
                _settings->setValue("integrations/mapupconverter_path", value.trimmed());
              }
      );

      connect(ui->_mapupconverter_path_browse, &QPushButton::clicked, [=]
              {
                QString const start = ui->_mapupconverter_path_field->text();
                auto result(QFileDialog::getOpenFileName(
                    nullptr, "MapUpconverter executable or folder", start.isEmpty() ? QDir::homePath() : start,
                    "Executable (*.exe);;All files (*)"));

                if (result.isNull())
                {
                  result = QFileDialog::getExistingDirectory(
                      nullptr, "MapUpconverter install folder", start.isEmpty() ? QDir::homePath() : start);
                }

                if (!result.isNull())
                  ui->_mapupconverter_path_field->setText(result);
              }
      );

      connect(ui->_ingame_live_preview_idle_sec, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
              [&](double value)
              {
                _settings->setValue("map_view/ingame_live_preview_stroke_sec", value);
              }
      );

      connect(ui->_checkout_integration_cb, &QCheckBox::toggled, [&](bool value)
              {
                _settings->setValue("integrations/checkout_enabled", value);
                ui->_checkout_offline_mode_cb->setEnabled(value);
              }
      );

      connect(ui->_checkout_offline_mode_cb, &QCheckBox::toggled, [&](bool value)
              {
                _settings->setValue("integrations/checkout_offline_mode", value);
              }
      );

      connect(ui->_github_username_field, &QLineEdit::textChanged, [&](QString value)
              {
                _settings->setValue("integrations/github_username", value.trimmed());
              }
      );

      connect(ui->_github_pat_field, &QLineEdit::textChanged, [&](QString value)
              {
                _settings->setValue("integrations/github_pat", value);
              }
      );

#ifdef USE_MYSQL_UID_STORAGE
      ui->MySQL_box->setEnabled(true);
      ui->MySQL_box->setCheckable(true);
      ui->mysql_warning->setVisible(false);
#endif

      ui->_theme->addItem("System");

      QDir theme_dir = QDir("./themes/");
      if (theme_dir.exists())
      {
        for (auto dir : theme_dir.entryList(QDir::AllDirs | QDir::NoDotAndDotDot))
        {
          if (QDir(theme_dir.path() + "/" + dir).exists("theme.qss"))
          {
            ui->_theme->addItem(dir);
          }
        }
      }
      else
      {
        LogError
            << "Failed to load themes. The \"themes/\" folder does not exist in Noggit directory. Using system theme."
            << std::endl;
      }

      connect(ui->_theme, &QComboBox::currentTextChanged, [&](QString s)
              {
                if (s == "System")
                {
                  qApp->setStyleSheet("");
                  return;
                }

                auto sstream = std::stringstream();
                sstream << "./themes/" << s.toStdString() << "/theme.qss";

                QFile file(sstream.str().c_str());
                if (file.open(QFile::ReadOnly))
                {
                  QString style_sheet = QLatin1String(file.readAll());
                  QString style_sheet_fixed = style_sheet.replace("@rpath", QCoreApplication::applicationDirPath());

                  if (style_sheet_fixed.endsWith("/"))
                    style_sheet_fixed.chop(1);
                  else if (style_sheet_fixed.endsWith("\\"))
                    style_sheet_fixed.chop(2);

                  qApp->setStyleSheet(style_sheet_fixed);
                }
              }
      );

      connect(ui->_fps_limit_slider, &QSlider::valueChanged, [&](int value)
              {
                  ui->_fps_limit_current_label->setText(
                      QString(tr("FPS limitation, current : %1")).arg(value));
              });

      connect(ui->_adt_unload_dist, qOverload<int>(&QSpinBox::valueChanged)
          , [&](int v)
          {
              QSignalBlocker const blocker(ui->_adt_loading_radius);
              ui->_adt_loading_radius->setMaximum(v - 1);
          });

      connect(ui->_adt_loading_radius, qOverload<int>(&QSpinBox::valueChanged)
          , [&](int v)
          {
              QSignalBlocker const blocker(ui->_adt_unload_dist);
              ui->_adt_unload_dist->setMinimum(v + 1);
          });

      ui->_wireframe_color->setColor(Qt::white);
      ui->_brush_cursor_inner_color->setColor(Qt::white);
      ui->_brush_cursor_outer_color->setColor(Qt::red);

      connect(ui->saveButton, &QPushButton::clicked, [this]
              {
                hide();
                save_changes();
              }
      );

      connect(ui->discardButton, &QPushButton::clicked, [this]
              {
                hide();
                discard_changes();
              }
      );

      connect(ui->mysql_connect_test, &QPushButton::clicked, [this]
          {
              save_changes();
              #ifdef USE_MYSQL_UID_STORAGE
              mysql::testConnection();
              #endif
          }
      );

      // load the values in the fields
      discard_changes();

      // ui->_adt_loading_radius->setMaximum(ui->_adt_unload_dist->value() - 1);
      // ui->_adt_unload_dist->setMinimum(ui->_adt_loading_radius->value() + 1);
    }

    void settings::discard_changes()
    {
      ui->importPathField->setText(_settings->value("project/import_file", "import.txt").toString());
      ui->wmvLogPathField->setText(_settings->value("project/wmv_log_file").toString());
      ui->_view_distance->setValue(_settings->value("view_distance", kModernViewDistanceYards).toFloat());
      ui->_fov->setValue(_settings->value("fov", 54.f).toFloat());
      if (_ground_effect_quality)
        _ground_effect_quality->setCurrentIndex(
          _settings->value("ground_effect_quality", Noggit::Rendering::default_ground_effect_quality).toInt());
      ui->_undock_tool_properties->setChecked(
          _settings->value("undock_tool_properties/enabled", true).toBool());
      ui->_undock_small_texture_palette->setChecked(
          _settings->value("undock_small_texture_palette/enabled", true).toBool());
      ui->_vsync_cb->setChecked(_settings->value("vsync", false).toBool());
      ui->_anti_aliasing_cb->setChecked(_settings->value("anti_aliasing", false).toBool());
      ui->_fullscreen_cb->setChecked(_settings->value("fullscreen", false).toBool());
      ui->_background_fps_limit_cb->setChecked(_settings->value("background_fps_limit", true).toBool());
      ui->_directional_light_cb->setChecked(_settings->value("directional_lightning", true).toBool());
      ui->_local_lightning_cb->setChecked(_settings->value("local_lightning", true).toBool());
      ui->_adt_unload_dist->setValue(_settings->value("unload_dist", 5).toInt());
      ui->_adt_unload_check_interval->setValue(_settings->value("unload_interval", 30).toInt());
      ui->_adt_loading_radius->setValue(_settings->value("loading_radius", 2).toInt());
      ui->_uid_cb->setChecked(_settings->value("uid_startup_check", true).toBool());
      ui->_load_fav_cb->setChecked(_settings->value("auto_load_fav_project", true).toBool());
      ui->_systemWindowFrame->setChecked(_settings->value("systemWindowFrame", true).toBool());
      ui->_nativeMenubar->setChecked(_settings->value("nativeMenubar", true).toBool());
      ui->_classic_split_terrain_tools->setChecked(_settings->value(QStringLiteral("terrain_tools/classic_split"), false).toBool());
      {
        bool const load_log = _settings->value("additional_file_loading_log", false).toBool()
                           || _settings->value("load_trace", false).toBool();
        ui->_additional_file_loading_log->setChecked(load_log);
      }
      ui->_keyboard_locale->setCurrentText(_settings->value("keyboard_locale", "QWERTY").toString());
      ui->_use_mclq_liquids_export->setChecked(_settings->value("use_mclq_liquids_export", false).toBool());
      if (_asset_hot_reload)
        _asset_hot_reload->setChecked(_settings->value("asset_hot_reload", false).toBool());
      if (_auto_backup_enabled)
      {
        _auto_backup_enabled->setChecked(_settings->value("collab/auto_backup_enabled", true).toBool());
        _auto_backup_minutes->setValue(_settings->value("collab/auto_backup_minutes", 30).toInt());
        emit _auto_backup_minutes->valueChanged(_auto_backup_minutes->value()); // refresh the label
        _auto_backup_keep->setValue(_settings->value("collab/auto_backup_keep", 50).toInt());
        _auto_backup_save_first->setChecked(_settings->value("collab/auto_backup_save_first", false).toBool());
        emit _auto_backup_enabled->toggled(_auto_backup_enabled->isChecked());
      }
      ui->_theme->setCurrentText(_settings->value("theme", "Dark").toString());
      ui->_modern_features->setChecked(_settings->value("modern_features", false).toBool());
      ui->_use_windows_ink->setChecked(_settings->value("tablet/use_windows_ink", true).toBool());
      ui->_tablet_pressure_strength->setChecked(_settings->value("tablet/pressure_strength", true).toBool());
      ui->_discord_rich_presence_cb->setChecked(_settings->value("integrations/discord_rich_presence", false).toBool());
      ui->_discord_app_id_field->setText(_settings->value("integrations/discord_app_id", "959654402141085748").toString());
      ui->_discord_large_image_key_field->setText(_settings->value("integrations/discord_large_image_key", "").toString());
      ui->_discord_large_image_text_field->setText(_settings->value("integrations/discord_large_image_text", Noggit::Branding::product_name).toString());

      ui->_epsilon_integration_cb->setChecked(_settings->value("integrations/epsilon_enabled", false).toBool());
      ui->_epsilon_patches_path_field->setText(_settings->value("integrations/epsilon_patches_path").toString());
      ui->_epsilon_patch_name_field->setText(_settings->value("integrations/epsilon_patch_name").toString());
      populate_epsilon_export_map_combo (ui, _settings);
      ui->_epsilon_starting_fdid_field->setValue(_settings->value("integrations/epsilon_starting_fdid", 5000000).toInt());
      ui->_epsilon_wdt_fdid_field->setValue(_settings->value("integrations/epsilon_wdt_fdid", 0).toInt());

      ui->_mapupconverter_path_field->setText(_settings->value("integrations/mapupconverter_path").toString());
      ui->_ingame_live_preview_idle_sec->setValue(
        _settings->value("map_view/ingame_live_preview_stroke_sec", 0.5).toDouble());

      ui->_checkout_integration_cb->setChecked(_settings->value("integrations/checkout_enabled", false).toBool());
      ui->_checkout_offline_mode_cb->setChecked(_settings->value("integrations/checkout_offline_mode", false).toBool());
      ui->_checkout_offline_mode_cb->setEnabled(ui->_checkout_integration_cb->isChecked());
      ui->_github_username_field->setText(_settings->value("integrations/github_username").toString());
      ui->_github_pat_field->setText(_settings->value("integrations/github_pat").toString());

      ui->assetBrowserBgCol->setColor(_settings->value("assetBrowser/background_color",
        QVariant::fromValue(QColor(127, 127, 127))).value<QColor>());
      ui->assetBrowserDiffuseLight->setColor(_settings->value("assetBrowser/diffuse_light",
        QVariant::fromValue(QColor::fromRgbF(1.0f, 0.532352924f, 0.0f))).value<QColor>());

      ui->assetBrowserAmbientLight->setColor(_settings->value("assetBrowser/ambient_light",
        QVariant::fromValue(QColor::fromRgbF(0.407770514f, 0.508424163f, 0.602650642f))).value<QColor>());

      ui->assetBrowserCopyToClipboard->setChecked(_settings->value("assetBrowser/copy_to_clipboard", true).toBool());
      ui->assetBrowserDefaultModel->setText(_settings->value("assetBrowser/default_model",
                                     "world/wmo/azeroth/human/buildings/human_farm/farm.wmo").toString());
      ui->assetBrowserMoveSensitivity->setValue(_settings->value("assetBrowser/move_sensitivity", 15.0f).toFloat());
      ui->assetBrowserRenderAssetPreview->setChecked(_settings->value("assetBrowser/render_asset_preview", false).toBool());

      ui->_m2_aabb_2->setChecked(_settings->value("render/m2_aabb", false).toBool());
      ui->_m2_coll_bb->setChecked(_settings->value("render/m2_coll_bb", false).toBool());
      ui->_wmo_aabb->setChecked(_settings->value("render/wmo_aabb", false).toBool());
      ui->_wmo_group_bounds->setChecked(_settings->value("render/wmo_groups_bounds", false).toBool());


#ifdef USE_MYSQL_UID_STORAGE
      ui->MySQL_box->setChecked (_settings->value ("project/mysql/enabled").toBool());

      auto server_str = _settings->value("project/mysql/server", "127.0.0.1").toString();
      auto user_str = _settings->value("project/mysql/user", "127.0.0.1").toString();
      auto pwd_str = _settings->value("project/mysql/pwd", "127.0.0.1").toString();
      auto db_str = _settings->value("project/mysql/db", "127.0.0.1").toString();
      auto port_int = _settings->value("project/mysql/port", "127.0.0.1").toInt();

      // set some default
      if (server_str.isEmpty())
          server_str = "127.0.0.1";
      if (user_str.isEmpty())
          user_str = "root";
      if (pwd_str.isEmpty())
          pwd_str = "root";
      if (db_str.isEmpty())
          db_str = "noggit";
      if (!port_int)
          port_int = 3306;

      ui->_mysql_server_field->setText (server_str);
      ui->_mysql_user_field->setText(user_str);
      ui->_mysql_pwd_field->setText (pwd_str);
      ui->_mysql_db_field->setText (db_str);
      ui->_mysql_port_field->setValue (port_int);
#endif

      bool wireframe_type = _settings->value("wireframe/type", false).toBool();

      if (wireframe_type)
      {
        ui->radio_wire_cursor->setChecked(true);
      }
      else
      {
        ui->radio_wire_full->setChecked(true);
      }

      ui->_wireframe_radius->setValue(_settings->value("wireframe/radius", 1.5f).toFloat());
      ui->_wireframe_width->setValue(_settings->value("wireframe/width", 1.f).toFloat());
      ui->_wireframe_color->setColor(_settings->value("wireframe/color").value<QColor>());
      ui->_brush_cursor_inner_color->setColor(
        _settings->value("brush_cursor/inner_color", QColor(255, 255, 255)).value<QColor>());
      ui->_brush_cursor_outer_color->setColor(
        _settings->value("brush_cursor/outer_color", QColor(255, 0, 0)).value<QColor>());
      ui->_fps_limit_slider->setValue(_settings->value("fps_limit", 60).toInt());
    }

    void settings::save_changes()
    {
      _settings->setValue("project/import_file", ui->importPathField->text());
      _settings->setValue("project/wmv_log_file", ui->wmvLogPathField->text());
      _settings->setValue("view_distance", ui->_view_distance->value());
      _settings->setValue("fov", ui->_fov->value());
      if (_ground_effect_quality)
        _settings->setValue("ground_effect_quality", _ground_effect_quality->currentIndex());
      _settings->setValue("undock_tool_properties/enabled", ui->_undock_tool_properties->isChecked());
      _settings->setValue("undock_small_texture_palette/enabled",
                          ui->_undock_small_texture_palette->isChecked());
      _settings->setValue("vsync", ui->_vsync_cb->isChecked());
      _settings->setValue("anti_aliasing", ui->_anti_aliasing_cb->isChecked());
      _settings->setValue("fullscreen", ui->_fullscreen_cb->isChecked());
      _settings->setValue("background_fps_limit", ui->_background_fps_limit_cb->isChecked());
      _settings->setValue("directional_lightning", ui->_directional_light_cb->isChecked());
      _settings->setValue("local_lightning", ui->_local_lightning_cb->isChecked());
      _settings->setValue("unload_dist", ui->_adt_unload_dist->value());
      _settings->setValue("unload_interval", ui->_adt_unload_check_interval->value());
      _settings->setValue("loading_radius", ui->_adt_loading_radius->value());
      _settings->setValue("uid_startup_check", ui->_uid_cb->isChecked());
      _settings->setValue("auto_load_fav_project", ui->_load_fav_cb->isChecked());
      {
        bool const load_log = ui->_additional_file_loading_log->isChecked();
        _settings->setValue("additional_file_loading_log", load_log);
        _settings->setValue("load_trace", load_log);
      }
      _settings->setValue("keyboard_locale", ui->_keyboard_locale->currentText());
      _settings->setValue("systemWindowFrame", ui->_systemWindowFrame->isChecked());
      _settings->setValue("nativeMenubar", ui->_nativeMenubar->isChecked());
      _settings->setValue("classicUI", ui->_classic_ui->isChecked());
      _settings->setValue(QStringLiteral("terrain_tools/classic_split"), ui->_classic_split_terrain_tools->isChecked());
      _settings->setValue("modern_features", ui->_modern_features->isChecked());
      _settings->setValue("tablet/use_windows_ink", ui->_use_windows_ink->isChecked());
      _settings->setValue("tablet/pressure_strength", ui->_tablet_pressure_strength->isChecked());
      _settings->setValue("use_mclq_liquids_export", ui->_use_mclq_liquids_export->isChecked());
      if (_asset_hot_reload)
        _settings->setValue("asset_hot_reload", _asset_hot_reload->isChecked());
      if (_auto_backup_enabled)
      {
        _settings->setValue("collab/auto_backup_enabled", _auto_backup_enabled->isChecked());
        _settings->setValue("collab/auto_backup_minutes", _auto_backup_minutes->value());
        _settings->setValue("collab/auto_backup_keep", _auto_backup_keep->value());
        _settings->setValue("collab/auto_backup_save_first", _auto_backup_save_first->isChecked());
      }
      _settings->setValue("integrations/discord_rich_presence", ui->_discord_rich_presence_cb->isChecked());
      _settings->setValue("integrations/discord_app_id", ui->_discord_app_id_field->text());
      _settings->setValue("integrations/discord_large_image_key", ui->_discord_large_image_key_field->text());
      _settings->setValue("integrations/discord_large_image_text", ui->_discord_large_image_text_field->text());

      _settings->setValue("integrations/epsilon_enabled", ui->_epsilon_integration_cb->isChecked());
      _settings->setValue("integrations/epsilon_patches_path", ui->_epsilon_patches_path_field->text());
      _settings->setValue("integrations/epsilon_patch_name", ui->_epsilon_patch_name_field->text());
      _settings->setValue("integrations/epsilon_export_map", ui->_epsilon_export_map_combo->currentText().trimmed());
      _settings->setValue("integrations/epsilon_starting_fdid", ui->_epsilon_starting_fdid_field->value());
      _settings->setValue("integrations/epsilon_wdt_fdid", ui->_epsilon_wdt_fdid_field->value());
      _settings->setValue("integrations/mapupconverter_path", ui->_mapupconverter_path_field->text().trimmed());
      _settings->setValue("map_view/ingame_live_preview_stroke_sec", ui->_ingame_live_preview_idle_sec->value());

      _settings->setValue("integrations/checkout_enabled", ui->_checkout_integration_cb->isChecked());
      _settings->setValue("integrations/checkout_offline_mode", ui->_checkout_offline_mode_cb->isChecked());
      _settings->setValue("integrations/github_username", ui->_github_username_field->text().trimmed());
      _settings->setValue("integrations/github_pat", ui->_github_pat_field->text());

#ifdef USE_MYSQL_UID_STORAGE
      _settings->setValue ("project/mysql/enabled", ui->MySQL_box->isChecked());
      _settings->setValue ("project/mysql/server", ui->_mysql_server_field->text());
      _settings->setValue ("project/mysql/user", ui->_mysql_user_field->text());
      _settings->setValue ("project/mysql/pwd", ui->_mysql_pwd_field->text());
      _settings->setValue ("project/mysql/db", ui->_mysql_db_field->text());
      _settings->setValue ("project/mysql/port", ui->_mysql_port_field->text());
#endif

      _settings->setValue("wireframe/type", ui->radio_wire_cursor->isChecked());
      _settings->setValue("wireframe/radius", ui->_wireframe_radius->value());
      _settings->setValue("wireframe/width", ui->_wireframe_width->value());
      _settings->setValue("wireframe/color", ui->_wireframe_color->color());
      _settings->setValue("brush_cursor/inner_color", ui->_brush_cursor_inner_color->color());
      _settings->setValue("brush_cursor/outer_color", ui->_brush_cursor_outer_color->color());
      _settings->setValue("theme", ui->_theme->currentText());
      _settings->setValue("assetBrowser/background_color", ui->assetBrowserBgCol->color());
      _settings->setValue("assetBrowser/diffuse_light", ui->assetBrowserDiffuseLight->color());
      _settings->setValue("assetBrowser/ambient_light", ui->assetBrowserAmbientLight->color());
      _settings->setValue("assetBrowser/copy_to_clipboard", ui->assetBrowserCopyToClipboard->isChecked());
      _settings->setValue("assetBrowser/default_model", ui->assetBrowserDefaultModel->text());
      _settings->setValue("assetBrowser/move_sensitivity", ui->assetBrowserMoveSensitivity->value());
      _settings->setValue("assetBrowser/render_asset_preview", ui->assetBrowserRenderAssetPreview->isChecked());
      _settings->setValue("fps_limit", ui->_fps_limit_slider->value());

      _settings->setValue("render/m2_aabb", ui->_m2_aabb_2->isChecked());
      _settings->setValue("render/m2_coll_bb", ui->_m2_coll_bb->isChecked());
      _settings->setValue("render/wmo_aabb", ui->_wmo_aabb->isChecked());
      _settings->setValue("render/wmo_groups_bounds", ui->_wmo_group_bounds->isChecked());

      _settings->sync();

      // calls MapView::onSettingsSave()
      emit saved();
    }
  }
}
