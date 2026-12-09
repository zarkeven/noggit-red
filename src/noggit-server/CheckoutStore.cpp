// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "CheckoutStore.hpp"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSaveFile>

namespace Noggit::Server
{
  using namespace Noggit::Collab;

  namespace
  {
    bool validTile(qint32 x, qint32 y)
    {
      return x >= 0 && x < 64 && y >= 0 && y < 64;
    }

    //! JSON string literal for `s` (quotes and escapes), via Qt's own serializer.
    QString jsonString(QString const& s)
    {
      QByteArray const array = QJsonDocument(QJsonArray { s }).toJson(QJsonDocument::Compact); // ["..."]
      return QString::fromUtf8(array.mid(1, array.size() - 2));
    }

    //! "Map" may be written as a string ("2547") or a number (2547).
    bool readMapId(QJsonValue const& v, qint32& out)
    {
      bool ok = false;
      if (v.isDouble())
      {
        out = v.toInt();
        return true;
      }
      out = v.toString().trimmed().toInt(&ok);
      return ok;
    }

    //! "Tile": "TileX, TileY" (also accepts "34_28" and "34 28").
    bool readTile(QString const& text, qint32& x, qint32& y)
    {
      QStringList const parts = text.split(QRegularExpression("[,_\\s]+"), Qt::SkipEmptyParts);
      if (parts.size() != 2)
        return false;
      bool ok_x = false, ok_y = false;
      x = parts[0].toInt(&ok_x);
      y = parts[1].toInt(&ok_y);
      return ok_x && ok_y && validTile(x, y);
    }
  }

  CheckoutStore::CheckoutStore(QString path)
    : _path(std::move(path))
  {
  }

  QDateTime CheckoutStore::fileTime() const
  {
    QFileInfo const info(_path);
    return info.exists() ? info.lastModified() : QDateTime();
  }

  bool CheckoutStore::load(QString* error)
  {
    _known_time = fileTime();
    QFile f(_path);
    if (!f.exists())
    {
      _owners.clear();
      return true;
    }
    if (!f.open(QIODevice::ReadOnly))
    {
      if (error)
        *error = f.errorString();
      return false;
    }

    QJsonParseError parse_error;
    QJsonDocument const doc = QJsonDocument::fromJson(f.readAll(), &parse_error);
    if (parse_error.error != QJsonParseError::NoError)
    {
      if (error)
        *error = parse_error.errorString();
      return false; // keep what we had rather than dropping everyone's checkouts
    }

    // a bare array, or {"checkouts": [...]}
    QJsonArray const array = doc.isArray() ? doc.array() : doc.object().value("checkouts").toArray();
    std::map<Key, QString> owners;
    for (QJsonValue const v : array)
    {
      QJsonObject const o = v.toObject();
      qint32 map_id = 0, x = 0, y = 0;
      QString const user = o.value("Checked_out_by").toString().trimmed();
      if (!readMapId(o.value("Map"), map_id) || !readTile(o.value("Tile").toString(), x, y) || user.isEmpty())
        continue;
      owners[{ map_id, x, y }] = user;
    }
    _owners = std::move(owners);
    return true;
  }

  bool CheckoutStore::reloadIfChangedOnDisk()
  {
    if (fileTime() == _known_time)
      return false;
    auto const before = _owners;
    QString error;
    if (!load(&error))
      return false;
    return before != _owners;
  }

  QString CheckoutStore::ownerOf(qint32 map_id, qint32 x, qint32 y) const
  {
    auto const it = _owners.find({ map_id, x, y });
    return it == _owners.end() ? QString() : it->second;
  }

  bool CheckoutStore::mayEdit(qint32 map_id, qint32 x, qint32 y, QString const& user) const
  {
    QString const owner = ownerOf(map_id, x, y);
    return owner.isEmpty() || owner.compare(user, Qt::CaseInsensitive) == 0;
  }

  QVector<CheckoutEntry> CheckoutStore::entriesFor(qint32 map_id) const
  {
    QVector<CheckoutEntry> out;
    for (auto const& [key, user] : _owners)
      if (std::get<0>(key) == map_id)
        out.push_back(CheckoutEntry { std::get<1>(key), std::get<2>(key), user });
    return out;
  }

  QStringList CheckoutStore::checkOut(qint32 map_id, QVector<CheckoutTile> const& tiles, QString const& user,
                                      bool* changed)
  {
    QStringList refused;
    for (auto const& t : tiles)
    {
      if (!validTile(t.x, t.y))
        continue;
      QString const owner = ownerOf(map_id, t.x, t.y);
      if (!owner.isEmpty() && owner.compare(user, Qt::CaseInsensitive) != 0)
      {
        refused << QString("%1_%2 (checked out by %3)").arg(t.x).arg(t.y).arg(owner);
        continue;
      }
      if (owner.isEmpty())
      {
        _owners[{ map_id, t.x, t.y }] = user;
        if (changed)
          *changed = true;
      }
    }
    return refused;
  }

  QStringList CheckoutStore::checkIn(qint32 map_id, QVector<CheckoutTile> const& tiles, QString const& user,
                                     bool force, bool* changed)
  {
    QStringList refused;
    for (auto const& t : tiles)
    {
      auto const it = _owners.find({ map_id, t.x, t.y });
      if (it == _owners.end())
        continue;
      if (!force && it->second.compare(user, Qt::CaseInsensitive) != 0)
      {
        refused << QString("%1_%2 (checked out by %3)").arg(t.x).arg(t.y).arg(it->second);
        continue;
      }
      _owners.erase(it);
      if (changed)
        *changed = true;
    }
    return refused;
  }

  bool CheckoutStore::save()
  {
    // Written by hand so the keys keep the documented order (QJsonObject would sort them).
    QString text = "[\n";
    bool first = true;
    for (auto const& [key, user] : _owners)
    {
      if (!first)
        text += ",\n";
      first = false;
      text += QString("  {\n    \"Map\": %1,\n    \"Tile\": %2,\n    \"Checked_out_by\": %3\n  }")
                .arg(jsonString(QString::number(std::get<0>(key))),
                     jsonString(QString("%1, %2").arg(std::get<1>(key)).arg(std::get<2>(key))),
                     jsonString(user));
    }
    text += first ? "]\n" : "\n]\n";

    QSaveFile f(_path);
    if (!f.open(QIODevice::WriteOnly))
      return false;
    f.write(text.toUtf8());
    if (!f.commit())
      return false;
    _known_time = fileTime();
    return true;
  }
}
