// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/collab/CollabProtocol.hpp>

#include <QCryptographicHash>
#include <QtEndian>

#include <algorithm>
#include <cstring>

namespace Noggit::Collab
{
  namespace
  {
    constexpr int HeaderAfterLength = 2 + 4 + 4 + 8 + 1;
    constexpr int CompressThreshold = 1024;
  }

  void configureStream(QDataStream& s)
  {
    s.setVersion(QDataStream::Qt_5_15);
    s.setByteOrder(QDataStream::LittleEndian);
    s.setFloatingPointPrecision(QDataStream::SinglePrecision);
  }

  QByteArray encodeFrame(Frame const& frame)
  {
    bool const compress = frame.payload.size() >= CompressThreshold;
    QByteArray const body = compress ? qCompress(frame.payload, 6) : frame.payload;

    QByteArray out;
    out.resize(4 + HeaderAfterLength + body.size());
    uchar* p = reinterpret_cast<uchar*>(out.data());

    qToLittleEndian<quint32>(static_cast<quint32>(HeaderAfterLength + body.size()), p); p += 4;
    qToLittleEndian<quint16>(static_cast<quint16>(frame.type), p); p += 2;
    qToLittleEndian<quint32>(frame.sender, p); p += 4;
    qToLittleEndian<quint32>(frame.target, p); p += 4;
    qToLittleEndian<quint64>(frame.seq, p); p += 8;
    *p++ = compress ? 1 : 0;
    if (!body.isEmpty())
      std::memcpy(p, body.constData(), static_cast<std::size_t>(body.size()));
    return out;
  }

  void FrameReader::append(QByteArray const& bytes)
  {
    _buffer.append(bytes);
  }

  bool FrameReader::next(Frame& out)
  {
    if (_failed || _buffer.size() < 4)
      return false;

    auto const* p = reinterpret_cast<uchar const*>(_buffer.constData());
    quint32 const length = qFromLittleEndian<quint32>(p);
    if (length < HeaderAfterLength || length > _max_frame)
    {
      _failed = true;
      return false;
    }
    if (static_cast<quint32>(_buffer.size()) < 4 + length)
      return false;

    p += 4;
    out.type = static_cast<MsgType>(qFromLittleEndian<quint16>(p)); p += 2;
    out.sender = qFromLittleEndian<quint32>(p); p += 4;
    out.target = qFromLittleEndian<quint32>(p); p += 4;
    out.seq = qFromLittleEndian<quint64>(p); p += 8;
    bool const compressed = *p++ != 0;

    int const body_size = static_cast<int>(length) - HeaderAfterLength;
    QByteArray body(reinterpret_cast<char const*>(p), body_size);
    _buffer.remove(0, static_cast<int>(4 + length));

    if (compressed)
    {
      // qCompress data starts with the uncompressed size (big endian). Check it before
      // inflating so a small frame can't make us allocate gigabytes.
      if (body.size() < 4
          || qFromBigEndian<quint32>(reinterpret_cast<uchar const*>(body.constData())) > _max_frame)
      {
        _failed = true;
        return false;
      }
      out.payload = qUncompress(body);
      if (out.payload.isEmpty() && !body.isEmpty())
      {
        _failed = true;
        return false;
      }
    }
    else
    {
      out.payload = std::move(body);
    }
    return true;
  }

  // Handshake structs are versioned by length: fields are only ever appended, and readers
  // stop at the end of the data, keeping defaults for fields an older build did not send.
  // PeerInfo is nested in a list, so it is wrapped in a length-prefixed blob.

  QDataStream& operator<<(QDataStream& s, ChunkKey const& k)
  {
    return s << k.tile_x << k.tile_z << k.px << k.py;
  }
  QDataStream& operator>>(QDataStream& s, ChunkKey& k)
  {
    return s >> k.tile_x >> k.tile_z >> k.px >> k.py;
  }

  QDataStream& operator<<(QDataStream& s, PeerInfo const& v)
  {
    QByteArray blob;
    QDataStream b(&blob, QIODevice::WriteOnly);
    configureStream(b);
    b << v.id << v.display_name << v.github_user << v.color << v.joined_ms << v.build_number << v.is_host;
    return s << blob;
  }
  QDataStream& operator>>(QDataStream& s, PeerInfo& v)
  {
    QByteArray blob;
    s >> blob;
    QDataStream b(blob);
    configureStream(b);
    b >> v.id >> v.display_name >> v.github_user >> v.color >> v.joined_ms;
    if (!b.atEnd()) b >> v.build_number;
    if (!b.atEnd()) b >> v.is_host;
    return s;
  }

  QDataStream& operator<<(QDataStream& s, HelloInfo const& v)
  {
    return s << v.wire_max << v.password << v.display_name << v.github_user
             << v.map_id << v.map_basename << v.highest_uid
             << v.wire_min << v.data_format_min << v.data_format_max << v.build_number << v.host_key;
  }
  QDataStream& operator>>(QDataStream& s, HelloInfo& v)
  {
    s >> v.wire_max >> v.password >> v.display_name >> v.github_user
      >> v.map_id >> v.map_basename >> v.highest_uid;
    v.wire_min = v.wire_max;
    v.data_format_min = v.data_format_max = 1;
    if (!s.atEnd()) s >> v.wire_min;
    if (!s.atEnd()) s >> v.data_format_min;
    if (!s.atEnd()) s >> v.data_format_max;
    if (!s.atEnd()) s >> v.build_number;
    if (!s.atEnd()) s >> v.host_key;
    return s;
  }

  QDataStream& operator<<(QDataStream& s, WelcomeInfo const& v)
  {
    s << v.your_id << v.your_color << static_cast<quint32>(v.peers.size());
    for (auto const& p : v.peers)
      s << p;
    return s << v.wire_version << v.data_format << v.server_build
             << v.store_file_count << v.store_pending_edits << v.you_are_host;
  }
  QDataStream& operator>>(QDataStream& s, WelcomeInfo& v)
  {
    quint32 n = 0;
    s >> v.your_id >> v.your_color >> n;
    v.peers.clear();
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      PeerInfo p;
      s >> p;
      v.peers.push_back(p);
    }
    if (!s.atEnd()) s >> v.wire_version;
    if (!s.atEnd()) s >> v.data_format;
    if (!s.atEnd()) s >> v.server_build;
    if (!s.atEnd()) s >> v.store_file_count;
    if (!s.atEnd()) s >> v.store_pending_edits;
    if (!s.atEnd()) s >> v.you_are_host;
    return s;
  }

  QDataStream& operator<<(QDataStream& s, SaveFilesInfo const& v)
  {
    s << v.resync << static_cast<quint32>(v.files.size());
    for (auto const& f : v.files)
      s << f.relative_path << f.bytes;
    return s;
  }
  QDataStream& operator>>(QDataStream& s, SaveFilesInfo& v)
  {
    quint32 n = 0;
    s >> v.resync >> n;
    v.files.clear();
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      SaveFileEntry f;
      s >> f.relative_path >> f.bytes;
      v.files.push_back(std::move(f));
    }
    return s;
  }

  QDataStream& operator<<(QDataStream& s, ResyncRequestInfo const& v)
  {
    s << static_cast<quint32>(v.files.size());
    for (auto const& f : v.files)
      s << f.relative_path << f.sha1;
    return s;
  }
  QDataStream& operator>>(QDataStream& s, ResyncRequestInfo& v)
  {
    quint32 n = 0;
    s >> n;
    v.files.clear();
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      FileHashEntry f;
      s >> f.relative_path >> f.sha1;
      v.files.push_back(std::move(f));
    }
    return s;
  }

  QDataStream& operator<<(QDataStream& s, PresenceInfo const& v)
  {
    for (float f : v.camera) s << f;
    for (float f : v.camera_dir) s << f;
    for (float f : v.cursor) s << f;
    return s << v.tile_x << v.tile_z << v.tool;
  }
  QDataStream& operator>>(QDataStream& s, PresenceInfo& v)
  {
    for (float& f : v.camera) s >> f;
    for (float& f : v.camera_dir) s >> f;
    for (float& f : v.cursor) s >> f;
    return s >> v.tile_x >> v.tile_z >> v.tool;
  }

  QDataStream& operator<<(QDataStream& s, ModerationInfo const& v)
  {
    return s << v.peer_id << v.reason;
  }
  QDataStream& operator>>(QDataStream& s, ModerationInfo& v)
  {
    return s >> v.peer_id >> v.reason;
  }

  QDataStream& operator<<(QDataStream& s, BanEntry const& v)
  {
    return s << v.id << v.ip << v.display_name << v.github_user << v.reason << v.banned_by << v.when_ms;
  }
  QDataStream& operator>>(QDataStream& s, BanEntry& v)
  {
    return s >> v.id >> v.ip >> v.display_name >> v.github_user >> v.reason >> v.banned_by >> v.when_ms;
  }

  QDataStream& operator<<(QDataStream& s, BanListInfo const& v)
  {
    s << static_cast<quint32>(v.bans.size());
    for (auto const& b : v.bans)
      s << b;
    return s;
  }
  QDataStream& operator>>(QDataStream& s, BanListInfo& v)
  {
    quint32 n = 0;
    s >> n;
    v.bans.clear();
    for (quint32 i = 0; i < n && i < 100000 && s.status() == QDataStream::Ok; ++i)
    {
      BanEntry b;
      s >> b;
      v.bans.push_back(b);
    }
    return s;
  }

  QDataStream& operator<<(QDataStream& s, CheckoutRequestInfo const& v)
  {
    s << v.check_out << static_cast<quint32>(v.tiles.size());
    for (auto const& t : v.tiles)
      s << t.x << t.y;
    return s;
  }
  QDataStream& operator>>(QDataStream& s, CheckoutRequestInfo& v)
  {
    quint32 n = 0;
    s >> v.check_out >> n;
    v.tiles.clear();
    for (quint32 i = 0; i < n && i < 64 * 64 && s.status() == QDataStream::Ok; ++i)
    {
      CheckoutTile t;
      s >> t.x >> t.y;
      v.tiles.push_back(t);
    }
    return s;
  }

  QDataStream& operator<<(QDataStream& s, CheckoutListInfo const& v)
  {
    s << v.map_id << static_cast<quint32>(v.entries.size());
    for (auto const& e : v.entries)
      s << e.x << e.y << e.checked_out_by;
    return s;
  }
  QDataStream& operator>>(QDataStream& s, CheckoutListInfo& v)
  {
    quint32 n = 0;
    s >> v.map_id >> n;
    v.entries.clear();
    for (quint32 i = 0; i < n && i < 64 * 64 && s.status() == QDataStream::Ok; ++i)
    {
      CheckoutEntry e;
      s >> e.x >> e.y >> e.checked_out_by;
      v.entries.push_back(e);
    }
    return s;
  }

  bool secretEquals(QString const& a, QString const& b)
  {
    QByteArray const x = a.toUtf8();
    QByteArray const y = b.toUtf8();
    int const n = std::max(x.size(), y.size());
    unsigned diff = static_cast<unsigned>(x.size() ^ y.size());
    for (int i = 0; i < n; ++i)
    {
      unsigned char const cx = i < x.size() ? static_cast<unsigned char>(x[i]) : 0;
      unsigned char const cy = i < y.size() ? static_cast<unsigned char>(y[i]) : 0;
      diff |= static_cast<unsigned>(cx ^ cy);
    }
    return diff == 0;
  }

  QVector<QByteArray> packSaveFiles(SaveFilesInfo const& info)
  {
    QVector<QByteArray> out;
    SaveFilesInfo part;
    part.resync = info.resync;
    qint64 bytes = 0;
    for (auto const& f : info.files)
    {
      if (!part.files.isEmpty() && bytes + f.bytes.size() > MaxFilesPerFrameBytes)
      {
        out.push_back(pack(part));
        part.files.clear();
        bytes = 0;
      }
      part.files.push_back(f);
      bytes += f.bytes.size();
    }
    if (!part.files.isEmpty())
      out.push_back(pack(part));
    return out;
  }

  QDataStream& operator<<(QDataStream& s, PushFilesInfo const& v)
  {
    s << v.transfer_id << v.part << v.part_count << v.origin << v.replace_unsaved
      << static_cast<quint32>(v.files.size());
    for (auto const& f : v.files)
      s << f.relative_path << f.bytes << f.sha1;
    return s;
  }
  QDataStream& operator>>(QDataStream& s, PushFilesInfo& v)
  {
    quint32 n = 0;
    s >> v.transfer_id >> v.part >> v.part_count >> v.origin >> v.replace_unsaved >> n;
    v.files.clear();
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      PushFileEntry f;
      s >> f.relative_path >> f.bytes >> f.sha1;
      v.files.push_back(std::move(f));
    }
    return s;
  }

  QDataStream& operator<<(QDataStream& s, FileRequestInfo const& v)
  {
    s << static_cast<quint32>(v.paths.size());
    for (QString const& p : v.paths)
      s << p;
    s << static_cast<quint32>(v.have.size());
    for (auto const& h : v.have)
      s << h.relative_path << h.sha1;
    s << v.to_peer;
    return s;
  }
  QDataStream& operator>>(QDataStream& s, FileRequestInfo& v)
  {
    quint32 n = 0;
    s >> n;
    v.paths.clear();
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      QString p;
      s >> p;
      v.paths.push_back(p);
    }
    s >> n;
    v.have.clear();
    for (quint32 i = 0; i < n && s.status() == QDataStream::Ok; ++i)
    {
      FileHashEntry h;
      s >> h.relative_path >> h.sha1;
      v.have.push_back(std::move(h));
    }
    s >> v.to_peer;
    return s;
  }

  QDataStream& operator<<(QDataStream& s, EditAckInfo const& v)
  {
    s << v.edit_frames << static_cast<quint32>(v.need_full.size());
    for (auto const& k : v.need_full)
      s << k;
    return s;
  }
  QDataStream& operator>>(QDataStream& s, EditAckInfo& v)
  {
    quint32 n = 0;
    s >> v.edit_frames >> n;
    v.need_full.clear();
    for (quint32 i = 0; i < n && i < 64u * 64u * 256u && s.status() == QDataStream::Ok; ++i)
    {
      ChunkKey k;
      s >> k;
      v.need_full.push_back(k);
    }
    return s;
  }

  quint64 blobHash(QByteArray const& bytes)
  {
    quint64 h = 1469598103934665603ull;
    for (char const c : bytes)
    {
      h ^= static_cast<unsigned char>(c);
      h *= 1099511628211ull;
    }
    return h;
  }

  namespace
  {
    void putVarint(QByteArray& out, quint32 v)
    {
      while (v >= 0x80)
      {
        out.append(static_cast<char>((v & 0x7f) | 0x80));
        v >>= 7;
      }
      out.append(static_cast<char>(v));
    }

    bool getVarint(QByteArray const& in, int& pos, quint32& v)
    {
      v = 0;
      for (int shift = 0; shift < 35; shift += 7)
      {
        if (pos >= in.size())
          return false;
        auto const b = static_cast<unsigned char>(in[pos++]);
        v |= static_cast<quint32>(b & 0x7f) << shift;
        if (!(b & 0x80))
          return true;
      }
      return false;
    }
  }

  QByteArray makeBytePatch(QByteArray const& base, QByteArray const& target)
  {
    // Two runs closer than this are merged: a new run header costs about as much.
    constexpr int MergeGap = 6;
    int const n = target.size();
    auto byteAt = [&](QByteArray const& a, int i) { return i < a.size() ? a[i] : '\0'; };

    QByteArray out;
    out.resize(4);
    qToLittleEndian<quint32>(static_cast<quint32>(n), reinterpret_cast<uchar*>(out.data()));

    int prev_end = 0;
    int i = 0;
    while (i < n)
    {
      if (target[i] == byteAt(base, i))
      {
        ++i;
        continue;
      }
      int const start = i;
      int end = i + 1; // exclusive
      int same = 0;
      for (int j = end; j < n; ++j)
      {
        if (target[j] == byteAt(base, j))
        {
          if (++same > MergeGap)
            break;
        }
        else
        {
          same = 0;
          end = j + 1;
        }
      }
      putVarint(out, static_cast<quint32>(start - prev_end));
      putVarint(out, static_cast<quint32>(end - start));
      out.append(target.constData() + start, end - start);
      prev_end = end;
      i = end;
    }
    return out;
  }

  bool applyBytePatch(QByteArray const& base, QByteArray const& patch, QByteArray& out)
  {
    if (patch.size() < 4)
      return false;
    quint32 const n = qFromLittleEndian<quint32>(reinterpret_cast<uchar const*>(patch.constData()));
    if (n > MaxFrameBytes)
      return false;
    out = base.left(static_cast<int>(n));
    if (out.size() < static_cast<int>(n))
      out.append(QByteArray(static_cast<int>(n) - out.size(), '\0'));

    int pos = 4;
    quint64 at = 0;
    while (pos < patch.size())
    {
      quint32 skip = 0, len = 0;
      if (!getVarint(patch, pos, skip) || !getVarint(patch, pos, len))
        return false;
      at += skip;
      if (at + len > n || static_cast<quint64>(pos) + len > static_cast<quint64>(patch.size()))
        return false;
      std::memcpy(out.data() + at, patch.constData() + pos, len);
      pos += static_cast<int>(len);
      at += len;
    }
    return true;
  }

  QByteArray fileSha1(QByteArray const& bytes)
  {
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha1);
  }

  QVector<QByteArray> packPushFiles(PushFilesInfo const& info)
  {
    QVector<PushFilesInfo> parts;
    PushFilesInfo part = info;
    part.files.clear();
    qint64 bytes = 0;
    for (auto const& f : info.files)
    {
      if (!part.files.isEmpty() && bytes + f.bytes.size() > MaxFilesPerFrameBytes)
      {
        parts.push_back(part);
        part.files.clear();
        bytes = 0;
      }
      PushFileEntry e = f;
      e.sha1 = fileSha1(e.bytes);
      part.files.push_back(std::move(e));
      bytes += f.bytes.size();
    }
    if (!part.files.isEmpty())
      parts.push_back(part);

    QVector<QByteArray> out;
    for (int i = 0; i < parts.size(); ++i)
    {
      parts[i].part = static_cast<quint32>(i);
      parts[i].part_count = static_cast<quint32>(parts.size());
      out.push_back(pack(parts[i]));
    }
    return out;
  }

  bool isSafeRelativePath(QString const& relative)
  {
    if (relative.isEmpty() || relative.startsWith('/') || relative.contains('\\')
        || relative.contains(':'))
      return false;
    for (QString const& part : relative.split('/'))
    {
      if (part.isEmpty() || part == "." || part == "..")
        return false;
    }
    return true;
  }

  namespace
  {
    QString extensionOf(QString const& relative)
    {
      int const slash = relative.lastIndexOf('/');
      int const dot = relative.lastIndexOf('.');
      return dot > slash ? relative.mid(dot + 1).toLower() : QString();
    }
  }

  bool isDirectMapFilePath(QString const& relative)
  {
    QStringList const parts = relative.split('/');
    return parts.size() == 4
        && parts[0].compare("world", Qt::CaseInsensitive) == 0
        && parts[1].compare("maps", Qt::CaseInsensitive) == 0
        && !parts[2].isEmpty() && !parts[3].isEmpty();
  }

  bool hasAllowedMapFileExtension(QString const& relative)
  {
    QString const ext = extensionOf(relative);
    return ext == "adt" || ext == "wdt" || ext == "wdl" || ext == "csv";
  }

  bool isAllowedMapFile(QString const& relative, QByteArray const& bytes, QString* why)
  {
    auto refuse = [&](QString const& reason)
    {
      if (why)
        *why = reason;
      return false;
    };

    if (!isSafeRelativePath(relative))
      return refuse("unsafe path");
    if (!isDirectMapFilePath(relative))
      return refuse("not directly in a map folder (world/maps/<map>/<file>; subfolders such as backups never travel)");
    if (!hasAllowedMapFileExtension(relative))
      return refuse("file type not allowed (only .adt, .wdt, .wdl, .csv)");
    if (bytes.size() > MaxMapFileBytes)
      return refuse("file too large");

    if (extensionOf(relative) == "csv")
    {
      for (char const c : bytes)
      {
        auto const u = static_cast<unsigned char>(c);
        if (u < 0x20 && u != '\t' && u != '\n' && u != '\r')
          return refuse("not a text file");
      }
      return true;
    }

    // ADT / WDT / WDL: chunked files whose first chunk is MVER, stored as the bytes "REVM".
    if (bytes.size() < 12 || !bytes.startsWith("REVM"))
      return refuse("not a valid map file (missing MVER header)");
    return true;
  }

  quint32 colorForPeer(quint32 id)
  {
    static constexpr quint32 palette[] = {
      0xffe6194b, 0xff3cb44b, 0xffffe119, 0xff4363d8, 0xfff58231, 0xff911eb4,
      0xff46f0f0, 0xfff032e6, 0xffbcf60c, 0xfffabebe, 0xff008080, 0xffe6beff,
    };
    return palette[id % (sizeof(palette) / sizeof(palette[0]))];
  }
}
