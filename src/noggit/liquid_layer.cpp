// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/DBC.h>
#include <noggit/liquid_layer.hpp>
#include <noggit/Log.h>
#include <noggit/MapChunk.h>
#include <noggit/Misc.h>
#include <opengl/scoped.hpp>
#include <ClientFile.hpp>

#include <util/sExtendableArray.hpp>

#include <algorithm>
#include <string>

namespace
{
  // wowlib UVMapEntry / wowdev MAGMA_SCALE_ADT:
  //   LVF 3 (height_uv_depth, water family): stored u16 / 8 in shaders.
  //   LVF 1 (height_uv, magma/slime): stored u16 * (3/256) as TEXCOORD0.
  constexpr float kMh2oWaterUvDivisor = 8.f;
  constexpr float kMh2oMagmaUvScale = 3.f / 256.f;

  inline glm::vec2 default_uv(int px, int pz)
  {
    // Synthesized UVs when the instance has no UV map (height_depth / depth_only).
    return {static_cast<float>(px) / 4.f, static_cast<float>(pz) / 4.f};
  }

  inline bool lvf_uses_magma_uv_scale(int lvf)
  {
    return lvf == LVF_HEIGHT_UV;
  }

  inline glm::vec2 mh2o_uv_to_shader(std::uint16_t x, std::uint16_t y, int lvf)
  {
    if (lvf_uses_magma_uv_scale(lvf))
    {
      return {static_cast<float>(x) * kMh2oMagmaUvScale
            , static_cast<float>(y) * kMh2oMagmaUvScale};
    }
    return {static_cast<float>(x) / kMh2oWaterUvDivisor
          , static_cast<float>(y) / kMh2oWaterUvDivisor};
  }

  inline mh2o_uv shader_uv_to_mh2o(glm::vec2 const& uv, int lvf)
  {
    auto const encode = [lvf](float v) -> std::uint16_t {
      float s = std::max(0.f, v);
      if (lvf_uses_magma_uv_scale(lvf))
        s /= kMh2oMagmaUvScale;
      else
        s *= kMh2oWaterUvDivisor;
      return static_cast<std::uint16_t>(std::min(s, 65535.f));
    };
    return mh2o_uv(encode(uv.x), encode(uv.y));
  }

  // wowlib::formats::adt::detail::resolve_vertex_format — exact bytes/vertex only.
  inline int resolve_mh2o_vertex_format(std::uint16_t stored
    , std::size_t total_bytes
    , std::size_t vertex_count)
  {
    if (vertex_count != 0 && total_bytes % vertex_count == 0)
    {
      switch (total_bytes / vertex_count)
      {
        case 5: return LVF_HEIGHT_DEPTH;     // float + byte
        case 8: return LVF_HEIGHT_UV;        // float + 2 u16
        case 1: return LVF_DEPTH;            // byte
        case 9: return LVF_HEIGHT_DEPTH_UV;  // float + 2 u16 + byte
        default: break;
      }
    }
    if (stored <= 3)
      return static_cast<int>(stored);
    return LVF_DEPTH; // LiquidObject id with no usable vertex block → flat depth
  }
}

liquid_layer::liquid_layer(ChunkWater* chunk, glm::vec3 const& base, float height, int liquid_id)
  : _liquid_id(liquid_id)
  , _liquid_vertex_format(LVF_HEIGHT_DEPTH)
  , _minimum(height)
  , _maximum(height)
  , _subchunks(0)
  , pos(base)
  , _chunk(chunk)
{
  // Only remap against classic LiquidType.dbc — empty on Shadowlands/DB2 projects.
  if (gLiquidTypeDB.getRecordCount() > 0 && !gLiquidTypeDB.CheckIfIdExists(_liquid_id))
    _liquid_id = LIQUID_WATER;

  create_vertices(height);

  changeLiquidID(_liquid_id);
  
  update_min_max();
}

liquid_layer::liquid_layer(ChunkWater* chunk, glm::vec3 const& base, mclq& liquid, int liquid_id)
  : _liquid_id(liquid_id)
  , _minimum(liquid.min_height)
  , _maximum(liquid.max_height)
  , _subchunks(0)
  , pos(base)
  , _chunk(chunk)
{
  // Only remap against classic LiquidType.dbc — empty on Shadowlands/DB2 projects.
  if (gLiquidTypeDB.getRecordCount() > 0 && !gLiquidTypeDB.CheckIfIdExists(_liquid_id))
    _liquid_id = LIQUID_WATER;

  changeLiquidID(_liquid_id);

  for (int z = 0; z < 8; ++z)
  {
    for (int x = 0; x < 8; ++x)
    {
      misc::set_bit(_subchunks, x, z, !liquid.tiles[z * 8 + x].dont_render);
    }
  }

  for (int z = 0; z < 9; ++z)
  {
    for (int x = 0; x < 9; ++x)
    {
      const unsigned v_index = z * 9 + x;
      mclq_vertex const& v = liquid.vertices[v_index];

      liquid_vertex lv;

      // _liquid_vertex_format is set by changeLiquidID()
      if (_liquid_vertex_format == LVF_HEIGHT_UV)
      {
        lv.depth = 1.f;
        lv.uv = { static_cast<float>(v.magma.x) * kMh2oMagmaUvScale
                , static_cast<float>(v.magma.y) * kMh2oMagmaUvScale };
      }
      else
      {
        lv.depth = static_cast<float>(v.water.depth) / 255.f;
        lv.uv = default_uv(x, z);
        // wowlib SLVert: Water flow0 = flow percent; Ocean flow0 = foam.
        if (_liquid_type == liquid_basic_types_ocean)
          lv.foam = static_cast<float>(v.water.flow_0_pct) / 255.f;
        else
          lv.foam = 1.f - lv.depth;
      }

      // sometimes there's garbage data on unused tiles that mess things up
      lv.position = { pos.x + UNITSIZE * x, std::clamp(v.height, _minimum, _maximum), pos.z + UNITSIZE * z };


      _vertices[v_index] = lv;
    }
  }
  update_min_max();
}

liquid_layer::liquid_layer(ChunkWater* chunk
                           , BlizzardArchive::ClientFile& f
                           , std::size_t base_pos
                           , glm::vec3 const& base
                           , MH2O_Information const& info
                           , std::uint64_t infomask
                           , std::size_t vertex_block_bytes)
  : _liquid_id(info.liquid_id)
  , _liquid_vertex_format(info.liquid_vertex_format)
  , _minimum(info.minHeight)
  , _maximum(info.maxHeight)
  , _subchunks(0)
  , pos(base)
  , _chunk(chunk)
{
  // check if liquid id is valid or some downported maps will crash
  // Only remap against classic LiquidType.dbc — empty on Shadowlands/DB2 projects.
  if (gLiquidTypeDB.getRecordCount() > 0 && !gLiquidTypeDB.CheckIfIdExists(_liquid_id))
    _liquid_id = LIQUID_WATER;

  // Modern MH2O stores a LiquidObject id (>= 42) in the LVF field. Always resolve via
  // wowlib's bytes-per-vertex method (exact 1/5/8/9 only — never rest-of-file), even when
  // the stored value is 0-3, so a header/payload mismatch decodes what is actually there.
  {
    std::uint16_t const stored = info.liquid_vertex_format;
    std::size_t const n = static_cast<std::size_t>(info.width + 1) * static_cast<std::size_t>(info.height + 1);
    std::size_t const total_bytes = info.ofsHeightMap ? vertex_block_bytes : 0;
    _liquid_vertex_format = resolve_mh2o_vertex_format(stored, total_bytes, n);
    if (stored > 3)
      _liquid_object = stored;
  }

  int offset = 0;
  for (int z = 0; z < info.height; ++z)
  {
    for (int x = 0; x < info.width; ++x)
    {
      setSubchunk(x + info.xOffset, z + info.yOffset, (infomask >> offset) & 1);
      offset++;
    }
  }

  // default values
  create_vertices(_minimum);

  if (info.ofsHeightMap)
  {
    f.seek(base_pos + info.ofsHeightMap);

    auto const write_vertex = [&](int x, int z, auto&& fn) {
      if (x < 0 || z < 0 || x > 8 || z > 8)
        return;
      fn(_vertices[z * 9 + x]);
    };

    if (_liquid_vertex_format == LVF_HEIGHT_DEPTH || _liquid_vertex_format == LVF_HEIGHT_UV
        || _liquid_vertex_format == LVF_HEIGHT_DEPTH_UV)
    {
      for (int z = info.yOffset; z <= info.yOffset + info.height; ++z)
      {
        for (int x = info.xOffset; x <= info.xOffset + info.width; ++x)
        {
            float h;
            f.read(&h, sizeof(float));
            write_vertex(x, z, [&](liquid_vertex& v) {
              v.position.y = std::clamp(h, _minimum, _maximum);
            });
        }
      }
    }

    if (_liquid_vertex_format == LVF_HEIGHT_UV || _liquid_vertex_format == LVF_HEIGHT_DEPTH_UV)
    {
      for (int z = info.yOffset; z <= info.yOffset + info.height; ++z)
      {
        for (int x = info.xOffset; x <= info.xOffset + info.width; ++x)
        {
          mh2o_uv uv;
          f.read(&uv, sizeof(mh2o_uv));
          write_vertex(x, z, [&](liquid_vertex& v) {
            v.uv = mh2o_uv_to_shader(uv.x, uv.y, _liquid_vertex_format);
          });
        }
      }
    }

    if (_liquid_vertex_format == LVF_HEIGHT_DEPTH || _liquid_vertex_format == LVF_DEPTH
        || _liquid_vertex_format == LVF_HEIGHT_DEPTH_UV)
    {
      for (int z = info.yOffset; z <= info.yOffset + info.height; ++z)
      {
        for (int x = info.xOffset; x <= info.xOffset + info.width; ++x)
        {
          std::uint8_t depth;
          f.read(&depth, sizeof(std::uint8_t));
          write_vertex(x, z, [&](liquid_vertex& v) {
            v.depth = static_cast<float>(depth) / 255.f;
            v.foam = 1.f - v.depth;
          });
        }
      }
    }
  }

  int const resolved_lvf = _liquid_vertex_format;
  changeLiquidID(_liquid_id, false);
  _liquid_vertex_format = resolved_lvf;

  update_min_max();
}

liquid_layer::liquid_layer(liquid_layer&& other) noexcept
  : _liquid_id(other._liquid_id)
  , _liquid_type(other._liquid_type)
  , _liquid_vertex_format(other._liquid_vertex_format)
  , _liquid_object(other._liquid_object)
  , _mclq_liquid_type(other._mclq_liquid_type)
  , _minimum(other._minimum)
  , _maximum(other._maximum)
  // , _center(other._center)
  , _subchunks(other._subchunks)
  , _vertices(other._vertices)
  // , _indices_by_lod(other._indices_by_lod)
  , _fatigue_enabled(other._fatigue_enabled)
  , pos(other.pos)
  , _chunk(other._chunk)
{
}

liquid_layer::liquid_layer(liquid_layer const& other)
  : _liquid_id(other._liquid_id)
  , _liquid_type(other._liquid_type)
  , _liquid_vertex_format(other._liquid_vertex_format)
  , _liquid_object(other._liquid_object)
  , _mclq_liquid_type(other._mclq_liquid_type)
  , _minimum(other._minimum)
  , _maximum(other._maximum)
  , _subchunks(other._subchunks)
  , _vertices(other._vertices)
  // , _indices_by_lod(other._indices_by_lod)
  , _fatigue_enabled(other._fatigue_enabled)
  , pos(other.pos)
  , _chunk(other._chunk)
{
}

liquid_layer& liquid_layer::operator= (liquid_layer&& other) noexcept
{
  std::swap(_liquid_id, other._liquid_id);
  std::swap(_liquid_type, other._liquid_type);
  std::swap(_liquid_vertex_format, other._liquid_vertex_format);
  std::swap(_liquid_object, other._liquid_object);
  std::swap(_mclq_liquid_type, other._mclq_liquid_type);
  std::swap(_minimum, other._minimum);
  std::swap(_maximum, other._maximum);
  std::swap(_subchunks, other._subchunks);
  std::swap(_vertices, other._vertices);
  std::swap(_fatigue_enabled, other._fatigue_enabled);
  std::swap(pos, other.pos);
  // std::swap(_indices_by_lod, other._indices_by_lod);
  std::swap(_chunk, other._chunk);

  return *this;
}

liquid_layer& liquid_layer::operator=(liquid_layer const& other)
{
  _liquid_id = other._liquid_id;
  _liquid_type = other._liquid_type;
  _liquid_vertex_format = other._liquid_vertex_format;
  _liquid_object = other._liquid_object;
  _mclq_liquid_type = other._mclq_liquid_type;
  _minimum = other._minimum;
  _maximum = other._maximum;
  _subchunks = other._subchunks;
  _vertices = other._vertices;
  pos = other.pos;
  // _indices_by_lod = other._indices_by_lod;
  _fatigue_enabled = other._fatigue_enabled;
  _chunk = other._chunk;

  return *this;
}

void liquid_layer::create_vertices(float height)
{
    int index = 0;
    for (int z = 0; z < 9; ++z)
    {
        const float posZ = pos.z + UNITSIZE * z;
        for (int x = 0; x < 9; ++x, ++index)
        {
            _vertices[index] = liquid_vertex( glm::vec3(pos.x + UNITSIZE * x, height, posZ)
                , default_uv(x, z)
                , 1.f
            );
        }
    }
}

void liquid_layer::save(util::sExtendableArray& adt, int base_pos, int& info_pos, int& current_pos) const
{
  int min_x = 9, min_z = 9, max_x = 0, max_z = 0;
  bool filled = true;

  for (int z = 0; z < 8; ++z)
  {
    for (int x = 0; x < 8; ++x)
    {
      if (hasSubchunk(x, z))
      {
        min_x = std::min(x, min_x);
        min_z = std::min(z, min_z);
        max_x = std::max(x + 1, max_x);
        max_z = std::max(z + 1, max_z);
      }
      else
      {
        filled = false;
      }
    }
  }

  MH2O_Information info;
  std::uint64_t mask = 0;

  info.liquid_id = _liquid_id;
  // The client resolves the vertex layout from bytes-per-vertex when a vertex block is present,
  // so the LiquidObject id can be kept as long as we write an exact 1/5/8/9 block below.
  info.liquid_vertex_format = _liquid_object ? _liquid_object
                                             : static_cast<std::uint16_t>(_liquid_vertex_format);
  info.minHeight = _minimum;
  info.maxHeight = _maximum;
  info.xOffset = min_x;
  info.yOffset = min_z;
  info.width = max_x - min_x;
  info.height = max_z - min_z;

  if (filled)
  {
    info.ofsInfoMask = 0;
  }
  else
  {
    std::uint64_t value = 1;
    for (int z = info.yOffset; z < info.yOffset + info.height; ++z)
    {
      for (int x = info.xOffset; x < info.xOffset + info.width; ++x)
      {
        if (hasSubchunk(x, z))
        {
          mask |= value;
        }
        value <<= 1;
      }
    }

    if (mask > 0)
    {
      // wowlib: exists mask is (width*height+7)/8 bytes, LSB first.
      int const mask_bytes = (info.width * info.height + 7) / 8;
      info.ofsInfoMask = current_pos - base_pos;
      adt.Insert(current_pos, mask_bytes, reinterpret_cast<char*>(&mask));
      current_pos += mask_bytes;
    }
  }

  int vertices_count = (info.width + 1) * (info.height + 1);
  info.ofsHeightMap = current_pos - base_pos;

  bool const has_height = _liquid_vertex_format == LVF_HEIGHT_DEPTH
                       || _liquid_vertex_format == LVF_HEIGHT_UV
                       || _liquid_vertex_format == LVF_HEIGHT_DEPTH_UV;
  bool const has_uv = _liquid_vertex_format == LVF_HEIGHT_UV
                   || _liquid_vertex_format == LVF_HEIGHT_DEPTH_UV;
  bool const has_depth = _liquid_vertex_format == LVF_HEIGHT_DEPTH
                      || _liquid_vertex_format == LVF_HEIGHT_DEPTH_UV
                      || (_liquid_vertex_format == LVF_DEPTH && !_fatigue_enabled);

  if (has_height)
  {
    adt.Extend(vertices_count * sizeof(float));

    for (int z = info.yOffset; z <= info.yOffset + info.height; ++z)
    {
      for (int x = info.xOffset; x <= info.xOffset + info.width; ++x)
      {
        memcpy(adt.GetPointer<char>(current_pos).get(), &_vertices[z * 9 + x].position.y, sizeof(float));
        current_pos += sizeof(float);
      }
    }
  }
  // no heightmap/depth data for fatigue chunks
  else if (_fatigue_enabled)
  {
      info.ofsHeightMap = 0;
  }

  if (has_uv)
  {
    adt.Extend(vertices_count * sizeof(mh2o_uv));

    for (int z = info.yOffset; z <= info.yOffset + info.height; ++z)
    {
      for (int x = info.xOffset; x <= info.xOffset + info.width; ++x)
      {
        mh2o_uv uv = shader_uv_to_mh2o(_vertices[z * 9 + x].uv, _liquid_vertex_format);

        memcpy(adt.GetPointer<char>(current_pos).get(), &uv, sizeof(mh2o_uv));
        current_pos += sizeof(mh2o_uv);
      }
    }
  }

  if (has_depth)
  {
    adt.Extend(vertices_count * sizeof(std::uint8_t));

    for (int z = info.yOffset; z <= info.yOffset + info.height; ++z)
    {
      for (int x = info.xOffset; x <= info.xOffset + info.width; ++x)
      {
          std::uint8_t depth = static_cast<std::uint8_t>(std::min(_vertices[z * 9 + x].depth * 255.0f, 255.f));
        memcpy(adt.GetPointer<char>(current_pos).get(), &depth, sizeof(std::uint8_t));
        current_pos += sizeof(std::uint8_t);
      }
    }
  }

  memcpy(adt.GetPointer<char>(info_pos).get(), &info, sizeof(MH2O_Information));
  info_pos += sizeof(MH2O_Information);
}

void liquid_layer::changeLiquidID(int id, bool update_vertex_format)
{
  // A LiquidObject belongs to the original liquid type; drop it when the user picks another one.
  if (id != _liquid_id)
    _liquid_object = 0;
  _liquid_id = id;

  int type = LiquidTypeDB::getLiquidType(_liquid_id);
  if (gLiquidTypeDB.getRecordCount() > 0 && !gLiquidTypeDB.CheckIfIdExists(_liquid_id))
  {
    LogError << "Liquid type id " << _liquid_id << " not found in LiquidType dbc" << std::endl;
    type = liquid_basic_types_water;
  }

  _liquid_type = type;

  switch (_liquid_type)
  {
  case liquid_basic_types_magma:
    _mclq_liquid_type = mclq_liquid_magma;
    if (update_vertex_format)
      _liquid_vertex_format = LVF_HEIGHT_UV;
    break;
  case liquid_basic_types_slime:
    _mclq_liquid_type = mclq_liquid_slime;
    if (update_vertex_format)
      _liquid_vertex_format = LVF_HEIGHT_UV;
    break;
  case liquid_basic_types_ocean:
    _mclq_liquid_type = mclq_liquid_ocean;
    if (update_vertex_format)
    {
      // wowlib: depth_only (LVF 2) is a flat surface at min_height (no heightmap).
      _liquid_vertex_format = misc::float_equals(_minimum, _maximum)
                            ? LVF_DEPTH
                            : LVF_HEIGHT_DEPTH;
    }
    break;
  default:
    _mclq_liquid_type = mclq_liquid_river;
    if (update_vertex_format)
      _liquid_vertex_format = misc::float_equals(_minimum, _maximum)
                            ? LVF_DEPTH
                            : LVF_HEIGHT_DEPTH;
    break;
  }
}

void liquid_layer::crop(MapChunk* chunk)
{
  if (_maximum < chunk->getMinHeight())
  {
    _subchunks = 0;
  }
  else
  {
    for (int z = 0; z < 8; ++z)
    {
      for (int x = 0; x < 8; ++x)
      {
        if (hasSubchunk(x, z))
        {
          int water_index = 9 * z + x, terrain_index = 17 * z + x;

          if ( _vertices[water_index +  0].position.y < chunk->mVertices[terrain_index +  0].y
            && _vertices[water_index +  1].position.y < chunk->mVertices[terrain_index +  1].y
            && _vertices[water_index +  9].position.y < chunk->mVertices[terrain_index + 17].y
            && _vertices[water_index + 10].position.y < chunk->mVertices[terrain_index + 18].y
            )
          {
            setSubchunk(x, z, false);
          }
        }
      }
    }
  }

  update_min_max();
}

void liquid_layer::update_opacity(MapChunk* chunk, float factor)
{
  for (int z = 0; z < 9; ++z)
  {
    for (int x = 0; x < 9; ++x)
    {
      update_vertex_opacity(x, z, chunk, factor);
    }
  }
}

void liquid_layer::update_underground_vertices_depth(MapChunk* chunk)
{
  // set depth = 0 to liquid verts under ground. This is for LODs.
  {
    for (int z = 0; z < 9; ++z)
    {
      for (int x = 0; x < 9; ++x)
      {
        float diff = _vertices[z * 9 + x].position.y - chunk->mVertices[z * 17 + x].y;

        if (diff < 0.f)
        {
          _vertices[z * 9 + x].depth = 0.f;
          _vertices[z * 9 + x].foam = 1.f;
        }
        else
        {
          if (x < 8 && z < 8 && !hasSubchunk(x, z))
          {
            _vertices[z * 9 + x].depth = 0.f;
            _vertices[z * 9 + x].foam = 1.f;
            _vertices[z * 9 + x + 1].depth = 0.f;
            _vertices[z * 9 + x + 1].foam = 1.f;
            _vertices[(z + 1) * 9 + x].depth = 0.f;
            _vertices[(z + 1) * 9 + x].foam = 1.f;
            _vertices[(z + 1) * 9 + (x + 1)].depth = 0.f;
            _vertices[(z + 1) * 9 + (x + 1)].foam = 1.f;
          }
        }
      }
    }
  }
}

std::array<liquid_layer::liquid_vertex, 9 * 9>& liquid_layer::getVertices()
{
  return _vertices;
}

float liquid_layer::min() const
{
  return _minimum;
}

float liquid_layer::max() const
{
  return _maximum;
}

int liquid_layer::liquidID() const
{
  return _liquid_id;
}

int liquid_layer::mclq_liquid_type() const
{
  return _mclq_liquid_type;
}

bool liquid_layer::hasSubchunk(int x, int z, int size) const
{
  for (int pz = z; pz < z + size; ++pz)
  {
    for (int px = x; px < x + size; ++px)
    {
      if ((_subchunks >> (pz * 8 + px)) & 1)
      {
        return true;
      }
    }
  }
  return false;
}

void liquid_layer::setSubchunk(int x, int z, bool water)
{
  misc::set_bit(_subchunks, x, z, water);
}

std::uint64_t liquid_layer::getSubchunks()
{
  return _subchunks;
}

bool liquid_layer::empty() const
{
  return !_subchunks;
}

bool liquid_layer::full() const
{
  return _subchunks == std::uint64_t(-1);
}

void liquid_layer::clear()
{
  _subchunks = std::uint64_t(0);
}

void liquid_layer::paintLiquid( glm::vec3 const& cursor_pos
                              , float radius
                              , bool add
                              , math::radians const& angle
                              , math::radians const& orientation
                              , bool lock
                              , glm::vec3 const& origin
                              , bool override_height
                              , MapChunk* chunk
                              , float opacity_factor
                              )
{
  glm::vec3 ref ( lock
                      ? origin
                      : glm::vec3 (cursor_pos.x, cursor_pos.y + 1.0f, cursor_pos.z)
                      );
  bool const flat_plane = misc::float_equals(angle._, 0.f);
  bool painted_any = false;

  auto vertex_height = [&](glm::vec3 const& at) {
    return flat_plane ? ref.y : misc::angledHeight(ref, at, angle, orientation);
  };

  int id = 0;

  for (int z = 0; z < 8; ++z)
  {
    for (int x = 0; x < 8; ++x)
    {
      if (misc::getShortestDist(cursor_pos, _vertices[id].position, UNITSIZE) <= radius)
      {
        painted_any = true;
        if (add)
        {
          for (int index : {id, id + 1, id + 9, id + 10})
          {
            bool no_subchunk = !hasSubchunk(x, z);
            bool in_range = misc::dist(cursor_pos, _vertices[index].position) <= radius;

            if (no_subchunk || (in_range && override_height))
            {
              _vertices[index].position.y = vertex_height(_vertices[index].position);
            }
            if (no_subchunk || in_range)
            {
              update_vertex_opacity(index % 9, index / 9, chunk, opacity_factor);
            }
          }
        }
        setSubchunk(x, z, add);
      }

      id++;
    }
    // to go to the next row of subchunks
    id++;
  }

  if (add && flat_plane && painted_any)
  {
    auto vertex_used = [&](int vx, int vz) {
      for (int dz = -1; dz <= 0; ++dz)
      {
        for (int dx = -1; dx <= 0; ++dx)
        {
          int const sx = vx + dx;
          int const sz = vz + dz;
          if (sx >= 0 && sx < 8 && sz >= 0 && sz < 8 && hasSubchunk(sx, sz))
            return true;
        }
      }
      return false;
    };

    for (int z = 0; z < 9; ++z)
    {
      for (int x = 0; x < 9; ++x)
      {
        if (override_height || !vertex_used(x, z))
          _vertices[z * 9 + x].position.y = ref.y;
      }
    }
  }

  update_min_max();
}

void liquid_layer::update_min_max()
{
  _minimum = std::numeric_limits<float>::max();
  _maximum = std::numeric_limits<float>::lowest();
  int x = 0, z = 0;

  for (liquid_vertex& v : _vertices)
  {
    if (hasSubchunk(std::min(x, 7), std::min(z, 7)))
    {
      _maximum = std::max(_maximum, v.position.y);
      _minimum = std::min(_minimum, v.position.y);
    }

    if (++x == 9)
    {
      z++;
      x = 0;
    }
  }

  // wowlib: depth_only (LVF 2) has no heightmap; the surface is min_height.
  // Use it whenever every vertex shares one Z. Magma/slime keep their UV layout.
  if (_liquid_vertex_format != LVF_HEIGHT_UV && _liquid_vertex_format != LVF_HEIGHT_DEPTH_UV)
  {
    if (misc::float_equals(_minimum, _maximum))
      _liquid_vertex_format = LVF_DEPTH;
    else if (_liquid_vertex_format == LVF_DEPTH)
      _liquid_vertex_format = LVF_HEIGHT_DEPTH;
  }

  _fatigue_enabled = check_fatigue();
  // recalc all atributes instead?
  // _chunk->update_layers();
}

void liquid_layer::copy_subchunk_height(int x, int z, liquid_layer const& from)
{
  int id = 9 * z + x;

  for (int index : {id, id + 1, id + 9, id + 10})
  {
    _vertices[index].position.y = from._vertices[index].position.y;
  }

  setSubchunk(x, z, true);
}

ChunkWater* liquid_layer::getChunk()
{
  return _chunk;
}

bool liquid_layer::has_fatigue() const
{
  return _fatigue_enabled;
}

void liquid_layer::update_vertex_opacity(int x, int z, MapChunk* chunk, float factor)
{
  const int  index = z * 9 + x;
  float diff = _vertices[index].position.y - chunk->mVertices[z * 17 + x].y;
  _vertices[z * 9 + x].depth = diff < 0.0f ? 0.0f : (std::min(1.0f, std::max(0.0f, (diff + 1.0f) * factor)));
  _vertices[z * 9 + x].foam = 1.f - _vertices[z * 9 + x].depth;
}

int liquid_layer::get_lod_level(glm::vec3 const& camera_pos) const
{
  glm::vec3 const& center_vertex (_vertices[5 * 9 + 4].position);
  // this doesn't look like it's using the right length function...
  // auto const dist ((center_vertex - camera_pos).length());
  float const dist = misc::dist(center_vertex, camera_pos);

  return dist < 1000.f ? 0
       : dist < 2000.f ? 1
       : dist < 4000.f ? 2
       : 3;
}
// if ocean and all subchunks are at max depth
bool liquid_layer::check_fatigue() const
{
    // only oceans have fatigue
    if (_liquid_type != liquid_basic_types_ocean)
    {
        return false;
    }

    for (int z = 0; z < 8; ++z)
    {
        for (int x = 0; x < 8; ++x)
        {
            if (!(hasSubchunk(x, z) && subchunk_at_max_depth(x, z)))
            {
                return false;
            }
        }
    }

    return true;
}

mclq liquid_layer::to_mclq(MH2O_Attributes& attributes) const
{
  mclq mclq_data;

  mclq_data.min_height = _minimum;
  mclq_data.max_height = _maximum;

  for (int i = 0; i < 8 * 8; ++i)
  {
    if (hasSubchunk(i % 8, i / 8))
    {
      mclq_data.tiles[i].liquid_type = _mclq_liquid_type & 0x7;
      mclq_data.tiles[i].dont_render = 0;
      mclq_data.tiles[i].fishable = (attributes.fishable >> i) & 1;
      mclq_data.tiles[i].fatigue = (attributes.fatigue >> i) & 1;
    }
    else
    {
      mclq_data.tiles[i].liquid_type = 7;
      mclq_data.tiles[i].dont_render = 1;
      mclq_data.tiles[i].fishable = 0;
      mclq_data.tiles[i].fatigue = 0;
    }
  }

  for (int i = 0; i < 9 * 9; ++i)
  {
    mclq_data.vertices[i].height = _vertices[i].position.y;

    // magma and slime — wowdev MAGMA_SCALE_ADT (u16 * 3/256)
    if (_liquid_type == 2 || _liquid_type == 3)
    {
      mclq_data.vertices[i].magma.x = static_cast<std::uint16_t>(
        std::min(_vertices[i].uv.x / kMh2oMagmaUvScale, 65535.f));
      mclq_data.vertices[i].magma.y = static_cast<std::uint16_t>(
        std::min(_vertices[i].uv.y / kMh2oMagmaUvScale, 65535.f));
    }
    else
    {
      mclq_data.vertices[i].water.depth = static_cast<std::uint8_t>(std::clamp(_vertices[i].depth * 255.f, 0.f, 255.f));
      if (_liquid_type == liquid_basic_types_ocean)
        mclq_data.vertices[i].water.flow_0_pct = static_cast<std::uint8_t>(std::clamp(_vertices[i].foam * 255.f, 0.f, 255.f));
    }
  }

  return mclq_data;
}

int liquid_layer::mclq_flag_ordering() const
{
  switch (_mclq_liquid_type)
  {
  case 6: return 2;  // lava
  case 3: return 3;  // slime
  case 1: return 1;  // ocean
  default: return 0; // river

  }
}

void liquid_layer::update_attributes(MH2O_Attributes& attributes)
{
    if (check_fatigue())
    {
        attributes.fishable = 0xFFFFFFFFFFFFFFFF;
        attributes.fatigue = 0xFFFFFFFFFFFFFFFF;

        _fatigue_enabled = true;
    }
    else
    {
        _fatigue_enabled = false;
        for (int z = 0; z < 8; ++z)
        {
            for (int x = 0; x < 8; ++x)
            {
                if (hasSubchunk(x, z))
                {
                    // todo : find out when fishable isn't set. maybe lava/slime or very shallow water ?
                    // Most likely when subchunk is entirely above terrain.
                    misc::set_bit(attributes.fishable, x, z, true);

                    // only oceans have fatigue
                    // warning: not used by TrinityCore
                    if (_liquid_type == liquid_basic_types_ocean && subchunk_at_max_depth(x, z))
                    {
                        misc::set_bit(attributes.fatigue, x, z, true);
                    }
                }
            }
        }
    }
}

bool liquid_layer::subchunk_at_max_depth(int x, int z) const
{
    for (int id_z = z; id_z <= z + 1; ++id_z)
    {
        for (int id_x = x; id_x <= x + 1; ++id_x)
        {
            if (_vertices[id_x + 9 * id_z].depth < 1.f)
            {
                return false;
            }
        }
    }

    return true;
}

liquid_layer::liquid_vertex::liquid_vertex(glm::vec3 const& pos, glm::vec2 const& uv, float depth)
  : position(pos), uv(uv), depth(depth), foam(1.f - depth)
{
}
