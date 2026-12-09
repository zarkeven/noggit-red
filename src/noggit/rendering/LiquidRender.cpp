// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "LiquidRender.hpp"
#include <noggit/ChunkWater.hpp>
#include <noggit/MapTile.h>
#include <noggit/liquid_layer.hpp>
#include <noggit/rendering/LiquidTextureManager.hpp>

#include <opengl/context.inl>
#include <opengl/shader.hpp>

#include <algorithm>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

using namespace Noggit::Rendering;

namespace
{
  int use_albedo_tint_for_batch(unsigned material_id, int sound_bank, unsigned slot0_frames)
  {
    // CMaterialWater (1/3/5): Light.dbc is the body. Never treat lake_a as albedo.
    if (material_id == 1 || material_id == 3 || material_id == 5)
      return 0;
    if (material_id == 12 || material_id == 13)
      return 1;
    if (material_id == 14 || material_id == 18)
      return 0;
    if (sound_bank == 2 || sound_bank == 3)
      return 0;
    return slot0_frames <= 1u ? 1 : 0;
  }

  glm::vec3 rgb_from_packed(unsigned packed)
  {
    return glm::vec3(
      float((packed >> 16) & 0xFFu) / 255.f
      , float((packed >> 8) & 0xFFu) / 255.f
      , float(packed & 0xFFu) / 255.f);
  }

  void ensure_batch_gl(LiquidLayerDrawCallData& batch)
  {
    if (batch.vertex_data_tex && batch.chunk_data_buf)
      return;

    gl.genTextures(1, &batch.vertex_data_tex);
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, batch.vertex_data_tex);
    gl.texImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA32F, 9, 9, 256, 0, GL_RGBA, GL_FLOAT, nullptr);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);

    gl.genBuffers(1, &batch.chunk_data_buf);
    gl.bindBuffer(GL_UNIFORM_BUFFER, batch.chunk_data_buf);
    gl.bufferData(GL_UNIFORM_BUFFER, sizeof(OpenGL::LiquidChunkInstanceDataUniformBlock) * 256, NULL, GL_DYNAMIC_DRAW);
  }

  void destroy_batch_gl(LiquidLayerDrawCallData& batch)
  {
    if (batch.chunk_data_buf)
      gl.deleteBuffers(1, &batch.chunk_data_buf);
    if (batch.vertex_data_tex)
      gl.deleteTextures(1, &batch.vertex_data_tex);
    batch.chunk_data_buf = 0;
    batch.vertex_data_tex = 0;
  }
}

LiquidRender::LiquidRender(MapTile* map_tile)
: _map_tile(map_tile)
, _need_buffer_update(true)
{
}

void LiquidRender::draw(math::frustum const& frustum
    , const glm::vec3& camera
    , bool camera_moved
    , OpenGL::Scoped::use_program& water_shader
    , int animtime
    , int layer
    , display_mode display
    , LiquidTextureManager* tex_manager
)
{
  if (!_map_tile->Water.hasData() && !_map_tile->Water.needsUpdate())
  {
    return;
  }

  constexpr int N_SLOTS = LiquidTextureManager::k_slot_count;

  updateLayerData(tex_manager);

  if (_map_tile->Water._extents_changed)
  {
    _map_tile->Water.recalcExtents();
  }

  GLuint const dummy = tex_manager ? tex_manager->dummySlot() : 0;

  for (auto& render_layer : _render_layers)
  {
    if (!render_layer.vertex_data_tex || !render_layer.chunk_data_buf || render_layer.n_used_chunks == 0)
    {
      continue;
    }

    gl.bindBufferRange(GL_UNIFORM_BUFFER, OpenGL::ubo_targets::CHUNK_LIQUID_INSTANCE_INDEX, render_layer.chunk_data_buf, 0, sizeof(OpenGL::LiquidChunkInstanceDataUniformBlock) * 256);

    gl.activeTexture(GL_TEXTURE0);
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, render_layer.vertex_data_tex);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl.texParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    int slot_mask = 0;
    std::vector<int> slot_frames(N_SLOTS, 1);
    for (int i = 0; i < N_SLOTS; ++i)
    {
      GLuint tex = render_layer.texture_samplers[static_cast<std::size_t>(i)] > 0
        ? static_cast<GLuint>(render_layer.texture_samplers[static_cast<std::size_t>(i)])
        : dummy;
      if (render_layer.texture_samplers[static_cast<std::size_t>(i)] > 0)
      {
        slot_mask |= (1 << i);
        slot_frames[static_cast<std::size_t>(i)] = std::max(1u, render_layer.slot_frames[static_cast<std::size_t>(i)]);
      }
      gl.activeTexture(static_cast<GLenum>(GL_TEXTURE0 + 2 + i));
      gl.bindTexture(GL_TEXTURE_2D_ARRAY, tex);
    }

    water_shader.uniform("material_id", static_cast<GLint>(render_layer.material_id));
    water_shader.uniform("slot_mask", slot_mask);
    water_shader.uniform("slot_n_frames", slot_frames);
    int const albedo_tint = (render_layer.color0 != 0u)
      ? use_albedo_tint_for_batch(render_layer.material_id, render_layer.sound_bank
          , render_layer.slot_frames[0])
      : 0;
    water_shader.uniform("use_albedo_tint", albedo_tint);
    water_shader.uniform("liquid_tint", rgb_from_packed(render_layer.color0));
    water_shader.uniform("anim2", render_layer.anim2);
    water_shader.uniform("param345", render_layer.param345);

    gl.drawArraysInstanced(GL_TRIANGLES, 0, kLiquidMeshVertexCount, render_layer.n_used_chunks);
  }
}

void LiquidRender::updateLayerData(LiquidTextureManager* tex_manager)
{
  if (!_need_buffer_update)
  {
    return;
  }

  _map_tile->Water._has_data = false;

  std::size_t max_layers = 0;
  for (std::size_t z = 0; z < 16; ++z)
  {
    for (std::size_t x = 0; x < 16; ++x)
    {
      ChunkWater* chunk = _map_tile->Water.chunks[z][x].get();
      max_layers = std::max(max_layers, chunk->getLayers()->size());
      for (std::size_t i = 0; i < chunk->getLayers()->size(); ++i)
      {
        if (chunk->hasData(i))
          _map_tile->Water._has_data = true;
      }
    }
  }

  auto fill_batch = [&](LiquidLayerDrawCallData& batch
    , unsigned liquid_id
    , std::vector<std::pair<std::size_t, std::size_t>> const& coords
    , std::size_t layer_idx)
  {
    LiquidTextureManager::LiquidTextureProfile const* const tex_profile_ptr
      = tex_manager->findProfile(liquid_id);
    batch.n_used_chunks = 0;
    if (!tex_profile_ptr)
      return;

    LiquidTextureManager::LiquidTextureProfile const& tex_profile = *tex_profile_ptr;
    ensure_batch_gl(batch);

    batch.material_id = tex_profile.material_id;
    batch.color0 = tex_profile.color0;
    batch.sound_bank = tex_profile.type;
    batch.anim2 = tex_profile.anim2;
    batch.param345 = tex_profile.param345;
    batch.slot_frames = tex_profile.slot_frames;
    for (int i = 0; i < LiquidTextureManager::k_slot_count; ++i)
    {
      batch.texture_samplers[static_cast<std::size_t>(i)]
        = static_cast<int>(tex_profile.slot[static_cast<std::size_t>(i)]);
    }

    std::size_t n_chunks = 0;
    for (auto const& zx : coords)
    {
      if (n_chunks >= batch.chunk_data.size())
        break;

      ChunkWater* chunk = _map_tile->Water.chunks[zx.first][zx.second].get();
      if (layer_idx >= chunk->getLayers()->size())
        continue;

      liquid_layer& layer = (*chunk->getLayers())[layer_idx];
      OpenGL::LiquidChunkInstanceDataUniformBlock& params_data = batch.chunk_data[n_chunks];

      params_data.xbase = layer.getChunk()->xbase;
      params_data.zbase = layer.getChunk()->zbase;
      params_data.texture_array = 0;
      params_data.type = static_cast<unsigned>(tex_profile.type);
      params_data.n_texture_frames = std::max(1u, tex_profile.slot_frames[0]);
      params_data.overlay_array = 0;
      params_data.overlay_frames = 0;
      params_data.color0 = tex_profile.color0;
      params_data.anim_u = tex_profile.anim.x;
      params_data.anim_v = tex_profile.anim.y;

      int const lvf = layer.liquidVertexFormat();
      bool const file_uv = lvf == LVF_HEIGHT_UV || lvf == LVF_HEIGHT_DEPTH_UV;
      params_data.vertex_flags = file_uv ? 1u : 0u;

      std::uint64_t subchunks = layer.getSubchunks();
      params_data.subchunks_1 = subchunks & 0xFF'FF'FF'FF;
      params_data.subchunks_2 = subchunks >> 32;

      auto& vertices = layer.getVertices();
      for (int z_v = 0; z_v < 9; ++z_v)
      {
        for (int x_v = 0; x_v < 9; ++x_v)
        {
          const unsigned v_index = z_v * 9 + x_v;
          glm::vec2 const& tex_coord = vertices[v_index].uv;
          // .g = wowlib depthmap byte / 255. .ba = UVMapEntry (/8) when file_uv,
          // else .a = vertex foam (MCLQ ocean flow0, or 1 - depth).
          batch.vertex_data[n_chunks][v_index] = glm::vec4(
            vertices[v_index].position.y,
            vertices[v_index].depth,
            tex_coord.x,
            file_uv ? tex_coord.y : vertices[v_index].foam
          );
        }
      }

      ++n_chunks;
    }

    batch.n_used_chunks = static_cast<unsigned>(n_chunks);
    if (!n_chunks)
      return;

    gl.bindTexture(GL_TEXTURE_2D_ARRAY, batch.vertex_data_tex);
    gl.bindBuffer(GL_UNIFORM_BUFFER, batch.chunk_data_buf);
    gl.bufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(OpenGL::LiquidChunkInstanceDataUniformBlock) * n_chunks, batch.chunk_data.data());
    gl.texSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, 0, 9, 9, static_cast<GLsizei>(n_chunks), GL_RGBA, GL_FLOAT, batch.vertex_data.data());
  };

  std::size_t batch_i = 0;
  for (std::size_t layer_idx = 0; layer_idx < max_layers; ++layer_idx)
  {
    std::map<unsigned, std::vector<std::pair<std::size_t, std::size_t>>> groups;
    for (std::size_t z = 0; z < 16; ++z)
    {
      for (std::size_t x = 0; x < 16; ++x)
      {
        ChunkWater* chunk = _map_tile->Water.chunks[z][x].get();
        if (layer_idx >= chunk->getLayers()->size())
          continue;
        liquid_layer& layer = (*chunk->getLayers())[layer_idx];
        groups[static_cast<unsigned>(layer.liquidID())].push_back({z, x});
      }
    }

    for (auto const& group : groups)
    {
      if (batch_i >= _render_layers.size())
        _render_layers.emplace_back();
      fill_batch(_render_layers[batch_i], group.first, group.second, layer_idx);
      if (_render_layers[batch_i].n_used_chunks > 0)
        ++batch_i;
    }
  }

  while (_render_layers.size() > batch_i)
  {
    destroy_batch_gl(_render_layers.back());
    _render_layers.pop_back();
  }

  _need_buffer_update = false;
}

void LiquidRender::unload()
{
  _need_buffer_update = true;

  for (auto& render_layer : _render_layers)
  {
    destroy_batch_gl(render_layer);
  }

  _render_layers.clear();
}

void LiquidRender::upload()
{
}
