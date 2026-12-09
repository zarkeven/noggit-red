// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <QDateTime>
#include <QString>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class QWidget;
class World;

namespace Noggit::Integrations
{
  struct MapBackupInfo
  {
    QString folder_name;
    QString display_label;
    std::filesystem::path path;
    QDateTime created;
  };

  struct MapBackupResult
  {
    bool success = false;
    QString message;
    std::filesystem::path backup_path;
  };

  class MapBackupManager
  {
  public:
    static std::optional<std::filesystem::path> mapDirectory(std::string const& basename);
    static std::filesystem::path backupsDirectory(std::filesystem::path const& map_dir);

    static std::vector<MapBackupInfo> listBackups(std::string const& basename);

    //! `quiet`: no progress dialog (automatic backups while hosting a Live Session).
    static MapBackupResult createBackup(World* world, QWidget* parent, bool quiet = false);

    //! File inside a backup folder that marks it as made automatically (see pruneAutomaticBackups).
    static constexpr char const* AutoBackupMarker = ".noggit_auto_backup";
    //! Delete the oldest automatic backups of `basename` beyond `keep`; manual ones are never touched.
    static int pruneAutomaticBackups(std::string const& basename, int keep);
    static MapBackupResult restoreBackup(World* world
                                        , std::filesystem::path const& backup_dir
                                        , QWidget* parent);

    static QString makeBackupFolderName(QString const& basename, QDateTime const& when);
    static MapBackupInfo backupInfoFromPath(std::filesystem::path const& path);
  };
}
