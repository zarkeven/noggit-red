// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <math/bounding_box.hpp>
#include <math/ray.hpp>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/Log.h>
#include <noggit/m2/M2Loader.hpp>
#include <noggit/format/ChunkReader.hpp>
#include <noggit/Model.h>
#include <noggit/Particle.h>
#include <noggit/project/CurrentProject.hpp>
#include <noggit/scoped_blp_texture_reference.hpp>
#include <noggit/TextureManager.h> // TextureManager, Texture

#include <Listfile.hpp>

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <glm/geometric.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtx/quaternion.hpp>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
  // wowlib m2::skin::skin_magic: FourCC 'SKIN' as a little-endian uint32.
  constexpr std::uint32_t kM2SkinProfileMagicLe = 0x4E494B53u;

  struct M2ArrayU32
  {
    std::uint32_t count;
    std::uint32_t ofs;
  };

  bool try_load_m2_skin_profile(BlizzardArchive::ClientFile const& g
    , std::vector<std::uint16_t>& indices_out
    , std::vector<ModelGeoset>& geosets_out
    , ModelView* synthetic_view_out
    , ModelTexUnit const** tex_units_out
  )
  {
    indices_out.clear();
    geosets_out.clear();
    *tex_units_out = nullptr;

    std::uint8_t const* const base = reinterpret_cast<std::uint8_t const*>(g.getBuffer());
    std::size_t const size = g.getSize();

    if (size < 4u + 5u * sizeof(M2ArrayU32) + sizeof(std::uint32_t))
    {
      return false;
    }

    std::uint32_t const magic = *reinterpret_cast<std::uint32_t const*>(base);
    if (magic != kM2SkinProfileMagicLe)
    {
      return false;
    }

    M2ArrayU32 const* const arrays = reinterpret_cast<M2ArrayU32 const*>(base + 4);
    M2ArrayU32 const aVert = arrays[0];
    M2ArrayU32 const aIdx = arrays[1];
    M2ArrayU32 const aBone = arrays[2];
    M2ArrayU32 const aSub = arrays[3];
    M2ArrayU32 const aBatch = arrays[4];

    auto in_range = [&](std::uint32_t ofs, std::uint64_t byte_len) -> bool
    {
      if (ofs > size)
      {
        return false;
      }
      if (byte_len > size)
      {
        return false;
      }
      if (ofs + byte_len > size)
      {
        return false;
      }
      return true;
    };

    if (aIdx.count % 3u != 0)
    {
      return false;
    }

    if (!in_range(aVert.ofs, static_cast<std::uint64_t>(aVert.count) * sizeof(std::uint16_t)))
    {
      return false;
    }
    if (!in_range(aIdx.ofs, static_cast<std::uint64_t>(aIdx.count) * sizeof(std::uint16_t)))
    {
      return false;
    }
    if (!in_range(aBone.ofs, static_cast<std::uint64_t>(aBone.count) * 4u))
    {
      return false;
    }
    if (aSub.count == 0 || aBatch.ofs < aSub.ofs)
    {
      return false;
    }

    std::uint64_t const submesh_span = static_cast<std::uint64_t>(aBatch.ofs) - static_cast<std::uint64_t>(aSub.ofs);
    if (submesh_span % aSub.count != 0)
    {
      return false;
    }
    std::size_t const skin_stride = static_cast<std::size_t>(submesh_span / aSub.count);
    if (skin_stride < 24 || skin_stride > 128)
    {
      return false;
    }
    if (!in_range(aSub.ofs, skin_stride * static_cast<std::uint64_t>(aSub.count)))
    {
      return false;
    }
    if (!in_range(aBatch.ofs, static_cast<std::uint64_t>(aBatch.count) * sizeof(ModelTexUnit)))
    {
      return false;
    }

    ModelTexUnit const* const batches = reinterpret_cast<ModelTexUnit const*>(base + aBatch.ofs);
    for (std::uint32_t bi = 0; bi < aBatch.count; ++bi)
    {
      if (batches[bi].texture_count > 4)
      {
        return false;
      }
    }

    std::uint16_t const* const skin_vert = reinterpret_cast<std::uint16_t const*>(base + aVert.ofs);
    std::uint16_t const* const tri = reinterpret_cast<std::uint16_t const*>(base + aIdx.ofs);

    indices_out.resize(aIdx.count);
    for (std::uint32_t i = 0; i < aIdx.count; ++i)
    {
      std::uint32_t const local = tri[i];
      if (local >= aVert.count)
      {
        indices_out.clear();
        return false;
      }
      indices_out[i] = skin_vert[local];
    }

    geosets_out.resize(aSub.count);
    for (std::uint32_t si = 0; si < aSub.count; ++si)
    {
      std::uint8_t const* p = base + aSub.ofs + si * skin_stride;
      auto u16 = [&](std::size_t off) -> std::uint16_t
      {
        return *reinterpret_cast<std::uint16_t const*>(p + off);
      };

      ModelGeoset& dst = geosets_out[si];
      dst.id = u16(0);
      dst.d2 = u16(2);
      dst.vstart = u16(4);
      dst.vcount = u16(6);
      dst.istart = u16(8);
      dst.icount = u16(10);
      dst.d3 = u16(12);
      dst.d4 = u16(14);
      dst.d5 = u16(16);
      dst.d6 = u16(18);
      if (skin_stride >= 32)
      {
        std::memcpy(&dst.BoundingBox[0], p + 20, sizeof(glm::vec3));
        dst.BoundingBox[1] = dst.BoundingBox[0];
      }
      else
      {
        dst.BoundingBox[0] = {};
        dst.BoundingBox[1] = {};
      }
      if (skin_stride >= 48)
      {
        dst.radius = *reinterpret_cast<float const*>(p + 44);
      }
      else
      {
        dst.radius = 1.f;
      }
    }

    *synthetic_view_out = ModelView{};
    synthetic_view_out->n_texture_unit = aBatch.count;
    synthetic_view_out->n_submesh = aSub.count;

    *tex_units_out = reinterpret_cast<ModelTexUnit const*>(base + aBatch.ofs);
    return true;
  }

  struct ParsedM2Skin
  {
    std::vector<std::uint16_t> indices;
    std::vector<ModelGeoset> geosets;
    std::vector<ModelTexUnit> tex_units;
    ModelView view{};
  };

  bool parse_m2_skin(BlizzardArchive::ClientFile const& g, ParsedM2Skin& out)
  {
    out = {};
    if (g.isEof() || g.getSize() < 4)
    {
      return false;
    }

    std::uint32_t const file_magic = *reinterpret_cast<std::uint32_t const*>(g.getBuffer());
    if (file_magic == kM2SkinProfileMagicLe)
    {
      ModelTexUnit const* tex_units = nullptr;
      if (try_load_m2_skin_profile(g, out.indices, out.geosets, &out.view, &tex_units))
      {
        if (tex_units && out.view.n_texture_unit)
        {
          out.tex_units.assign(tex_units, tex_units + out.view.n_texture_unit);
        }
        return true;
      }
      // Same on-disk layout as ModelView; fall through if the strict profile
      // walk rejected a file the overlay can still read.
    }

    if (g.getSize() < sizeof(ModelView))
    {
      return false;
    }

    auto const* view = reinterpret_cast<ModelView const*>(g.getBuffer());
    auto const* indexLookup = reinterpret_cast<std::uint16_t const*>(g.getBuffer() + view->ofs_index);
    auto const* triangles = reinterpret_cast<std::uint16_t const*>(g.getBuffer() + view->ofs_triangle);

    out.indices.resize(view->n_triangle);
    for (size_t i = 0; i < out.indices.size(); ++i)
    {
      out.indices[i] = indexLookup[triangles[i]];
    }

    auto const* geosets = reinterpret_cast<ModelGeoset const*>(g.getBuffer() + view->ofs_submesh);
    out.geosets.assign(geosets, geosets + view->n_submesh);

    auto const* tex = reinterpret_cast<ModelTexUnit const*>(g.getBuffer() + view->ofs_texture_unit);
    out.tex_units.assign(tex, tex + view->n_texture_unit);
    out.view = *view;
    return true;
  }

  std::string m2_stem_from_key(BlizzardArchive::Listfile::FileKey const& key)
  {
    if (!key.hasFilepath())
    {
      return {};
    }
    std::string stem = key.filepath();
    auto const dot = stem.find_last_of('.');
    if (dot != std::string::npos)
    {
      stem.resize(dot);
    }
    return stem;
  }

  std::string m2_view_skin_path(std::string const& stem, unsigned index)
  {
    if (stem.empty())
    {
      return {};
    }
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02u.skin", index);
    return stem + buf;
  }

  std::optional<ParsedM2Skin> try_open_m2_skin(std::vector<std::uint32_t> const* sfid
                                             , std::uint32_t sfid_index
                                             , std::string const& path_fallback)
  {
    auto* client = Noggit::Application::NoggitApplication::instance()->clientData();

    if (sfid && sfid_index < sfid->size() && (*sfid)[sfid_index] != 0)
    {
      BlizzardArchive::Listfile::FileKey key((*sfid)[sfid_index]);
      key.deduceOtherComponent(client->listfile());
      BlizzardArchive::ClientFile f(key, client);
      ParsedM2Skin parsed;
      if (!f.isEof() && parse_m2_skin(f, parsed))
      {
        return parsed;
      }
    }

    if (!path_fallback.empty())
    {
      BlizzardArchive::ClientFile f(path_fallback, client);
      ParsedM2Skin parsed;
      if (!f.isEof() && parse_m2_skin(f, parsed))
      {
        return parsed;
      }
    }

    return std::nullopt;
  }
}

Model::Model(BlizzardArchive::Listfile::FileKey const& file_key, Noggit::NoggitRenderContext context)
  : AsyncObject(file_key)
  , _context(context)
  , _renderer(this)
{
}

void Model::clear_cpu_state()
{
  showGeosets.clear();
  _textures.clear();
  _textureFilenames.clear();
  _replaceTextures.clear();
  _specialTextures.clear();
  _useReplaceTextures.clear();
  _texture_flags.clear();
  _texture_unit_lookup.clear();
  bones.clear();
  bone_matrices.clear();
  blend_override.clear();
  _vertices.clear();
  _indices.clear();
  _skin_profile_geosets.clear();
  _fake_geometry.reset();
  _animation_sequences.clear();
  _animations_seq_per_id.clear();
  _animation_length.clear();
  _render_flags.clear();
  _particles.clear();
  _ribbons.clear();
  _global_sequences.clear();
  _texture_animations.clear();
  _texture_animation_lookups.clear();
  _texture_lookup.clear();
  _colors.clear();
  _transparency.clear();
  _transparency_lookup.clear();
  _lights.clear();
  animated = false;
  animGeometry = false;
  animTextures = false;
  animBones = false;
  anim_calculated = false;
  _has_billboard_bones = false;
  _has_waterfall_path = false;
  _m2_has_edgf = false;
  _m2_geoset_index_is_flags2 = false;
  nBoundingTriangles = 0;
}

void Model::setup_missing_placeholder()
{
  bounding_box_min = glm::vec3(-1.f, -1.f, -1.f);
  bounding_box_max = glm::vec3( 1.f,  1.f,  1.f);
  bounding_box_radius = glm::length(bounding_box_max - bounding_box_min) * 0.5f;
  collision_box_min = bounding_box_min;
  collision_box_max = bounding_box_max;
  collision_box_radius = bounding_box_radius;
  vertices_bounds = { bounding_box_min, bounding_box_max };
  _fake_geometry.emplace(this);
}

void Model::error_on_loading()
{
  setup_missing_placeholder();
  AsyncObject::error_on_loading();
}

void Model::begin_overlay_reload()
{
  // Mark not-finished first so draw/pick/wait_until_loaded never see a half-cleared model.
  begin_reload();
  _renderer.unload();
  clear_cpu_state();
}

void Model::finishLoading()
{
  BlizzardArchive::ClientFile f(_file_key, Noggit::Application::NoggitApplication::instance()->clientData());

  if (f.isEof() || f.getSize() < 4)
  {
    throw std::runtime_error("Error loading file \"" + _file_key.stringRepr() + "\". Aborting to load model.");
  }

  Noggit::M2::LoadedData loaded = Noggit::M2::load(f, _file_key);
  ModelHeader header = loaded.header;

  uint32_t packed_version = 0;
  std::memcpy(&packed_version, header.version, sizeof(packed_version));

  if (!Noggit::M2::is_valid_m2_version(packed_version, Noggit::Project::CurrentProject::get()->projectVersion))
  [[unlikely]]
  {
    LogError << "Error loading file \"" << _file_key.stringRepr() << "\". Wrong M2 version " << std::to_string(packed_version) << std::endl;
    throw std::runtime_error("Error loading file \"" + _file_key.stringRepr() + "\". Wrong M2 version " + std::to_string(packed_version));
  }

  // MD21 stores the MD20 header mid-file; remap the ClientFile so offsets are relative to it.
  if (loaded.is_md21 && loaded.data_base && loaded.data_size > 0)
  {
    std::vector<char> md20_buf(
      reinterpret_cast<char const*>(loaded.data_base)
    , reinterpret_cast<char const*>(loaded.data_base) + loaded.data_size);
    f.setBuffer(md20_buf);
    f.seek(0);
  }

  // blend mode override
  if (header.Flags & m2_flag_use_texture_combiner_combos)
  {
    // go to the end of the header (where the blend override data is)    
    uint32_t const* blend_override_info = reinterpret_cast<uint32_t const*>(f.getBuffer() + sizeof(ModelHeader));
    uint32_t n_blend_override = *blend_override_info++;
    uint32_t ofs_blend_override = *blend_override_info;

    blend_override = M2Array<uint16_t>(f, ofs_blend_override, n_blend_override);
  }

  animated = isAnimated(f, header, &loaded);  // isAnimated will set animGeometry and animTextures

  trans = 1.0f;
  _current_anim_seq = 0;
  _anim_time = 0;
  _global_animtime = 0;

  bounding_box_min = header.bounding_box_min;
  bounding_box_max = header.bounding_box_max;
  bounding_box_radius = header.bounding_box_radius;

  collision_box_min = header.collision_box_min;
  collision_box_max = header.collision_box_max;
  collision_box_radius = header.collision_box_radius;

  Flags = header.Flags;
  _has_waterfall_path = loaded.has_waterfall_path;
  _m2_has_edgf = loaded.has_edgf;

  if (header.nGlobalSequences)
  {
    _global_sequences = M2Array<int>(f, header.ofsGlobalSequences, header.nGlobalSequences);
  }

  //! \todo  This takes a biiiiiit long. Have a look at this.
  initCommon(f, header, &loaded.texture_file_data_ids, &loaded.skin_file_data_ids);

  if (animated)
  {
    initAnimated(f, header, &loaded);

    mesh_bounds_ratio = calcMeshBoundsRatio();
  }

  f.close();

  // add fake geometry for selection
  if (_renderer.renderPasses().empty() || particles_only() /* || this->file_key().filepath() == "world/generic/passivedoodads/particleemitters/ashenvalewisps.m2"*/)
  {
    _fake_geometry.emplace(this);
  }

  finished = true;
  _state_changed.notify_all();
}

void Model::waitForChildrenLoaded()
{
  for (auto& tex : _textures)
  {
    tex.get()->wait_until_loaded();
  }

  for (auto& pair : _replaceTextures)
  {
    pair.second.get()->wait_until_loaded();
  }
}

[[nodiscard]]
bool Model::is_hidden() const
{
  return _hidden;
}

void Model::toggle_visibility()
{
  _hidden = !_hidden;
}

void Model::show()
{
  _hidden = false;
}

void Model::hide()
{
  _hidden = true;
}

[[nodiscard]]
bool Model::use_fake_geometry() const
{
  return !!_fake_geometry;
}

[[nodiscard]]
bool Model::animated_mesh() const
{
  return (animGeometry || animBones);
}

[[nodiscard]]
bool Model::particles_only() const
{ // some particle emitters like wisps in ashenvale have a few vertices but no collision, using that to detect
  return !_particles.empty()
    && (_renderer.renderPasses().empty() || _vertices.empty() || !nBoundingTriangles);
}

[[nodiscard]]
bool Model::is_required_when_saving() const
{
  return true;
}

[[nodiscard]]
Noggit::Rendering::ModelRender* Model::renderer()
{
  return &_renderer;
}

uint32_t Model::get_anim_lenght(int16_t anim_id) const
{
  auto it = _animation_length.find(anim_id);
  if (it != _animation_length.end() && it->second > 0)
  {
    return it->second;
  }
  if (!_animation_length.empty())
  {
    return _animation_length.begin()->second;
  }
  return 0;
}

bool Model::isAnimated(const BlizzardArchive::ClientFile& f, ModelHeader& header
                     , Noggit::M2::LoadedData const* loaded)
{
  // see if we have any animated bones
  ModelBoneDef const* bo = header.nBones
    ? reinterpret_cast<ModelBoneDef const*>(f.getBuffer() + header.ofsBones)
    : nullptr;

  animGeometry = false;
  animBones = false;
  _per_instance_animation = false;

  ModelVertex const* verts = reinterpret_cast<ModelVertex const*>(f.getBuffer() + header.ofsVertices);
  if (bo)
  {
    // Stopping at the first animated bone used to hide billboards behind a merely
    // transformed one, leaving those models on the shared bone palette.
    for (size_t i = 0; i<header.nVertices && !(animGeometry && _per_instance_animation); ++i)
    {
      for (size_t b = 0; b<4; b++)
      {
        if (verts[i].weights[b]>0)
        {
          std::uint8_t const bone_index = verts[i].bones[b];
          if (bone_index >= header.nBones)
          {
            continue;
          }
          ModelBoneDef const& bb = bo[bone_index];
          bool billboard = (bb.flags & (0x78)); // billboard | billboard_lock_[xyz]

          if ((bb.flags & 0x200) || billboard)
          {
            if (billboard)
            {
              // if we have billboarding, the model will need per-instance animation
              _per_instance_animation = true;
            }
            animGeometry = true;
          }
        }
      }
    }
  }

  _has_billboard_bones = _per_instance_animation;

  if (animGeometry || header.nParticleEmitters || header.nRibbonEmitters || header.nLights)
  {
    animBones = true;
  }
  else if (bo)
  {
    for (size_t i = 0; i<header.nBones; ++i)
    {
      ModelBoneDef const& bb = bo[i];
      if (bb.translation.type || bb.rotation.type || bb.scaling.type)
      {
        animBones = true;
        break;
      }
    }
  }

  // wowlib: SKID-engaged models keep sequences/bones in .skel; treat as animated.
  if (loaded && loaded->skeleton_file_id != 0)
  {
    animBones = true;
    animGeometry = true;
  }

  animTextures = header.nTexAnims > 0;

  // animated colors
  if (header.nColors)
  {
    ModelColorDef const* cols = reinterpret_cast<ModelColorDef const*>(f.getBuffer() + header.ofsColors);
    for (size_t i = 0; i<header.nColors; ++i)
    {
      if (cols[i].color.type != 0 || cols[i].opacity.type != 0)
      {
        return true;
      }
    }
  }

  // animated opacity
  if (header.nTransparency)
  {
    ModelTransDef const* trs = reinterpret_cast<ModelTransDef const*>(f.getBuffer() + header.ofsTransparency);
    for (size_t i = 0; i<header.nTransparency; ++i)
    {
      if (trs[i].trans.type != 0)
      {
        return true;
      }
    }
  }

  // guess not...
  return animGeometry || animTextures || animBones;
}


glm::vec3 fixCoordSystem(glm::vec3 v)
{
  return glm::vec3(v.x, v.z, -v.y);
}

namespace
{
  glm::vec3 fixCoordSystem2(glm::vec3 v)
  {
    return glm::vec3(v.x, v.z, v.y);
  }

  glm::quat fixCoordSystemQuat(glm::quat v)
  {
    return glm::quat(-v.x, -v.z, v.y, v.w);
  }
}


void Model::initCommon(const BlizzardArchive::ClientFile& f, ModelHeader& header
                     , std::vector<std::uint32_t> const* texture_file_data_ids
                     , std::vector<std::uint32_t> const* skin_file_data_ids)
{
  // vertices, normals, texcoords
  _vertices = M2Array<ModelVertex>(f, header.ofsVertices, header.nVertices);

  vertices_bounds = { glm::vec3(std::numeric_limits<float>::max()),
                      glm::vec3(std::numeric_limits<float>::lowest()) };

  for (auto& v : _vertices)
  {

    if ((animGeometry || animBones))
    {
      // for animated models, calculate base vertex box of initial vertice positions to know the mesh size
      vertices_bounds[0].x = std::min(vertices_bounds[0].x, v.position.x);
      vertices_bounds[0].y = std::min(vertices_bounds[0].y, v.position.y);
      vertices_bounds[0].z = std::min(vertices_bounds[0].z, v.position.z);

      vertices_bounds[1].x = std::max(vertices_bounds[1].x, v.position.x);
      vertices_bounds[1].y = std::max(vertices_bounds[1].y, v.position.y);
      vertices_bounds[1].z = std::max(vertices_bounds[1].z, v.position.z);
    }

    v.position = fixCoordSystem(v.position);
    v.normal = fixCoordSystem(v.normal);
  }

  nBoundingTriangles = header.nBoundingTriangles;
  // Optional, load collision
  // collision_indices = M2Array<glm::uint16_t>(f, header.ofsBoundingTriangles, header.nBoundingTriangles);
  // collision_vertices = M2Array<glm::vec3>(f, header.ofsBoundingVertices, header.nBoundingVertices);
  // collision_normals = M2Array<glm::vec3>(f, header.ofsBoundingNormals, header.nBoundingNormals);

  // textures
  ModelTextureDef const* texdef = reinterpret_cast<ModelTextureDef const*>(f.getBuffer() + header.ofsTextures);
  _textureFilenames.resize(header.nTextures);
  _specialTextures.resize(header.nTextures);
  _texture_flags.resize(header.nTextures);

  for (size_t i = 0; i < header.nTextures; ++i)
  {
    _texture_flags[i] = static_cast<uint8_t>(texdef[i].flags & 0x3);

    if (texdef[i].type == 0)
    {
      // BFA+/Shadowlands: filenames are zeroed; TXID supplies FileDataIDs.
      BlizzardArchive::Listfile::FileKey tex_key;
      if (texture_file_data_ids && i < texture_file_data_ids->size() && (*texture_file_data_ids)[i] != 0)
      {
        tex_key = BlizzardArchive::Listfile::FileKey((*texture_file_data_ids)[i]);
        auto* client = Noggit::Application::NoggitApplication::instance()->clientData();
        tex_key.deduceOtherComponent(client->listfile());
      }

      if (!tex_key.hasFileDataID() && !tex_key.hasFilepath() && texdef[i].nameLen > 0)
      {
        const char* blp_ptr = f.getBuffer() + texdef[i].nameOfs;
        // some tools export the size without accounting for the \0
        bool invalid_size = *(blp_ptr + texdef[i].nameLen - 1) != '\0';
        std::string path(blp_ptr, texdef[i].nameLen - (invalid_size ? 0 : 1));
        tex_key = BlizzardArchive::Listfile::FileKey(path);
      }

      if (!tex_key.hasFileDataID() && !tex_key.hasFilepath())
      {
        LogDebug << "Texture " << i << " has no path/TXID for '" << _file_key.stringRepr() << "'" << std::endl;
        _specialTextures[i] = -1;
        _textureFilenames[i] = BlizzardArchive::Listfile::FileKey("tileset/generic/black.blp");
        continue;
      }

      _specialTextures[i] = -1;
      _textureFilenames[i] = std::move(tex_key);
    }
    else
    {
#ifndef NO_REPLACIBLE_TEXTURES_HACK
      _specialTextures[i] = -1;
      _textureFilenames[i] = BlizzardArchive::Listfile::FileKey("tileset/generic/black.blp");
#else
      //! \note special texture - only on characters and such... Noggit should not even render these.
      //! \todo Check if this is actually correct. Or just remove it.

      _specialTextures[i] = texdef[i].type;

      if (texdef[i].type == 3)
      {
        _textureFilenames[i] = BlizzardArchive::Listfile::FileKey("Item\\ObjectComponents\\Weapon\\ArmorReflect4.BLP");
        // a fix for weapons with type-3 textures.
        _replaceTextures.emplace (texdef[i].type, scoped_blp_texture_reference(_textureFilenames[i].filepath(), _context));
      }
#endif
    }
  }

  // Color/transparency tracks often live in .anim; fill them in initAnimated
  // once external sequence files are loaded. Static models keep the inline path.
  if (!animated && header.nColors)
  {
    _colors.reserve(header.nColors);
    ModelColorDef const* colorDefs = reinterpret_cast<ModelColorDef const*>(f.getBuffer() + header.ofsColors);
    for (size_t i = 0; i < header.nColors; ++i)
    {
      _colors.emplace_back (f, colorDefs[i], _global_sequences.data());
    }
  }

  // init transparency
  _transparency_lookup = M2Array<int16_t>(f, header.ofsTransparencyLookup, header.nTransparencyLookup);

  if (!animated && header.nTransparency)
  {
    _transparency.reserve(header.nTransparency);
    ModelTransDef const* trDefs = reinterpret_cast<ModelTransDef const*>(f.getBuffer() + header.ofsTransparency);
    for (size_t i = 0; i < header.nTransparency; ++i)
    {
      _transparency.emplace_back (f, trDefs[i], _global_sequences.data());
    }
  }


  // wowlib: SFID[0] / `{stem}00.skin` is the canonical view. Vertices live in the M2;
  // the skin is the index/submesh/texunit table. Some MD21 headers report nViews == 0
  // but still ship a profile/legacy 00.skin.
  std::string const stem = m2_stem_from_key(_file_key);
  auto parsed = try_open_m2_skin(skin_file_data_ids, 0, m2_view_skin_path(stem, 0));
  if (!parsed)
  {
    LogError << "loading skinfile " << m2_view_skin_path(stem, 0) << std::endl;
    return;
  }

  _indices = std::move(parsed->indices);
  _skin_profile_geosets = std::move(parsed->geosets);

  _texture_lookup = M2Array<uint16_t>(f, header.ofsTexLookup, header.nTexLookup);
  _texture_animation_lookups = M2Array<int16_t>(f, header.ofsTexAnimLookup, header.nTexAnimLookup);
  _texture_unit_lookup = M2Array<int16_t>(f, header.ofsTexUnitLookup, header.nTexUnitLookup);

  showGeosets.assign(parsed->view.n_submesh, true);
  _render_flags = M2Array<ModelRenderFlags>(f, header.ofsRenderFlags, header.nRenderFlags);

  _renderer.initRenderPasses(&parsed->view
                            , parsed->tex_units.data()
                            , _skin_profile_geosets.data());
}


FakeGeometry::FakeGeometry(Model* m)
{
  glm::vec3 min = m->bounding_box_min, max = m->bounding_box_max;

  vertices.emplace_back(min.x, max.y, min.z);
  vertices.emplace_back(min.x, max.y, max.z);
  vertices.emplace_back(max.x, max.y, max.z);
  vertices.emplace_back(max.x, max.y, min.z);

  vertices.emplace_back(min.x, min.y, min.z);
  vertices.emplace_back(min.x, min.y, max.z);
  vertices.emplace_back(max.x, min.y, max.z);
  vertices.emplace_back(max.x, min.y, min.z);

  indices =
  {
    0,1,2,  2,3,0,
    0,4,5,  5,1,0,
    0,3,7,  7,4,0,
    1,5,6,  6,2,1,
    2,6,7,  7,3,2,
    5,6,7,  7,4,5
  }; 
}


void Model::initAnimated(const BlizzardArchive::ClientFile& f, ModelHeader& header
                       , Noggit::M2::LoadedData const* loaded)
{
  auto* client = Noggit::Application::NoggitApplication::instance()->clientData();
  auto* listfile = client ? client->listfile() : nullptr;

  std::optional<Noggit::M2::LoadedSkeleton> skel;
  if (loaded && loaded->skeleton_file_id != 0)
  {
    skel = Noggit::M2::load_skeleton(loaded->skeleton_file_id);
  }

  if (skel && _global_sequences.empty() && !skel->global_loops.empty())
  {
    _global_sequences = skel->global_loops;
  }

  std::unordered_map<std::uint32_t, std::uint32_t> afid_lookup;
  auto add_afid = [&](std::vector<Noggit::M2::AnimFileEntry> const& entries)
  {
    for (auto const& e : entries)
    {
      if (e.file_id == 0)
        continue;
      afid_lookup[(static_cast<std::uint32_t>(e.anim_id) << 16) | e.sub_anim_id] = e.file_id;
    }
  };
  if (loaded)
    add_afid(loaded->anim_file_entries);
  if (skel)
    add_afid(skel->anim_file_entries);

  bool const use_skel_sequences = skel && !skel->sequences.empty();
  if (use_skel_sequences)
  {
    _animation_sequences = skel->sequences;
  }
  else if (header.nAnimations > 0)
  {
    _animation_sequences.resize(header.nAnimations);
    std::memcpy(_animation_sequences.data(), f.getBuffer() + header.ofsAnimations
              , header.nAnimations * sizeof(ModelAnimation));
  }

  Animation::M2AnimFileList animation_files_afm2;
  Animation::M2AnimFileList animation_files_afsb;
  animation_files_afm2.resize(_animation_sequences.size());
  animation_files_afsb.resize(_animation_sequences.size());

  constexpr std::uint32_t kAfm2 = Noggit::Format::make_fourcc('A', 'F', 'M', '2');
  constexpr std::uint32_t kAfsb = Noggit::Format::make_fourcc('A', 'F', 'S', 'B');

  auto wrap_payload = [&](BlizzardArchive::Listfile::FileKey const& key, std::vector<char> payload)
    -> std::unique_ptr<BlizzardArchive::ClientFile>
  {
    if (!client)
      return {};
    BlizzardArchive::Listfile::FileKey wrap_key = key;
    if (!wrap_key.hasFileDataID() && !wrap_key.hasFilepath())
      wrap_key = _file_key;
    auto wrapped = std::make_unique<BlizzardArchive::ClientFile>(
      wrap_key, client, BlizzardArchive::ClientFile::NEW_FILE);
    wrapped->setBuffer(std::move(payload));
    return wrapped;
  };

  std::string const stem = _file_key.hasFilepath()
    ? _file_key.filepath().substr(0, _file_key.filepath().length() - 3)
    : std::string{};

  for (std::size_t i = 0; i < _animation_sequences.size(); ++i)
  {
    auto& anim = _animation_sequences[i];
    anim.length = std::max(anim.length, 1U);

    _animation_length[anim.animID] += anim.length;
    _animations_seq_per_id[anim.animID][anim.subAnimID] = static_cast<uint16_t>(i);

    if (!Noggit::M2::sequence_owns_anim_file(anim.flags))
      continue;

    std::unique_ptr<BlizzardArchive::ClientFile> anim_file;
    BlizzardArchive::Listfile::FileKey anim_key;

    auto const afid_it = afid_lookup.find(
      (static_cast<std::uint32_t>(anim.animID) << 16) | static_cast<std::uint16_t>(anim.subAnimID));
    if (afid_it != afid_lookup.end() && afid_it->second != 0 && client)
    {
      anim_key = BlizzardArchive::Listfile::FileKey(afid_it->second);
      if (listfile)
        anim_key.deduceOtherComponent(listfile);
      if (client->exists(anim_key))
      {
        try
        {
          anim_file = std::make_unique<BlizzardArchive::ClientFile>(anim_key, client);
        }
        catch (...)
        {
          anim_file.reset();
        }
      }
    }

    if ((!anim_file || anim_file->isEof()) && !stem.empty() && client)
    {
      char name_buf[64];
      std::snprintf(name_buf, sizeof(name_buf), "%04d-%02d.anim"
                    , static_cast<int>(anim.animID), static_cast<int>(anim.subAnimID));
      anim_key = BlizzardArchive::Listfile::FileKey(stem + name_buf);
      if (client->exists(anim_key))
      {
        try
        {
          anim_file = std::make_unique<BlizzardArchive::ClientFile>(anim_key, client);
        }
        catch (...)
        {
          anim_file.reset();
        }
      }
    }

    std::vector<char> afm2;
    std::vector<char> afsb;
    if (anim_file && !anim_file->isEof())
    {
      char const* data = anim_file->getBuffer();
      std::size_t const len = anim_file->getSize();
      afm2 = Noggit::M2::anim_chunk_payload(data, len, kAfm2);
      afsb = Noggit::M2::anim_chunk_payload(data, len, kAfsb);
    }
    // Always occupy the slot for owned sequences so M2Value does not treat a
    // missing AFM2/AFSB window as inline MD20 data (wowlib empty-span policy).
    animation_files_afm2[i] = wrap_payload(anim_key, std::move(afm2));
    animation_files_afsb[i] = wrap_payload(anim_key, std::move(afsb));
  }

  bool const use_skel_bones = skel && skel->n_bones > 0 && !skel->bone_block.empty();
  if (animBones || use_skel_bones)
  {
    if (use_skel_bones && client)
    {
      BlizzardArchive::Listfile::FileKey skel_key(loaded->skeleton_file_id);
      if (listfile)
        skel_key.deduceOtherComponent(listfile);
      auto skb_file = std::make_unique<BlizzardArchive::ClientFile>(
        skel_key, client, BlizzardArchive::ClientFile::NEW_FILE);
      skb_file->setBuffer(skel->bone_block);
      ModelBoneDef const* mb = reinterpret_cast<ModelBoneDef const*>(
        skb_file->getBuffer() + skel->ofs_bones);
      bones.reserve(skel->n_bones);
      for (std::uint32_t i = 0; i < skel->n_bones; ++i)
      {
        bones.emplace_back(*skb_file, mb[i], _global_sequences.data(), animation_files_afsb);
      }
    }
    else if (header.nBones > 0)
    {
      ModelBoneDef const* mb = reinterpret_cast<ModelBoneDef const*>(f.getBuffer() + header.ofsBones);
      bones.reserve(header.nBones);
      for (size_t i = 0; i < header.nBones; ++i)
      {
        bones.emplace_back(f, mb[i], _global_sequences.data(), animation_files_afm2);
      }
    }

    bone_matrices.resize(bones.size());
  }

  // SKID .skel bones are loaded after isAnimated(), which only sees MD20 nBones.
  // SL fog cards keep SphericalBillboard / cylindrical lock bits on those bones;
  // missing them leaves the billboard matrix in camera space and stretches the mesh.
  _has_billboard_bones = false;
  _per_instance_animation = false;
  for (auto const& bone : bones)
  {
    if (bone.is_billboarded())
    {
      _has_billboard_bones = true;
      _per_instance_animation = true;
      animBones = true;
      animGeometry = true;
      break;
    }
  }

  if (header.nColors)
  {
    _colors.clear();
    _colors.reserve(header.nColors);
    ModelColorDef const* colorDefs = reinterpret_cast<ModelColorDef const*>(f.getBuffer() + header.ofsColors);
    for (size_t i = 0; i < header.nColors; ++i)
    {
      _colors.emplace_back(f, colorDefs[i], _global_sequences.data(), animation_files_afm2);
    }
  }

  if (header.nTransparency)
  {
    _transparency.clear();
    _transparency.reserve(header.nTransparency);
    ModelTransDef const* trDefs = reinterpret_cast<ModelTransDef const*>(f.getBuffer() + header.ofsTransparency);
    for (size_t i = 0; i < header.nTransparency; ++i)
    {
      _transparency.emplace_back(f, trDefs[i], _global_sequences.data(), animation_files_afm2);
    }
  }

  if (animTextures)
  {
    _texture_animations.reserve(header.nTexAnims);
    ModelTexAnimDef const* ta = reinterpret_cast<ModelTexAnimDef const*>(f.getBuffer() + header.ofsTexAnims);
    for (size_t i = 0; i < header.nTexAnims; ++i)
    {
      _texture_animations.emplace_back(f, ta[i], _global_sequences.data(), animation_files_afm2);
    }
  }

  if (header.nParticleEmitters)
  {
    uint32_t packed_version = 0;
    std::memcpy(&packed_version, header.version, sizeof(packed_version));
    bool const cata_particles = packed_version >= m2_version_cataclysm
      || (header.Flags & m2_flag_new_particle_record);
    std::size_t const particle_stride = cata_particles
      ? sizeof(ModelParticleEmitterDefCata)
      : sizeof(ModelParticleEmitterDef);

    _particles.reserve(header.nParticleEmitters);
    char const* const particle_base = f.getBuffer() + header.ofsParticleEmitters;
    for (size_t i = 0; i < header.nParticleEmitters; ++i)
    {
      try
      {
        std::uint64_t const rec_end = static_cast<std::uint64_t>(header.ofsParticleEmitters)
          + (i + 1u) * particle_stride;
        if (rec_end > f.getSize())
        {
          LogError << "Particle emitter " << i << " for '" << _file_key.stringRepr()
                   << "' overruns the M2 buffer" << std::endl;
          break;
        }
        auto const* pdef = reinterpret_cast<ModelParticleEmitterDef const*>(
          particle_base + i * particle_stride);
        ModelParticleEmitterDefCata const* cata = nullptr;
        if (cata_particles)
        {
          cata = reinterpret_cast<ModelParticleEmitterDefCata const*>(
            particle_base + i * particle_stride);
        }
        ParticleExtendedParams ext;
        if (loaded && i < loaded->extended_particles.size())
        {
          auto const& e = loaded->extended_particles[i];
          ext.z_source = e.z_source;
          ext.color_mult = e.color_mult;
          ext.alpha_mult = e.alpha_mult;
          ext.cutoff_times = e.cutoff_times;
          ext.cutoff_values = e.cutoff_values;
        }
        _particles.emplace_back(this, f, *pdef, cata_particles, cata, std::move(ext)
                              , _global_sequences.data(), animation_files_afm2, _context);
      }
      catch (std::exception const& error) // skip just this emitter; any throw used to fail the whole M2
      {
        LogError << "Loading particles for '" << _file_key.stringRepr() << "' " << error.what() << std::endl;
      }
    }
  }

  if (header.nRibbonEmitters)
  {
    _ribbons.reserve(header.nRibbonEmitters);
    ModelRibbonEmitterDef const* rdefs = reinterpret_cast<ModelRibbonEmitterDef const*>(f.getBuffer() + header.ofsRibbonEmitters);
    for (size_t i = 0; i < header.nRibbonEmitters; ++i)
    {
      _ribbons.emplace_back(this, f, rdefs[i], _global_sequences.data(), animation_files_afm2, _context);
    }
  }

  if (header.nLights)
  {
    _lights.reserve(header.nLights);
    ModelLightDef const* lDefs = reinterpret_cast<ModelLightDef const*>(f.getBuffer() + header.ofsLights);
    for (size_t i = 0; i < header.nLights; ++i)
      _lights.emplace_back(f, lDefs[i], _global_sequences.data(), animation_files_afm2);
  }

  anim_calculated = false;
}

int Model::resolve_animation_sequence(int seq_index) const
{
  if (seq_index < 0 || static_cast<std::size_t>(seq_index) >= _animation_sequences.size())
    return 0;

  int i = seq_index;
  for (std::size_t guard = 0; guard < _animation_sequences.size(); ++guard)
  {
    auto const& seq = _animation_sequences[static_cast<std::size_t>(i)];
    if ((seq.flags & 0x40u) == 0)
      return i;
    int const next = seq.alias_next;
    if (next < 0 || static_cast<std::size_t>(next) >= _animation_sequences.size())
      return i;
    i = next;
  }
  return seq_index;
}

void Model::calcBones(glm::mat4x4 const& model_view
                     , int _anim
                     , int time
                     , int animation_time
                     )
{
  for (size_t i = 0; i< bones.size(); ++i)
  {
    bones[i].calc = false;
  }

  for (size_t i = 0; i< bones.size(); ++i)
  {
    bones[i].calcMatrix(model_view, bones.data(), _anim, time, animation_time);
  }
}

void Model::updateBonesForPlacement(glm::mat4x4 const& model_view, int anim_time)
{
  if (!animBones || !_has_billboard_bones)
  {
    return;
  }

  _global_animtime = anim_time;
  calcBones(model_view, _current_anim_seq, _anim_time, _global_animtime);

  std::size_t bone_counter = 0;
  for (auto& bone : bones)
  {
    bone_matrices[bone_counter] = bone.mat;
    bone_counter++;
  }

  _renderer.updateBoneMatrices();
}

void Model::updateAnimationForRender (glm::mat4x4 const& model_view, int anim_id, int anim_time)
{
  if (!(animated || animBones || animTextures))
  {
    return;
  }

  animate (model_view, anim_id, anim_time);
  anim_calculated = true;
}

void Model::animate(glm::mat4x4 const& model_view, int anim_id, int anim_time)
{
  _global_animtime = anim_time;

  // Doodads often have no sequence 0 (Stand). Play the first available id so
  // UV/color tracks and bones still advance. Texture-only models may have no
  // sequences at all — still tick global-sequence UV anims.
  if (_animations_seq_per_id.find(static_cast<uint16_t>(anim_id)) == _animations_seq_per_id.end()
      || _animations_seq_per_id[static_cast<uint16_t>(anim_id)].empty())
  {
    if (!_animations_seq_per_id.empty())
      anim_id = _animations_seq_per_id.begin()->first;
    else
    {
      _current_anim_seq = 0;
      _anim_time = anim_time;
      for (auto& tex_anim : _texture_animations)
        tex_anim.calc(0, anim_time, anim_time);
      for (auto& particle : _particles)
        particle.setup(0, anim_time, anim_time);
      for (auto& ribbon : _ribbons)
        ribbon.setup(0, anim_time, anim_time);
      return;
    }
  }

  int tmax = static_cast<int>(_animation_length[static_cast<int16_t>(anim_id)]);
  if (tmax < 1)
    tmax = 1;
  int t = anim_time % tmax;
  int current_sub_anim = 0;
  int time_for_anim = t;

  for (auto const& sub_animation : _animations_seq_per_id[static_cast<uint16_t>(anim_id)])
  {
    auto const& seq = _animation_sequences[sub_animation.second];
    // Time inside this variation, not the concatenated Stand timeline.
    // itk_lightning_exterior flashes for ~200ms at the start of sub 1+;
    // feeding the summed clock into those tracks never hit the pulse keys.
    if (time_for_anim < static_cast<int>(seq.length))
    {
      current_sub_anim = sub_animation.first;
      break;
    }

    time_for_anim -= seq.length;
  }

  uint16_t const table_index = _animations_seq_per_id[static_cast<uint16_t>(anim_id)][current_sub_anim];
  // Track arrays are indexed by the non-alias sequence that owns the data.
  _current_anim_seq = resolve_animation_sequence(static_cast<int>(table_index));
  _anim_time = time_for_anim;

  if (animBones)
  {
    calcBones(model_view, _current_anim_seq, time_for_anim, _global_animtime);
  }

  if (animGeometry || animBones)
  {
    std::size_t bone_counter = 0;
    for (auto& bone : bones)
    {
    	bone_matrices[bone_counter] = bone.mat;
      bone_counter++;
    }

    _renderer.updateBoneMatrices();
  }

  for (size_t i=0; i< _lights.size(); ++i)
  {
    if (_lights[i].parent >= 0)
    {
        _lights[i].tpos = bones[_lights[i].parent].mat * glm::vec4(_lights[i].pos,0);
      _lights[i].tdir = bones[_lights[i].parent].mrot * glm::vec4(_lights[i].dir,0);
    }
  }

  int const var_len = [&]() {
    if (_current_anim_seq >= 0
        && static_cast<std::size_t>(_current_anim_seq) < _animation_sequences.size())
    {
      return std::max(1, static_cast<int>(_animation_sequences[static_cast<std::size_t>(_current_anim_seq)].length));
    }
    return 1;
  }();

  for (auto& particle : _particles)
  {
    int pt = (time_for_anim + static_cast<int>(var_len * particle.tofs)) % var_len;
    particle.setup(_current_anim_seq, pt, _global_animtime);
  }

  for (auto& ribbon : _ribbons)
  {
    ribbon.setup(_current_anim_seq, time_for_anim, _global_animtime);
  }

  for (auto& tex_anim : _texture_animations)
  {
    // Global-sequence UV tracks (waterfalls) must use the world clock, not the
    // sequence-wrapped _anim_time — a 0/1ms Stand pose would freeze the scroll.
    tex_anim.calc(_current_anim_seq, time_for_anim, _global_animtime);
  }
}

std::vector<ModelVertex> Model::getTransformVertices() const
{
  if (!animGeometry)
    return {};

  // Don't need to store them anymore, we only need them for operations like intersections
  // _current_vertices = _vertices;
  std::vector<ModelVertex> _current_vertices = _vertices;

  for (auto& vertex : _current_vertices)
  {
    ::glm::vec3 v(0, 0, 0), n(0, 0, 0);

    for (size_t b(0); b < 4; ++b)
    {
      if (vertex.weights[b] <= 0)
        continue;

      ::glm::vec3 tv = bones[vertex.bones[b]].mat * glm::vec4(vertex.position, 1.0f);
      ::glm::vec3 tn = bones[vertex.bones[b]].mrot * glm::vec4(vertex.normal, 1.0f);

      v += tv * (static_cast<float> (vertex.weights[b]) / 255.0f);
      n += tn * (static_cast<float> (vertex.weights[b]) / 255.0f);
    }

    vertex.position = v;
    vertex.normal = glm::normalize(n);
  }
  /*
  OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const binder (_vertices_buffer);
  gl.bufferData (GL_ARRAY_BUFFER, _current_vertices.size() * sizeof (ModelVertex), _current_vertices.data(), GL_STREAM_DRAW);

   */
  return _current_vertices;
}

std::optional<std::array<glm::vec3, 2>> Model::getCurrentSequenceBounds()
{
  if (_current_anim_seq < 0
      || static_cast<std::size_t>(_current_anim_seq) >= _animation_sequences.size())
  {
    return std::nullopt;
  }

  auto const& animation = _animation_sequences[static_cast<std::size_t>(_current_anim_seq)];
  return std::array<glm::vec3, 2>{ animation.boxA, animation.boxB };
}

std::array<glm::vec3, 2> Model::getAnimatedBoundingBox() const
{
  if (mesh_bounds_ratio >= 1.0f)
    return { bounding_box_min, bounding_box_max };;

  auto const transform_verts = getTransformVertices();

  if (!animGeometry || transform_verts.empty())
    return { bounding_box_min, bounding_box_max };

  glm::vec3 min_bound(std::numeric_limits<float>::max());
  glm::vec3 max_bound(std::numeric_limits<float>::lowest());

  for (const auto& vertex : transform_verts) {
    min_bound.x = std::min(min_bound.x, vertex.position.x);
    min_bound.y = std::min(min_bound.y, vertex.position.y);
    min_bound.z = std::min(min_bound.z, vertex.position.z);

    max_bound.x = std::max(max_bound.x, vertex.position.x);
    max_bound.y = std::max(max_bound.y, vertex.position.y);
    max_bound.z = std::max(max_bound.z, vertex.position.z);
  }
  return { min_bound, max_bound };
}

float Model::calcMeshBoundsRatio() const
{
  if (!animated_mesh())
    return 1.0f;

  float global_bounds_volume = math::aabb(bounding_box_min, bounding_box_max).volume();

  if (global_bounds_volume == 0.0f)
    return 1.0f;

  float vertex_box_volume = math::aabb(vertices_bounds[0], vertices_bounds[1]).volume();

  // 0.0-1.0
  return (vertex_box_volume / global_bounds_volume);
}

void TextureAnim::calc(int anim, int time, int animtime)
{
    mat = glm::mat4x4(1);
  if (trans.uses(anim)) 
  {
      mat = glm::translate(mat, trans.getValue(anim, time, animtime));
  }
  if (rot.uses(anim)) 
  {
      mat *= glm::toMat4(rot.getValue(anim, time, animtime));
  }
  if (scale.uses(anim)) 
  {
      mat = glm::scale(mat, scale.getValue(anim, time, animtime));
  }
}

ModelColor::ModelColor(const BlizzardArchive::ClientFile& f, const ModelColorDef &mcd, int *global
                       , Animation::M2AnimFileList const& animation_files)
  : color (mcd.color, f, global, animation_files)
  , opacity(mcd.opacity, f, global, animation_files)
{}

ModelTransparency::ModelTransparency(const BlizzardArchive::ClientFile& f, const ModelTransDef &mcd, int *global
                                     , Animation::M2AnimFileList const& animation_files)
  : trans (mcd.trans, f, global, animation_files)
{}

ModelLight::ModelLight(const BlizzardArchive::ClientFile& f, const ModelLightDef &mld, int *global
                       , Animation::M2AnimFileList const& animation_files)
  : type (mld.type)
  , parent (mld.bone)
  , pos (fixCoordSystem(mld.pos))
  , tpos (fixCoordSystem(mld.pos))
  , dir (::glm::vec3(0,1,0))
  , tdir (::glm::vec3(0,1,0)) // obviously wrong
  , diffColor (mld.color, f, global, animation_files)
  , ambColor (mld.ambColor, f, global, animation_files)
  , diffIntensity (mld.intensity, f, global, animation_files)
  , ambIntensity (mld.ambIntensity, f, global, animation_files)
{}

void ModelLight::setup(int time, OpenGL::light, int animtime)
{
	auto ambient = ambColor.getValue(0, time, animtime) * ambIntensity.getValue(0, time, animtime);
    auto diffuse = diffColor.getValue(0, time, animtime) * diffIntensity.getValue(0, time, animtime);

  glm::vec4 ambcol(ambient.x, ambient.y,ambient.z, 1.0f);
  glm::vec4 diffcol(diffuse.x, diffuse.y, diffuse.z, 1.0f);
  glm::vec4 p;

  enum ModelLightTypes {
    MODELLIGHT_DIRECTIONAL = 0,
    MODELLIGHT_POINT
  };

  if (type == MODELLIGHT_DIRECTIONAL) {
    // directional
    p = glm::vec4(tdir.x, tdir.y, tdir.z, 0.0f);
  }
  else if (type == MODELLIGHT_POINT) {
    // point
    p = glm::vec4(tpos.x, tpos.y,tpos.z, 1.0f);
  }
  else {
    p = glm::vec4(tpos.x, tpos.y, tpos.z, 1.0f);
    LogError << "Light type " << type << " is unknown." << std::endl;
  }
 
  // todo: use models' light
}

TextureAnim::TextureAnim (const BlizzardArchive::ClientFile& f, const ModelTexAnimDef &mta, int *global
                          , Animation::M2AnimFileList const& animation_files)
  : trans (mta.trans, f, global, animation_files)
  , rot (mta.rot, f, global, animation_files)
  , scale (mta.scale, f, global, animation_files)
  , mat (glm::mat4x4(1.f))
{}

Bone::Bone( const BlizzardArchive::ClientFile& f,
            const ModelBoneDef &b,
            int *global,
            const Animation::M2AnimFileList& animation_files)
  : trans (b.translation, f, global, animation_files)
  , rot (b.rotation, f, global, animation_files)
  , scale (b.scaling, f, global, animation_files)
  , pivot (fixCoordSystem (b.pivot))
  , parent (b.parent)
{
  memcpy(&flags, &b.flags, sizeof(uint32_t));

  trans.apply(fixCoordSystem);
  rot.apply(fixCoordSystemQuat);
  scale.apply(fixCoordSystem2);
}

void Bone::calcMatrix(glm::mat4x4 const& model_view
                     , Bone *allbones
                     , int anim
                     , int time
                     , int animtime
                     )
{

  if (calc) return;

  glm::mat4x4 m = glm::mat4x4(1);
  glm::mat4x4 mr = glm::mat4x4(1);

  if ( flags.transformed
    || flags.billboard
    || flags.cylindrical_billboard_lock_x
    || flags.cylindrical_billboard_lock_y
    || flags.cylindrical_billboard_lock_z
      )
  {
  	m = glm::translate(m, pivot);


    if (trans.uses(anim))
    {
      m = glm::translate(m, trans.getValue (anim, time, animtime));
    }

    if (rot.uses(anim))
    {
      glm::quat ref = glm::quat_cast(glm::mat4x4(1));
      glm::quat q = rot.getValue(anim, time, animtime);
      glm::vec3 rot_euler = glm::eulerAngles(q);

      glm::vec3 test_rot_vec = glm::vec3(rot_euler[2],
        -(rot_euler[1] + glm::radians(180.f)),
        -(rot_euler[0] + glm::radians(180.f)));

      mr = glm::eulerAngleXYZ(test_rot_vec.x, test_rot_vec.y, test_rot_vec.z);

      m = m * mr;
    }

    if (scale.uses(anim))
    {
      m = glm::scale(m, scale.getValue (anim, time, animtime));
    }

    if (flags.billboard
        || flags.cylindrical_billboard_lock_x
        || flags.cylindrical_billboard_lock_y
        || flags.cylindrical_billboard_lock_z)
    {
      // glm::lookAt stores camera axes on the rows (same as Particle.cpp).
      // Using model_view[0]/[1] (columns) mixed translation into the 3x3 and
      // stretched SL fog-volume cards across the view on map 2222.
      auto axis_or = [](glm::vec3 v, glm::vec3 const& fallback) -> glm::vec3
      {
        float const l2 = glm::dot(v, v);
        return l2 > 1e-12f ? v * (1.f / std::sqrt(l2)) : fallback;
      };

      glm::vec3 cam_right(model_view[0][0], model_view[1][0], model_view[2][0]);
      glm::vec3 cam_up(model_view[0][1], model_view[1][1], model_view[2][1]);
      glm::vec3 cam_forward(model_view[0][2], model_view[1][2], model_view[2][2]);
      cam_right = axis_or(cam_right, glm::vec3(1.f, 0.f, 0.f));
      cam_up = axis_or(cam_up, glm::vec3(0.f, 1.f, 0.f));
      cam_forward = axis_or(cam_forward, glm::vec3(0.f, 0.f, 1.f));

      glm::vec3 axis_x = -cam_right;
      glm::vec3 axis_y = cam_up;
      glm::vec3 axis_z = axis_or(glm::cross(axis_x, axis_y), cam_forward);
      axis_x = axis_or(glm::cross(axis_y, axis_z), axis_x);

      // File lock-Z is client vertical; fixCoordSystem maps that to Noggit Y.
      // Cylindrical locks keep that axis and yaw the card to face the camera.
      if (!flags.billboard)
      {
        glm::vec3 locked(0.f);
        if (flags.cylindrical_billboard_lock_z)
        {
          locked = glm::vec3(0.f, 1.f, 0.f);
        }
        else if (flags.cylindrical_billboard_lock_y)
        {
          locked = glm::vec3(0.f, 0.f, 1.f);
        }
        else if (flags.cylindrical_billboard_lock_x)
        {
          locked = glm::vec3(1.f, 0.f, 0.f);
        }

        if (glm::dot(locked, locked) > 0.5f)
        {
          glm::vec3 look = cam_forward - locked * glm::dot(cam_forward, locked);
          look = axis_or(look, axis_or(cam_right - locked * glm::dot(cam_right, locked), glm::vec3(0.f, 0.f, 1.f)));
          glm::vec3 right = axis_or(glm::cross(locked, look), glm::vec3(1.f, 0.f, 0.f));
          look = axis_or(glm::cross(right, locked), look);

          if (flags.cylindrical_billboard_lock_z)
          {
            axis_x = right;
            axis_y = locked;
            axis_z = look;
          }
          else if (flags.cylindrical_billboard_lock_y)
          {
            axis_x = right;
            axis_y = look;
            axis_z = locked;
          }
          else
          {
            axis_x = locked;
            axis_y = look;
            axis_z = right;
          }
        }
      }

      glm::vec3 const scale_v(
        glm::length(glm::vec3(m[0])),
        glm::length(glm::vec3(m[1])),
        glm::length(glm::vec3(m[2])));
      m[0] = glm::vec4(axis_x * (scale_v.x > 1e-6f ? scale_v.x : 1.f), 0.f);
      m[1] = glm::vec4(axis_y * (scale_v.y > 1e-6f ? scale_v.y : 1.f), 0.f);
      m[2] = glm::vec4(axis_z * (scale_v.z > 1e-6f ? scale_v.z : 1.f), 0.f);
    }

    m = glm::translate(m, -pivot);
  }

  if (parent >= 0)
  {
    allbones[parent].calcMatrix (model_view, allbones, anim, time, animtime);
    mat = allbones[parent].mat * m;
  }
  else
  {
    mat = m;
  }

  // transform matrix for normal vectors ... ??
  if (rot.uses(anim))
  {
    if (parent >= 0)
    {
        mrot = allbones[parent].mrot * mr;
    }
    else
    {
      mrot = mr;
    }
  }
  else
  {
    mrot = glm::mat4x4(1);
  }

  calc = true;
}


std::vector<std::pair<float, std::tuple<int, int, int>>> Model::intersect (glm::mat4x4 const& model_view, math::ray const& ray, int animtime, bool calc_anims)
{
  std::vector<std::pair<float, std::tuple<int, int, int>>> results;

  if (!finishedLoading())
  {
    return results;
  }

  if (animated && calc_anims && (!anim_calculated || _per_instance_animation))
  {
    animate (model_view, 0, animtime);
    anim_calculated = true;
  }

  if (use_fake_geometry())
  {
    auto& fake_geom = _fake_geometry.value();

    for (size_t i = 0; i < fake_geom.indices.size(); i += 3)
    {
      if (auto distance
        = ray.intersect_triangle(fake_geom.vertices[fake_geom.indices[i + 0]],
          fake_geom.vertices[fake_geom.indices[i + 1]],
          fake_geom.vertices[fake_geom.indices[i + 2]])
        )
      {
        results.emplace_back (*distance, std::make_tuple(static_cast<int>(i), static_cast<int>(i+1), 1+2));
        return results;
      }
    }

    return results;
  }

  auto const transformed_verts = getTransformVertices();
  bool const has_transformed_verts = !transformed_verts.empty();
  for (auto const& pass : _renderer.renderPasses())
  {
    for (int i (pass.index_start); i < pass.index_start + pass.index_count; i += 3)
    {
      std::optional<float> distance;
      if (!has_transformed_verts)
      {
        distance = ray.intersect_triangle(_vertices[_indices[static_cast<std::size_t>(i + 0)]].position,
                                          _vertices[_indices[static_cast<std::size_t>(i + 1)]].position,
                                          _vertices[_indices[static_cast<std::size_t>(i + 2)]].position);
      }
      else
      {
        distance = ray.intersect_triangle(transformed_verts[_indices[static_cast<std::size_t>(i + 0)]].position,
                                          transformed_verts[_indices[static_cast<std::size_t>(i + 1)]].position,
                                          transformed_verts[_indices[static_cast<std::size_t>(i + 2)]].position);
      }

      glm::vec3 debug_vert1 = _vertices[_indices[static_cast<std::size_t>(i + 0)]].position; ////
      glm::vec3 debug_vert2 = _vertices[_indices[static_cast<std::size_t>(i + 1)]].position; ////
      glm::vec3 debug_vert3 = _vertices[_indices[static_cast<std::size_t>(i + 2)]].position; ////

      if (distance)
      {
        results.emplace_back (*distance, std::make_tuple(i, i + 1, 1 + 2));
      }
    }
  }

  return results;
}

void Model::lightsOn(OpenGL::light lbase)
{
  // setup lights
  for (unsigned int i=0, l=lbase; i< _lights.size(); ++i) _lights[i].setup(_anim_time, l++, _global_animtime);
}

void Model::lightsOff(OpenGL::light lbase)
{
  for (unsigned int i = 0, l = lbase; i< _lights.size(); ++i) gl.disable(l++);
}


void Model::updateEmitters(float dt)
{
  if (finished)
  {
    for (auto& particle : _particles)
    {
      particle.update (dt);
    }
  }
}

