// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/MapHeaders.h>

#include <cstddef>
#include <cstdint>
#include <string>

namespace BlizzardArchive
{
  class ClientFile;
  class ClientData;
}

namespace Noggit::Adt
{
  //! Physical ADT file a chunk slice is written to (wowlib FileKind).
  enum class AdtFileKind
  {
    monolithic, //!< Pre-Cata single .adt (every sub-chunk).
    root,       //!< Cata+ root: header + terrain / liquids / sounds.
    tex0,       //!< Cata+ _tex0.adt: headerless MCNK (MCLY/MCSH/MCAL).
    obj0        //!< Cata+ _obj0.adt: headerless MCNK (MCRD/MCRW).
  };

  [[nodiscard]] std::string split_adt_path(std::string const& root_adt_path, char const* suffix);

  //! Write overlay bytes without ClientFile copies or stdout chatter.
  //! Writes to a temp file then replaces the target; returns false (target untouched) on failure.
  [[nodiscard]] bool write_overlay_file ( std::string const& archive_path
                          , char const* bytes
                          , std::size_t size
                          , BlizzardArchive::ClientData* client_data
                          , bool verbose);

  [[nodiscard]] std::uint32_t read_holes_from_header(
    mcnk_flags const& flags
  , std::uint64_t holes_high_res
  , std::uint16_t holes_low_res);

  void decode_holes_to_mask(
    mcnk_flags const& flags
  , std::uint64_t holes_high_res
  , std::uint16_t holes_low_res
  , std::uint32_t& out_holes_mask);

  // Collapse an 8×8 unit mask to classic 4×4 (OR of each 2×2). Matches wowlib/wowdev.
  [[nodiscard]] std::uint32_t collapse_holes_8x8_to_4x4(std::uint64_t holes_8x8);

  // Expand classic 4×4 hole bits into an 8×8 mask (each low-res cell → its 2×2 units).
  [[nodiscard]] std::uint64_t expand_holes_4x4_to_8x8(std::uint32_t holes_4x4);

  // Mask used for terrain rendering: true 8×8 when high_res_holes is set, else expanded 4×4.
  [[nodiscard]] std::uint64_t render_holes_mask(
    mcnk_flags const& flags
  , std::uint64_t holes_high_res
  , std::uint32_t holes_4x4);

  // Write the 64-bit hole mask into SMChunk ofsHeight/ofsNormal (header +0x14) and set high_res_holes.
  void stamp_high_res_holes(MapChunkHeader& header, std::uint64_t holes_8x8);


  struct ChunkIter
  {
    std::uint32_t fourcc = 0;
    std::uint32_t size = 0;
    std::size_t data_pos = 0;
  };

  [[nodiscard]] bool read_next_chunk(BlizzardArchive::ClientFile& file, std::size_t end_pos, ChunkIter& out);
}
