// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/integrations/MapBackupManager.hpp>

#include <noggit/Log.h>
#include <noggit/MapTile.h>
#include <noggit/World.h>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/map_index.hpp>
#include <noggit/project/CurrentProject.hpp>
#include <noggit/rendering/WorldRender.hpp>

#include <ClientData.hpp>
#include <Listfile.hpp>

#include <QCoreApplication>
#include <QDate>
#include <QFileInfo>
#include <QImage>
#include <QLocale>
#include <QProgressDialog>

#include <algorithm>
#include <limits>
#include <QRegularExpression>
#include <QTime>

#include <algorithm>
#include <fstream>
#include <system_error>
#include <utility>

namespace Noggit::Integrations
{
  namespace
  {
    QString qpath(std::filesystem::path const& path)
    {
      return QString::fromStdString(path.string());
    }

    bool namesEqual(QString const& a, QString const& b)
    {
      return a.compare(b, Qt::CaseInsensitive) == 0;
    }

    bool isBackupsDirectoryName(QString const& name)
    {
      return namesEqual(name, QStringLiteral("backups"));
    }

    bool isMapBackupFile(QString const& filename, QString const& basename)
    {
      if (namesEqual(filename, basename + QStringLiteral(".wdt"))
          || namesEqual(filename, basename + QStringLiteral(".wdl")))
      {
        return true;
      }

      if (!filename.startsWith(basename, Qt::CaseInsensitive))
      {
        return false;
      }

      // ADTs (root/_tex0/_obj0/_obj1/_lod) plus the sibling WDTs (_lgt, _occ, _fogs, _mpv) so
      // point lights and other per-map data restore together with the terrain.
      return filename.endsWith(QStringLiteral(".adt"), Qt::CaseInsensitive)
          || (filename.startsWith(basename + QStringLiteral("_"), Qt::CaseInsensitive)
              && filename.endsWith(QStringLiteral(".wdt"), Qt::CaseInsensitive));
    }

    std::vector<std::filesystem::path> collectLiveMapFiles(std::filesystem::path const& map_dir
                                                          , QString const& basename)
    {
      std::vector<std::filesystem::path> files;
      std::error_code ec;
      for (auto const& entry : std::filesystem::directory_iterator(map_dir, ec))
      {
        if (ec)
        {
          break;
        }
        if (entry.is_directory(ec))
        {
          if (isBackupsDirectoryName(qpath(entry.path().filename())))
          {
            continue;
          }
          continue;
        }
        if (!entry.is_regular_file(ec))
        {
          continue;
        }

        QString const name = qpath(entry.path().filename());
        if (isMapBackupFile(name, basename))
        {
          files.push_back(entry.path());
        }
      }

      std::sort(files.begin(), files.end());
      return files;
    }

    std::vector<std::filesystem::path> collectRestoreFiles(std::filesystem::path const& backup_dir
                                                          , QString const& basename)
    {
      std::vector<std::filesystem::path> files;
      std::error_code ec;
      for (auto const& entry : std::filesystem::directory_iterator(backup_dir, ec))
      {
        if (ec || !entry.is_regular_file(ec))
        {
          continue;
        }

        QString const name = qpath(entry.path().filename());
        if (namesEqual(name, QStringLiteral("minimap.png"))
            || namesEqual(name, QStringLiteral(".gitignore")))
        {
          continue;
        }
        if (isMapBackupFile(name, basename))
        {
          files.push_back(entry.path());
        }
      }

      std::sort(files.begin(), files.end());
      return files;
    }

    void ensureBackupsGitignore(std::filesystem::path const& backups_dir)
    {
      std::error_code ec;
      std::filesystem::create_directories(backups_dir, ec);

      auto const gitignore = backups_dir / ".gitignore";
      if (std::filesystem::exists(gitignore, ec))
      {
        return;
      }

      std::ofstream out(gitignore, std::ios::binary | std::ios::trunc);
      if (out)
      {
        out << "*\n";
      }
    }

    bool copyFilesWithProgress(std::vector<std::filesystem::path> const& sources
                              , std::filesystem::path const& dest_dir
                              , QProgressDialog& progress
                              , int& value
                              , QString* error_out)
    {
      for (auto const& src : sources)
      {
        if (progress.wasCanceled())
        {
          if (error_out)
          {
            *error_out = QStringLiteral("Cancelled.");
          }
          return false;
        }

        auto const dest = dest_dir / src.filename();
        std::error_code ec;
        std::filesystem::copy_file(src, dest, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec)
        {
          if (error_out)
          {
            *error_out = QStringLiteral("Failed to copy %1: %2")
                           .arg(qpath(src.filename()), QString::fromStdString(ec.message()));
          }
          return false;
        }

        progress.setValue(++value);
        QCoreApplication::processEvents();
      }

      return true;
    }
  }

  std::optional<std::filesystem::path> MapBackupManager::mapDirectory(std::string const& basename)
  {
    auto* app = Noggit::Application::NoggitApplication::instance();
    if (!app || !app->hasClientData() || !app->clientData() || basename.empty())
    {
      return std::nullopt;
    }

    std::string const rel = "World\\Maps\\" + basename + "\\" + basename + ".wdt";
    std::filesystem::path const wdt(app->clientData()->getDiskPath(BlizzardArchive::Listfile::FileKey(rel)));
    auto dir = wdt.parent_path();
    if (std::filesystem::is_directory(dir))
    {
      return dir;
    }

    auto* project = Noggit::Project::CurrentProject::get();
    if (project)
    {
      auto fallback = std::filesystem::path(project->ProjectPath) / "World" / "Maps" / basename;
      if (std::filesystem::is_directory(fallback))
      {
        return fallback;
      }
    }

    if (!dir.empty())
    {
      return dir;
    }

    return std::nullopt;
  }

  std::filesystem::path MapBackupManager::backupsDirectory(std::filesystem::path const& map_dir)
  {
    return map_dir / "backups";
  }

  QString MapBackupManager::makeBackupFolderName(QString const& basename, QDateTime const& when)
  {
    QDate const date = when.date();
    QTime const time = when.time();
    int const h24 = time.hour();
    int h12 = h24 % 12;
    if (h12 == 0)
    {
      h12 = 12;
    }

    return QStringLiteral("%1__%2_%3_%4__%5_%6_%7")
      .arg(basename)
      .arg(date.month(), 2, 10, QChar('0'))
      .arg(date.day(), 2, 10, QChar('0'))
      .arg(date.year())
      .arg(h12)
      .arg(time.minute(), 2, 10, QChar('0'))
      .arg(h24 >= 12 ? QStringLiteral("pm") : QStringLiteral("am"));
  }

  MapBackupInfo MapBackupManager::backupInfoFromPath(std::filesystem::path const& path)
  {
    MapBackupInfo info;
    info.path = path;
    info.folder_name = qpath(path.filename());

    static QRegularExpression const re(
      QStringLiteral(R"(^.+__(\d{2})_(\d{2})_(\d{4})__(\d{1,2})_(\d{2})_(am|pm)(?:_(\d+))?$)")
      , QRegularExpression::CaseInsensitiveOption);

    QRegularExpressionMatch const match = re.match(info.folder_name);
    if (match.hasMatch())
    {
      int const month = match.captured(1).toInt();
      int const day = match.captured(2).toInt();
      int const year = match.captured(3).toInt();
      int const hour12 = match.captured(4).toInt();
      int const minute = match.captured(5).toInt();
      QString const ampm = match.captured(6).toLower();

      int hour24 = hour12 % 12;
      if (ampm == QStringLiteral("pm"))
      {
        hour24 += 12;
      }
      if (hour12 == 12)
      {
        hour24 = (ampm == QStringLiteral("pm")) ? 12 : 0;
      }

      QDateTime parsed(QDate(year, month, day), QTime(hour24, minute));
      if (parsed.isValid())
      {
        info.created = parsed;
        info.display_label = QLocale(QLocale::English).toString(
          parsed, QStringLiteral("MMM d, yyyy  h:mm AP"));
        if (!match.captured(7).isEmpty())
        {
          info.display_label += QStringLiteral(" (%1)").arg(match.captured(7));
        }
        return info;
      }
    }

    QFileInfo const fi(qpath(path));
    info.created = fi.lastModified();
    if (info.created.isValid())
    {
      info.display_label = QLocale(QLocale::English).toString(
        info.created, QStringLiteral("MMM d, yyyy  h:mm AP"));
    }
    else
    {
      info.display_label = info.folder_name;
    }
    return info;
  }

  std::vector<MapBackupInfo> MapBackupManager::listBackups(std::string const& basename)
  {
    std::vector<MapBackupInfo> backups;
    auto const map_dir = mapDirectory(basename);
    if (!map_dir)
    {
      return backups;
    }

    auto const backups_dir = backupsDirectory(*map_dir);
    std::error_code ec;
    if (!std::filesystem::is_directory(backups_dir, ec))
    {
      return backups;
    }

    for (auto const& entry : std::filesystem::directory_iterator(backups_dir, ec))
    {
      if (ec || !entry.is_directory(ec))
      {
        continue;
      }
      backups.push_back(backupInfoFromPath(entry.path()));
    }

    std::sort(backups.begin(), backups.end(), [](MapBackupInfo const& a, MapBackupInfo const& b) {
      if (a.created != b.created)
      {
        return a.created > b.created;
      }
      return a.folder_name > b.folder_name;
    });

    return backups;
  }

  int MapBackupManager::pruneAutomaticBackups(std::string const& basename, int keep)
  {
    std::vector<std::pair<std::filesystem::file_time_type, std::filesystem::path>> automatic;
    for (MapBackupInfo const& info : listBackups(basename))
    {
      std::error_code ec;
      if (!std::filesystem::exists(info.path / AutoBackupMarker, ec))
        continue;
      automatic.emplace_back(std::filesystem::last_write_time(info.path, ec), info.path);
    }
    if (static_cast<int>(automatic.size()) <= keep)
      return 0;

    std::sort(automatic.begin(), automatic.end()); // oldest first
    int removed = 0;
    for (std::size_t i = 0; i + static_cast<std::size_t>(std::max(keep, 0)) < automatic.size(); ++i)
    {
      std::error_code ec;
      std::filesystem::remove_all(automatic[i].second, ec);
      if (!ec)
        ++removed;
    }
    return removed;
  }

  MapBackupResult MapBackupManager::createBackup(World* world, QWidget* parent, bool quiet)
  {
    MapBackupResult result;
    if (!world)
    {
      result.message = QStringLiteral("No map loaded.");
      return result;
    }

    auto const map_dir = mapDirectory(world->basename);
    if (!map_dir)
    {
      result.message = QStringLiteral("Could not resolve the map directory.");
      return result;
    }
    if (!std::filesystem::is_directory(*map_dir))
    {
      result.message = QStringLiteral("Map directory does not exist:\n%1").arg(qpath(*map_dir));
      return result;
    }

    QString const basename = QString::fromStdString(world->basename);
    auto const files = collectLiveMapFiles(*map_dir, basename);
    if (files.empty())
    {
      result.message = QStringLiteral("No WDT, WDL, or ADT files found to back up.");
      return result;
    }

    auto const backups_dir = backupsDirectory(*map_dir);
    ensureBackupsGitignore(backups_dir);

    QString folder_name = makeBackupFolderName(basename, QDateTime::currentDateTime());
    auto dest = backups_dir / folder_name.toStdString();
    int suffix = 2;
    while (std::filesystem::exists(dest))
    {
      dest = backups_dir / (folder_name + QStringLiteral("_%1").arg(suffix++)).toStdString();
    }

    std::error_code create_ec;
    std::filesystem::create_directories(dest, create_ec);
    if (create_ec)
    {
      result.message = QStringLiteral("Could not create backup folder:\n%1")
                         .arg(QString::fromStdString(create_ec.message()));
      return result;
    }

    int const total = static_cast<int>(files.size()) + 1;
    QProgressDialog progress(QStringLiteral("Creating backup..."), QString(), 0, total, parent);
    progress.setWindowModality(quiet ? Qt::NonModal : Qt::WindowModal);
    // quiet: the dialog only drives the copy helper and never appears
    progress.setMinimumDuration(quiet ? std::numeric_limits<int>::max() : 0);
    progress.setCancelButton(nullptr);
    progress.setValue(0);

    QString copy_error;
    int value = 0;
    if (!copyFilesWithProgress(files, dest, progress, value, &copy_error))
    {
      std::error_code rm_ec;
      std::filesystem::remove_all(dest, rm_ec);
      result.message = copy_error;
      return result;
    }

    world->horizon.set_minimap(&world->mapIndex);
    auto const minimap_path = dest / "minimap.png";
    QImage const& minimap = world->horizon._qt_minimap;
    if (!minimap.isNull())
    {
      if (!minimap.save(qpath(minimap_path), "PNG"))
      {
        LogError << "Map backup: failed to write " << minimap_path.string() << std::endl;
      }
    }

    progress.setValue(total);

    result.success = true;
    result.backup_path = dest;
    result.message = QStringLiteral("Backup created: %1").arg(qpath(dest.filename()));
    return result;
  }

  MapBackupResult MapBackupManager::restoreBackup(World* world
                                                 , std::filesystem::path const& backup_dir
                                                 , QWidget* parent)
  {
    MapBackupResult result;
    if (!world)
    {
      result.message = QStringLiteral("No map loaded.");
      return result;
    }

    auto const map_dir = mapDirectory(world->basename);
    if (!map_dir || !std::filesystem::is_directory(*map_dir))
    {
      result.message = QStringLiteral("Could not resolve the live map directory.");
      return result;
    }

    std::error_code exists_ec;
    if (!std::filesystem::is_directory(backup_dir, exists_ec))
    {
      result.message = QStringLiteral("Backup folder does not exist.");
      return result;
    }

    QString const basename = QString::fromStdString(world->basename);
    auto const files = collectRestoreFiles(backup_dir, basename);
    if (files.empty())
    {
      result.message = QStringLiteral("This backup does not contain WDT, WDL, or ADT files.");
      return result;
    }

    QProgressDialog progress(QStringLiteral("Restoring backup..."), QString(), 0
                            , static_cast<int>(files.size()), parent);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setCancelButton(nullptr);
    progress.setValue(0);

    QString copy_error;
    int value = 0;
    if (!copyFilesWithProgress(files, *map_dir, progress, value, &copy_error))
    {
      result.message = copy_error;
      return result;
    }

    std::vector<TileIndex> loaded;
    for (MapTile* tile : world->mapIndex.loaded_tiles())
    {
      if (tile)
      {
        loaded.push_back(tile->index);
      }
    }

    for (TileIndex const& tile : loaded)
    {
      world->reload_tile(tile);
    }

    // Refresh in-memory WDL/lights too; otherwise the next save writes the pre-restore state back.
    world->horizon.reload_from_disk(world->basename);
    world->mapIndex.reloadPointLightsFromDisk();

    for (TileIndex const& tile : world->mapIndex.existingTiles())
    {
      world->renderer()->invalidateLodTile(tile);
    }

    world->horizon.set_minimap(&world->mapIndex);

    result.success = true;
    result.backup_path = backup_dir;
    result.message = QStringLiteral("Reverted to backup: %1 (reloaded %2 tile(s)).")
                       .arg(qpath(backup_dir.filename()))
                       .arg(static_cast<int>(loaded.size()));
    return result;
  }
}
