// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/project/WowExportListfileDownload.hpp>

#include <ClientData.hpp>
#include <noggit/Log.h>

#include <QEventLoop>
#include <QIcon>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QTimer>
#include <QtGlobal>
#include <QUrl>
#include <QWidget>

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace Noggit::Project
{
  namespace
  {
    bool body_looks_like_listfile_csv (QByteArray const& data, QString* error_message)
    {
      if (data.size() < 64)
      {
        if (error_message)
          *error_message = QStringLiteral("Response too small to be a listfile.");
        return false;
      }

      QByteArray view = data;
      if (view.startsWith("\xef\xbb\xbf"))
        view = view.mid(3);

      QString const view_text = QString::fromUtf8(view);
      if (view_text.startsWith("<!DOCTYPE", Qt::CaseInsensitive) || view_text.startsWith("<html", Qt::CaseInsensitive)
          || view_text.startsWith("<!doctype", Qt::CaseInsensitive))
      {
        if (error_message)
          *error_message = QStringLiteral("Server returned HTML, not CSV (check build slug and URL).");
        return false;
      }

      int i = 0;
      while (i < view.size() && (view[i] == '\r' || view[i] == '\n' || std::isspace (static_cast<unsigned char>(view[i]))))
        ++i;

      int j = i;
      while (j < view.size() && std::isdigit (static_cast<unsigned char>(view[j])))
        ++j;

      if (j == i || j >= view.size() || view[j] != ';')
      {
        if (error_message)
          *error_message = QStringLiteral("Response is not listfile CSV (expected `id;path` on first line).");
        return false;
      }

      return true;
    }

    QString build_url (QString const& url_template, QString const& build_slug)
    {
      QString t = url_template;
      bool const needs_slug = t.contains(QStringLiteral("%s")) || t.contains(QStringLiteral("%1"));
      if (!needs_slug)
        return t;

      if (t.contains(QStringLiteral("%s")))
        t.replace(QStringLiteral("%s"), build_slug, Qt::CaseSensitive);
      else
        t = t.arg(build_slug);
      return t;
    }

    bool ascii_iequals (std::string const& a, std::string const& b)
    {
      if (a.size() != b.size())
        return false;
      for (std::size_t i = 0; i < a.size(); ++i)
      {
        if (std::tolower (static_cast<unsigned char>(a[i]))
            != std::tolower (static_cast<unsigned char>(b[i])))
          return false;
      }
      return true;
    }

    bool skip_project_listfile_path (std::filesystem::path const& relative)
    {
      auto const ext = relative.extension().string();
      // .noggit_tmp / .tmp: in-flight atomic saves (ADT/DB2) left behind by a crash.
      if (ext == ".noggitproj" || ext == ".json" || ext == ".ini" || ext == ".noggit_tmp" || ext == ".tmp")
        return true;

      auto const filename = relative.filename().string();
      if (ascii_iequals (filename, "listfile.csv")
          || ascii_iequals (filename, "log.txt")
          || ascii_iequals (filename, "community-listfile.csv"))
        return true;

      return false;
    }

    //! Project-assigned rows (FileDataID >= kCustomListfileFileDataIdBase) from an existing CSV,
    //! each newline-prefixed, so a fresh download can keep them (e.g. the `_lgt.wdt` id the WDT uses).
    QByteArray preserved_custom_rows (std::filesystem::path const& csv)
    {
      QByteArray rows;
      std::ifstream in (csv, std::ios::binary);
      std::string line;
      while (in && std::getline (in, line))
      {
        if (!line.empty() && line.back() == '\r')
          line.pop_back();
        if (line.find (';') == std::string::npos)
          continue;
        if (std::strtoul (line.c_str(), nullptr, 10) < kCustomListfileFileDataIdBase)
          continue;
        rows.append ('\n');
        rows.append (line.c_str(), static_cast<int> (line.size()));
      }
      return rows;
    }

    bool listfile_looks_populated (std::filesystem::path const& path)
    {
      std::error_code ec;
      if (!std::filesystem::is_regular_file (path, ec) || ec)
        return false;
      auto const size = std::filesystem::file_size (path, ec);
      return !ec && size >= 64;
    }

    QString resolve_listfile_download_url (QString const& url_template, QString const& build_slug)
    {
      QString url = canonicalize_listfile_download_url (url_template);
      bool const needs_slug = url.contains (QStringLiteral("%s")) || url.contains (QStringLiteral("%1"));
      if (url.isEmpty() || (needs_slug && build_slug.isEmpty()))
        return QString::fromUtf8 (kDefaultCommunityListfileUrl);
      return url;
    }
  }

  QString canonicalize_listfile_download_url (QString url)
  {
    url.replace(QStringLiteral("community_listfile.csv"), QStringLiteral("community-listfile.csv"));
    return url;
  }

  bool wow_export_download_listfile_csv (QString const& url_template
                                        , QString const& build_slug
                                        , std::filesystem::path const& dest_csv
                                        , QString* error_message)
  {
    QString const canon = canonicalize_listfile_download_url(url_template);
    bool const needs_slug = canon.contains(QStringLiteral("%s")) || canon.contains(QStringLiteral("%1"));
    if (needs_slug && build_slug.isEmpty())
    {
      if (error_message)
        *error_message = QStringLiteral("Build slug is empty.");
      return false;
    }

    QString const url_str = build_url (canon, build_slug);
    QUrl const url (url_str);
    if (!url.isValid() || url.scheme().isEmpty())
    {
      if (error_message)
        *error_message = QStringLiteral("Invalid URL: %1").arg(url_str);
      return false;
    }

    QNetworkAccessManager nam;
    QNetworkRequest req (url);
    req.setHeader (QNetworkRequest::UserAgentHeader,
                   QStringLiteral("Noggit/1.0 (listfile; +https://github.com/wowdev/wow-listfile)"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 9, 0)
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
#else
    req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
#endif
    QNetworkReply* reply = nam.get (req);

    QEventLoop loop;
    QObject::connect (reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

    QTimer timer;
    timer.setSingleShot (true);
    timer.setInterval (300000);
    QObject::connect (&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timer.start();
    loop.exec();

    if (!timer.isActive())
    {
      reply->abort();
      if (error_message)
        *error_message = QStringLiteral("Download timed out.");
      reply->deleteLater();
      return false;
    }
    timer.stop();

    if (reply->error() != QNetworkReply::NoError)
    {
      if (error_message)
        *error_message = reply->errorString();
      reply->deleteLater();
      return false;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    if (!body_looks_like_listfile_csv (data, error_message))
      return false;

    if (data.startsWith("\xef\xbb\xbf"))
      data = data.mid(3);

    QString const dest_q = QString::fromStdString (dest_csv.generic_string());
    QSaveFile out (dest_q);
    if (!out.open (QIODevice::WriteOnly))
    {
      if (error_message)
        *error_message = QStringLiteral("Cannot write %1").arg(dest_q);
      return false;
    }
    data.append (preserved_custom_rows (dest_csv));
    if (out.write (data) != data.size())
    {
      if (error_message)
        *error_message = QStringLiteral("Short write to %1").arg(dest_q);
      return false;
    }
    if (!out.commit())
    {
      if (error_message)
        *error_message = QStringLiteral("Cannot commit %1").arg(dest_q);
      return false;
    }
    return true;
  }

  std::uint32_t reserve_listfile_file_data_id (std::filesystem::path const& listfile_csv
                                              , std::string const& wow_path
                                              , QString* error_message)
  {
    namespace fs = std::filesystem;

    std::string const wanted = BlizzardArchive::ClientData::normalizeFilenameInternal(wow_path);
    if (wanted.empty())
      return 0;

    std::uint32_t next_id = kCustomListfileFileDataIdBase;

    if (fs::exists(listfile_csv))
    {
      std::ifstream in (listfile_csv, std::ios::binary);
      if (!in)
      {
        if (error_message)
          *error_message = QStringLiteral("Cannot read %1")
                             .arg(QString::fromStdString(listfile_csv.generic_string()));
        return 0;
      }

      std::string line;
      while (std::getline(in, line))
      {
        if (!line.empty() && line.back() == '\r')
          line.pop_back();
        auto const semi = line.find(';');
        if (semi == std::string::npos)
          continue;

        std::uint32_t const uid = static_cast<std::uint32_t>(std::strtoul(line.c_str(), nullptr, 10));
        if (BlizzardArchive::ClientData::normalizeFilenameInternal(line.substr(semi + 1)) == wanted)
          return uid;
        if (uid >= kCustomListfileFileDataIdBase && uid + 1u > next_id)
          next_id = uid + 1u;
      }
    }

    std::error_code size_ec;
    auto const existing_size = fs::exists(listfile_csv) ? fs::file_size(listfile_csv, size_ec) : 0;

    std::ofstream out (listfile_csv, std::ios::binary | std::ios::app);
    if (!out)
    {
      if (error_message)
        *error_message = QStringLiteral("Cannot append %1")
                           .arg(QString::fromStdString(listfile_csv.generic_string()));
      return 0;
    }

    if (!size_ec && existing_size > 0)
      out.put('\n');
    out << next_id << ';' << wanted << '\n';

    Log << "Assigned FileDataID " << next_id << " to " << wanted << " in listfile.csv" << std::endl;
    return next_id;
  }

  std::size_t append_unlisted_project_files_to_listfile (std::filesystem::path const& project_path
                                                        , std::filesystem::path const& listfile_csv
                                                        , QString* error_message)
  {
    namespace fs = std::filesystem;

    std::vector<std::string> candidates;
    std::error_code walk_ec;
    auto dir_it = fs::recursive_directory_iterator(
      project_path, fs::directory_options::skip_permission_denied, walk_ec);
    auto const dir_end = fs::recursive_directory_iterator();
    for (; !walk_ec && dir_it != dir_end; dir_it.increment(walk_ec))
    {
      if (walk_ec)
        break;

      fs::path const& path = dir_it->path();
      if (dir_it->is_directory(walk_ec))
      {
        auto const name = path.filename().string();
        if (name == ".git" || name == "extraData")
          dir_it.disable_recursion_pending();
        continue;
      }

      if (!dir_it->is_regular_file(walk_ec))
        continue;

      fs::path const relative = fs::relative(path, project_path, walk_ec);
      if (walk_ec || relative.empty())
        continue;

      std::string const rel = relative.generic_string();
      if (rel == "." || rel == ".." || rel.starts_with("../")
          || rel.starts_with("extraData/") || rel == "extraData")
        continue;

      if (skip_project_listfile_path(relative))
        continue;

      std::string const wow_path =
        BlizzardArchive::ClientData::normalizeFilenameInternal(rel);
      if (!wow_path.empty())
        candidates.push_back(wow_path);
    }

    if (candidates.empty())
      return 0;

    std::unordered_set<std::string> known_paths;
    std::uint32_t next_id = kCustomListfileFileDataIdBase;

    if (fs::exists(listfile_csv))
    {
      std::ifstream in (listfile_csv, std::ios::binary);
      if (!in)
      {
        if (error_message)
          *error_message = QStringLiteral("Cannot read %1")
                             .arg(QString::fromStdString(listfile_csv.generic_string()));
        return 0;
      }

      std::string line;
      while (std::getline(in, line))
      {
        if (!line.empty() && line.back() == '\r')
          line.pop_back();
        if (line.empty())
          continue;

        auto const semi = line.find(';');
        if (semi == std::string::npos)
          continue;

        std::uint32_t const uid = static_cast<std::uint32_t>(std::strtoul(line.c_str(), nullptr, 10));
        std::string path = line.substr(semi + 1);
        if (path.empty())
          continue;

        known_paths.insert(BlizzardArchive::ClientData::normalizeFilenameInternal(path));
        if (uid >= kCustomListfileFileDataIdBase && uid + 1u > next_id)
          next_id = uid + 1u;
      }
    }

    std::vector<std::pair<std::uint32_t, std::string>> additions;
    for (auto const& wow_path : candidates)
    {
      if (known_paths.count(wow_path))
        continue;
      known_paths.insert(wow_path);
      additions.emplace_back(next_id++, wow_path);
    }

    if (additions.empty())
      return 0;

    std::error_code size_ec;
    auto const existing_size = fs::exists(listfile_csv) ? fs::file_size(listfile_csv, size_ec) : 0;

    std::ofstream out (listfile_csv, std::ios::binary | std::ios::app);
    if (!out)
    {
      if (error_message)
        *error_message = QStringLiteral("Cannot append %1")
                           .arg(QString::fromStdString(listfile_csv.generic_string()));
      return 0;
    }

    if (!size_ec && existing_size > 0)
      out.put('\n');

    for (auto const& row : additions)
      out << row.first << ';' << row.second << '\n';

    Log << "Added " << additions.size() << " project file(s) to listfile.csv starting at FileDataID "
        << additions.front().first << std::endl;

    return additions.size();
  }

  std::filesystem::path project_listfile_csv_path (std::filesystem::path const& project_path)
  {
    auto const canonical = project_path / kProjectListfileCsvName;
    if (listfile_looks_populated (canonical))
      return canonical;

    auto const alt = project_path / "Listfile.csv";
    if (listfile_looks_populated (alt))
      return alt;

    return canonical;
  }

  bool project_has_listfile_csv (std::filesystem::path const& project_path)
  {
    return listfile_looks_populated (project_listfile_csv_path (project_path));
  }

  bool ensure_project_listfile_csv (std::filesystem::path const& project_path
                                   , QString const& url_template
                                   , QString const& build_slug
                                   , bool always_download
                                   , QString* error_message)
  {
    auto const dest = project_listfile_csv_path (project_path);
    bool const had_usable = listfile_looks_populated (dest);

    if (!had_usable || always_download)
    {
      QString const url = resolve_listfile_download_url (url_template, build_slug);
      QString dl_err;
      if (wow_export_download_listfile_csv (url, build_slug, dest, &dl_err))
      {
        Log << "Downloaded listfile.csv from " << url.toStdString() << std::endl;
      }
      else if (!had_usable)
      {
        if (error_message)
          *error_message = dl_err;
        LogError << "Listfile download failed: " << dl_err.toStdString() << std::endl;
        return false;
      }
      else
      {
        LogError << "Listfile re-download failed, keeping existing file: "
                 << dl_err.toStdString() << std::endl;
      }
    }

    QString merge_err;
    try
    {
      append_unlisted_project_files_to_listfile (project_path, dest, &merge_err);
      if (!merge_err.isEmpty())
        LogError << "Listfile merge failed: " << merge_err.toStdString() << std::endl;
    }
    catch (std::exception const& e)
    {
      LogError << "Listfile merge failed: " << e.what() << std::endl;
    }

    return listfile_looks_populated (dest);
  }

  namespace
  {
    QString display_project_name (QString const& name, std::filesystem::path const& project_path)
    {
      if (!name.isEmpty())
        return name;
      return QString::fromStdString (project_path.filename().generic_string());
    }

    void configure_listfile_request (QNetworkRequest& req)
    {
      req.setHeader (QNetworkRequest::UserAgentHeader,
                     QStringLiteral("Noggit/1.0 (listfile; +https://github.com/wowdev/wow-listfile)"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 9, 0)
      req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
#else
      req.setAttribute (QNetworkRequest::FollowRedirectsAttribute, true);
#endif
    }
  }

  ListfileDownloadManager& ListfileDownloadManager::instance()
  {
    static ListfileDownloadManager manager;
    return manager;
  }

  ListfileDownloadManager::ListfileDownloadManager (QObject* parent)
    : QObject (parent)
  {
    _nam = new QNetworkAccessManager (this);
    _timeout = new QTimer (this);
    _timeout->setSingleShot (true);
    _timeout->setInterval (300000);
    connect (_timeout, &QTimer::timeout, this, [this] { handleTimeout(); });
  }

  bool ListfileDownloadManager::isDownloading() const
  {
    return _reply != nullptr;
  }

  void ListfileDownloadManager::informDownloadStarted (QWidget* parent)
  {
    auto* box = new QMessageBox (QMessageBox::Information
                                , QStringLiteral("Listfile")
                                , QStringLiteral("No listfile detected. Downloading one off the internet. Please wait a couple moments before reopening the project.")
                                , QMessageBox::Ok
                                , parent);
    box->setAttribute (Qt::WA_DeleteOnClose);
    box->setWindowModality (Qt::NonModal);
    box->setWindowIcon (QIcon (":/icon"));
    box->show();
  }

  bool ListfileDownloadManager::startDownloadIfMissing (std::filesystem::path const& project_path
                                                       , QString const& project_name
                                                       , QString const& url_template
                                                       , QString const& build_slug
                                                       , QWidget* message_parent)
  {
    if (project_has_listfile_csv (project_path))
      return false;

    if (isDownloading())
    {
      informDownloadStarted (message_parent);
      return true;
    }

    _project_path = project_path;
    _project_name = display_project_name (project_name, project_path);
    _dest = project_listfile_csv_path (project_path);
    _aborted = false;
    _saw_csv_header = false;
    _header_buf.clear();

    QString const url_str = build_url (resolve_listfile_download_url (url_template, build_slug), build_slug);
    QUrl const url (url_str);
    if (!url.isValid() || url.scheme().isEmpty())
    {
      QMessageBox::warning (message_parent
                           , QStringLiteral("Listfile download")
                           , QStringLiteral("Could not download listfile.csv.\nInvalid URL: %1").arg (url_str));
      return true;
    }

    _save = new QSaveFile (QString::fromStdString (_dest.generic_string()), this);
    if (!_save->open (QIODevice::WriteOnly))
    {
      QString const dest_q = QString::fromStdString (_dest.generic_string());
      QMessageBox::warning (message_parent
                           , QStringLiteral("Listfile download")
                           , QStringLiteral("Could not download listfile.csv.\nCannot write %1").arg (dest_q));
      delete _save;
      _save = nullptr;
      return true;
    }

    QNetworkRequest req (url);
    configure_listfile_request (req);
    _reply = _nam->get (req);
    connect (_reply, &QNetworkReply::readyRead, this, [this]
    {
      if (!_reply || !_save)
        return;

      _header_buf.append (_reply->readAll());
      if (!_saw_csv_header)
      {
        if (_header_buf.size() < 64)
          return;

        QString csv_err;
        if (!body_looks_like_listfile_csv (_header_buf, &csv_err))
        {
          fail (csv_err);
          return;
        }

        if (_header_buf.startsWith ("\xef\xbb\xbf"))
          _header_buf = _header_buf.mid (3);

        _saw_csv_header = true;
      }

      if (_save->write (_header_buf) != _header_buf.size())
      {
        fail (QStringLiteral("Short write to %1")
                .arg (QString::fromStdString (_dest.generic_string())));
        return;
      }
      _header_buf.clear();
    });
    connect (_reply, &QNetworkReply::finished, this, [this] { handleFinished(); });

    _timeout->start();
    Log << "Downloading listfile.csv for " << _project_name.toStdString()
        << " from " << url_str.toStdString() << std::endl;

    informDownloadStarted (message_parent);
    return true;
  }

  bool ListfileDownloadManager::promptAbortIfExiting (QWidget* parent)
  {
    if (!isDownloading())
      return true;

    auto const answer = QMessageBox::question (
      parent
      , QStringLiteral("Listfile")
      , QStringLiteral("A listfile for %1 is currently downloading. Exiting Noggit now will abort the download. Proceed?")
          .arg (_project_name)
      , QMessageBox::Yes | QMessageBox::No
      , QMessageBox::No);

    if (answer != QMessageBox::Yes)
      return false;

    abortDownload();
    return true;
  }

  void ListfileDownloadManager::abortDownload()
  {
    _aborted = true;
    if (_reply)
      _reply->abort();
  }

  void ListfileDownloadManager::handleTimeout()
  {
    if (!_reply)
      return;
    fail (QStringLiteral("Download timed out."));
  }

  void ListfileDownloadManager::handleFinished()
  {
    if (_aborted || (_reply && _reply->error() == QNetworkReply::OperationCanceledError))
    {
      resetState();
      return;
    }

    if (!_reply)
    {
      resetState();
      return;
    }

    if (_reply->error() != QNetworkReply::NoError)
    {
      fail (_reply->errorString());
      return;
    }

    if (!_save)
    {
      fail (QStringLiteral("Download did not open a destination file."));
      return;
    }

    if (!_header_buf.isEmpty())
    {
      if (!_saw_csv_header)
      {
        QString csv_err;
        if (!body_looks_like_listfile_csv (_header_buf, &csv_err))
        {
          fail (csv_err);
          return;
        }
        if (_header_buf.startsWith ("\xef\xbb\xbf"))
          _header_buf = _header_buf.mid (3);
      }

      if (_save->write (_header_buf) != _header_buf.size())
      {
        fail (QStringLiteral("Short write to %1")
                .arg (QString::fromStdString (_dest.generic_string())));
        return;
      }
      _header_buf.clear();
    }

    // Keep project-assigned FileDataIDs from the file being replaced (QSaveFile has not swapped yet).
    {
      QByteArray const keep = preserved_custom_rows (_dest);
      if (!keep.isEmpty() && _save->write (keep) != keep.size())
      {
        fail (QStringLiteral("Short write to %1")
                .arg (QString::fromStdString (_dest.generic_string())));
        return;
      }
    }

    if (!_save->commit())
    {
      fail (QStringLiteral("Cannot commit %1")
              .arg (QString::fromStdString (_dest.generic_string())));
      return;
    }

    succeed();
  }

  void ListfileDownloadManager::fail (QString const& error)
  {
    QString const name = _project_name;
    if (_reply)
    {
      _reply->disconnect();
      _reply->abort();
    }
    resetState();
    LogError << "Listfile download failed: " << error.toStdString() << std::endl;
    QMessageBox::warning (nullptr
                         , QStringLiteral("Listfile download")
                         , QStringLiteral("Could not download listfile.csv%1.\n%2")
                             .arg (name.isEmpty() ? QString() : QStringLiteral(" for %1").arg (name))
                             .arg (error));
  }

  void ListfileDownloadManager::succeed()
  {
    QString const name = _project_name;
    auto const project_path = _project_path;
    auto const dest = _dest;

    Log << "Downloaded listfile.csv from wowdev/wow-listfile for "
        << name.toStdString() << std::endl;

    resetState();

    QString merge_err;
    try
    {
      append_unlisted_project_files_to_listfile (project_path, dest, &merge_err);
      if (!merge_err.isEmpty())
        LogError << "Listfile merge failed: " << merge_err.toStdString() << std::endl;
    }
    catch (std::exception const& e)
    {
      LogError << "Listfile merge failed: " << e.what() << std::endl;
    }

    QMessageBox::information (nullptr
                             , QStringLiteral("Listfile")
                             , QStringLiteral("Listfile download for %1 is finished.").arg (name));
  }

  void ListfileDownloadManager::resetState()
  {
    _timeout->stop();
    _header_buf.clear();
    _saw_csv_header = false;
    _aborted = false;
    _project_name.clear();
    _project_path.clear();
    _dest.clear();

    if (_save)
    {
      delete _save;
      _save = nullptr;
    }

    if (_reply)
    {
      _reply->disconnect();
      _reply->deleteLater();
      _reply = nullptr;
    }
  }
}
