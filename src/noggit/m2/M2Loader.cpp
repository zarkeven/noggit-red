// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/m2/M2Loader.hpp>

#include <noggit/Log.h>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/format/ChunkReader.hpp>
#include <noggit/project/CurrentProject.hpp>

#include <ClientData.hpp>
#include <ClientFile.hpp>
#include <Listfile.hpp>

#include <cstring>
#include <optional>
#include <stdexcept>
#include <vector>

namespace Noggit::M2
{
  namespace
  {
    using ChunkHeader = Noggit::Format::ChunkHeader;

    constexpr std::uint32_t kMd20Magic = Noggit::Format::make_fourcc('M', 'D', '2', '0');
    constexpr std::uint32_t kMd21Magic = Noggit::Format::make_fourcc('M', 'D', '2', '1');

    struct M2ArrayU32Disk
    {
      std::uint32_t count;
      std::uint32_t ofs;
    };

    struct M2PartTrackDisk
    {
      M2ArrayU32Disk times;
      M2ArrayU32Disk values;
    };

    struct M2ExtendedParticleDisk
    {
      float z_source;
      float color_mult;
      float alpha_mult;
      M2PartTrackDisk alpha_cutoff;
    };
    static_assert(sizeof(M2ExtendedParticleDisk) == 28, "wowlib M2ExtendedParticle on-disk size");

    void read_part_track(
      char const* base
    , std::size_t size
    , M2ArrayU32Disk const& times
    , M2ArrayU32Disk const& values
    , LoadedData::ExtendedParticle& out)
    {
      out.cutoff_times.clear();
      out.cutoff_values.clear();
      auto in_range = [&](std::uint32_t ofs, std::uint64_t bytes) -> bool
      {
        return bytes == 0 || (static_cast<std::uint64_t>(ofs) + bytes <= size);
      };

      std::uint64_t const tbytes = static_cast<std::uint64_t>(times.count) * sizeof(std::int16_t);
      std::uint64_t const vbytes = static_cast<std::uint64_t>(values.count) * sizeof(std::int16_t);
      if (times.count && in_range(times.ofs, tbytes))
      {
        auto const* p = reinterpret_cast<std::int16_t const*>(base + times.ofs);
        out.cutoff_times.assign(p, p + times.count);
      }
      if (values.count && in_range(values.ofs, vbytes))
      {
        auto const* p = reinterpret_cast<std::int16_t const*>(base + values.ofs);
        out.cutoff_values.assign(p, p + values.count);
      }
      if (out.cutoff_values.size() > out.cutoff_times.size())
      {
        out.cutoff_values.resize(out.cutoff_times.size());
      }
      if (out.cutoff_times.size() > out.cutoff_values.size())
      {
        out.cutoff_times.resize(out.cutoff_values.size());
      }
    }

    void parse_expt_chunk(LoadedData& out, BlizzardArchive::ClientFile& file, ChunkHeader const& chunk)
    {
      if (chunk.size < 12u || (chunk.size % 12u) != 0)
      {
        file.seek(chunk.data_pos + chunk.size);
        return;
      }
      std::size_t const n = chunk.size / 12u;
      out.extended_particles.resize(n);
      file.seek(chunk.data_pos);
      for (std::size_t i = 0; i < n; ++i)
      {
        float trip[3] = {};
        file.read(trip, sizeof(trip));
        out.extended_particles[i].z_source = trip[0];
        out.extended_particles[i].color_mult = trip[1];
        out.extended_particles[i].alpha_mult = trip[2];
      }
    }

    void parse_exp2_chunk(LoadedData& out, BlizzardArchive::ClientFile& file, ChunkHeader const& chunk)
    {
      if (chunk.size < sizeof(M2ArrayU32Disk))
      {
        file.seek(chunk.data_pos + chunk.size);
        return;
      }

      std::vector<char> payload(chunk.size);
      file.seek(chunk.data_pos);
      file.read(payload.data(), chunk.size);

      auto const* arr = reinterpret_cast<M2ArrayU32Disk const*>(payload.data());
      std::uint64_t const rec_bytes = static_cast<std::uint64_t>(arr->count) * sizeof(M2ExtendedParticleDisk);
      if (arr->count == 0
          || static_cast<std::uint64_t>(arr->ofs) + rec_bytes > payload.size())
      {
        return;
      }

      out.extended_particles.resize(arr->count);
      char const* const base = payload.data();
      auto const* recs = reinterpret_cast<M2ExtendedParticleDisk const*>(base + arr->ofs);
      for (std::uint32_t i = 0; i < arr->count; ++i)
      {
        LoadedData::ExtendedParticle& dst = out.extended_particles[i];
        dst.z_source = recs[i].z_source;
        dst.color_mult = recs[i].color_mult;
        dst.alpha_mult = recs[i].alpha_mult;
        read_part_track(base, payload.size(), recs[i].alpha_cutoff.times, recs[i].alpha_cutoff.values, dst);
      }
    }

    void read_u32_array(
      BlizzardArchive::ClientFile& file
    , ChunkHeader const& chunk
    , std::vector<std::uint32_t>& out)
    {
      if (chunk.size % sizeof(std::uint32_t) != 0)
      {
        throw std::runtime_error("M2 chunk size is not a multiple of uint32_t");
      }

      out.resize(chunk.size / sizeof(std::uint32_t));
      if (!out.empty())
      {
        file.seek(chunk.data_pos);
        file.read(out.data(), chunk.size);
      }
    }

    void parse_md21_chunk(
      LoadedData& out
    , BlizzardArchive::ClientFile& file
    , ChunkHeader const& chunk)
    {
      if (chunk.size < sizeof(ModelHeader))
      {
        throw std::runtime_error("MD21 chunk too small for ModelHeader");
      }

      file.seek(chunk.data_pos);
      std::memcpy(&out.header, file.getPointer(), sizeof(ModelHeader));

      if (std::memcmp(out.header.id, "MD20", 4) != 0)
      {
        throw std::runtime_error("MD21 chunk does not contain MD20 header");
      }

      out.data_base = reinterpret_cast<std::uint8_t const*>(file.getBuffer()) + chunk.data_pos;
      out.data_size = chunk.size;
      out.is_md21 = true;
    }

    void load_legacy_md20(LoadedData& out, BlizzardArchive::ClientFile& file)
    {
      file.seek(0);
      std::memcpy(&out.header, file.getBuffer(), sizeof(ModelHeader));

      if (std::memcmp(out.header.id, "MD20", 4) != 0)
      {
        throw std::runtime_error("File does not start with MD20 header");
      }

      out.data_base = reinterpret_cast<std::uint8_t const*>(file.getBuffer());
      out.data_size = file.getSize();
      out.is_md21 = false;
    }

    void load_chunked(LoadedData& out, BlizzardArchive::ClientFile& file, std::string const& path)
    {
      std::size_t const file_end = file.getSize();
      bool found_md21 = false;
      bool have_exp2 = false;

      file.seek(0);
      try
      {
        while (file.getPos() < file_end)
        {
          ChunkHeader chunk;
          if (!Noggit::Format::read_chunk_header(file, file_end, chunk))
          {
            break;
          }

          switch (chunk.fourcc)
          {
          case kMd21Magic:
            parse_md21_chunk(out, file, chunk);
            found_md21 = true;
            Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
            break;
          case Noggit::Format::make_fourcc('T', 'X', 'I', 'D'):
            read_u32_array(file, chunk, out.texture_file_data_ids);
            // read_u32_array already leaves the cursor at the end of the payload.
            break;
          case Noggit::Format::make_fourcc('S', 'F', 'I', 'D'):
            read_u32_array(file, chunk, out.skin_file_data_ids);
            break;
          case Noggit::Format::make_fourcc('A', 'F', 'I', 'D'):
          {
            if (chunk.size % sizeof(AnimFileEntry) != 0)
            {
              throw std::runtime_error("AFID chunk size is not a multiple of AnimFileEntry");
            }
            out.anim_file_entries.resize(chunk.size / sizeof(AnimFileEntry));
            if (!out.anim_file_entries.empty())
            {
              file.seek(chunk.data_pos);
              file.read(out.anim_file_entries.data(), chunk.size);
            }
            break;
          }
          case Noggit::Format::make_fourcc('S', 'K', 'I', 'D'):
          {
            if (chunk.size >= sizeof(std::uint32_t))
            {
              file.seek(chunk.data_pos);
              file.read(&out.skeleton_file_id, sizeof(std::uint32_t));
            }
            file.seek(chunk.data_pos + chunk.size);
            break;
          }
          case Noggit::Format::make_fourcc('P', 'F', 'I', 'D'):
          case Noggit::Format::make_fourcc('B', 'F', 'I', 'D'):
          case Noggit::Format::make_fourcc('T', 'X', 'A', 'C'):
            Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
            break;
          case Noggit::Format::make_fourcc('E', 'X', 'P', 'T'):
            if (!have_exp2)
            {
              parse_expt_chunk(out, file, chunk);
            }
            else
            {
              Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
            }
            break;
          case Noggit::Format::make_fourcc('E', 'X', 'P', '2'):
            parse_exp2_chunk(out, file, chunk);
            have_exp2 = true;
            break;
          case Noggit::Format::make_fourcc('P', 'A', 'B', 'C'):
          case Noggit::Format::make_fourcc('P', 'A', 'D', 'C'):
          case Noggit::Format::make_fourcc('P', 'S', 'B', 'C'):
          case Noggit::Format::make_fourcc('P', 'E', 'D', 'C'):
          case Noggit::Format::make_fourcc('L', 'D', 'V', '1'):
          case Noggit::Format::make_fourcc('R', 'P', 'I', 'D'):
          case Noggit::Format::make_fourcc('G', 'P', 'I', 'D'):
            Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
            break;
          case Noggit::Format::make_fourcc('W', 'F', 'V', '1'):
          case Noggit::Format::make_fourcc('W', 'F', 'V', '2'):
          case Noggit::Format::make_fourcc('W', 'F', 'V', '3'):
            out.has_waterfall_path = true;
            Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
            break;
          case Noggit::Format::make_fourcc('E', 'D', 'G', 'F'):
            out.has_edgf = true;
            Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
            break;
          case Noggit::Format::make_fourcc('P', 'G', 'D', '1'):
          case Noggit::Format::make_fourcc('P', 'F', 'D', 'C'):
          case Noggit::Format::make_fourcc('N', 'E', 'R', 'F'):
          case Noggit::Format::make_fourcc('D', 'E', 'T', 'L'):
          case Noggit::Format::make_fourcc('D', 'B', 'O', 'C'):
          case Noggit::Format::make_fourcc('A', 'F', 'R', 'A'):
          case Noggit::Format::make_fourcc('P', 'C', 'O', 'L'):
          case Noggit::Format::make_fourcc('D', 'P', 'I', 'V'):
          case Noggit::Format::make_fourcc('T', 'E', 'X', 'L'):
            Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
            break;
          default:
            Noggit::Format::log_unknown_chunk_once(path, chunk.fourcc, chunk.size);
            Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
            break;
          }
        }
      }
      catch (std::exception const& e)
      {
        // Keep MD21/TXID already parsed — trailing unknown/corrupt chunks must not reject the model.
        if (!found_md21)
        {
          throw;
        }
        LogError << "M2 chunk walk stopped early for '" << path << "': " << e.what() << std::endl;
      }

      if (!found_md21)
      {
        throw std::runtime_error("Chunked M2 file missing MD21 chunk");
      }
    }
  }

  bool is_valid_m2_version(
    std::uint32_t packed_version
  , Noggit::Project::ProjectVersion project_version)
  {
    switch (project_version)
    {
    case Noggit::Project::ProjectVersion::WOTLK:
      return packed_version == m2_version_wrath;
    case Noggit::Project::ProjectVersion::SL:
    case Noggit::Project::ProjectVersion::LEGION:
    case Noggit::Project::ProjectVersion::BFA:
      return packed_version >= m2_version_cataclysm && packed_version <= 280;
    case Noggit::Project::ProjectVersion::CATA:
    case Noggit::Project::ProjectVersion::PANDARIA:
    case Noggit::Project::ProjectVersion::WOD:
      return packed_version >= m2_version_cataclysm && packed_version <= m2_version_legion_bfa_sl;
    default:
      return packed_version >= m2_version_classic && packed_version <= 280;
    }
  }

  std::string resolve_file_data_id_path(std::uint32_t file_data_id)
  {
    if (file_data_id == 0)
    {
      return {};
    }

    auto* client = Noggit::Application::NoggitApplication::instance()->clientData();
    BlizzardArchive::Listfile::FileKey key(file_data_id);
    key.deduceOtherComponent(client->listfile());
    if (!key.hasFilepath())
    {
      return {};
    }
    return key.filepath();
  }

  LoadedData load(
    BlizzardArchive::ClientFile& file
  , BlizzardArchive::Listfile::FileKey const& file_key)
  {
    LoadedData out;

    if (file.isEof() || file.getSize() < 4)
    {
      throw std::runtime_error("M2 file is empty or too small");
    }

    std::uint32_t const first_magic = *reinterpret_cast<std::uint32_t const*>(file.getBuffer());
    std::string const path = file_key.hasFilepath()
      ? file_key.filepath()
      : std::to_string(file_key.fileDataID());

    if (first_magic == kMd20Magic)
    {
      load_legacy_md20(out, file);
    }
    else
    {
      load_chunked(out, file, path);
    }

    return out;
  }

  std::vector<char> anim_chunk_payload(char const* data, std::size_t size, std::uint32_t fourcc)
  {
    if (!data || size < 8)
    {
      return {};
    }

    std::uint32_t lead = 0;
    std::memcpy(&lead, data, 4);
    constexpr std::uint32_t kAfm2 = Noggit::Format::make_fourcc('A', 'F', 'M', '2');
    if (lead != kAfm2)
    {
      if (fourcc == kAfm2)
      {
        return std::vector<char>(data, data + size);
      }
      return {};
    }

    for (std::size_t pos = 0; pos + 8 <= size;)
    {
      std::uint32_t magic = 0;
      std::uint32_t chunk_size = 0;
      std::memcpy(&magic, data + pos, 4);
      std::memcpy(&chunk_size, data + pos + 4, 4);
      if (chunk_size > size - pos - 8)
      {
        break;
      }
      if (magic == fourcc)
      {
        return std::vector<char>(data + pos + 8, data + pos + 8 + chunk_size);
      }
      pos += 8 + chunk_size;
    }
    return {};
  }

  namespace
  {
    struct M2ArrayRef
    {
      std::uint32_t n = 0;
      std::uint32_t ofs = 0;
    };

    bool array_in_range(std::size_t buf_size, M2ArrayRef const& ref, std::size_t elem_size)
    {
      if (ref.n == 0)
      {
        return true;
      }
      if (elem_size == 0)
      {
        return false;
      }
      std::uint64_t const bytes = static_cast<std::uint64_t>(ref.n) * elem_size;
      return ref.ofs <= buf_size && bytes <= buf_size - ref.ofs;
    }

    void parse_skel_afid(char const* data, std::size_t size, std::vector<AnimFileEntry>& out)
    {
      if (!data || size < sizeof(AnimFileEntry) || (size % sizeof(AnimFileEntry)) != 0)
      {
        return;
      }
      out.resize(size / sizeof(AnimFileEntry));
      std::memcpy(out.data(), data, size);
    }

    void parse_sks1(char const* data, std::size_t size, LoadedSkeleton& out)
    {
      if (!data || size < 32)
      {
        return;
      }
      M2ArrayRef loops{};
      M2ArrayRef seqs{};
      M2ArrayRef lookups{};
      std::memcpy(&loops, data + 0, sizeof(loops));
      std::memcpy(&seqs, data + 8, sizeof(seqs));
      std::memcpy(&lookups, data + 16, sizeof(lookups));

      if (array_in_range(size, loops, sizeof(std::uint32_t)))
      {
        out.global_loops.resize(loops.n);
        if (loops.n)
        {
          std::memcpy(out.global_loops.data(), data + loops.ofs, loops.n * sizeof(std::uint32_t));
        }
      }
      if (array_in_range(size, seqs, sizeof(ModelAnimation)))
      {
        out.sequences.resize(seqs.n);
        if (seqs.n)
        {
          std::memcpy(out.sequences.data(), data + seqs.ofs, seqs.n * sizeof(ModelAnimation));
        }
      }
    }

    void parse_skb1(char const* data, std::size_t size, LoadedSkeleton& out)
    {
      if (!data || size < 16)
      {
        return;
      }
      M2ArrayRef bones{};
      std::memcpy(&bones, data, sizeof(bones));
      if (!array_in_range(size, bones, sizeof(ModelBoneDef)))
      {
        return;
      }
      out.bone_block.assign(data, data + size);
      out.n_bones = bones.n;
      out.ofs_bones = bones.ofs;
    }

    void parse_skpd_parent(char const* data, std::size_t size, std::uint32_t& parent_id)
    {
      // wowlib SkelParentData: 8 bytes pad, u32 parent_skel_file_id, 4 bytes pad.
      if (!data || size < 12)
      {
        return;
      }
      std::memcpy(&parent_id, data + 8, sizeof(parent_id));
    }

    void parse_skel_file(BlizzardArchive::ClientFile& file, LoadedSkeleton& out, std::uint32_t* parent_id)
    {
      std::size_t const file_end = file.getSize();
      file.seek(0);
      while (file.getPos() < file_end)
      {
        Noggit::Format::ChunkHeader chunk;
        if (!Noggit::Format::read_chunk_header(file, file_end, chunk))
        {
          break;
        }
        switch (chunk.fourcc)
        {
        case Noggit::Format::make_fourcc('S', 'K', 'S', '1'):
        {
          std::vector<char> payload(chunk.size);
          file.seek(chunk.data_pos);
          if (chunk.size)
          {
            file.read(payload.data(), chunk.size);
          }
          parse_sks1(payload.data(), payload.size(), out);
          break;
        }
        case Noggit::Format::make_fourcc('S', 'K', 'B', '1'):
        {
          std::vector<char> payload(chunk.size);
          file.seek(chunk.data_pos);
          if (chunk.size)
          {
            file.read(payload.data(), chunk.size);
          }
          parse_skb1(payload.data(), payload.size(), out);
          break;
        }
        case Noggit::Format::make_fourcc('A', 'F', 'I', 'D'):
        {
          std::vector<char> payload(chunk.size);
          file.seek(chunk.data_pos);
          if (chunk.size)
          {
            file.read(payload.data(), chunk.size);
          }
          parse_skel_afid(payload.data(), payload.size(), out.anim_file_entries);
          break;
        }
        case Noggit::Format::make_fourcc('S', 'K', 'P', 'D'):
        {
          if (parent_id && chunk.size >= 12)
          {
            std::vector<char> payload(chunk.size);
            file.seek(chunk.data_pos);
            file.read(payload.data(), chunk.size);
            parse_skpd_parent(payload.data(), payload.size(), *parent_id);
          }
          else
          {
            Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
          }
          break;
        }
        default:
          Noggit::Format::skip_chunk_data(file, chunk.size, file_end);
          break;
        }
      }
    }
  }

  std::optional<LoadedSkeleton> load_skeleton(std::uint32_t skeleton_file_id)
  {
    if (skeleton_file_id == 0)
    {
      return std::nullopt;
    }

    auto* client = Noggit::Application::NoggitApplication::instance()->clientData();
    if (!client)
    {
      return std::nullopt;
    }

    BlizzardArchive::Listfile::FileKey key(skeleton_file_id);
    key.deduceOtherComponent(client->listfile());
    if (!client->exists(key))
    {
      LogError << "M2 SKID .skel " << skeleton_file_id << " not found." << std::endl;
      return std::nullopt;
    }

    try
    {
      BlizzardArchive::ClientFile file(key, client);
      if (file.isEof())
      {
        return std::nullopt;
      }

      LoadedSkeleton out;
      std::uint32_t parent_id = 0;
      parse_skel_file(file, out, &parent_id);

      if (out.anim_file_entries.empty() && parent_id != 0 && client->exists(BlizzardArchive::Listfile::FileKey(parent_id)))
      {
        BlizzardArchive::Listfile::FileKey parent_key(parent_id);
        parent_key.deduceOtherComponent(client->listfile());
        try
        {
          BlizzardArchive::ClientFile parent(parent_key, client);
          LoadedSkeleton parent_skel;
          parse_skel_file(parent, parent_skel, nullptr);
          if (out.anim_file_entries.empty())
          {
            out.anim_file_entries = std::move(parent_skel.anim_file_entries);
          }
        }
        catch (...)
        {
        }
      }

      return out;
    }
    catch (std::exception const& e)
    {
      LogError << "Failed to load M2 .skel " << skeleton_file_id << ": " << e.what() << std::endl;
      return std::nullopt;
    }
  }
}
