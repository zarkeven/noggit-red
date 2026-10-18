// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/integrations/ClientTileRefresh.hpp>
#include <noggit/Log.h>

#include <QtNetwork/QTcpSocket>

#include <cstdint>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace
{
  //! Terrain | texture | objects. LOD (0x8) is not part of a WotLK ADT save.
  constexpr int k_reload_flags = 0x1 | 0x2 | 0x4;

  void append_varint (std::vector<std::uint8_t>& out, std::uint32_t value)
  {
    while (value >= 0x80u)
    {
      out.push_back (static_cast<std::uint8_t>(value | 0x80u));
      value >>= 7;
    }
    out.push_back (static_cast<std::uint8_t>(value));
  }

  void append_key (std::vector<std::uint8_t>& out, std::uint32_t field_number, std::uint32_t value)
  {
    append_varint (out, (field_number << 3) | 0u);
    append_varint (out, value);
  }

  //! proto2 RequestMapTileOperation: mapID, then every tile id, then every flag.
  std::vector<std::uint8_t> encode_request (int map_id, std::vector<int> const& tile_ids)
  {
    std::vector<std::uint8_t> out;
    out.reserve (8 + tile_ids.size() * 6);
    append_key (out, 1, static_cast<std::uint32_t>(map_id));
    for (int const id : tile_ids)
      append_key (out, 2, static_cast<std::uint32_t>(id));
    for (std::size_t i = 0; i < tile_ids.size(); ++i)
      append_key (out, 3, static_cast<std::uint32_t>(k_reload_flags));
    return out;
  }

  void append_frame (QByteArray& out, char const* body, int size, bool more, bool command)
  {
    unsigned char flags = 0;
    if (more)
      flags |= 0x01;
    if (command)
      flags |= 0x04;
    if (size > 255)
      flags |= 0x02;

    out.append (static_cast<char>(flags));
    if (size > 255)
    {
      auto const n = static_cast<std::uint64_t>(size);
      for (int shift = 56; shift >= 0; shift -= 8)
        out.append (static_cast<char>((n >> shift) & 0xffu));
    }
    else
    {
      out.append (static_cast<char>(size));
    }
    out.append (body, size);
  }

  QByteArray ready_command()
  {
    // ZMTP command body: name length, "READY", then Socket-Type = "PUB".
    unsigned char body[32];
    int n = 0;
    body[n++] = 5;
    body[n++] = 'R';
    body[n++] = 'E';
    body[n++] = 'A';
    body[n++] = 'D';
    body[n++] = 'Y';
    char const* const prop = "Socket-Type";
    body[n++] = 11;
    for (int i = 0; i < 11; ++i)
      body[n++] = static_cast<unsigned char>(prop[i]);
    body[n++] = 0;
    body[n++] = 0;
    body[n++] = 0;
    body[n++] = 3;
    body[n++] = 'P';
    body[n++] = 'U';
    body[n++] = 'B';

    QByteArray frame;
    append_frame (frame, reinterpret_cast<char const*>(body), n, false, true);
    return frame;
  }

  QByteArray greeting()
  {
    QByteArray g (64, '\0');
    g[0] = static_cast<char>(0xFF);
    g[9] = static_cast<char>(0x7F);
    g[10] = 3;
    g[11] = 1;
    g[12] = 'N';
    g[13] = 'U';
    g[14] = 'L';
    g[15] = 'L';
    return g;
  }

  bool read_exact (QTcpSocket& socket, char* dst, int count)
  {
    int got = 0;
    while (got < count)
    {
      if (socket.bytesAvailable() <= 0 && !socket.waitForReadyRead (500))
        return false;
      qint64 const n = socket.read (dst + got, count - got);
      if (n < 0)
        return false;
      if (n == 0)
        continue;
      got += static_cast<int>(n);
    }
    return true;
  }

  bool write_all (QTcpSocket& socket, QByteArray const& bytes)
  {
    qint64 sent = 0;
    while (sent < bytes.size())
    {
      qint64 const n = socket.write (bytes.constData() + sent, bytes.size() - sent);
      if (n < 0)
        return false;
      if (n == 0)
      {
        if (!socket.waitForBytesWritten (500))
          return false;
        continue;
      }
      sent += n;
      if (!socket.waitForBytesWritten (500))
        return false;
    }
    return true;
  }

  bool read_frame (QTcpSocket& socket)
  {
    char flags_buf = 0;
    if (!read_exact (socket, &flags_buf, 1))
      return false;
    auto const flags = static_cast<unsigned char>(flags_buf);
    int size = 0;
    if (flags & 0x02)
    {
      unsigned char raw[8];
      if (!read_exact (socket, reinterpret_cast<char*>(raw), 8))
        return false;
      std::uint64_t n = 0;
      for (unsigned char const b : raw)
        n = (n << 8) | b;
      if (n > 1024 * 1024)
        return false;
      size = static_cast<int>(n);
    }
    else
    {
      char size_buf = 0;
      if (!read_exact (socket, &size_buf, 1))
        return false;
      size = static_cast<unsigned char>(size_buf);
    }

    std::vector<char> body (static_cast<std::size_t>(size));
    if (size > 0 && !read_exact (socket, body.data(), size))
      return false;

    bool const ready = (flags & 0x04) && size >= 6 && body[0] == 5
      && body[1] == 'R' && body[2] == 'E' && body[3] == 'A' && body[4] == 'D' && body[5] == 'Y';
    return ready;
  }

  class RefreshPublisher
  {
  public:
    bool send (std::vector<std::uint8_t> const& payload)
    {
      if (!ensure() && !(reset() && ensure()))
        return false;
      if (write_payload (payload))
        return true;
      return reset() && ensure() && write_payload (payload);
    }

  private:
    bool ensure()
    {
      if (_ready && _socket.state() == QAbstractSocket::ConnectedState)
        return true;

      _socket.abort();
      _ready = false;
      _socket.connectToHost (QStringLiteral ("127.0.0.1"), 38415);
      if (!_socket.waitForConnected (500))
        return false;
      if (!write_all (_socket, greeting()))
        return false;

      char peer[64];
      if (!read_exact (_socket, peer, 64))
        return false;
      auto const* raw = reinterpret_cast<unsigned char const*>(peer);
      if (raw[0] != 0xFF || raw[9] != 0x7F || raw[10] != 3)
        return false;
      if (raw[12] != 'N' || raw[13] != 'U' || raw[14] != 'L' || raw[15] != 'L')
        return false;

      if (!write_all (_socket, ready_command()))
        return false;
      if (!read_frame (_socket))
        return false;

      _ready = true;
      return true;
    }

    bool write_payload (std::vector<std::uint8_t> const& payload)
    {
      QByteArray message;
      append_frame (message, "ROM2", 4, true, false);
      append_frame (message,
                    reinterpret_cast<char const*>(payload.data()),
                    static_cast<int>(payload.size()),
                    false,
                    false);
      if (!write_all (_socket, message))
      {
        _ready = false;
        return false;
      }
      return true;
    }

    bool reset()
    {
      _socket.abort();
      _ready = false;
      return true;
    }

    QTcpSocket _socket;
    bool _ready = false;
  };

  RefreshPublisher& publisher()
  {
    static RefreshPublisher pub;
    return pub;
  }

#ifdef _WIN32
  bool exe_running (wchar_t const* name)
  {
    HANDLE const snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
      return false;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof (entry);
    bool found = false;
    if (Process32FirstW (snap, &entry))
    {
      do
      {
        if (_wcsicmp (entry.szExeFile, name) == 0)
        {
          found = true;
          break;
        }
      }
      while (Process32NextW (snap, &entry));
    }
    CloseHandle (snap);
    return found;
  }
#endif
}

namespace Noggit::Integrations
{
  bool client_process_running()
  {
#ifdef _WIN32
    return exe_running (L"Wow.exe") || exe_running (L"Epsilon.exe");
#else
    return false;
#endif
  }

  bool request_client_tile_refresh (int map_id, std::vector<TileIndex> const& tiles)
  {
    if (tiles.empty() || map_id < 0 || !client_process_running())
      return false;

    std::vector<int> tile_ids;
    tile_ids.reserve (tiles.size());
    for (TileIndex const& tile : tiles)
    {
      if (tile.x >= 64 || tile.z >= 64)
        continue;
      // MapUpconverter: filename map_X_Y, tile id = Y * 64 + X. Noggit stores Y as z.
      tile_ids.push_back (static_cast<int>(tile.z) * 64 + static_cast<int>(tile.x));
    }
    if (tile_ids.empty())
      return false;

    std::vector<std::uint8_t> const payload = encode_request (map_id, tile_ids);
    if (!publisher().send (payload))
    {
      LogError << "Client tile refresh: Wow.exe or Epsilon.exe is running, but the refresh socket at 127.0.0.1:38415 did not accept the update." << std::endl;
      return false;
    }

    Log << "Client tile refresh: asked the client to reload " << tile_ids.size()
        << " tile(s) on map " << map_id << "." << std::endl;
    return true;
  }
}
