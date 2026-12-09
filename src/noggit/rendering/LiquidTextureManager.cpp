// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "LiquidTextureManager.hpp"
#include "opengl/context.inl"
#include "noggit/DBC.h"
#include "noggit/Log.h"
#include "noggit/MapHeaders.h"
#include "noggit/application/NoggitApplication.hpp"
#include "noggit/application/Utils.hpp"
#include "noggit/project/CurrentProject.hpp"
#include <noggit/TextureManager.h>

#include <blizzard-database-library/include/BlizzardDatabase.h>
#include <blizzard-database-library/include/BlizzardDatabaseTable.h>
#include <structures/FileStructures.h>

#include <ClientFile.hpp>
#include <Listfile.hpp>

#include <QCoreApplication>
#include <QDir>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace Noggit::Rendering;

namespace
{
  std::string to_lower_ascii(std::string s)
  {
    for (auto& ch : s)
      ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
  }

  std::string repair_liquid_texture_path(std::string path)
  {
    // WDC3 string-array offsets sometimes land 4 bytes into "xtextures\...", yielding "tures\...".
    if (path.size() >= 5)
    {
      std::string lower = to_lower_ascii(path);
      if (lower.starts_with("tures/") || lower.starts_with("tures\\"))
        path.insert(0, "xtex");
    }
    return path;
  }

  // "XTextures\\river\\lake_a.1.blp" / "lake_a.%d.blp" → strip prefix for numbered loader.
  // Static single BLPs keep the full path including ".blp".
  std::string normalize_liquid_filename(std::string path)
  {
    path = repair_liquid_texture_path(std::move(path));
    auto pct = path.find('%');
    if (pct != std::string::npos)
      return path.substr(0, pct);

    std::string const lower = to_lower_ascii(path);
    if (lower.size() >= 5 && lower.ends_with(".blp"))
    {
      // Match "...name.12.blp" (classic animated strip frame).
      std::size_t end = lower.size() - 4; // before .blp
      std::size_t i = end;
      while (i > 0 && std::isdigit(static_cast<unsigned char>(lower[i - 1])))
        --i;
      if (i < end && i > 0 && lower[i - 1] == '.')
        return path.substr(0, i); // keep trailing '.'
    }
    return path;
  }

  // lake_a.1.blp / fast_a.16.blp → "…/lake_a." strip prefix. swampalgae_shallow01.blp is static.
  std::optional<std::string> numbered_strip_prefix(std::string const& path)
  {
    std::string const lower = to_lower_ascii(path);
    if (lower.size() < 5 || !lower.ends_with(".blp"))
      return std::nullopt;
    std::size_t const end = lower.size() - 4;
    std::size_t i = end;
    while (i > 0 && std::isdigit(static_cast<unsigned char>(lower[i - 1])))
      --i;
    if (i == end || i == 0 || lower[i - 1] != '.')
      return std::nullopt;
    return path.substr(0, i);
  }

  using ProfileMap = tsl::robin_map<unsigned, LiquidTextureManager::LiquidTextureProfile>;

  bool is_procedural_slot(std::string const& path)
  {
    return to_lower_ascii(path).find("procedural") != std::string::npos;
  }

  // Client unused slots are empty or procedural* tokens — do not invent a BLP.
  // Magma0 / Slime0 stills omit ".blp"; numbered prefixes end with '.' (lava.).
  std::string prepare_slot_filename(std::string path)
  {
    path = repair_liquid_texture_path(std::move(path));
    if (path.empty() || is_procedural_slot(path))
      return {};

    std::string const lower = to_lower_ascii(path);
    bool const has_pct = path.find('%') != std::string::npos;
    bool const has_blp = lower.size() >= 4 && lower.ends_with(".blp");
    bool const numbered_prefix = !path.empty() && path.back() == '.';
    if (!has_pct && !has_blp && !numbered_prefix)
      path += ".blp";
    return path;
  }

  GLuint make_dummy_liquid_array()
  {
    GLuint tex = 0;
    gl.genTextures(1, &tex);
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, tex);
    unsigned char const px[4] = {0, 0, 0, 0};
    gl.texImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, 1, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    return tex;
  }

  struct UploadedLiquidArray
  {
    GLuint texture = 0;
    unsigned n_frames = 0;
  };

  UploadedLiquidArray upload_liquid_array(Noggit::NoggitRenderContext context
    , std::string filename
    , bool fallback_lake
    , unsigned frame_hint = 0)
  {
    filename = prepare_slot_filename(std::move(filename));
    if (filename.empty())
    {
      if (!fallback_lake)
        return {};
      filename = "XTextures\\river\\lake_a.";
    }

    filename = normalize_liquid_filename(filename);

    // Numbered strip ("lake_a." + "1.blp") or a single static ".blp" path from modern LiquidType.
    bool static_blp = filename.size() >= 4
      && (filename.compare(filename.size() - 4, 4, ".blp") == 0
          || filename.compare(filename.size() - 4, 4, ".BLP") == 0);
    std::string frame0 = static_blp ? filename : (filename + "1.blp");

    auto* client = Noggit::Application::NoggitApplication::instance()->clientData();
    if (!client->exists(BlizzardArchive::Listfile::FileKey(frame0)))
    {
      if (!fallback_lake)
      {
        return {};
      }
      LogError << "Liquid texture missing (" << frame0
               << "); falling back to lake_a." << std::endl;
      filename = "XTextures\\river\\lake_a.";
      frame0 = filename + "1.blp";
      static_blp = false;
    }

    GLuint array = 0;
    gl.genTextures(1, &array);
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, array);

    blp_texture tex(frame0, context);
    tex.finishLoading();

    int width_ = tex.width();
    int height_ = tex.height();
    const unsigned mip_level = tex.mip_level();
    const bool is_uncompressed = !tex.compression_format();

    constexpr unsigned N_FRAMES = 30;
    unsigned const max_frames = static_blp
      ? 1u
      : (frame_hint > 1u ? std::min(N_FRAMES, frame_hint) : N_FRAMES);

    if (is_uncompressed)
    {
      for (unsigned int j = 0; j < mip_level; ++j)
      {
        gl.texImage3D(GL_TEXTURE_2D_ARRAY, j, GL_RGBA8, width_, height_, static_cast<GLsizei>(max_frames), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                      nullptr);

        width_ = std::max(width_ >> 1, 1);
        height_ = std::max(height_ >> 1, 1);
      }
    }
    else
    {
      for (unsigned int j = 0; j < mip_level; ++j)
      {
        gl.compressedTexImage3D(GL_TEXTURE_2D_ARRAY, j, tex.compression_format().value(), width_, height_, static_cast<GLsizei>(max_frames),
                                0, static_cast<GLsizei>(tex.compressed_data()[j].size() * max_frames), nullptr);

        width_ = std::max(width_ >> 1, 1);
        height_ = std::max(height_ >> 1, 1);
      }
    }

    unsigned n_frames = max_frames;
    for (int j = 0; j < static_cast<int>(max_frames); ++j)
    {
      std::string const frame_path = static_blp
        ? filename
        : (filename + std::to_string(j + 1) + ".blp");

      if (!static_blp && !client->exists(BlizzardArchive::Listfile::FileKey(frame_path)))
      {
        n_frames = static_cast<unsigned>(j);
        break;
      }

      blp_texture tex_frame(frame_path, context);
      tex_frame.finishLoading();

      if (tex_frame.height() != tex.height() || tex_frame.width() != tex.width())
        LogError << "Liquid texture resolution mismatch. Make sure all textures within a liquid type use identical format." << std::endl;
      else if (tex_frame.compression_format() != tex.compression_format())
        LogError << "Liquid texture compression mismatch. Make sure all textures within a liquid type use identical format." << std::endl;
      else if (tex_frame.mip_level() != tex.mip_level())
        LogError << "Liquid texture mip level mismatch. Make sure all textures within a liquid type use identical format." << std::endl;
      else
      {
        tex_frame.uploadToArray(j);
        continue;
      }

      tex.uploadToArray(j);
    }

    if (n_frames == 0)
    {
      gl.deleteTextures(1, &array);
      return {};
    }

    // Classic lake_a / ocean_h mips below ~64px collapse into a polka-dot grid when
    // viewed from altitude (DXT + noisy foam highlights). Keep only the top mips.
    unsigned const usable_mips = mip_level > 0 ? std::min(3u, mip_level) : 1u;
    GLint const max_level = static_cast<GLint>(usable_mips - 1);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, max_level);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER,
                     max_level > 0 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.texParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_LOD_BIAS, -0.75f);

    return {array, n_frames};
  }

  char const* classic_strip_for_soundbank(int sound_bank)
  {
    switch (sound_bank)
    {
      case liquid_basic_types_ocean: return "XTextures\\ocean\\ocean_h.";
      case liquid_basic_types_magma: return "XTextures\\lava\\lava.";
      case liquid_basic_types_slime: return "XTextures\\slime\\slime.";
      default: return "XTextures\\river\\lake_a.";
    }
  }

  unsigned default_material_for_sound_bank(int type)
  {
    if (type == liquid_basic_types_magma || type == liquid_basic_types_slime)
      return 2;
    return 1;
  }

  bool try_upload_slot(LiquidTextureManager::LiquidTextureProfile& profile
    , Noggit::NoggitRenderContext context
    , int slot
    , std::string const& path
    , unsigned frame_hint
    , bool fallback_lake)
  {
    if (path.empty() && !fallback_lake)
      return false;

    try
    {
      UploadedLiquidArray const up = upload_liquid_array(context, path, fallback_lake, frame_hint);
      if (!up.texture)
        return false;
      profile.slot[static_cast<std::size_t>(slot)] = up.texture;
      profile.slot_frames[static_cast<std::size_t>(slot)] = up.n_frames;
      return true;
    }
    catch (std::exception const& e)
    {
      LogError << "Failed to upload liquid slot " << slot << " (" << path << "): " << e.what() << std::endl;
      return false;
    }
  }

  void register_six_slot_profile(ProfileMap& out
    , Noggit::NoggitRenderContext context
    , unsigned liquid_type_id
    , int type
    , glm::vec2 anim
    , std::array<std::string, LiquidTextureManager::k_slot_count> const& paths
    , std::array<unsigned, LiquidTextureManager::k_slot_count> const& frame_hints
    , unsigned material_id
    , unsigned color0
    , unsigned color1
    , glm::vec2 anim2 = {}
    , glm::vec3 param345 = {})
  {
    LiquidTextureManager::LiquidTextureProfile profile;
    profile.anim = anim;
    profile.anim2 = anim2;
    profile.param345 = param345;
    profile.type = type;
    profile.material_id = material_id ? material_id : default_material_for_sound_bank(type);
    profile.color0 = color0;
    profile.color1 = color1;

    bool any = false;
    for (int i = 0; i < LiquidTextureManager::k_slot_count; ++i)
    {
      if (paths[static_cast<std::size_t>(i)].empty())
        continue;
      if (try_upload_slot(profile, context, i, paths[static_cast<std::size_t>(i)]
            , frame_hints[static_cast<std::size_t>(i)], false))
      {
        any = true;
      }
    }

    if (!any)
    {
      if (!try_upload_slot(profile, context, 0, classic_strip_for_soundbank(type), 30, true))
      {
        LogError << "Failed to upload liquid textures for id " << liquid_type_id << std::endl;
        return;
      }
    }

    out[liquid_type_id] = profile;
  }

  void register_liquid_profile(ProfileMap& out
    , Noggit::NoggitRenderContext context
    , unsigned liquid_type_id
    , int type
    , glm::vec2 anim
    , std::string const& filename_in)
  {
    std::array<std::string, LiquidTextureManager::k_slot_count> paths{};
    std::array<unsigned, LiquidTextureManager::k_slot_count> frames{};
    paths[0] = filename_in;
    frames[0] = 30;
    register_six_slot_profile(out, context, liquid_type_id, type, anim, paths, frames
      , default_material_for_sound_bank(type), 0, 0);
  }

  void add_fallback_liquid_profile(ProfileMap& out
    , Noggit::NoggitRenderContext context)
  {
    // Matches procedural-water path: lake_a strip, used when LiquidType.dbc/db2 is missing.
    unsigned const liquid_type_id = 1;
    glm::vec2 const anim{1.f, 0.f};
    int const type = 0;
    std::string const filename = "XTextures\\river\\lake_a.";
    register_liquid_profile(out, context, liquid_type_id, type, anim, filename);
  }


  bool candidate_texture_exists(std::string const& value)
  {
    auto* client = Noggit::Application::NoggitApplication::instance()->clientData();
    if (!client)
      return false;
    std::string const probe = normalize_liquid_filename(value);
    bool const static_blp = probe.size() >= 4
      && (probe.compare(probe.size() - 4, 4, ".blp") == 0
          || probe.compare(probe.size() - 4, 4, ".BLP") == 0);
    std::string const frame0 = static_blp ? probe : (probe + "1.blp");
    return client->exists(BlizzardArchive::Listfile::FileKey(frame0));
  }

  int legacy_liquid_type_rank_from_modern_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row)
  {
    // SoundBank is the modern name for classic LiquidType.Type (0=water,1=ocean,2=magma,3=slime).
    auto sbit = row.Columns.find("SoundBank");
    if (sbit != row.Columns.end() && !sbit->second.Value.empty())
    {
      try
      {
        int const bank = std::stoi(sbit->second.Value);
        if (bank >= 0 && bank <= 3)
          return bank;
      }
      catch (...)
      {
      }
    }

    std::string name;
    auto nit = row.Columns.find("Name");
    if (nit != row.Columns.end())
      name = to_lower_ascii(nit->second.Value);

    if (name.find("ocean") != std::string::npos)
      return liquid_basic_types_ocean;
    if (name.find("magma") != std::string::npos || name.find("lava") != std::string::npos
        || name.find("feldeep") != std::string::npos || name.find("felshallow") != std::string::npos)
      return liquid_basic_types_magma;
    if (name.find("slime") != std::string::npos || name.find("ooze") != std::string::npos
        || name.find("plague") != std::string::npos)
      return liquid_basic_types_slime;

    return liquid_basic_types_water;
  }

  bool try_parse_float_field(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row
    , char const* key
    , float& out)
  {
    auto it = row.Columns.find(key);
    if (it == row.Columns.end() || it->second.Value.empty())
      return false;
    try
    {
      out = std::stof(it->second.Value);
      return true;
    }
    catch (...)
    {
      return false;
    }
  }

  unsigned parse_packed_color_string(std::string const& s)
  {
    if (s.empty())
      return 0;
    try
    {
      auto const v = std::stoll(s);
      return static_cast<unsigned>(static_cast<std::uint32_t>(static_cast<std::int32_t>(v)));
    }
    catch (...)
    {
      return 0;
    }
  }

  bool try_parse_packed_color_field(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row
    , char const* key
    , unsigned& out)
  {
    auto it = row.Columns.find(key);
    if (it == row.Columns.end() || it->second.Value.empty())
      return false;
    unsigned const parsed = parse_packed_color_string(it->second.Value);
    if (!parsed && it->second.Value != "0")
      return false;
    out = parsed;
    return true;
  }

  bool try_parse_int_field(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row
    , char const* key
    , int& out)
  {
    auto it = row.Columns.find(key);
    if (it == row.Columns.end() || it->second.Value.empty())
      return false;
    try
    {
      out = std::stoi(it->second.Value);
      return true;
    }
    catch (...)
    {
      return false;
    }
  }

  std::string column_value_at(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row
    , char const* key
    , int index)
  {
    auto it = row.Columns.find(key);
    if (it == row.Columns.end())
      return {};
    if (index >= 0 && static_cast<std::size_t>(index) < it->second.Values.size())
      return it->second.Values[static_cast<std::size_t>(index)];
    if (index == 0)
      return it->second.Value;
    return {};
  }

  std::string texture_slot_string(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row, int slot)
  {
    std::string v = column_value_at(row, "Texture", slot);
    if (!v.empty())
      return v;

    char key[16];
    std::snprintf(key, sizeof(key), "Texture_%d", slot);
    v = column_value_at(row, key, 0);
    if (!v.empty())
      return v;

    if (slot == 0)
    {
      v = column_value_at(row, "TextureFilenames", 0);
      if (v.empty())
        v = column_value_at(row, "TextureFilename", 0);
    }
    return v;
  }

  unsigned frame_count_slot(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row, int slot)
  {
    char key[32];
    std::snprintf(key, sizeof(key), "FrameCountTexture_%d", slot);
    int v = 0;
    if (try_parse_int_field(row, key, v) && v > 0)
      return static_cast<unsigned>(v);

    std::string const s = column_value_at(row, "FrameCountTexture", slot);
    if (!s.empty())
    {
      try
      {
        int const n = std::stoi(s);
        if (n > 0)
          return static_cast<unsigned>(n);
      }
      catch (...)
      {
      }
    }
    return 0;
  }

  unsigned material_id_from_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row)
  {
    int v = 0;
    if (try_parse_int_field(row, "MaterialID", v) && v > 0)
      return static_cast<unsigned>(v);
    return 0;
  }

  void colors_from_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row
    , unsigned& color0
    , unsigned& color1)
  {
    color0 = 0;
    color1 = 0;
    auto cit = row.Columns.find("Color");
    if (cit != row.Columns.end())
    {
      if (!cit->second.Values.empty())
      {
        color0 = parse_packed_color_string(cit->second.Values[0]);
        if (cit->second.Values.size() > 1)
          color1 = parse_packed_color_string(cit->second.Values[1]);
      }
      else if (!cit->second.Value.empty())
      {
        color0 = parse_packed_color_string(cit->second.Value);
      }
    }
    if (!color0)
      try_parse_packed_color_field(row, "Color_0", color0);
    if (!color1)
      try_parse_packed_color_field(row, "Color_1", color1);
  }

  float packed_color_luma(unsigned packed)
  {
    float const r = float((packed >> 16) & 0xFFu);
    float const g = float((packed >> 8) & 0xFFu);
    float const b = float(packed & 0xFFu);
    return 0.3f * r + 0.59f * g + 0.11f * b;
  }

  unsigned layered_liquid_tint_from_modern_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row)
  {
    unsigned color0 = 0;
    unsigned minimap = 0;

    auto cit = row.Columns.find("Color");
    if (cit != row.Columns.end() && !cit->second.Values.empty())
      color0 = parse_packed_color_string(cit->second.Values[0]);
    if (!color0)
      try_parse_packed_color_field(row, "Color_0", color0);

    try_parse_packed_color_field(row, "MinimapStaticCol", minimap);

    if (!color0)
      return minimap;
    if (!minimap)
      return color0;
    // Color_0 is often a dark shader param; MinimapStaticCol is the display swatch
    // (Azerite: amber vs golden yellow). Use the brighter authored gold.
    return packed_color_luma(minimap) >= packed_color_luma(color0) ? minimap : color0;
  }

  glm::vec2 anim_from_modern_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row)
  {
    // Classic LiquidType.AnimationX/Y drive liquid_frag UV scroll (lava/slime) or scale/rotation (water).
    // Modern DB2 stores them as Float[0]/Float[1] (CSV: Float_0 / Float_1). Toxic slime uses ~0.15;
    // classic magma/slime use ~0.025. Defaulting to {1,0} makes lava/slime scroll ~40× too fast.
    float ax = 0.f;
    float ay = 0.f;
    bool have_x = false;
    bool have_y = false;

    auto fit = row.Columns.find("Float");
    if (fit != row.Columns.end() && fit->second.Values.size() >= 1)
    {
      try
      {
        ax = std::stof(fit->second.Values[0]);
        have_x = true;
        if (fit->second.Values.size() >= 2)
        {
          ay = std::stof(fit->second.Values[1]);
          have_y = true;
        }
      }
      catch (...)
      {
      }
    }

    if (!have_x)
      have_x = try_parse_float_field(row, "Float_0", ax) || try_parse_float_field(row, "AnimationX", ax);
    if (!have_y)
      have_y = try_parse_float_field(row, "Float_1", ay) || try_parse_float_field(row, "AnimationY", ay);

    if (have_x)
    {
      int const type = legacy_liquid_type_rank_from_modern_row(row);
      if (type == liquid_basic_types_magma || type == liquid_basic_types_slime)
      {
        // Layered fel/lava (Material 13) stores UV scale in Float_0 (~0.25–1.0) and
        // rotation degrees in Float_1 (90). Those are not magma scroll speeds.
        bool const looks_like_uv_scale = std::abs(ax) >= 0.22f || std::abs(ay) >= 10.f;
        if (looks_like_uv_scale)
          return {0.025f, 0.025f};
      }
      return {ax, have_y ? ay : 0.f};
    }

    int const type = legacy_liquid_type_rank_from_modern_row(row);
    if (type == liquid_basic_types_magma || type == liquid_basic_types_slime)
      return {0.025f, 0.025f};

    // Water / ocean / procedural: scale 1, no rotation (matches prior modern fallback).
    return {1.f, 0.f};
  }

  void extra_shader_floats_from_modern_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row
    , glm::vec2& anim2
    , glm::vec3& param345)
  {
    anim2 = {0.f, 0.f};
    param345 = {0.f, 0.f, 0.f};

    auto fit = row.Columns.find("Float");
    if (fit != row.Columns.end() && fit->second.Values.size() >= 3)
    {
      try
      {
        anim2.x = std::stof(fit->second.Values[2]);
        if (fit->second.Values.size() >= 4)
          anim2.y = std::stof(fit->second.Values[3]);
        if (fit->second.Values.size() >= 5)
          param345.x = std::stof(fit->second.Values[4]);
        if (fit->second.Values.size() >= 6)
          param345.y = std::stof(fit->second.Values[5]);
        if (fit->second.Values.size() >= 7)
          param345.z = std::stof(fit->second.Values[6]);
        return;
      }
      catch (...)
      {
      }
    }

    try_parse_float_field(row, "Float_2", anim2.x);
    try_parse_float_field(row, "Float_3", anim2.y);
    try_parse_float_field(row, "Float_4", param345.x);
    try_parse_float_field(row, "Float_5", param345.y);
    try_parse_float_field(row, "Float_6", param345.z);
  }

  unsigned liquid_type_id_from_modern_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row)
  {
    if (row.RecordId > 0)
      return static_cast<unsigned>(row.RecordId);

    auto it = row.Columns.find("ID");
    if (it != row.Columns.end())
    {
      try
      {
        return static_cast<unsigned>(std::stoul(it->second.Value));
      }
      catch (...)
      {
      }
    }

    return 0;
  }

  // LiquidTypeXTexture.OrderIndex is a flat list of frames, not a slot index.
  // Type 0/1/2 (FileDataID 0) is a procedural depth token and consumes one slot.
  // Consecutive lake_a.N / fast_a.N frames collapse into one numbered strip.
  struct XTexRawRow
  {
    int order = 0;
    std::uint32_t fdid = 0;
    int type = -1;
    std::string path;
  };

  struct XTexSlot
  {
    std::string path;
    unsigned frames = 0;
  };

  using XTexMap = std::unordered_map<unsigned, std::array<XTexSlot, LiquidTextureManager::k_slot_count>>;

  void group_xtex_rows_into_slots(std::vector<XTexRawRow>& rows, XTexMap& out, unsigned liquid_type_id)
  {
    if (rows.empty())
      return;

    std::sort(rows.begin(), rows.end()
      , [](XTexRawRow const& a, XTexRawRow const& b) { return a.order < b.order; });

    auto& grouped = out[liquid_type_id];
    int slot = 0;
    std::size_t i = 0;
    while (i < rows.size() && slot < LiquidTextureManager::k_slot_count)
    {
      XTexRawRow const& r = rows[i];
      bool const procedural = (r.type == 0 || r.type == 1 || r.type == 2) || r.fdid == 0;
      if (procedural)
      {
        ++slot;
        ++i;
        continue;
      }
      if (r.path.empty())
      {
        ++i;
        continue;
      }

      if (auto prefix = numbered_strip_prefix(r.path))
      {
        unsigned n = 0;
        while (i < rows.size() && slot < LiquidTextureManager::k_slot_count)
        {
          auto const next = numbered_strip_prefix(rows[i].path);
          if (!next || *next != *prefix)
            break;
          ++n;
          ++i;
        }
        grouped[static_cast<std::size_t>(slot)] = XTexSlot{*prefix, n};
        ++slot;
        continue;
      }

      grouped[static_cast<std::size_t>(slot)] = XTexSlot{r.path, 1};
      ++slot;
      ++i;
    }
  }

  unsigned liquid_type_id_from_xtexture_row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& row)
  {
    auto lit = row.Columns.find("LiquidTypeID");
    if (lit != row.Columns.end())
    {
      if (!lit->second.Value.empty())
      {
        try { return static_cast<unsigned>(std::stoul(lit->second.Value)); }
        catch (...) {}
      }
      if (lit->second.ReferenceId > 0)
        return static_cast<unsigned>(lit->second.ReferenceId);
    }
    return 0;
  }

  XTexMap load_liquid_type_xtextures(BlizzardArchive::Listfile::Listfile const* listfile
    , BlizzardDatabaseLib::BlizzardDatabaseTable& table)
  {
    XTexMap out;
    if (!listfile)
      return out;

    std::unordered_map<unsigned, std::vector<XTexRawRow>> by_type;
    auto iterator = table.Records();
    while (iterator.HasRecords())
    {
      auto const& row = iterator.Next();
      unsigned const liquid_type_id = liquid_type_id_from_xtexture_row(row);
      if (!liquid_type_id)
        continue;

      XTexRawRow raw;
      try_parse_int_field(row, "OrderIndex", raw.order);
      raw.type = -1;
      try_parse_int_field(row, "Type", raw.type);

      auto fit = row.Columns.find("FileDataID");
      if (fit != row.Columns.end() && !fit->second.Value.empty())
      {
        try { raw.fdid = static_cast<std::uint32_t>(std::stoul(fit->second.Value)); }
        catch (...) {}
      }
      if (raw.fdid)
        raw.path = listfile->getPath(raw.fdid);

      by_type[liquid_type_id].push_back(std::move(raw));
    }

    for (auto& kv : by_type)
      group_xtex_rows_into_slots(kv.second, out, kv.first);

    return out;
  }

  std::filesystem::path bundled_liquid_xtexture_csv()
  {
    QDir exe(QCoreApplication::applicationDirPath());
    return std::filesystem::path(
      exe.filePath(QStringLiteral("noggit-definitions/db2/LiquidTypeXTexture.csv")).toStdString());
  }

  void merge_bundled_xtexture_csv(XTexMap& out, BlizzardArchive::Listfile::Listfile const* listfile)
  {
    if (!listfile)
      return;

    std::ifstream in(bundled_liquid_xtexture_csv());
    if (!in)
      return;

    std::unordered_map<unsigned, std::vector<XTexRawRow>> by_type;
    std::string line;
    bool header = true;
    while (std::getline(in, line))
    {
      if (!line.empty() && line.back() == '\r')
        line.pop_back();
      if (header)
      {
        header = false;
        continue;
      }
      if (line.empty())
        continue;

      // ID,FileDataID,OrderIndex,Type,LiquidTypeID
      std::array<std::string, 5> col{};
      std::size_t start = 0;
      int field = 0;
      for (std::size_t i = 0; i <= line.size() && field < 5; ++i)
      {
        if (i == line.size() || line[i] == ',')
        {
          col[static_cast<std::size_t>(field++)] = line.substr(start, i - start);
          start = i + 1;
        }
      }
      if (field < 5)
        continue;

      unsigned liquid_type_id = 0;
      try { liquid_type_id = static_cast<unsigned>(std::stoul(col[4])); }
      catch (...) { continue; }
      if (!liquid_type_id)
        continue;

      XTexRawRow raw;
      try { raw.fdid = static_cast<std::uint32_t>(std::stoul(col[1])); }
      catch (...) {}
      try { raw.order = std::stoi(col[2]); }
      catch (...) {}
      try { raw.type = std::stoi(col[3]); }
      catch (...) { raw.type = -1; }
      if (raw.fdid)
        raw.path = listfile->getPath(raw.fdid);
      by_type[liquid_type_id].push_back(std::move(raw));
    }

    for (auto& kv : by_type)
    {
      auto it = out.find(kv.first);
      bool const missing = (it == out.end() || it->second[0].path.empty());
      if (!missing)
        continue;
      group_xtex_rows_into_slots(kv.second, out, kv.first);
    }
  }

  void apply_xtex_slots(std::array<std::string, LiquidTextureManager::k_slot_count>& paths
    , std::array<unsigned, LiquidTextureManager::k_slot_count>& frames
    , std::array<XTexSlot, LiquidTextureManager::k_slot_count> const& xtex_slots)
  {
    for (int i = 0; i < LiquidTextureManager::k_slot_count; ++i)
    {
      auto const si = static_cast<std::size_t>(i);
      if (xtex_slots[si].path.empty())
        continue;
      // Prefer FileDataID-backed XTexture over DB2 string paths (often empty on SL).
      paths[si] = xtex_slots[si].path;
      frames[si] = xtex_slots[si].frames ? xtex_slots[si].frames : 1u;
    }
  }

  unsigned material_id_for_modern_liquid(unsigned liquid_type_id
    , unsigned parsed_material
    , std::string const& name_lower)
  {
    if (parsed_material)
      return parsed_material;
    if (liquid_type_id == 5)
      return 1;
    if (name_lower.find("swamp") != std::string::npos)
      return 14;
    return 0;
  }

  void log_liquid_profile_slots(unsigned liquid_type_id
    , unsigned material_id
    , int sound_bank
    , std::array<std::string, LiquidTextureManager::k_slot_count> const& paths
    , std::array<unsigned, LiquidTextureManager::k_slot_count> const& frames)
  {
    if (liquid_type_id != 5 && liquid_type_id != 952 && material_id != 14)
      return;

    std::string msg = "LiquidType " + std::to_string(liquid_type_id)
      + " material=" + std::to_string(material_id)
      + " bank=" + std::to_string(sound_bank) + " slots:";
    for (int i = 0; i < LiquidTextureManager::k_slot_count; ++i)
    {
      auto const si = static_cast<std::size_t>(i);
      if (paths[si].empty())
        continue;
      msg += " [" + std::to_string(i) + "] " + paths[si];
      if (frames[si] > 1)
        msg += " x" + std::to_string(frames[si]);
    }
    Log << msg << std::endl;
  }

  void upload_from_modern_liquid_type_table(ProfileMap& out
    , Noggit::NoggitRenderContext context
    , BlizzardDatabaseLib::BlizzardDatabaseTable& table
    , XTexMap const& xtex)
  {
    auto iterator = table.Records();
    while (iterator.HasRecords())
    {
      auto const& row = iterator.Next();
      unsigned const liquid_type_id = liquid_type_id_from_modern_row(row);
      if (!liquid_type_id)
        continue;

      int const type = legacy_liquid_type_rank_from_modern_row(row);
      glm::vec2 anim = anim_from_modern_row(row);
      glm::vec2 anim2 {};
      glm::vec3 param345 {};
      extra_shader_floats_from_modern_row(row, anim2, param345);

      std::array<std::string, LiquidTextureManager::k_slot_count> paths{};
      std::array<unsigned, LiquidTextureManager::k_slot_count> frames{};
      for (int i = 0; i < LiquidTextureManager::k_slot_count; ++i)
      {
        paths[static_cast<std::size_t>(i)] = texture_slot_string(row, i);
        frames[static_cast<std::size_t>(i)] = frame_count_slot(row, i);
      }

      if (auto xit = xtex.find(liquid_type_id); xit != xtex.end())
        apply_xtex_slots(paths, frames, xit->second);

      unsigned color0 = 0;
      unsigned color1 = 0;
      colors_from_row(row, color0, color1);
      if (unsigned const layered = layered_liquid_tint_from_modern_row(row))
        color0 = layered;

      std::string name_lower;
      auto nit = row.Columns.find("Name");
      if (nit != row.Columns.end())
        name_lower = to_lower_ascii(nit->second.Value);

      unsigned const material_id = material_id_for_modern_liquid(
        liquid_type_id, material_id_from_row(row), name_lower);

      log_liquid_profile_slots(liquid_type_id, material_id, type, paths, frames);

      try
      {
        register_six_slot_profile(out, context, liquid_type_id, type, anim, paths, frames
          , material_id, color0, color1, anim2, param345);
      }
      catch (std::exception const& e)
      {
        LogError << "Failed to register modern liquid textures for id " << liquid_type_id
                 << ": " << e.what() << std::endl;
      }
    }
  }
} // namespace

LiquidTextureManager::LiquidTextureManager(Noggit::NoggitRenderContext context)
  : _context(context)
{
}

void LiquidTextureManager::upload()
{
  if (_uploaded)
    return;

  if (!_dummy_slot)
    _dummy_slot = make_dummy_liquid_array();

  if (gLiquidTypeDB.getRecordCount() > 0)
  {
    for (int i = 0; i < gLiquidTypeDB.getRecordCount(); ++i)
    {
      const DBCFile::Record record = gLiquidTypeDB.getRecord(i);
      unsigned liquid_type_id = record.getInt(LiquidTypeDB::ID);
      int type = record.getInt(LiquidTypeDB::Type);
      glm::vec2 anim = {record.getFloat(LiquidTypeDB::AnimationX), record.getFloat(LiquidTypeDB::AnimationY)};
      glm::vec2 const anim2 = {
        record.getFloat(LiquidTypeDB::FloatParams + 2),
        record.getFloat(LiquidTypeDB::FloatParams + 3)
      };
      glm::vec3 const param345 = {
        record.getFloat(LiquidTypeDB::FloatParams + 4),
        record.getFloat(LiquidTypeDB::FloatParams + 5),
        record.getFloat(LiquidTypeDB::FloatParams + 6)
      };

      std::array<std::string, LiquidTextureManager::k_slot_count> paths{};
      std::array<unsigned, LiquidTextureManager::k_slot_count> frames{};
      for (int s = 0; s < LiquidTextureManager::k_slot_count; ++s)
      {
        try
        {
          char const* str = record.getString(LiquidTypeDB::TextureFilenames + static_cast<std::size_t>(s));
          if (str && str[0])
            paths[static_cast<std::size_t>(s)] = str;
        }
        catch (...)
        {
        }
      }

      unsigned const material_id = record.getUInt(LiquidTypeDB::MaterialID);
      unsigned const color0 = record.getUInt(LiquidTypeDB::Color);
      unsigned const color1 = record.getUInt(LiquidTypeDB::Color + 1);

      try
      {
        register_six_slot_profile(_texture_frames_map, _context, liquid_type_id, type, anim
          , paths, frames, material_id, color0, color1, anim2, param345);
      }
      catch (std::exception const& e)
      {
        LogError << "Failed to register liquid textures for LiquidType id " << liquid_type_id
                 << ": " << e.what() << std::endl;
      }
    }
  }
  else if (auto* project = Noggit::Project::CurrentProject::get();
           project && project->ClientDatabase)
  {
    // Shadowlands skips classic OpenDBs(); load LiquidType.db2 for textures.
    try
    {
      auto* client = Noggit::Application::NoggitApplication::instance()->clientData();
      XTexMap xtex;
      try
      {
        auto& xtable = const_cast<BlizzardDatabaseLib::BlizzardDatabaseTable&>(
          project->ClientDatabase->LoadTable("LiquidTypeXTexture", readFileAsIMemStream));
        if (xtable.RecordCount() > 0)
        {
          xtex = load_liquid_type_xtextures(client ? client->listfile() : nullptr, xtable);
          Log << "Loaded LiquidTypeXTexture paths for " << xtex.size() << " liquid types." << std::endl;
        }
        project->ClientDatabase->UnloadTable("LiquidTypeXTexture");
      }
      catch (std::exception const& e)
      {
        LogError << "Failed to load LiquidTypeXTexture.db2: " << e.what() << std::endl;
      }

      merge_bundled_xtexture_csv(xtex, client ? client->listfile() : nullptr);

      auto& table = const_cast<BlizzardDatabaseLib::BlizzardDatabaseTable&>(
        project->ClientDatabase->LoadTable("LiquidType", readFileAsIMemStream));
      if (table.RecordCount() > 0)
      {
        Log << "Loading " << table.RecordCount() << " LiquidType rows from DB2 for liquid textures." << std::endl;
        upload_from_modern_liquid_type_table(_texture_frames_map, _context, table, xtex);
      }
      project->ClientDatabase->UnloadTable("LiquidType");
    }
    catch (std::exception const& e)
    {
      LogError << "Failed to load LiquidType.db2 for liquid textures: " << e.what() << std::endl;
    }
  }

  if (_texture_frames_map.empty())
  {
    Log << "Warning: LiquidType table has no rows - registering fallback liquid textures." << std::endl;
    add_fallback_liquid_profile(_texture_frames_map, _context);
    // Extra fallbacks so ocean/magma/slime IDs don't all share water tint incorrectly.
    try
    {
      register_liquid_profile(_texture_frames_map, _context, 2, liquid_basic_types_ocean, {1.f, 0.f}, "XTextures\\ocean\\ocean_h.");
    }
    catch (...) {}
    try
    {
      register_liquid_profile(_texture_frames_map, _context, 3, liquid_basic_types_magma, {0.025f, 0.025f}, "XTextures\\lava\\lava.");
    }
    catch (...) {}
    try
    {
      register_liquid_profile(_texture_frames_map, _context, 4, liquid_basic_types_slime, {0.025f, 0.025f}, "XTextures\\slime\\slime.");
    }
    catch (...) {}
  }

  _uploaded = true;
}

LiquidTextureManager::LiquidTextureProfile const* LiquidTextureManager::findProfile(unsigned liquid_type_id) const
{
  if (auto it = _texture_frames_map.find(liquid_type_id); it != _texture_frames_map.end())
  {
    return &it->second;
  }

  if (auto it = _texture_frames_map.find(1u); it != _texture_frames_map.end())
  {
    return &it->second;
  }

  if (!_texture_frames_map.empty())
  {
    return &_texture_frames_map.begin()->second;
  }

  return nullptr;
}

void LiquidTextureManager::unload()
{
  for (auto& pair : _texture_frames_map)
  {
    for (int i = 0; i < k_slot_count; ++i)
    {
      GLuint tex = pair.second.slot[static_cast<std::size_t>(i)];
      if (tex)
        gl.deleteTextures(1, &tex);
    }
  }

  _texture_frames_map.clear();

  if (_dummy_slot)
  {
    gl.deleteTextures(1, &_dummy_slot);
    _dummy_slot = 0;
  }

  _uploaded = false;
}
