// This file is part of Noggit3, licensed under GNU General Public License (version 3).
//
// Live Session map checkout without Git: who has which tile, kept in checkouts.json.
//
//   [
//     {
//       "Map": "2547",
//       "Tile": "34, 28",
//       "Checked_out_by": "Zarkeven"
//     }
//   ]
//
// "Map" is the map id, "Tile" is "TileX, TileY", "Checked_out_by" is the editor's session name.
// The file may be edited by hand while the server runs: it is re-read when it changes on disk.

#pragma once

#include <noggit/collab/CollabProtocol.hpp>

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

#include <map>
#include <tuple>

namespace Noggit::Server
{
  class CheckoutStore
  {
  public:
    explicit CheckoutStore(QString path);

    QString const& path() const { return _path; }

    //! Read the file (missing file = no checkouts). Returns false and fills `error` on bad JSON.
    bool load(QString* error = nullptr);
    //! Re-read when the file changed on disk since the last load/save. True if it changed.
    bool reloadIfChangedOnDisk();

    //! Empty when the tile is free.
    QString ownerOf(qint32 map_id, qint32 x, qint32 y) const;
    //! May `user` edit this tile? (free, or checked out by `user`)
    bool mayEdit(qint32 map_id, qint32 x, qint32 y, QString const& user) const;

    QVector<Collab::CheckoutEntry> entriesFor(qint32 map_id) const;

    //! Check tiles out for `user`. Returns one line per tile that is someone else's.
    QStringList checkOut(qint32 map_id, QVector<Collab::CheckoutTile> const& tiles, QString const& user,
                         bool* changed);
    //! Release tiles. Only the owner may, unless `force` (session host). Returns refused lines.
    QStringList checkIn(qint32 map_id, QVector<Collab::CheckoutTile> const& tiles, QString const& user,
                        bool force, bool* changed);

    bool save();

  private:
    using Key = std::tuple<qint32, qint32, qint32>; // map, x, y

    QDateTime fileTime() const;

    QString _path;
    QDateTime _known_time;
    std::map<Key, QString> _owners;
  };
}
