// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "WMOGroupRender.hpp"
#include <noggit/WMO.h>
#include <noggit/wmo_liquid.hpp>
#include <noggit/Log.h> // LogDebug
#include <noggit/TextureManager.h>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/application/Configuration/NoggitApplicationConfiguration.hpp>
#include <noggit/scoped_blp_texture_reference.hpp>

#include <ClientData.hpp>

#include <algorithm>
#include <cstring>
#include <string>

#include <math/frustum.hpp>

#include <opengl/shader.hpp>

#include <QSettings>

using namespace Noggit::Rendering;

namespace
{
  // wowlib SMOBatch (Legion+): flags bit 0x2 selects material_id_large (bytes 10-11 of
  // the old culling-box prelude), otherwise material_id (uint8 texture field).
  // This is a format layout rule for post-WotLK clients — not the UI "modern_features" toggle.
  bool wmo_uses_large_material_id()
  {
    auto* app = Noggit::Application::NoggitApplication::instance();
    if (!app || !app->hasClientData())
      return false;
    return app->clientData()->version() != BlizzardArchive::ClientVersion::WOTLK;
  }

  std::uint16_t resolve_wmo_batch_material(wmo_batch const& batch
                                          , bool use_large_material
                                          , std::size_t material_count)
  {
    std::uint16_t material_id = batch.texture;
    if (use_large_material && (batch.flags & 0x2))
    {
      std::uint16_t large = 0;
      std::memcpy(&large, &batch.unused[5], sizeof(large));
      material_id = large;
    }

    if (material_count == 0)
    {
      return 0;
    }

    if (material_id >= material_count)
    {
      LogError << "WMO batch material id " << material_id
               << " out of range (materials=" << material_count << ")" << std::endl;
      return 0;
    }

    return material_id;
  }

  scoped_blp_texture_reference* safe_wmo_texture(
    std::vector<scoped_blp_texture_reference>& textures, std::uint32_t index)
  {
    if (index >= textures.size())
    {
      LogError << "WMO texture index " << index << " out of range (textures="
               << textures.size() << ")" << std::endl;
      return textures.empty() ? nullptr : &textures.front();
    }
    return &textures[index];
  }
}

WMOGroupRender::WMOGroupRender(WMOGroup* wmo_group)
: _wmo_group(wmo_group)
{

}

void WMOGroupRender::upload()
{
  // Vector copies of WMOGroup construct a fresh renderer and drop this mapping.
  if (_render_batches.size() != _wmo_group->_batches.size()
      || _render_batch_mapping.size() != _wmo_group->_vertices.size())
  {
    initRenderBatches();
  }

  // render batches

  bool texture_not_uploaded = false;
  bool const use_large_material = wmo_uses_large_material_id();
  std::size_t const material_count = _wmo_group->wmo->materials.size();
  auto& textures = _wmo_group->wmo->textures;

  std::size_t batch_counter = 0;
  for (auto& batch : _wmo_group->_batches)
  {
    std::uint16_t const material_to_use =
      resolve_wmo_batch_material(batch, use_large_material, material_count);

    WMOMaterial const& mat(_wmo_group->wmo->materials.at(material_to_use));

    auto* tex1_ptr = safe_wmo_texture(textures, mat.texture1);
    if (!tex1_ptr)
    {
      texture_not_uploaded = true;
      batch_counter++;
      continue;
    }
    auto& tex1 = *tex1_ptr;

    tex1->wait_until_loaded();
    tex1->upload();

    std::uint32_t tex_array0 = tex1->texture_array();
    std::uint32_t array_index0 = tex1->array_index();

    std::uint32_t tex_array1 = 0;
    std::uint32_t array_index1 = 0;

    bool use_tex2 = wmo_material_uses_second_texture(mat.shader);

    if (use_tex2)
    {
      if (auto* tex2_ptr = safe_wmo_texture(textures, mat.texture2))
      {
        auto& tex2 = *tex2_ptr;
        tex2->wait_until_loaded();
        tex2->upload();

        tex_array1 = tex2->texture_array();
        array_index1 = tex2->array_index();
      }
    }

    if (batch_counter >= _render_batches.size())
    {
      break;
    }

    _render_batches[batch_counter].tex_array0 = tex_array0;
    _render_batches[batch_counter].tex_array1 = tex_array1;
    _render_batches[batch_counter].tex0 = array_index0;
    _render_batches[batch_counter].tex1 = array_index1;

    batch_counter++;
  }

  if (texture_not_uploaded)
  {
    return;
  }

  _draw_calls.clear();
  WMOCombinedDrawCall* draw_call = nullptr;
  std::vector<WMORenderBatch*> _used_batches;

  batch_counter = 0;
  for (auto& batch : _wmo_group->_batches)
  {
    if (batch_counter >= _render_batches.size())
    {
      break;
    }

    std::uint16_t const material_to_use =
      resolve_wmo_batch_material(batch, use_large_material, material_count);

    WMOMaterial& mat(_wmo_group->wmo->materials.at(material_to_use));

    bool backface_cull = !mat.flags.unculled;
    bool use_tex2 = wmo_material_uses_second_texture(mat.shader);

    bool create_draw_call = false;
    if (draw_call && draw_call->backface_cull == backface_cull && batch.index_start == draw_call->index_start + draw_call->index_count)
    {
      // identify if we can fit this batch into current draw_call
      unsigned n_required_slots = use_tex2 ? 2 : 1;
      unsigned n_avaliable_slots = static_cast<unsigned>(draw_call->samplers.size()) - draw_call->n_used_samplers;
      unsigned n_slots_to_be_occupied = 0;

      std::vector<int>::iterator it2;
      auto it = std::find(draw_call->samplers.begin(), draw_call->samplers.end(), _render_batches[batch_counter].tex_array0);

      if (it == draw_call->samplers.end())
      {
        if (n_avaliable_slots)
          n_slots_to_be_occupied++;
        else
          create_draw_call = true;
      }


      if (!create_draw_call && use_tex2)
      {
        it2 = std::find(draw_call->samplers.begin(), draw_call->samplers.end(), _render_batches[batch_counter].tex_array1);

        if (it2 == draw_call->samplers.end())
        {
          if (n_slots_to_be_occupied < n_avaliable_slots)
            n_slots_to_be_occupied++;
          else
            create_draw_call = true;
        }

      }

      if (!create_draw_call)
      {
        if (it != draw_call->samplers.end())
        {
          _render_batches[batch_counter].tex_array0 = it - draw_call->samplers.begin();
        }
        else
        {
          draw_call->samplers[draw_call->n_used_samplers] = _render_batches[batch_counter].tex_array0;
          _render_batches[batch_counter].tex_array0 = draw_call->n_used_samplers;
          draw_call->n_used_samplers++;
        }

        if (use_tex2)
        {
          if (it2 != draw_call->samplers.end())
          {
            _render_batches[batch_counter].tex_array1 = it2 - draw_call->samplers.begin();
          }
          else
          {
            draw_call->samplers[draw_call->n_used_samplers] = _render_batches[batch_counter].tex_array1;
            _render_batches[batch_counter].tex_array1 = draw_call->n_used_samplers;
            draw_call->n_used_samplers++;
          }
        }
      }

    }
    else
    {
      create_draw_call = true;
    }

    if (create_draw_call)
    {
      // create new combined draw call
      draw_call = &_draw_calls.emplace_back();
      draw_call->samplers = std::vector<int>{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
      draw_call->index_start = batch.index_start;
      draw_call->index_count = 0;
      draw_call->n_used_samplers = use_tex2 ? 2 : 1;
      draw_call->backface_cull = backface_cull;

      draw_call->samplers[0] = _render_batches[batch_counter].tex_array0;
      _render_batches[batch_counter].tex_array0 = 0;

      if (use_tex2)
          [[unlikely]]
      {
        draw_call->samplers[1] = _render_batches[batch_counter].tex_array1;
        _render_batches[batch_counter].tex_array1 = 1;
      }

    }

    draw_call->index_count += batch.index_count;

    batch_counter++;
  }

  // opengl resources
  _vertex_array.upload();
  _buffers.upload();
  gl.genTextures(1, &_render_batch_tex);

  gl.bufferData<GL_ARRAY_BUFFER> ( _vertices_buffer
      , _wmo_group->_vertices.size() * sizeof (*_wmo_group->_vertices.data())
      , _wmo_group->_vertices.data()
      , GL_STATIC_DRAW
  );

  gl.bufferData<GL_ARRAY_BUFFER> ( _normals_buffer
      , _wmo_group->_normals.size() * sizeof (*_wmo_group->_normals.data())
      , _wmo_group->_normals.data()
      , GL_STATIC_DRAW
  );

  gl.bufferData<GL_ARRAY_BUFFER> ( _texcoords_buffer
      , _wmo_group->_texcoords.size() * sizeof (*_wmo_group->_texcoords.data())
      , _wmo_group->_texcoords.data()
      , GL_STATIC_DRAW
  );

  gl.bufferData<GL_ARRAY_BUFFER> ( _render_batch_mapping_buffer
      , _render_batch_mapping.size() * sizeof(unsigned)
      , _render_batch_mapping.data()
      , GL_STATIC_DRAW
  );

  gl.bindBuffer(GL_TEXTURE_BUFFER, _render_batch_tex_buffer);
  gl.bufferData(GL_TEXTURE_BUFFER, _render_batches.size() * sizeof(WMORenderBatch),_render_batches.data(), GL_STATIC_DRAW);
  gl.bindTexture(GL_TEXTURE_BUFFER, _render_batch_tex);
  gl.texBuffer(GL_TEXTURE_BUFFER,  GL_RGBA32UI, _render_batch_tex_buffer);

  gl.bufferData<GL_ELEMENT_ARRAY_BUFFER, std::uint32_t>(_indices_buffer, _wmo_group->_indices, GL_STATIC_DRAW);

  // Modern groups often ship 2–4 MOTV chunks even when MOGP.has_two_motv is clear.
  // Shader 23 (and other dual-UV paths) sample texcoord_2 — upload whenever present.
  _has_texcoords_2 = !_wmo_group->_texcoords_2.empty();
  if (_has_texcoords_2)
  {
    gl.bufferData<GL_ARRAY_BUFFER, glm::vec2> ( _texcoords_buffer_2
        , _wmo_group->_texcoords_2
        , GL_STATIC_DRAW
    );
  }

  gl.bufferData<GL_ARRAY_BUFFER> ( _vertex_colors_buffer
      , _wmo_group->_vertex_colors.size() * sizeof (*_wmo_group->_vertex_colors.data())
      , _wmo_group->_vertex_colors.data()
      , GL_STATIC_DRAW
  );

  // free unused data
  _wmo_group->_normals.clear();
  _wmo_group->_texcoords.clear();
  _wmo_group->_texcoords_2.clear();
  _wmo_group->_vertex_colors.clear();
  _render_batches.clear();
  _render_batch_mapping.clear();

  _uploaded = true;
}

void WMOGroupRender::unload()
{
  _vertex_array.unload();
  _buffers.unload();

  gl.deleteTextures(1, &_render_batch_tex);

  _uploaded = false;
  _vao_is_setup = false;
  _shadow_vao_is_setup = false;
  _has_texcoords_2 = false;
}

void WMOGroupRender::setupVao(OpenGL::Scoped::use_program& wmo_shader)
{
  OpenGL::Scoped::index_buffer_manual_binder indices (_indices_buffer);
  {
    OpenGL::Scoped::vao_binder const _ (_vao);

    wmo_shader.attrib("position", _vertices_buffer, 3, GL_FLOAT, GL_FALSE, 0, 0);
    wmo_shader.attrib("normal", _normals_buffer, 3, GL_FLOAT, GL_FALSE, 0, 0);
    wmo_shader.attrib("texcoord", _texcoords_buffer, 2, GL_FLOAT, GL_FALSE, 0, 0);
    wmo_shader.attribi("batch_mapping", _render_batch_mapping_buffer, 1, GL_UNSIGNED_INT, 0, 0);

    if (_has_texcoords_2)
    {
      wmo_shader.attrib("texcoord_2", _texcoords_buffer_2, 2, GL_FLOAT, GL_FALSE, 0, 0);
    }

    // even if the 2 flags are set there's only one vertex color vector, the 2nd chunk is used for alpha only
    if (_wmo_group->header.flags.has_vertex_color || _wmo_group->header.flags.use_mocv2_for_texture_blending)
    {
      wmo_shader.attrib("vertex_color", _vertex_colors_buffer, 4, GL_FLOAT, GL_FALSE, 0, 0);
    }

    indices.bind();
  }

  _vao_is_setup = true;
}

void WMOGroupRender::setupShadowVao(OpenGL::Scoped::use_program& wmo_shader)
{
  OpenGL::Scoped::index_buffer_manual_binder indices(_indices_buffer);
  {
    OpenGL::Scoped::vao_binder const _(_shadow_vao);

    wmo_shader.attrib("position", _vertices_buffer, 3, GL_FLOAT, GL_FALSE, 0, 0);

    indices.bind();
  }

  _shadow_vao_is_setup = true;
}

void WMOGroupRender::draw(OpenGL::Scoped::use_program& wmo_shader
    , math::frustum const& // frustum
    , const float& //cull_distance
    , const glm::vec3& //camera
    , bool // draw_fog
    , bool // world_has_skies
    , bool shadow_depth_pass
)
{
  if (!_uploaded)
  [[unlikely]]
  {
    upload();

    if (!_uploaded)
    [[unlikely]]
    {
      return;
    }
  }

  if (shadow_depth_pass)
  {
    if (!_shadow_vao_is_setup)
    {
      setupShadowVao(wmo_shader);
    }
  }
  else if (!_vao_is_setup)
  {
    setupVao(wmo_shader);
  }

  OpenGL::Scoped::vao_binder const _ (shadow_depth_pass ? _shadow_vao : _vao);

  if (shadow_depth_pass)
  {
    OpenGL::Scoped::bool_setter<GL_CULL_FACE, GL_FALSE> const no_cull;

    OpenGL::Scoped::index_buffer_manual_binder indices(_indices_buffer);

    for (auto& draw_call : _draw_calls)
    {
      gl.drawElements (GL_TRIANGLES, draw_call.index_count, GL_UNSIGNED_INT, reinterpret_cast<void*>(sizeof(std::uint32_t)*draw_call.index_start));
    }

    return;
  }

  gl.activeTexture(GL_TEXTURE0);
  gl.bindTexture(GL_TEXTURE_BUFFER, _render_batch_tex);

  bool backface_cull = true;
  gl.enable(GL_CULL_FACE);

  for (auto& draw_call : _draw_calls)
  {
    if (backface_cull != draw_call.backface_cull)
    {
      if (draw_call.backface_cull)
      {
        gl.enable(GL_CULL_FACE);
      }
      else
      {
        gl.disable(GL_CULL_FACE);
      }

      backface_cull = draw_call.backface_cull;
    }

    for(std::size_t i = 0; i < draw_call.samplers.size(); ++i)
    {
      if (draw_call.samplers[i] < 0)
        break;

      gl.activeTexture(static_cast<GLenum>(GL_TEXTURE0 + 1 + i));
      gl.bindTexture(GL_TEXTURE_2D_ARRAY, draw_call.samplers[i]);
    }

    gl.drawElements (GL_TRIANGLES, draw_call.index_count, GL_UNSIGNED_INT, reinterpret_cast<void*>(sizeof(std::uint32_t)*draw_call.index_start));
  }
}

void WMOGroupRender::initRenderBatches()
{
  _render_batch_mapping.resize(_wmo_group->_vertices.size());
  std::fill(_render_batch_mapping.begin(), _render_batch_mapping.end(), 0);

  _render_batches.resize(_wmo_group->_batches.size());

  bool const use_large_material = wmo_uses_large_material_id();
  static bool log_inited = false;
  static bool log_wmo_terrain_blend = false;
  if (!log_inited)
  {
    QSettings settings;
    log_wmo_terrain_blend = settings.value("log_wmo_terrain_blend", false).toBool();
    log_inited = true;
  }
  std::size_t const material_count = _wmo_group->wmo->materials.size();

  std::size_t batch_counter = 0;
  for (auto& batch : _wmo_group->_batches)
  {
    // some custom models have bugged batch.vertex_end as 0, avoid crash
    if (batch.vertex_end >= batch.vertex_start
        && static_cast<std::size_t>(batch.vertex_start) < _render_batch_mapping.size())
    {
        std::size_t const last = std::min<std::size_t>(batch.vertex_end
                                                      , _render_batch_mapping.size() - 1);
        for (std::size_t i = batch.vertex_start; i <= last; ++i)
        {
          _render_batch_mapping[i] = static_cast<unsigned>(batch_counter + 1);
        }
    }
    else if (batch.vertex_end < batch.vertex_start)
        LogError << "WMO has incorrect render batch data. batch.vertex_end < batch.vertex_start" << std::endl;

    std::uint16_t const material_to_use =
      resolve_wmo_batch_material(batch, use_large_material, material_count);

    WMOMaterial const& mat (_wmo_group->wmo->materials.at (material_to_use));

    std::uint32_t flags = 0;

    if ((_wmo_group->header.flags.has_vertex_color || _wmo_group->header.flags.use_mocv2_for_texture_blending)
        && !_wmo_group->_vertex_colors.empty())
    {
      flags |= WMORenderBatchFlags::eWMOBatch_HasMOCV;
    }

    // Portal culling is disabled in the editor, so INTERIOR groups are still drawn
    // from outside. Using only MOHD ambient for those makes facades look "unlit"
    // (black) at night while EXTERIOR groups look fine. Prefer exterior lighting
    // for every lit batch; material Unlit (SIDN windows, etc.) stays on the unlit path.
    if (mat.flags.unlit)
    {
      flags |= WMORenderBatchFlags::eWMOBatch_Unlit;
    }
    else
    {
      flags |= WMORenderBatchFlags::eWMOBatch_ExteriorLit;
    }

    if (_wmo_group->header.flags.exterior_lit || _wmo_group->header.flags.exterior
        || mat.flags.ext_light)
    {
      flags |= WMORenderBatchFlags::eWMOBatch_ExteriorLit;
    }

    if (mat.flags.unfogged)
    {
      flags |= WMORenderBatchFlags::eWMOBatch_Unfogged;
    }

    // wowdev WMO MOMT shader 8 TwoLayerTerrain — first layer uses terrain-style world XZ mapping
    if (mat.shader == 8 && _wmo_group->header.flags.has_two_motv)
    {
      flags |= WMORenderBatchFlags::eWMOBatch_GroundProjectTex;
    }

    std::uint32_t alpha_test;

    switch (mat.blend_mode)
    {
      case 1:
        alpha_test = 1; // 224/255
        break;
      case 2:
      case 3:
      case 4:
      case 5:
      case 6:
        alpha_test = 2;
        break;
      case 0:
      default:
        alpha_test = 0;
        break;
    }

    _render_batches[batch_counter] = WMORenderBatch{flags, mat.shader, 0, 0, 0, 0, alpha_test, 0
      , 0.f, 0.f, 0.f, 0.f};

    auto const& speeds = _wmo_group->wmo->material_uv_speed;
    if (material_to_use < speeds.size())
    {
      _render_batches[batch_counter].uv_speed0_x = speeds[material_to_use][0];
      _render_batches[batch_counter].uv_speed0_y = speeds[material_to_use][1];
      _render_batches[batch_counter].uv_speed1_x = speeds[material_to_use][2];
      _render_batches[batch_counter].uv_speed1_y = speeds[material_to_use][3];
    }

    if (log_wmo_terrain_blend && mat.shader == 16)
    {
      float min_a = 1.f;
      float max_a = 0.f;
      bool have_alpha = false;

      if (!_wmo_group->_vertex_colors.empty()
          && batch.vertex_end >= batch.vertex_start
          && batch.vertex_end < _wmo_group->_vertex_colors.size())
      {
        for (std::size_t v = batch.vertex_start; v <= batch.vertex_end; ++v)
        {
          float const a = _wmo_group->_vertex_colors[v].w;
          min_a = std::min(min_a, a);
          max_a = std::max(max_a, a);
          have_alpha = true;
        }
      }

      LogDebug
          << "[WMO terrain blend] shader=16"
          << " wmo=\"" << _wmo_group->wmo->file_key().stringRepr() << "\""
          << " group=\"" << _wmo_group->name << "\""
          << " batch=" << batch_counter
          << " material=" << material_to_use
          << " mocv=" << int(_wmo_group->header.flags.has_vertex_color)
          << " mocv2=" << int(_wmo_group->header.flags.use_mocv2_for_texture_blending)
          << " alpha=" << (have_alpha ? (std::to_string(min_a) + ".." + std::to_string(max_a)) : std::string("<none>"))
          << std::endl;
    }

    batch_counter++;
  }
}
