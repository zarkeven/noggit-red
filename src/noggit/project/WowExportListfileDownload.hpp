// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <cstddef>
#include <cstdint>
#include <filesystem>

class QNetworkAccessManager;
class QNetworkReply;
class QSaveFile;
class QTimer;
class QWidget;

namespace Noggit::Project
{
  inline constexpr std::uint32_t kCustomListfileFileDataIdBase = 27000000u;

  //! Canonical name written into the project root (wowdev file is `community-listfile.csv`).
  inline constexpr char const* kProjectListfileCsvName = "listfile.csv";

  //! Official community listfile (wowdev/wow-listfile releases).
  inline constexpr char const* kDefaultCommunityListfileUrl =
    "https://github.com/wowdev/wow-listfile/releases/latest/download/community-listfile.csv";

  //! Fetch `id;path` listfile CSV. @p url_template may be a fixed URL, or contain `%s` / `%1` for a build slug.
  bool wow_export_download_listfile_csv (QString const& url_template
                                        , QString const& build_slug
                                        , std::filesystem::path const& dest_csv
                                        , QString* error_message);

  //! Rewrite a known-bad default URL (`community_listfile.csv`) to the official hyphenated filename.
  QString canonicalize_listfile_download_url (QString url);

  //! Existing populated `listfile.csv`, or that path as the download target.
  std::filesystem::path project_listfile_csv_path (std::filesystem::path const& project_path);

  //! True when the project root already has a usable listfile CSV.
  bool project_has_listfile_csv (std::filesystem::path const& project_path);

  //! Download the community listfile into the project root when missing (or always, if requested).
  //! Falls back to `kDefaultCommunityListfileUrl` when the configured URL cannot be used.
  //! Then appends unlisted project files. Returns false if no usable listfile exists afterwards.
  bool ensure_project_listfile_csv (std::filesystem::path const& project_path
                                   , QString const& url_template
                                   , QString const& build_slug
                                   , bool always_download
                                   , QString* error_message);

  //! Assign FileDataIDs starting at 27000000 (or one past the highest existing custom id)
  //! to project files that are not already in the listfile CSV, and append those rows.
  //! Creates the CSV if it does not exist. Returns how many rows were added.
  std::size_t append_unlisted_project_files_to_listfile (std::filesystem::path const& project_path
                                                        , std::filesystem::path const& listfile_csv
                                                        , QString* error_message);

  //! FileDataID for @p wow_path in @p listfile_csv: the existing row's id, or a new custom id
  //! (same allocation as append_unlisted_project_files_to_listfile) appended to the CSV.
  //! Returns 0 when the CSV cannot be read or written.
  std::uint32_t reserve_listfile_file_data_id (std::filesystem::path const& listfile_csv
                                              , std::string const& wow_path
                                              , QString* error_message);

  //! Background download of `listfile.csv` into a project that does not have one yet.
  class ListfileDownloadManager : public QObject
  {
    Q_OBJECT
  public:
    static ListfileDownloadManager& instance();

    bool isDownloading() const;

    //! If the project has no listfile, start a background download and return true
    //! (the project must not be opened yet). Returns false when a listfile is already present.
    bool startDownloadIfMissing (std::filesystem::path const& project_path
                                , QString const& project_name
                                , QString const& url_template
                                , QString const& build_slug
                                , QWidget* message_parent);

    //! Returns true if the app may quit. If a download is running, asks the user first.
    bool promptAbortIfExiting (QWidget* parent);

  private:
    explicit ListfileDownloadManager (QObject* parent = nullptr);
    void abortDownload();
    void handleFinished();
    void handleTimeout();
    void fail (QString const& error);
    void succeed();
    void resetState();
    void informDownloadStarted (QWidget* parent);

    QNetworkAccessManager* _nam = nullptr;
    QNetworkReply* _reply = nullptr;
    QSaveFile* _save = nullptr;
    QTimer* _timeout = nullptr;
    QByteArray _header_buf;
    QString _project_name;
    std::filesystem::path _project_path;
    std::filesystem::path _dest;
    bool _saw_csv_header = false;
    bool _aborted = false;
  };
}
