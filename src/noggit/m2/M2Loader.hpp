// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/ModelHeaders.h>
#include <noggit/project/ApplicationProject.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace BlizzardArchive
{
  class ClientFile;
}

namespace BlizzardArchive::Listfile
{
  class FileKey;
}

namespace Noggit::M2
{
  //! wowlib m2::chunked::record::AnimFileEntry — AFID payload (FourCC not reversed).
  struct AnimFileEntry
  {
    std::uint16_t anim_id = 0;
    std::uint16_t sub_anim_id = 0;
    std::uint32_t file_id = 0;
  };
  static_assert(sizeof(AnimFileEntry) == 8, "AFID AnimFileEntry size");

  struct LoadedData
  {
    std::uint8_t const* data_base = nullptr;
    std::size_t data_size = 0;
    ModelHeader header{};
    bool is_md21 = false;

    std::vector<std::uint32_t> texture_file_data_ids;
    std::vector<std::uint32_t> skin_file_data_ids;
    //! AFID entries: (anim_id, sub_anim_id) → .anim FileDataID (wowlib AnimFileEntry).
    std::vector<AnimFileEntry> anim_file_entries;
    //! SKID: .skel FileDataID (0 = not skel-based). wowlib `_skeleton_engaged`.
    std::uint32_t skeleton_file_id = 0;
    //! WFV1/WFV2/WFV3 present — client waterfall (or waterfall-tech) shader path.
    bool has_waterfall_path = false;
    //! EDGF chunk (SL 9.0.1+). wowlib: applied to batches whose flags2 has 0x8.
    //! Presence means the skin's geoset_index field is BfA+ flags2, not a leftover id.
    bool has_edgf = false;

    //! wowlib EXPT / EXP2: one record per particle emitter (empty if neither chunk).
    struct ExtendedParticle
    {
      float z_source = 0.f;
      float color_mult = 1.f;
      float alpha_mult = 1.f;
      std::vector<std::int16_t> cutoff_times;
      std::vector<std::int16_t> cutoff_values;
    };
    std::vector<ExtendedParticle> extended_particles;
  };

  //! wowlib Skeleton: sequences/bones/AFID pulled out of the MD20 into .skel (7.3+).
  struct LoadedSkeleton
  {
    std::vector<ModelAnimation> sequences;
    std::vector<int> global_loops;
    //! Full SKB1 payload; bone defs live at ofs_bones (relative to this buffer).
    std::vector<char> bone_block;
    std::uint32_t n_bones = 0;
    std::uint32_t ofs_bones = 0;
    std::vector<AnimFileEntry> anim_file_entries;
  };

  [[nodiscard]] std::optional<LoadedSkeleton> load_skeleton(std::uint32_t skeleton_file_id);

  //! AFM2 / AFSA / AFSB payload from a chunked .anim; raw files return the whole
  //! buffer only when @a fourcc is AFM2 (wowlib AnimCache::window).
  [[nodiscard]] std::vector<char> anim_chunk_payload(
    char const* data
  , std::size_t size
  , std::uint32_t fourcc);

  [[nodiscard]] LoadedData load(
    BlizzardArchive::ClientFile& file
  , BlizzardArchive::Listfile::FileKey const& file_key);

  [[nodiscard]] bool is_valid_m2_version(
    std::uint32_t packed_version
  , Noggit::Project::ProjectVersion project_version);

  [[nodiscard]] std::string resolve_file_data_id_path(std::uint32_t file_data_id);

  //! wowlib: external .anim iff (flags & 0x130) == 0 and not an alias (0x40).
  [[nodiscard]] inline bool sequence_owns_anim_file(std::uint32_t sequence_flags)
  {
    return (sequence_flags & 0x130u) == 0u && (sequence_flags & 0x40u) == 0u;
  }
}
