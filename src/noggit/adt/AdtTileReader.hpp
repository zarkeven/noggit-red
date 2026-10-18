// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <ClientData.hpp>
#include <Listfile.hpp>

#include <cstdint>
#include <vector>

namespace noggit::adt
{
  //! Load archive data into \p out. Returns false if missing or read fails.
  [[nodiscard]] bool read_archive_file(BlizzardArchive::ClientData* client_data
      , BlizzardArchive::Listfile::FileKey const& key
      , std::vector<char>& out);

  /*!
   * Combine split ADT streams (root / tex0 / obj0) into one buffer compatible with
   * legacy single-file parsing (MHDR offsets relative to file offset 0x14).
   * Pass empty vectors for unused splits.
   */
  [[nodiscard]] std::vector<char> merge_split_adt_tile(std::vector<char> root_buffer
      , std::vector<char> const& tex0_buffer
      , std::vector<char> const& obj0_buffer);

  //! wowlib/wowdev Shadowlands+ MWDR/MWDS: MODF.doodadSet is an MWDR index when
  //! flags has use_sets_from_mwds (0x80). MWDS entries are WMO MODS indices.
  struct AdtDoodadSetTables
  {
    std::vector<std::uint16_t> mwds;
    struct Range
    {
      std::uint32_t begin = 0;
      std::uint32_t end = 0;
    };
    std::vector<Range> mwdr;

    [[nodiscard]] std::vector<std::uint16_t> sets_for_range_index(std::uint16_t doodad_set) const
    {
      std::vector<std::uint16_t> out;
      if (doodad_set >= mwdr.size())
      {
        return out;
      }
      Range const& r = mwdr[doodad_set];
      if (r.end < r.begin)
      {
        return out;
      }
      for (std::uint32_t i = r.begin; i <= r.end && i < mwds.size(); ++i)
      {
        out.push_back(mwds[i]);
      }
      return out;
    }

    //! Append a MODS-index span and return the new MWDR index (for MODF.doodadSet).
    [[nodiscard]] std::uint16_t append_range(std::vector<std::uint16_t> const& sets)
    {
      Range r;
      if (sets.empty())
      {
        r.begin = 1;
        r.end = 0;
      }
      else
      {
        r.begin = static_cast<std::uint32_t>(mwds.size());
        mwds.insert(mwds.end(), sets.begin(), sets.end());
        r.end = static_cast<std::uint32_t>(mwds.size() - 1);
      }
      mwdr.push_back(r);
      return static_cast<std::uint16_t>(mwdr.size() - 1);
    }
  };

  [[nodiscard]] AdtDoodadSetTables parse_doodad_set_tables(std::vector<char> const& obj0_buffer);
}
