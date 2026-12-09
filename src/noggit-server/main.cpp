// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// noggit-server: the Live Session server.
//   noggit-server --port 4810 --password secret --data /srv/noggit-maps
// Runs on a VPS / always-on machine, or on an editor's own PC: "Live Session > Host session..."
// in Noggit starts it in its own console window. Builds on Windows with the editor and
// standalone on Linux (see CMakeLists.txt here).
// Editors join with "Live Session > Join server...". The server keeps a copy of every map
// edited through it (saved files + unsaved edits), so editors can join at any time.

#include "SessionServer.hpp"

#include <noggit_build_number.h>

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInterface>
#include <QTextStream>
#include <QTimer>

#include <csignal>
#include <iostream>
#include <string>
#include <thread>
#include <cstdio>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace
{
  // Only async-signal-safe work in the handler: set a flag, a timer on the event loop quits.
  volatile std::sig_atomic_t g_quit_requested = 0;

  void onSignal(int)
  {
    g_quit_requested = 1;
  }

  //! IPv4 addresses other machines may use to reach this one (LAN / VPN), for the banner.
  QStringList reachableAddresses()
  {
    QStringList out;
    for (QHostAddress const& a : QNetworkInterface::allAddresses())
    {
      if (a.isLoopback() || a.protocol() != QAbstractSocket::IPv4Protocol || a.isLinkLocal())
        continue;
      out << a.toString();
    }
    return out;
  }
}

int main(int argc, char* argv[])
{
  QCoreApplication app(argc, argv);
  QCoreApplication::setApplicationName("noggit-server");
  QCoreApplication::setApplicationVersion(QString::number(NOGGIT_BUILD_NUMBER));

  QCommandLineParser parser;
  parser.setApplicationDescription("Noggit Live Session server");
  parser.addHelpOption();
  parser.addVersionOption();
  QCommandLineOption port_opt({"p", "port"}, QString("TCP port to listen on (default %1).")
                              .arg(Noggit::Collab::DefaultPort), "port");
  QCommandLineOption password_opt({"w", "password"}, "Server password (strongly recommended). Or set "
                                  "NOGGIT_SERVER_PASSWORD, which keeps it out of the process list.", "password");
  QCommandLineOption data_opt({"d", "data"}, "Folder where maps are stored (default ServerData next to the server).", "dir");
  QCommandLineOption pause_opt("pause-on-error",
    "Wait for Enter before exiting on an error (used when Noggit opens the server in its own window).");
  QCommandLineOption title_opt("title", "Console window title.", "title");
  QCommandLineOption public_opt("public-address",
    "Domain or address editors use to reach this server (e.g. noggit.example.com), shown in the banner.", "host");
  QCommandLineOption config_opt("config",
    "Folder for config files: checkouts.json, bans.json, ops.json (default ServerConfig next to the server).", "dir");
  QCommandLineOption checkouts_opt("checkouts",
    "Map checkout file (default <config>/checkouts.json). Can be edited by hand while the server runs.", "file");
  QCommandLineOption op_opt("op",
    "Make <name> a server operator (kick, ban, force check-in of anyone's tiles). Repeat for more. "
    "Also: type 'op <name>' / 'deop <name>' in the server window.", "name");
  QCommandLineOption host_key_opt("host-key",
    "Key that gives an editor host rights (kick / ban) when typed in its Join dialog. Or set "
    "NOGGIT_SERVER_HOST_KEY. Without one, nobody can kick or ban.", "key");
  parser.addOption(port_opt);
  parser.addOption(password_opt);
  parser.addOption(data_opt);
  parser.addOption(pause_opt);
  parser.addOption(title_opt);
  parser.addOption(host_key_opt);
  parser.addOption(config_opt);
  parser.addOption(public_opt);
  parser.addOption(checkouts_opt);
  parser.addOption(op_opt);
  parser.process(app);

  QTextStream err(stderr);
  bool const pause_on_error = parser.isSet(pause_opt);
  auto fail = [&](QString const& message)
  {
    err << message << Qt::endl;
    if (pause_on_error)
    {
      QTextStream(stdout) << "Press Enter to close this window." << Qt::endl;
      std::getchar();
    }
    return 1;
  };

#ifdef _WIN32
  if (parser.isSet(title_opt))
    SetConsoleTitleW(reinterpret_cast<LPCWSTR>(parser.value(title_opt).utf16()));
  // QuickEdit: a click into the console window starts a text selection, and Windows then blocks
  // every write to the console until it ends. The server logs from its only thread, so one stray
  // click froze the whole session (no relays, no pongs) until someone pressed a key in the window.
  if (HANDLE const in = GetStdHandle(STD_INPUT_HANDLE); in && in != INVALID_HANDLE_VALUE)
  {
    DWORD mode = 0;
    if (GetConsoleMode(in, &mode))
      SetConsoleMode(in, (mode & ~ENABLE_QUICK_EDIT_MODE) | ENABLE_EXTENDED_FLAGS);
  }
#endif

  Noggit::Server::ServerConfig config;
  QDir const exe_dir(QCoreApplication::applicationDirPath());
  config.config_dir = parser.isSet(config_opt) ? QDir(parser.value(config_opt)).absolutePath()
                                               : exe_dir.absoluteFilePath("ServerConfig");

  // ServerConfig/server.json (written by "Setup Server.bat"): defaults that the command line
  // and environment variables override.
  QJsonObject settings;
  {
    QFile f(QDir(config.config_dir).filePath("server.json"));
    if (f.open(QIODevice::ReadOnly))
    {
      QJsonParseError parse_error;
      QJsonDocument const doc = QJsonDocument::fromJson(f.readAll(), &parse_error);
      if (parse_error.error != QJsonParseError::NoError)
        return fail(QString("%1: %2").arg(f.fileName(), parse_error.errorString()));
      settings = doc.object();
    }
  }

  bool ok = true;
  int const port = parser.isSet(port_opt) ? parser.value(port_opt).toInt(&ok)
                 : settings.contains("port") ? settings.value("port").toInt()
                                             : Noggit::Collab::DefaultPort;
  if (!ok || port <= 0 || port > 65535)
    return fail("Invalid port");
  config.port = static_cast<quint16>(port);

  if (parser.isSet(password_opt))
    config.password = parser.value(password_opt);
  else if (qEnvironmentVariableIsSet("NOGGIT_SERVER_PASSWORD"))
    config.password = qEnvironmentVariable("NOGGIT_SERVER_PASSWORD");
  else
  {
    config.password = settings.value("password").toString();
    config.password_salt = settings.value("password_salt").toString();
    config.password_sha256 = settings.value("password_sha256").toString();
  }
  config.public_address = parser.isSet(public_opt) ? parser.value(public_opt)
                                                   : settings.value("public_address").toString();
  config.data_dir = parser.isSet(data_opt) ? QDir(parser.value(data_opt)).absolutePath()
                                           : exe_dir.absoluteFilePath("ServerData");
  config.build_number = NOGGIT_BUILD_NUMBER;
  config.checkouts_path = parser.value(checkouts_opt);
  config.ops = parser.values(op_opt);
  config.host_key = parser.isSet(host_key_opt) ? parser.value(host_key_opt)
                                                : qEnvironmentVariable("NOGGIT_SERVER_HOST_KEY");

  if (!QDir().mkpath(config.data_dir))
    return fail(QString("Cannot create data folder %1").arg(config.data_dir));
  if (config.password.isEmpty() && config.password_sha256.isEmpty())
    err << "Warning: no password set; anyone who can reach this port can join and edit." << Qt::endl;

  Noggit::Server::SessionServer server(config);
  QObject::connect(&server, &Noggit::Server::SessionServer::log, [](QString const& line)
  {
    QTextStream out(stdout);
    out << QDateTime::currentDateTime().toString(Qt::ISODate) << "  " << line << Qt::endl;
  });

  QString error;
  if (!server.start(&error))
    return fail(QString("Cannot listen on port %1: %2. Is another server already using it?").arg(port).arg(error));

  {
    QTextStream out(stdout);
    out << "Editors join with Live Session > Join server..., port " << port << ", address:" << Qt::endl;
    if (!config.public_address.isEmpty())
      out << "  domain:       " << config.public_address << Qt::endl;
    out << "  this machine: 127.0.0.1" << Qt::endl;
    for (QString const& a : reachableAddresses())
      out << "  LAN / VPN:    " << a << Qt::endl;
    out << "  internet:     your public IP (forward TCP port " << port << " to this machine)" << Qt::endl;
    out << "Close this window or press Ctrl+C to stop the server." << Qt::endl << Qt::endl;
  }

  // Ctrl+C, `systemctl stop` (SIGTERM) and `docker stop` all end in a clean shutdown that
  // flushes every map store (~SessionServer).
  std::signal(SIGINT, onSignal);
  std::signal(SIGTERM, onSignal);
#ifdef SIGHUP
  std::signal(SIGHUP, onSignal);
#endif
#ifdef SIGBREAK
  std::signal(SIGBREAK, onSignal); // Windows: console window closed
#endif
  QTimer quit_poll;
  QObject::connect(&quit_poll, &QTimer::timeout, &app, [&]
  {
    if (g_quit_requested)
    {
      QTextStream(stdout) << "Shutting down, saving map stores..." << Qt::endl;
      server.stop();
      app.quit();
    }
  });
  quit_poll.start(200);

  // Server console: op / deop / ops / list / checkouts / release / kick / stop (like a game server).
  // stdin is read on a thread and each line is handed to the event loop.
  std::thread([&server, &app]
  {
    std::string line;
    while (std::getline(std::cin, line))
    {
      QString const command = QString::fromStdString(line);
      QMetaObject::invokeMethod(&server, [&server, &app, command]
      {
        if (command.trimmed().compare("stop", Qt::CaseInsensitive) == 0
            || command.trimmed().compare("quit", Qt::CaseInsensitive) == 0)
        {
          g_quit_requested = 1;
          return;
        }
        QString const reply = server.runCommand(command);
        if (!reply.isEmpty())
          QTextStream(stdout) << reply << Qt::endl;
      }, Qt::QueuedConnection);
    }
  }).detach();
  QTextStream(stdout) << "Type help for server commands (op, deop, ops, list, checkouts, release, kick, stop)." << Qt::endl;

  return app.exec();
}
