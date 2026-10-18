// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "ModelRender.hpp"
#include <noggit/ContextObject.hpp>
#include <noggit/Log.h>
#include <noggit/Model.h>
#include <noggit/ModelInstance.h>
#include <noggit/Misc.h>
#include <noggit/Particle.h>
#include <noggit/TextureManager.h>
#include <noggit/World.h>
#include <noggit/rendering/M2ProjectedDecal.hpp>

#include <math/bounding_box.hpp>
#include <math/frustum.hpp>

#include <opengl/shader.hpp>
#include <opengl/types.hpp>

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/vec4.hpp>

#include <external/tracy/Tracy.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <fstream>

#include <QtCore/QCoreApplication>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <sstream>
#include <unordered_map>
#include <utility>
#include <vector>


using namespace Noggit::Rendering;

namespace
{
  OpenGL::program* projected_decal_program(Noggit::NoggitRenderContext context)
  {
    static std::unordered_map<Noggit::NoggitRenderContext, std::unique_ptr<OpenGL::program>> programs;
    static std::unordered_map<Noggit::NoggitRenderContext, bool> failed;
    if (failed[context])
    {
      return nullptr;
    }
    auto& slot = programs[context];
    if (!slot)
    {
      try
      {
        slot.reset(new OpenGL::program{
          { GL_VERTEX_SHADER, OpenGL::shader::src_from_qrc("m2_projected_decal_vs") },
          { GL_FRAGMENT_SHADER, OpenGL::shader::src_from_qrc("m2_projected_decal_fs") },
        });
      }
      catch (std::exception const& e)
      {
        LogError << "projected decal shader failed: " << e.what() << std::endl;
        failed[context] = true;
        return nullptr;
      }
    }
    return slot.get();
  }

  void apply_projected_decal_blend(uint16_t blend, int& premultiply)
  {
    premultiply = 0;
    switch (static_cast<M2Blend>(blend))
    {
      default:
      case M2Blend::Alpha:
      case M2Blend::Alpha_Key:
        gl.enable(GL_BLEND);
        gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        break;
      case M2Blend::No_Add_Alpha:
        gl.enable(GL_BLEND);
        gl.blendFunc(GL_ONE, GL_ONE);
        break;
      case M2Blend::Add:
        gl.enable(GL_BLEND);
        gl.blendFunc(GL_SRC_ALPHA, GL_ONE);
        break;
      case M2Blend::Mod:
        gl.enable(GL_BLEND);
        gl.blendFunc(GL_DST_COLOR, GL_ZERO);
        break;
      case M2Blend::Mod2x:
        gl.enable(GL_BLEND);
        gl.blendFunc(GL_DST_COLOR, GL_SRC_COLOR);
        break;
      case M2Blend::Blend_Add:
        gl.enable(GL_BLEND);
        gl.blendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        premultiply = 1;
        break;
      case M2Blend::Opaque:
        gl.disable(GL_BLEND);
        break;
    }
  }
}

ModelRender::ModelRender(Model* model)
: _model(model)
, _bone_matrices_buf_tex(0)
{
}

void ModelRender::upload()
{
  dumpParticles();

  _vertex_box_points = math::box_points(
      misc::transform_model_box_coords(_model->bounding_box_min)
      , misc::transform_model_box_coords(_model->bounding_box_max));

  for (auto const& texture : _model->_textureFilenames)
    _model->_textures.emplace_back(texture, _model->_context);

  _buffers.upload();
  _vertex_arrays.upload();
  _bone_matrices_buf_tex = 0;

  if (_model->animBones)
  {
    gl.genTextures(1, &_bone_matrices_buf_tex);

    gl.bindTexture(GL_TEXTURE_BUFFER, _bone_matrices_buf_tex);
    OpenGL::Scoped::buffer_binder<GL_TEXTURE_BUFFER> const binder(_bone_matrices_buffer);
    // Identity, not an empty buffer: sampling zeros makes clip-space w=0 and pinwheels the mesh.
    gl.bufferData(GL_TEXTURE_BUFFER
                 , _model->bone_matrices.size() * sizeof(glm::mat4x4)
                 , _model->bone_matrices.data()
                 , GL_STREAM_DRAW);
    gl.texBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, _bone_matrices_buffer);
  }

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const binder(_vertices_buffer);
    gl.bufferData(GL_ARRAY_BUFFER, _model->_vertices.size() * sizeof(ModelVertex), _model->_vertices.data(), GL_STATIC_DRAW);
  }

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const binder (_box_vbo);
    gl.bufferData (GL_ARRAY_BUFFER, _vertex_box_points.size() * sizeof (glm::vec3), _vertex_box_points.data(), GL_STATIC_DRAW);
  }

  OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> indices_binder(_indices_buffer);
  gl.bufferData (GL_ELEMENT_ARRAY_BUFFER, _model->_indices.size() * sizeof(uint16_t), _model->_indices.data(), GL_STATIC_DRAW);

  OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> box_indices_binder(_box_indices_buffer);
  gl.bufferData (GL_ELEMENT_ARRAY_BUFFER, _box_indices.size() * sizeof(uint16_t), _box_indices.data(), GL_STATIC_DRAW);

  _model->_textureFilenames.clear();

  _uploaded = true;
}

void ModelRender::unload()
{
  _model->_textures.clear();
  _buffers.unload();
  _vertex_arrays.unload();

  if (_bone_matrices_buf_tex)
  {
    gl.deleteTextures(1, &_bone_matrices_buf_tex);
    _bone_matrices_buf_tex = 0;
  }

  for (auto& particle : _model->_particles)
  {
    particle.unload();
  }

  for (auto& ribbon : _model->_ribbons)
  {
    ribbon.unload();
  }

  _render_passes.clear();
  _uploaded = false;
  _vao_setup = false;
  _shadow_vao_setup = false;
  _single_vao_setup = false;
  _decal_vao_setup = false;
  _decal_cache.clear();
}

void ModelRender::draw(glm::mat4x4 const& model_view
    , ModelInstance& instance
    , OpenGL::Scoped::use_program& m2_shader
    , OpenGL::M2RenderState& model_render_state
    , math::frustum const& frustum
    , const float& cull_distance
    , const glm::vec3& camera
    , int animtime
    , display_mode display
    , bool no_cull
    , bool animate
    , World* world_for_terrain_projection
    , bool enable_terrain_texture_projection
    , M2PassFilter pass_filter
)
{
  (void)world_for_terrain_projection;
  (void)enable_terrain_texture_projection;

  if (!_model->finishedLoading() || _model->loading_failed())
  {
    return;
  }

  if (!no_cull && !instance.isInFrustum(frustum) && !instance.isInRenderDist(cull_distance, camera, display))
  {
    return;
  }

  if (!_uploaded)
  {
    upload();
  }

  if (!_single_vao_setup)
  {
    setupSingleInstanceVAO(m2_shader);
  }

  if ((_model->animated || _model->animBones || _model->animTextures) && animate
      && (!_model->anim_calculated || _model->_per_instance_animation))
  {
    _model->animate(model_view, 0, animtime);
    _model->anim_calculated = true;
  }
  else if (_model->has_billboard_bones() && !animate)
  {
    // Aiming a card at the viewer is not sequence playback; keep it even when
    // F11 animations are off, or fog/glow doodads freeze in bind pose.
    _model->updateBonesForPlacement(model_view, animtime);
  }

  if (_model->_has_waterfall_path)
  {
    _model->_waterfall_uv_mat = glm::mat4x4(1.f);
    _model->_waterfall_uv_mat[3][1] = static_cast<float>(animtime) * 0.00035f;
  }

  // Without this the draws land on whatever VAO the caller left bound — VAO 0 for the
  // skybox, which is a GL_INVALID_OPERATION and no sky at all.
  OpenGL::Scoped::vao_binder const vao(_single_vao);

  m2_shader.uniform("transform", instance.transformMatrix());

  OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> indices_binder(_indices_buffer);

  for (ModelRenderPass& p : _render_passes)
  {
    if (!m2_render_pass_matches_filter(p, pass_filter))
    {
      continue;
    }

    if (static_cast<std::size_t>(p.index_start) + p.index_count > _model->_indices.size())
    {
      LogError << "M2 index range out of buffer '" << _model->_file_key.stringRepr()
               << "' start=" << p.index_start << " count=" << p.index_count
               << " indices=" << _model->_indices.size() << std::endl;
      continue;
    }

    // Ground sheets stay in bind pose: billboard bones are what stands them into the sky.
    if (_model->animBones && !p.skin_projected && !p.terrain_follow)
    {
      gl.activeTexture(GL_TEXTURE0);
      gl.bindTexture(GL_TEXTURE_BUFFER, _bone_matrices_buf_tex);
      m2_shader.uniform("anim_bones", true);
    }
    else
    {
      m2_shader.uniform("anim_bones", false);
    }

    if (p.prepareDraw(m2_shader, _model, model_render_state, nullptr))
    {
      gl.drawElements(GL_TRIANGLES, p.index_count, GL_UNSIGNED_SHORT, reinterpret_cast<void*>(p.index_start * sizeof(GLushort)));
      p.afterDraw(model_render_state);
    }
  }

  gl.disable(GL_BLEND);
  gl.enable(GL_CULL_FACE);
  gl.enable(GL_DEPTH_TEST);
  gl.depthMask(GL_TRUE);
  gl.disable(GL_POLYGON_OFFSET_FILL);
  // The cache is shared with the models drawn after this one: leaving it describing
  // the last pass instead of the state just forced here made the next model skip
  // glEnable(GL_BLEND) / glDisable(GL_CULL_FACE) for its first matching pass.
  model_render_state.blend = OpenGL::m2_blend_state_unknown;
  model_render_state.backface_cull = true;
  model_render_state.depth_test = true;
  model_render_state.z_buffered = false;
}

void ModelRender::draw(glm::mat4x4 const& model_view
    , std::vector<glm::mat4x4> const& instances
    , OpenGL::Scoped::use_program& m2_shader
    , OpenGL::M2RenderState& model_render_state
    , math::frustum const& frustum
    , const float cull_distance
    , glm::vec3 const& camera
    , int animtime
    , bool all_boxes
    , std::unordered_map<Model*, std::size_t>& model_boxes_to_draw
    , display_mode display
    , bool no_cull
    , bool animate
    , bool draw_fake_geometry_box
    , bool draw_animation_box
    , World* world_for_terrain_projection
    , bool enable_terrain_texture_projection
    , bool shadow_depth_pass
    , M2PassFilter pass_filter
    , glm::mat4x4 const* projection
)
{
  ZoneScopedN(NOGGIT_CURRENT_FUNCTION);
  bool const drape = world_for_terrain_projection
                  && enable_terrain_texture_projection
                  && !shadow_depth_pass
                  && projection
                  && (_has_projected_passes || _has_terrain_follow_passes);

  {
    ZoneScopedN("Model::draw() : uploads")

    if (!_model->finishedLoading())
    {
      return;
    }

    // Missing client file: no mesh, but always show a placeholder box so the instance stays visible/pickable.
    if (_model->loading_failed())
    {
      if (shadow_depth_pass || pass_filter == M2PassFilter::Transparent || instances.empty())
      {
        return;
      }

      if (!_uploaded)
      {
        upload();
      }

      {
        OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder(_transform_buffer);
        gl.bufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(::glm::mat4x4), instances.data(), GL_DYNAMIC_DRAW);
      }

      model_boxes_to_draw.emplace(_model, instances.size());
      return;
    }

    if (!_uploaded)
    {
      upload();
    }

    if (shadow_depth_pass)
    {
      if (!_shadow_vao_setup)
      {
        setupShadowVAO(m2_shader);
      }
    }
    else if (!_vao_setup)
    {
      setupVAO(m2_shader);
    }
  }

  if (instances.empty())
  {
    return;
  }

  {
    ZoneScopedN("Model::draw() : drawing")

    if ((_model->animated || _model->animBones || _model->animTextures) && animate
        && (!_model->anim_calculated || _model->_per_instance_animation))
    {
      _model->animate(model_view, 0, animtime);
      _model->anim_calculated = true;
    }

    if (_model->_has_waterfall_path)
    {
      _model->_waterfall_uv_mat = glm::mat4x4(1.f);
      _model->_waterfall_uv_mat[3][1] = static_cast<float>(animtime) * 0.00035f;
    }

    // store the model count to draw the bounding boxes later
    if (pass_filter != M2PassFilter::Transparent)
    {
      if (all_boxes || _model->_hidden )
      {
        model_boxes_to_draw.emplace(_model, instances.size());

        if (draw_animation_box)
        {
        }

      }
      else if (draw_fake_geometry_box && _model->use_fake_geometry() /*|| _model->particles_only()*/)
      { // hackfix for rendering particle only objects bounds as they currently don't render
        model_boxes_to_draw.emplace(_model, instances.size());
      }
    }

    bool any_pass = false;
    auto has_filter_pass = [&](std::vector<ModelRenderPass> const& passes)
    {
      for (ModelRenderPass const& p : passes)
      {
        if (m2_render_pass_matches_filter(p, pass_filter))
        {
          return true;
        }
      }
      return false;
    };
    any_pass = has_filter_pass(_render_passes);
    bool const need_transform_upload = any_pass || hasParticles() || hasRibbons();
    if (!need_transform_upload)
    {
      return;
    }

    if (!any_pass)
    {
      OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder(_transform_buffer);
      gl.bufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(::glm::mat4x4), instances.data(), GL_DYNAMIC_DRAW);
      return;
    }

    bool draped = false;
    bool followed = false;
    if (drape)
    {
      draped = drawProjectedDecals(model_view, *projection, instances
                                  , world_for_terrain_projection, pass_filter);
      followed = drawTerrainFollowMeshes(m2_shader, model_render_state, instances
                                        , world_for_terrain_projection, pass_filter
                                        , shadow_depth_pass);
    }

    OpenGL::Scoped::vao_binder const _ (shadow_depth_pass ? _shadow_vao : _vao);

    if (_model->animBones)
    {
      gl.activeTexture(GL_TEXTURE0);
      gl.bindTexture(GL_TEXTURE_BUFFER, _bone_matrices_buf_tex);
      m2_shader.uniform("anim_bones", true);
    }
    else
    {
      m2_shader.uniform("anim_bones", false);
    }

    auto const draw_group = [&](std::vector<glm::mat4x4> const& group)
    {
      {
        OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder(_transform_buffer);
        gl.bufferData(GL_ARRAY_BUFFER, group.size() * sizeof(::glm::mat4x4), group.data(), GL_DYNAMIC_DRAW);
      }

      drawInstancePasses(m2_shader
                        , model_render_state
                        , group
                        , _render_passes
                        , _indices_buffer
                        , pass_filter
                        , shadow_depth_pass
                        , draped
                        , followed);
    };

    // Billboard aiming uses the view matrix's camera axes, so every instance
    // of a model shares one bone palette. F11 off still aims the cards.
    if (_model->has_billboard_bones() && !shadow_depth_pass && !animate)
    {
      _model->updateBonesForPlacement(model_view, animtime);
    }

    draw_group(instances);
  }

  gl.enable(GL_DEPTH_TEST);
  gl.depthMask(GL_TRUE);
  gl.enable(GL_CULL_FACE);
  gl.disable(GL_POLYGON_OFFSET_FILL);
  gl.disable(GL_BLEND);
  model_render_state.depth_test = true;
  model_render_state.z_buffered = false;
  // Culling was just re-enabled: a stale `false` here made the next model's two-sided
  // pass (billboarded FX cards) keep backface culling and lose half its geometry.
  model_render_state.backface_cull = true;
  model_render_state.blend = OpenGL::m2_blend_state_unknown;
}

bool ModelRender::hasParticles() const
{
  return _model && !_model->_particles.empty();
}

bool ModelRender::hasRibbons() const
{
  return _model && !_model->_ribbons.empty();
}

void ModelRender::drawParticles(glm::mat4x4 const& model_view
    , OpenGL::Scoped::use_program& particles_shader
    , std::size_t instance_count
)
{
  if (instance_count == 0)
  {
    return;
  }

  for (auto& p : _model->_particles)
  {
    p.draw(model_view, particles_shader, _transform_buffer, static_cast<int>(instance_count));
  }
}

void ModelRender::drawParticles(glm::mat4x4 const& model_view
    , OpenGL::Scoped::use_program& particles_shader
    , std::vector<glm::mat4x4> const& instances
)
{
  if (instances.empty())
  {
    return;
  }

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder(_transform_buffer);
    gl.bufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(::glm::mat4x4), instances.data(), GL_DYNAMIC_DRAW);
  }

  drawParticles(model_view, particles_shader, instances.size());
}

void ModelRender::drawRibbons( OpenGL::Scoped::use_program& ribbons_shader
    , std::size_t instance_count
)
{
  if (instance_count == 0)
  {
    return;
  }

  for (auto& r : _model->_ribbons)
  {
    r.draw(ribbons_shader, _transform_buffer, static_cast<int>(instance_count));
  }
}

void ModelRender::drawRibbons(OpenGL::Scoped::use_program& ribbons_shader
    , std::vector<glm::mat4x4> const& instances
)
{
  if (instances.empty())
  {
    return;
  }

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder(_transform_buffer);
    gl.bufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(::glm::mat4x4), instances.data(), GL_DYNAMIC_DRAW);
  }

  drawRibbons(ribbons_shader, instances.size());
}

void ModelRender::drawPlacementEffects(glm::mat4x4 const& model_view
    , glm::mat4x4 const& instance_transform
    , glm::mat4x4 const& mvp
    , OpenGL::program* particles_program
    , OpenGL::program* ribbons_program
)
{
  if (!_model || !_uploaded)
  {
    return;
  }

  bool const draw_particles = particles_program && hasParticles();
  bool const draw_ribbons = ribbons_program && hasRibbons();
  if (!draw_particles && !draw_ribbons)
  {
    return;
  }

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const binder(_transform_buffer);
    gl.bufferData(GL_ARRAY_BUFFER, sizeof(glm::mat4x4), &instance_transform, GL_DYNAMIC_DRAW);
  }

  OpenGL::Scoped::bool_setter<GL_CULL_FACE, GL_FALSE> const cull;
  OpenGL::Scoped::bool_setter<GL_DEPTH_TEST, GL_TRUE> const depth_test;
  OpenGL::Scoped::depth_mask_setter<GL_FALSE> const depth_mask;

  if (draw_particles)
  {
    OpenGL::Scoped::use_program particles_shader {*particles_program};
    particles_shader.uniform("model_view_projection", mvp);
    particles_shader.uniform("tex", 0);
    particles_shader.uniform("tex1", 1);
    particles_shader.uniform("tex2", 2);
    OpenGL::texture::set_active_texture(0);
    drawParticles(model_view, particles_shader, 1);
  }

  if (draw_ribbons)
  {
    OpenGL::Scoped::use_program ribbon_shader {*ribbons_program};
    ribbon_shader.uniform("model_view_projection", mvp);
    ribbon_shader.uniform("tex", 0);
    OpenGL::texture::set_active_texture(0);
    gl.blendFunc(GL_SRC_ALPHA, GL_ONE);
    drawRibbons(ribbon_shader, 1);
  }
}

void ModelRender::drawBox(OpenGL::Scoped::use_program& m2_box_shader, std::size_t box_count)
{

  OpenGL::Scoped::vao_binder const _ (_box_vao);

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder (_transform_buffer);
    m2_box_shader.attrib("transform", 0, 1);
  }

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const binder (_box_vbo);
    m2_box_shader.attrib("position", 3, GL_FLOAT, GL_FALSE, 0, 0);
  }

  OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> indices_binder(_box_indices_buffer);

  gl.drawElementsInstanced (GL_LINE_STRIP, static_cast<GLsizei>(_box_indices.size()), GL_UNSIGNED_SHORT, nullptr, static_cast<GLsizei>(box_count));
}

[[nodiscard]]
std::vector<ModelRenderPass> const& Noggit::Rendering::ModelRender::renderPasses() const
{
  return _render_passes;
}


void ModelRender::setupVAO(OpenGL::Scoped::use_program& m2_shader)
{
  OpenGL::Scoped::vao_binder const _(_vao);

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const binder (_vertices_buffer);
    m2_shader.attrib("pos",           3, GL_FLOAT, GL_FALSE, sizeof (ModelVertex), 0);
    m2_shader.attribi("bones_weight", 4, GL_UNSIGNED_BYTE,   sizeof (ModelVertex), reinterpret_cast<void*> (sizeof (::glm::vec3)));
    m2_shader.attribi("bones_indices",4, GL_UNSIGNED_BYTE,  sizeof (ModelVertex), reinterpret_cast<void*> (sizeof (::glm::vec3) + 4));
    m2_shader.attrib("normal",        3, GL_FLOAT, GL_FALSE, sizeof (ModelVertex), reinterpret_cast<void*> (sizeof (::glm::vec3) + 8));
    m2_shader.attrib("texcoord1",     2, GL_FLOAT, GL_FALSE, sizeof (ModelVertex), reinterpret_cast<void*> (sizeof (::glm::vec3) * 2 + 8));
    m2_shader.attrib("texcoord2",     2, GL_FLOAT, GL_FALSE, sizeof (ModelVertex), reinterpret_cast<void*> (sizeof (::glm::vec3) * 2 + 8 + sizeof(glm::vec2)));
  }

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder (_transform_buffer);
    gl.bufferData(GL_ARRAY_BUFFER, 10 * sizeof(::glm::mat4x4), nullptr, GL_DYNAMIC_DRAW);
    m2_shader.attrib("transform", 0, 1);
  }

  _vao_setup = true;
}

void ModelRender::setupShadowVAO(OpenGL::Scoped::use_program& m2_shader)
{
  OpenGL::Scoped::vao_binder const _(_shadow_vao);

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const binder(_vertices_buffer);
    m2_shader.attrib("pos", 3, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), 0);
    m2_shader.attribi("bones_weight", 4, GL_UNSIGNED_BYTE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3)));
    m2_shader.attribi("bones_indices", 4, GL_UNSIGNED_BYTE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3) + 4));
    // UVs and normals are required for the shared m2 vertex shader (alpha cutout + env/sphere UVs).
    m2_shader.attrib("normal", 3, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3) + 8));
    m2_shader.attrib("texcoord1", 2, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3) * 2 + 8));
    m2_shader.attrib("texcoord2", 2, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3) * 2 + 8 + sizeof(glm::vec2)));
  }

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const transform_binder(_transform_buffer);
    gl.bufferData(GL_ARRAY_BUFFER, 10 * sizeof(::glm::mat4x4), nullptr, GL_DYNAMIC_DRAW);
    m2_shader.attrib("transform", 0, 1);
  }

  _shadow_vao_setup = true;
}

void ModelRender::setupSingleInstanceVAO(OpenGL::Scoped::use_program& m2_shader)
{
  OpenGL::Scoped::vao_binder const _(_single_vao);

  OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const binder(_vertices_buffer);
  m2_shader.attrib("pos", 3, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), 0);
  m2_shader.attribi("bones_weight", 4, GL_UNSIGNED_BYTE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3)));
  m2_shader.attribi("bones_indices", 4, GL_UNSIGNED_BYTE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3) + 4));
  m2_shader.attrib("normal", 3, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3) + 8));
  m2_shader.attrib("texcoord1", 2, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3) * 2 + 8));
  m2_shader.attrib("texcoord2", 2, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), reinterpret_cast<void*>(sizeof(::glm::vec3) * 2 + 8 + sizeof(glm::vec2)));

  _single_vao_setup = true;
}

void ModelRender::fixShaderIdBlendOverride(std::vector<ModelRenderPass>& passes)
{
  for (auto& pass : passes)
  {
    if (pass.shader_id & 0x8000)
    {
      continue;
    }

    int shader = 0;
    bool blend_mode_override = (_model->Flags & m2_flag_use_texture_combiner_combos);

    // Cataclysm+ leaves textureCoordCombos unused (often empty). Missing lookup is not a
    // "fuckport" — default to T1 (0) and still resolve combiners from blend mode.
    // Forcing shader_id=0 here made every Alpha/Alpha_Key batch Combiners_Opaque (no tex alpha).
    auto texture_unit_at = [&](std::size_t index) -> std::uint16_t
    {
      if (index < _model->_texture_unit_lookup.size())
        return _model->_texture_unit_lookup[index];
      return 0;
    };

    if (!_model->_texture_unit_lookup.empty()
        && pass.texture_coord_combo_index + pass.texture_count - 1 >= _model->_texture_unit_lookup.size())
    {
      LogDebug << "wrong texture coord combo index on fuckported model: "
               << _model->_file_key.stringRepr() << std::endl;
    }

    // Without m2_flag_use_texture_combiner_combos, modern skins already store the
    // combiner encoding in shader_id (e.g. 0x4013). Only synthesize when unset —
    // overwriting destroyed Mod_Add glow batches on Ardenweald celestial trees.
    if (!blend_mode_override && pass.shader_id != 0)
    {
      continue;
    }

    if (!blend_mode_override)
    {
      uint16_t texture_unit_lookup = texture_unit_at(pass.texture_coord_combo_index);

      if (_model->_render_flags[pass.renderflag_index].blend)
      {
        shader = 1;

        if (texture_unit_lookup == 0xFFFF)
        {
          shader |= 0x8;
        }
      }

      shader <<= 4;

      if (texture_unit_lookup == 1)
      {
        shader |= 0x4000;
      }
    }
    else
    {
      uint16_t runtime_shader_val[2] = { 0, 0 };

      for (int i = 0; i < pass.texture_count; ++i)
      {
        uint16_t override_blend = _model->blend_override[pass.shader_id + i];
        uint16_t texture_unit_lookup = texture_unit_at(pass.texture_coord_combo_index + i);

        if (i == 0 && _model->_render_flags[pass.renderflag_index].blend == 0)
        {
          override_blend = 0;
        }

        runtime_shader_val[i] = override_blend;

        if (texture_unit_lookup == 0xFFFF)
        {
          runtime_shader_val[i] |= 0x8;
        }

        if (texture_unit_lookup == 1 && i + 1 == pass.texture_count)
        {
          shader |= 0x4000;
        }
      }

      shader |= (runtime_shader_val[1] & 0xFFFF) | ((runtime_shader_val[0] << 4) & 0xFFFF);
    }

    pass.shader_id = shader;
  }
}

void ModelRender::fixShaderIDLayer(std::vector<ModelRenderPass>& passes_io)
{
  int non_layered_count = 0;

  for (auto const& pass : passes_io)
  {
    if (pass.material_layer <= 0)
    {
      non_layered_count++;
    }
  }

  if (non_layered_count < passes_io.size())
  {
    std::vector<ModelRenderPass> passes;

    ModelRenderPass* first_pass = nullptr;
    bool need_reducing = false;
    uint16_t previous_render_flag = -1, some_flags = 0;

    for (auto& pass : passes_io)
    {
      if (pass.renderflag_index == previous_render_flag)
      {
        need_reducing = true;
        continue;
      }

      previous_render_flag = pass.renderflag_index;

      uint8_t lower_bits = pass.shader_id & 0x7;

      if (pass.material_layer == 0)
      {
        if (pass.texture_count >= 1 && _model->_render_flags[pass.renderflag_index].blend == 0)
        {
          pass.shader_id &= 0xFF8F;
        }

        first_pass = &pass;
      }
      assert(first_pass);
      if (first_pass == nullptr)
        return;

      bool xor_unlit = ((_model->_render_flags[pass.renderflag_index].flags.unlit ^ _model->_render_flags[first_pass->renderflag_index].flags.unlit) & 1) == 0;

      if ((some_flags & 0xFF) == 1)
      {
        if ((_model->_render_flags[pass.renderflag_index].blend == 1 || _model->_render_flags[pass.renderflag_index].blend == 2)
            && pass.texture_count == 1
            && xor_unlit
            && pass.texture_combo_index == first_pass->texture_combo_index
            )
        {
          if (_model->_transparency_lookup[pass.transparency_combo_index] == _model->_transparency_lookup[first_pass->transparency_combo_index])
          {
            pass.shader_id = 0x8000;
            first_pass->shader_id = 0x8001;

            some_flags = (some_flags & 0xFF00) | 3;

            // current pass removed (not needed)
            continue;
          }
        }

        some_flags = (some_flags & 0xFF00);
      }

      int16_t texture_unit_lookup = _model->_texture_unit_lookup[pass.texture_coord_combo_index];

      if ((some_flags & 0xFF) < 2)
      {
        if ((_model->_render_flags[pass.renderflag_index].blend == 0) && (pass.texture_count == 2) && ((lower_bits == 4) || (lower_bits == 6)))
        {
          if (texture_unit_lookup == 0 && (_model->_texture_unit_lookup[pass.texture_coord_combo_index + 1] == -1))
          {
            some_flags = (some_flags & 0xFF00) | 1;
          }
        }
      }

      if ((some_flags >> 8) != 0)
      {
        if ((some_flags >> 8) == 1)
        {
          if (((_model->_render_flags[pass.renderflag_index].blend != 4) && (_model->_render_flags[pass.renderflag_index].blend != 6)) || (pass.texture_count != 1) || (texture_unit_lookup >= 0))
          {
            some_flags &= 0xFF00;
          }
          // tod
          else  if ((_model->_transparency_lookup.size() > pass.transparency_combo_index
          && _model->_transparency_lookup.size() > first_pass->transparency_combo_index)
          && _model->_transparency_lookup[pass.transparency_combo_index]
            == _model->_transparency_lookup[first_pass->transparency_combo_index])
          {
            pass.shader_id = 0x8000;
            first_pass->shader_id = _model->_render_flags[pass.renderflag_index].blend != 4 ? 0xE : 0x8002;

            some_flags = (some_flags & 0xFF) | (2 << 8);

            first_pass->texture_count = 2;

            first_pass->textures[1] = pass.texture_combo_index;
            first_pass->uv_animations[1] = pass.animation_combo_index;

            // current pass removed (merged with the previous one)
            continue;
          }
        }
        else
        {
          if ((some_flags >> 8) != 2)
          {
            continue;
          }

          if ( ((_model->_render_flags[pass.renderflag_index].blend != 2) && (_model->_render_flags[pass.renderflag_index].blend != 1))
               || (pass.texture_count != 1)
               || xor_unlit
               || ((pass.texture_combo_index & 0xff) != (first_pass->texture_combo_index & 0xff))
              )
          {
            some_flags &= 0xFF00;
          }
          else  if (_model->_transparency_lookup[pass.transparency_combo_index] == _model->_transparency_lookup[first_pass->transparency_combo_index])
          {
            // current pass ignored/removed
            pass.shader_id = 0x8000;
            first_pass->shader_id = ((first_pass->shader_id == 0x8002 ? 2 : 0) - 0x7FFF) & 0xFFFF;
            some_flags = (some_flags & 0xFF) | (3 << 8);
            continue;
          }
        }
        some_flags = (some_flags & 0xFF);
      }

      if ((_model->_render_flags[pass.renderflag_index].blend == 0) && (pass.texture_count == 1) && (texture_unit_lookup == 0))
      {
        some_flags = (some_flags & 0xFF) | (1 << 8);
      }

      // setup texture and anim lookup indices
      pass.textures[0] = pass.texture_combo_index;
      pass.textures[1] = pass.texture_count > 1 ? pass.texture_combo_index + 1 : 0;
      pass.uv_animations[0] = pass.animation_combo_index;
      pass.uv_animations[1] = pass.texture_count > 1 ? pass.animation_combo_index + 1 : 0;

      passes.push_back(pass);
    }

    if (need_reducing)
    {
      previous_render_flag = -1;
      for (int i = 0; i < passes.size(); ++i)
      {
        auto& pass = passes[i];
        uint16_t renderflag_index = pass.renderflag_index;

        if (renderflag_index == previous_render_flag)
        {
          pass.shader_id = passes[i - 1].shader_id;
          pass.texture_count = passes[i - 1].texture_count;
          pass.texture_combo_index = passes[i - 1].texture_combo_index;
          pass.texture_coord_combo_index = passes[i - 1].texture_coord_combo_index;
          // Keep skin / projection flags from the merged batch (same render op).
          pass.flags = passes[i - 1].flags;
          pass.geoset_index = passes[i - 1].geoset_index;
        }
        else
        {
          previous_render_flag = renderflag_index;
        }
      }
    }

    passes_io = passes;
  }
    // no layering, just setting some infos
  else
  {
    for (auto& pass : passes_io)
    {
      // wowdev: the combo indices in a texture unit are only the base, so layer i reads
      // base + i. The crossfade combiners rely on layers 2 and 3 existing.
      for (int i = 0; i < ModelRenderPass::max_layers; ++i)
      {
        bool const present = i < pass.texture_count;
        pass.textures[i] = present ? static_cast<uint16_t>(pass.texture_combo_index + i) : 0;
        pass.uv_animations[i] = present ? static_cast<uint16_t>(pass.animation_combo_index + i) : 0;
      }
    }
  }
}

namespace
{

  // wowlib M2Batch.shader_id: pre-Cata 0 on disk (synthesized in
  // fixShaderIdBlendOverride); Cata+ stores the value. wowlib M2Material
  // blending_mode is M2BLEND (GL state in prepareDraw — never rewritten here).
  // Pixel shader: wowdev M2GetPixelShaderID + 8.0.1 s_modelShaderEffect[].pixel.
  // https://wowdev.wiki/M2/Rendering  https://wowdev.wiki/M2/.skin
  // Unimplemented table combiners map to the closest shader we already have;
  // unknown / guild / illum / dual-crossfade fall back to Combiners_Mod so
  // tex alpha is honored instead of painting Combiners_Opaque plates.
  ModelPixelShader pixel_shader_from_effect_index(std::uint16_t idx)
  {
    switch (idx)
    {
      case 0: return ModelPixelShader::Combiners_Opaque_Mod2xNA_Alpha;
      case 1: return ModelPixelShader::Combiners_Opaque_AddAlpha;
      case 2: return ModelPixelShader::Combiners_Opaque_AddAlpha_Alpha;
      case 3: return ModelPixelShader::Combiners_Opaque_Mod2xNA_Alpha; // +Add
      case 4: return ModelPixelShader::Combiners_Mod_Add;              // Mod_AddAlpha
      case 5: return ModelPixelShader::Combiners_Opaque_AddAlpha;
      case 6: return ModelPixelShader::Combiners_Mod_Add;              // Mod_AddAlpha
      case 7: return ModelPixelShader::Combiners_Mod_Add;              // Mod_AddAlpha_Alpha
      case 8: return ModelPixelShader::Combiners_Mod;                  // Opaque_Alpha_Alpha
      case 9: return ModelPixelShader::Combiners_Opaque_Mod2xNA_Alpha; // +3s
      case 10: return ModelPixelShader::Combiners_Opaque_AddAlpha;     // +Wgt
      case 11: return ModelPixelShader::Combiners_Mod_Add;             // Mod_Add_Alpha
      case 12: return ModelPixelShader::Combiners_Opaque_Mod;          // Opaque_ModNA_Alpha
      case 13: return ModelPixelShader::Combiners_Mod_Add;             // Mod_AddAlpha_Wgt
      case 14: return ModelPixelShader::Combiners_Mod_Add;
      case 15: return ModelPixelShader::Combiners_Opaque_AddAlpha;
      case 16: return ModelPixelShader::Combiners_Opaque_Mod;          // Opaque_Mod_Add_Wgt
      case 17: return ModelPixelShader::Combiners_Opaque_Mod2xNA_Alpha; // +UnshAlpha
      case 18: return ModelPixelShader::Combiners_Mod_Dual_Crossfade;
      case 19: return ModelPixelShader::Combiners_Mod;                 // Mod_Depth
      case 20: return ModelPixelShader::Combiners_Opaque_Mod2xNA_Alpha; // +Alpha
      case 21: return ModelPixelShader::Combiners_Mod_Mod;
      case 22: return ModelPixelShader::Combiners_Mod_Masked_Dual_Crossfade;
      case 23: return ModelPixelShader::Combiners_Mod;                 // Opaque_Alpha
      case 24: return ModelPixelShader::Combiners_Opaque_Mod2xNA_Alpha;
      case 25: return ModelPixelShader::Combiners_Mod;                 // Mod_Depth
      case 28: return ModelPixelShader::Combiners_Opaque;              // Guild_Opaque
      case 30:
      case 31: return ModelPixelShader::Combiners_Mod_Mod_Mod_Const;
      case 32: return ModelPixelShader::Combiners_Opaque;
      case 33: return ModelPixelShader::Combiners_Mod_Mod2x;
      default: return ModelPixelShader::Combiners_Mod;
    }
  }

  //! The table entries whose vertex shader is a Diffuse_EdgeFade_* variant. Those
  //! batches fade out as they turn edge-on to the viewer; skipping it leaves FX cards
  //! (fire, glows) as hard-edged slabs wherever the client shows nothing.
  bool effect_index_has_edge_fade(std::uint16_t idx)
  {
    switch (idx)
    {
      case 19: // Diffuse_EdgeFade_T1
      case 21: // Diffuse_EdgeFade_T1_T2
      case 25: // Diffuse_EdgeFade_Env
      case 33: // Diffuse_EdgeFade_T1_T2
        return true;
      default:
        return false;
    }
  }

  bool combiner_needs_second_texture(ModelPixelShader ps)
  {
    return static_cast<std::uint16_t>(ps)
         >= static_cast<std::uint16_t>(ModelPixelShader::Combiners_Opaque_Opaque);
  }

  // Entries wowdev documents (M2/.skin): 34, ending at 33 (Mod_Mod2x /
  // Diffuse_EdgeFade_T1_T2). That listing is from 5.0.1 and later clients extend it, so
  // this is the size of the *known* table, not a hard limit — see M2GetPixelShaderID.
  // WotLK runtime 0x8000 (index 0) means "no shader" and is safe to skip. Cata+ index 0 is
  // Combiners_Opaque_Mod2xNA_Alpha (2-tex). Only use the table when the batch can feed it.
  constexpr std::uint16_t kNumM2ShaderEffects = 34;

  //! Whether this batch's shader table entry carries the client's edge fade.
  bool M2GetEdgeFade(std::uint16_t shader_id)
  {
    if (!(shader_id & 0x8000))
    {
      return false;
    }

    std::uint16_t const idx = static_cast<std::uint16_t>(shader_id & 0x7FFF);
    return idx < kNumM2ShaderEffects && effect_index_has_edge_fade(idx);
  }

  std::optional<ModelPixelShader> M2GetPixelShaderID(std::uint16_t texture_count, std::uint16_t shader_id)
  {
    if (shader_id & 0x8000)
    {
      std::uint16_t const idx = static_cast<std::uint16_t>(shader_id & 0x7FFF);

      // Anything past the documented table still has to draw. wowdev's listing is from
      // 5.0.1 and later clients appended entries — this one ships batches on index 34
      // (SPELLS\AURACYANSHORT and friends) — so an unknown index falls back to a
      // single-texture modulate rather than dropping the batch on the floor.
      ModelPixelShader const ps = idx < kNumM2ShaderEffects
        ? pixel_shader_from_effect_index(idx)
        : ModelPixelShader::Combiners_Mod;
      if (combiner_needs_second_texture(ps) && texture_count < 2)
      {
        // WotLK 0x8000 / 1-tex batch: do not draw a 2-tex combiner (OOB tex lookup).
        if (idx == 0)
        {
          return std::nullopt;
        }
        return ModelPixelShader::Combiners_Mod;
      }
      return ps;
    }

    if (texture_count <= 1)
    {
      return (shader_id & 0x70) ? ModelPixelShader::Combiners_Mod
                                : ModelPixelShader::Combiners_Opaque;
    }

    std::uint16_t const lower = static_cast<std::uint16_t>(shader_id & 7);
    if (shader_id & 0x70)
    {
      switch (lower)
      {
        case 0: return ModelPixelShader::Combiners_Mod_Opaque;
        case 3: return ModelPixelShader::Combiners_Mod_Add;
        case 4: return ModelPixelShader::Combiners_Mod_Mod2x;
        case 6: return ModelPixelShader::Combiners_Mod_Mod2xNA;
        case 7: return ModelPixelShader::Combiners_Mod_AddNA;
        default: return ModelPixelShader::Combiners_Mod_Mod;
      }
    }

    switch (lower)
    {
      case 0: return ModelPixelShader::Combiners_Opaque_Opaque;
      case 3: return ModelPixelShader::Combiners_Opaque_AddAlpha;
      case 4: return ModelPixelShader::Combiners_Opaque_Mod2x;
      case 6: return ModelPixelShader::Combiners_Opaque_Mod2xNA;
      case 7: return ModelPixelShader::Combiners_Opaque_AddAlpha;
      default: return ModelPixelShader::Combiners_Opaque_Mod;
    }
  }
}

void ModelRender::computePixelShaderIDs(std::vector<ModelRenderPass>& passes)
{
  for (auto& pass : passes)
  {
    pass.pixel_shader = M2GetPixelShaderID(pass.texture_count, pass.shader_id);

    // Only Diffuse_EdgeFade_* table entries. wowlib flags2 0x8 means "this batch
    // has an EDGF record" (distance/coefficient fade), not the FX-card edgeScan
    // that zeros fragments past ~67°. Applying that scan to EDGF batches hid
    // horizontal tree canopies (mushroom caps) that the client still draws.
    pass.edge_fade = M2GetEdgeFade(pass.shader_id);
  }
}

void ModelRender::initRenderPasses(ModelView const* view, ModelTexUnit const* tex_unit, ModelGeoset const* model_geosets)
{
  _render_passes.clear();

  if (view && tex_unit && model_geosets)
  {
    _render_passes.reserve(view->n_texture_unit);
    for (size_t j = 0; j < view->n_texture_unit; j++)
    {
      size_t geoset = tex_unit[j].submesh;
      if (geoset >= view->n_submesh)
      {
        continue;
      }

      ModelRenderPass pass(tex_unit[j], _model);
      pass.ordering_thingy = model_geosets[geoset].BoundingBox[0].x;

      // wowlib: level extends the 16-bit index_start by (level << 16). Dropping it
      // wrapped Legion+ skins (Broken Isles, etc.) onto the wrong triangles.
      pass.index_start = static_cast<std::uint32_t>(model_geosets[geoset].istart)
                       + (static_cast<std::uint32_t>(model_geosets[geoset].d2) << 16);
      pass.index_count = model_geosets[geoset].icount;
      pass.vertex_start = model_geosets[geoset].vstart;
      pass.vertex_end = pass.vertex_start + model_geosets[geoset].vcount;

      _render_passes.push_back(std::move(pass));
    }

    finalizeRenderPasses(view, model_geosets, _render_passes);
  }

  refreshPassFlags();
}

void ModelRender::finalizeRenderPasses(ModelView const* view, ModelGeoset const* model_geosets, std::vector<ModelRenderPass>& passes)
{
  if (!view || !model_geosets)
  {
    return;
  }

  fixShaderIdBlendOverride(passes);
  fixShaderIDLayer(passes);
  computePixelShaderIDs(passes);

  // wowlib M2Batch.geoset_index is a leftover unused id until BfA, then flags2
  // (0x2 projected, 0x8 EDGF). Treating bit 0x2 as DrawBatchProj on WoD skins
  // stamps their meshes onto MCNK (6du_highmaulraid_arena_elevator).
  bool geoset_index_is_flags2 = _model && _model->_m2_has_edgf;
  if (!geoset_index_is_flags2)
  {
    bool leftover_bits = false;
    bool edgf_bit = false;
    for (auto const& p : passes)
    {
      leftover_bits = leftover_bits || ((p.geoset_index & ~0x000Fu) != 0);
      edgf_bit = edgf_bit || ((p.geoset_index & 0x8u) != 0);
    }
    geoset_index_is_flags2 = edgf_bit && !leftover_bits;
  }
  if (_model)
  {
    _model->_m2_geoset_index_is_flags2 = geoset_index_is_flags2;
  }

  for (auto& pass : passes)
  {
    ModelGeoset const* geoset = nullptr;
    if (pass.submesh < view->n_submesh)
    {
      geoset = &model_geosets[pass.submesh];
    }
    pass.initUVTypes(_model, geoset);
  }

  std::sort(passes.begin(), passes.end());

  dumpRenderPasses(passes);
}

namespace
{
//! Diagnostic dumps get their own file: this build drops std::cout once the GUI is up,
//! and the shared log interleaves mid-line across the loader threads.
std::mutex g_m2_dump_mutex;

void m2_dump_write(std::string const& text)
{
  std::lock_guard<std::mutex> const lock(g_m2_dump_mutex);

  // Next to the executable rather than the process CWD, which depends on how Noggit was
  // launched and made earlier dumps hard to locate.
  static std::ofstream file(
      (QCoreApplication::applicationDirPath() + "/noggit_m2_dump.txt").toStdString()
      , std::ios::out | std::ios::trunc);

  if (file.is_open())
  {
    file << text;
    file.flush();
  }
}

bool m2_dump_matches(Model const* model)
{
  // Diagnostic: NOGGIT_DUMP_M2 narrows the dump to model paths containing that
  // substring. Unset dumps every model (capped), so a plain run still produces data.
  static char const* const filter = std::getenv("NOGGIT_DUMP_M2");

  if (!model)
  {
    return false;
  }

  if (filter && *filter)
  {
    std::string const id = model->file_key().hasFilepath()
      ? model->file_key().filepath()
      : std::to_string(model->file_key().fileDataID());

    return id.find(filter) != std::string::npos;
  }

  return true;
}
}

void ModelRender::dumpParticles() const
{
  if (_model->_particles.empty() || !m2_dump_matches(_model))
  {
    return;
  }

  // Unlike dumpRenderPasses this runs from upload(), after initAnimated, so the emitters
  // are fully parsed by now.
  static int dumped = 0;
  if (++dumped > 5000)
  {
    return;
  }

  std::string const id = _model->file_key().hasFilepath()
    ? _model->file_key().filepath()
    : std::to_string(_model->file_key().fileDataID());

  std::ostringstream out;

  for (std::size_t i = 0; i < _model->_particles.size(); ++i)
  {
    out << "M2 particle '" << id << "' emitter " << i << ": "
        << _model->_particles[i].dump_summary() << "\n";
  }

  m2_dump_write(out.str());
}

void ModelRender::dumpRenderPasses(std::vector<ModelRenderPass> const& passes) const
{
  if (!m2_dump_matches(_model))
  {
    return;
  }

  // Unfiltered runs would otherwise log every doodad in the map.
  static int dumped = 0;
  if (++dumped > 5000)
  {
    return;
  }

  std::string const id = _model->file_key().hasFilepath()
    ? _model->file_key().filepath()
    : std::to_string(_model->file_key().fileDataID());

  // Whether layer 1 can legitimately sample the second UV set: the vertex struct always
  // carries two, but Cata+ models usually leave the second a copy of (or identical to)
  // the first, in which case tu_lookup t2 is meaningless.
  bool any_second = false;
  bool any_distinct = false;
  for (auto const& vertex : _model->_vertices)
  {
    any_second = any_second || vertex.texcoords[1] != glm::vec2(0.f);

    if (vertex.texcoords[1] != vertex.texcoords[0])
    {
      any_distinct = true;
      break;
    }
  }
  char const* const second_uv = any_distinct ? "distinct" : (any_second ? "copy" : "absent");

  std::ostringstream out;

  out << "M2 dump '" << id << "': flags=0x" << std::hex << _model->Flags << std::dec
           << " combiner_combos=" << ((_model->Flags & m2_flag_use_texture_combiner_combos) ? 1 : 0)
           << " waterfall=" << (_model->_has_waterfall_path ? 1 : 0)
           << " edgf=" << (_model->_m2_has_edgf ? 1 : 0)
           << " flags2_field=" << (_model->_m2_geoset_index_is_flags2 ? 1 : 0)
           << " textures=" << _model->_textures.size()
           << " passes=" << passes.size()
           << " second_uv=" << second_uv
           << "\n";

  {
    std::ostringstream lookups;
    for (std::size_t i = 0; i < _model->_texture_unit_lookup.size(); ++i)
    {
      lookups << (i ? "," : "") << _model->_texture_unit_lookup[i];
    }
    out << "  texture_unit_lookup=[" << lookups.str() << "]\n";
  }

  {
    std::ostringstream overrides;
    for (std::size_t i = 0; i < _model->blend_override.size(); ++i)
    {
      overrides << (i ? "," : "") << _model->blend_override[i];
    }
    out << "  blend_override=[" << overrides.str() << "]\n";
  }

  for (std::size_t i = 0; i < passes.size(); ++i)
  {
    ModelRenderPass const& pass = passes[i];
    bool const has_rf = pass.renderflag_index < _model->_render_flags.size();
    ModelRenderFlags const rf = has_rf
      ? _model->_render_flags[pass.renderflag_index]
      : ModelRenderFlags{};

    out << "  pass " << i
             << " submesh=" << pass.submesh
             << " batch_flags=0x" << std::hex << static_cast<int>(pass.flags) << std::dec
             << " geoset_index=" << pass.geoset_index
             << " layer=" << pass.material_layer
             << " tex_count=" << pass.texture_count
             << " shader_id=0x" << std::hex << pass.shader_id << std::dec
             << " pixel_shader=" << (pass.pixel_shader ? static_cast<int>(*pass.pixel_shader) : -1)
             << " edge_fade=" << (pass.edge_fade ? 1 : 0)
             << " blend=" << rf.blend
             << " rf_flags=(unlit=" << rf.flags.unlit
             << ",unfogged=" << rf.flags.unfogged
             << ",two_sided=" << rf.flags.two_sided
             << ",depth_test=" << rf.flags.billboard
             << ",depth_write=" << rf.flags.z_buffered << ")"
             << " tex_combo=" << pass.texture_combo_index
             << " tex=[" << pass.textures[0] << "," << pass.textures[1] << "]"
             << " uv_combo=" << pass.texture_coord_combo_index
             << " tu_lookup=[" << static_cast<int>(pass.tu_lookups[0])
             << "," << static_cast<int>(pass.tu_lookups[1]) << "]"
             << " uv_anim=[" << pass.uv_animations[0] << "," << pass.uv_animations[1] << "]"
             << " transparency=" << pass.transparency_combo_index
             << " projected=" << pass.skin_projected
             << " terrain_follow=" << pass.terrain_follow
             << " after_water=" << pass.sort_after_water
             << " indices=" << pass.index_count
             << " verts=" << (pass.vertex_end - pass.vertex_start)
             << "\n";

    // Every layer, not just the two this pipeline can bind. wowdev: the combo indices in
    // a texture unit are only the base, so layer i reads base + i — which is how the
    // 4-texture sky batches address their day/night set.
    for (int t = 0; t < pass.texture_count && t < 8; ++t)
    {
      std::uint16_t const combo = static_cast<std::uint16_t>(pass.texture_combo_index + t);

      if (combo >= _model->_texture_lookup.size())
      {
        out << "    texture " << t << " lookup " << combo << " out of range\n";
        continue;
      }

      std::uint16_t const weight_combo = static_cast<std::uint16_t>(pass.transparency_combo_index + t);
      float weight = -1.f;

      if (weight_combo < _model->_transparency_lookup.size())
      {
        std::uint16_t const wi = _model->_transparency_lookup[weight_combo];
        if (wi < _model->_transparency.size())
        {
          auto& track = _model->_transparency[wi].trans;
          weight = track.uses(_model->_current_anim_seq)
            ? track.getValue(_model->_current_anim_seq, _model->_anim_time, _model->_global_animtime)
            : -2.f;
        }
      }

      std::uint16_t const slot = _model->_texture_lookup[combo];
      std::string path("<unknown>");

      if (slot < _model->_textureFilenames.size())
      {
        auto const& key = _model->_textureFilenames[slot];
        path = key.hasFilepath() ? key.filepath() : std::to_string(key.fileDataID());
      }

      int const wrap = slot < _model->_texture_flags.size() ? _model->_texture_flags[slot] : -1;

      // weight -1: no such track; -2: the track exists but has no keys for this sequence.
      out << "    texture " << t << " slot=" << slot << " wrap=" << wrap
          << " weight=" << weight
          << " path='" << path << "'\n";
    }
  }

  m2_dump_write(out.str());
}

void ModelRender::refreshPassFlags()
{
  _has_transparent_passes = false;
  _has_projected_passes = false;
  _has_terrain_follow_passes = false;
  _composites_over_water = false;
  bool any_opaque = false;
  bool any_kelp = false;
  bool any_fx_alpha = false;

  auto scan = [&](std::vector<ModelRenderPass> const& passes)
  {
    for (auto const& pass : passes)
    {
      if (pass.skin_projected)
      {
        _has_projected_passes = true;
        any_fx_alpha = true;
      }
      if (pass.terrain_follow)
      {
        _has_terrain_follow_passes = true;
        any_fx_alpha = true;
      }
      if (m2_render_pass_matches_filter(pass, M2PassFilter::Transparent)
          || m2_render_pass_matches_filter(pass, M2PassFilter::Projected))
      {
        _has_transparent_passes = true;
      }

      if (pass.skin_projected || pass.renderflag_index >= _model->_render_flags.size())
      {
        continue;
      }
      auto const& rf = _model->_render_flags[pass.renderflag_index];
      if (rf.blend < static_cast<uint16_t>(M2Blend::Alpha))
      {
        any_opaque = true;
        continue;
      }
      bool const fx_volume = rf.flags.unlit && rf.flags.two_sided;
      if (!fx_volume && rf.flags.z_buffered)
      {
        any_kelp = true;
      }
      else
      {
        any_fx_alpha = true;
      }
    }
  };

  scan(_render_passes);

  _composites_over_water = any_fx_alpha && !any_kelp && !any_opaque;
}

void ModelRender::drawInstancePasses(OpenGL::Scoped::use_program& m2_shader
    , OpenGL::M2RenderState& model_render_state
    , std::vector<glm::mat4x4> const& instances
    , std::vector<ModelRenderPass>& passes
    , GLuint ibo
    , M2PassFilter pass_filter
    , bool shadow_depth_pass
    , bool skip_projected
    , bool skip_terrain_follow
)
{
  OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> indices_binder(ibo);

  for (ModelRenderPass& p : passes)
  {
    if (!m2_render_pass_matches_filter(p, pass_filter))
    {
      continue;
    }
    if (skip_projected && p.skin_projected)
    {
      continue;
    }
    if (skip_terrain_follow && p.terrain_follow)
    {
      continue;
    }

    if (static_cast<std::size_t>(p.index_start) + p.index_count > _model->_indices.size())
    {
      LogError << "M2 index range out of buffer '" << _model->_file_key.stringRepr()
               << "' start=" << p.index_start << " count=" << p.index_count
               << " indices=" << _model->_indices.size() << std::endl;
      continue;
    }

    if (_model->animBones && !p.skin_projected && !p.terrain_follow)
    {
      gl.activeTexture(GL_TEXTURE0);
      gl.bindTexture(GL_TEXTURE_BUFFER, _bone_matrices_buf_tex);
      m2_shader.uniform("anim_bones", true);
    }
    else
    {
      m2_shader.uniform("anim_bones", false);
    }

    if (p.prepareDraw(m2_shader, _model, model_render_state, nullptr, shadow_depth_pass))
    {
      if (shadow_depth_pass)
      {
        gl.disable(GL_BLEND);
        gl.depthMask(GL_TRUE);
        model_render_state.blend = OpenGL::m2_blend_state_unknown;
        model_render_state.z_buffered = false;
      }
      gl.drawElementsInstanced(GL_TRIANGLES
                              , p.index_count
                              , GL_UNSIGNED_SHORT
                              , reinterpret_cast<void*>(p.index_start * sizeof(GLushort))
                              , static_cast<GLsizei>(instances.size()));
    }
  }
}

bool ModelRender::drawProjectedDecals(glm::mat4x4 const& model_view
    , glm::mat4x4 const& projection
    , std::vector<glm::mat4x4> const& instances
    , World* world
    , M2PassFilter pass_filter
)
{
  if (!world || instances.empty() || !_has_projected_passes)
  {
    return false;
  }

  OpenGL::program* prog = projected_decal_program(_model->_context);
  if (!prog)
  {
    return false;
  }

  bool submitted = false;
  GLint prev_depth_func = GL_LESS;
  gl.getIntegerv(GL_DEPTH_FUNC, &prev_depth_func);

  try
  {
    OpenGL::Scoped::vao_binder const vao(_decal_vao);
    OpenGL::Scoped::use_program decal(*prog);

    {
      OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const vb(_decal_vbo);
      decal.attrib("position", 3, GL_FLOAT, GL_FALSE, sizeof(ProjectedDecalVert)
                  , reinterpret_cast<void*>(offsetof(ProjectedDecalVert, position)));
      decal.attrib("uv", 2, GL_FLOAT, GL_FALSE, sizeof(ProjectedDecalVert)
                  , reinterpret_cast<void*>(offsetof(ProjectedDecalVert, uv)));
    }

    decal.uniform("model_view", model_view);
    decal.uniform("projection", projection);
    decal.uniform("tex", 0);

    gl.enable(GL_DEPTH_TEST);
    gl.depthFunc(GL_LEQUAL);
    gl.depthMask(GL_FALSE);
    gl.disable(GL_CULL_FACE);
    gl.enable(GL_POLYGON_OFFSET_FILL);
    gl.polygonOffset(-1.f, -1.f);

    auto lookup_tex_anim = [&](std::uint16_t combo) -> glm::mat4x4
    {
      static glm::mat4x4 const unit(1.f);
      if (combo >= _model->_texture_animation_lookups.size())
      {
        return unit;
      }
      int16_t const idx = _model->_texture_animation_lookups[combo];
      if (idx < 0 || static_cast<std::size_t>(idx) >= _model->_texture_animations.size())
      {
        return unit;
      }
      return _model->_texture_animations[static_cast<std::size_t>(idx)].mat;
    };

    auto bind_pass_texture = [&](ModelRenderPass const& p) -> bool
    {
      if (p.texture_count < 1)
      {
        return false;
      }
      uint16_t tex = p.textures[0];
      if (!_model->_texture_lookup.empty())
      {
        if (tex >= _model->_texture_lookup.size())
        {
          return false;
        }
        tex = _model->_texture_lookup[tex];
      }
      if (tex >= _model->_textures.size())
      {
        return false;
      }

      blp_texture* texture = nullptr;
      if (tex < _model->_specialTextures.size() && _model->_specialTextures[tex] != -1)
      {
        auto const it = _model->_replaceTextures.find(
            static_cast<std::size_t>(_model->_specialTextures[tex]));
        if (it == _model->_replaceTextures.end())
        {
          return false;
        }
        texture = it->second.get();
      }
      else
      {
        texture = _model->_textures[tex].get();
      }
      if (!texture)
      {
        return false;
      }
      texture->upload();
      if (texture->array_index() < 0 || texture->texture_array() == 0)
      {
        return false;
      }
      gl.activeTexture(GL_TEXTURE0);
      gl.bindTexture(GL_TEXTURE_2D_ARRAY, texture->texture_array());
      decal.uniform("tex_index", texture->array_index());
      return true;
    };

    for (ModelRenderPass& p : _render_passes)
    {
      if (!p.skin_projected || !m2_render_pass_matches_filter(p, pass_filter))
      {
        continue;
      }
      if (p.submesh < _model->showGeosets.size() && !_model->showGeosets[p.submesh])
      {
        continue;
      }
      if (!bind_pass_texture(p))
      {
        continue;
      }

      ProjectedDecalUvMap const uv_map = make_projected_uv_map(
          _model, p.index_start, p.index_count, p.vertex_start, p.vertex_end);
      if (!uv_map.valid)
      {
        continue;
      }

      glm::vec4 mesh_color(1.f);
      int const anim_seq = _model->_current_anim_seq;
      if (p.color_index != -1 && p.color_index < static_cast<int>(_model->_colors.size()))
      {
        auto& col = _model->_colors[static_cast<std::size_t>(p.color_index)];
        if (col.color.uses(anim_seq))
        {
          glm::vec3 c = col.color.getValue(
              anim_seq, _model->_anim_time, _model->_global_animtime);
          mesh_color = glm::vec4(c, mesh_color.a);
        }
        if (col.opacity.uses(anim_seq))
        {
          mesh_color.a = col.opacity.getValue(
              anim_seq, _model->_anim_time, _model->_global_animtime);
        }
      }
      if (p.transparency_combo_index != 0xFFFF
          && p.transparency_combo_index < _model->_transparency_lookup.size())
      {
        std::size_t const tlookup = _model->_transparency_lookup[p.transparency_combo_index];
        if (tlookup < _model->_transparency.size())
        {
          auto& transparency(_model->_transparency[tlookup].trans);
          if (transparency.uses(anim_seq))
          {
            mesh_color.a *= transparency.getValue(
                anim_seq, _model->_anim_time, _model->_global_animtime);
          }
        }
      }
      mesh_color.a *= _model->trans;
      if (mesh_color.a <= 0.01f)
      {
        continue;
      }
      decal.uniform("mesh_color", mesh_color);
      decal.uniform("tex_matrix", lookup_tex_anim(p.uv_animations[0]));

      int premul = 0;
      apply_projected_decal_blend(p.blend_mode, premul);
      decal.uniform("premultiply", premul);

      for (glm::mat4x4 const& xform : instances)
      {
        glm::vec3 aabb_min;
        glm::vec3 aabb_max;
        projected_decal_world_aabb(_model, xform, p.index_start, p.index_count
                                  , p.vertex_start, p.vertex_end, aabb_min, aabb_max);
        if (!(aabb_min.x <= aabb_max.x))
        {
          continue;
        }

        ProjectedDecalCacheKey key;
        key.transform_hash = hash_transform_mat4(xform);
        key.index_start = p.index_start;
        collect_projected_decal_chunk_key(world, aabb_min, aabb_max, key);

        ProjectedDecalCacheEntry* cached = nullptr;
        for (auto& entry : _decal_cache)
        {
          if (projected_decal_cache_hit(entry, key))
          {
            cached = &entry;
            break;
          }
        }

        if (!cached)
        {
          ProjectedDecalCacheEntry fresh;
          fresh.key = key;
          stamp_projected_decal_on_terrain(world, xform, uv_map, aabb_min, aabb_max
                                          , fresh.verts, fresh.indices, fresh.key);
          if (fresh.indices.empty())
          {
            continue;
          }
          if (_decal_cache.size() >= 48)
          {
            _decal_cache.erase(_decal_cache.begin());
          }
          _decal_cache.push_back(std::move(fresh));
          cached = &_decal_cache.back();
        }

        if (!cached || cached->indices.empty())
        {
          continue;
        }

        {
          OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const vb(_decal_vbo);
          gl.bufferData(GL_ARRAY_BUFFER
                       , cached->verts.size() * sizeof(ProjectedDecalVert)
                       , cached->verts.data()
                       , GL_STREAM_DRAW);
        }
        {
          OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> const ib(_decal_ibo);
          gl.bufferData(GL_ELEMENT_ARRAY_BUFFER
                       , cached->indices.size() * sizeof(std::uint32_t)
                       , cached->indices.data()
                       , GL_STREAM_DRAW);
          gl.drawElements(GL_TRIANGLES
                         , static_cast<GLsizei>(cached->indices.size())
                         , GL_UNSIGNED_INT
                         , nullptr);
        }
        submitted = true;
      }
    }
  }
  catch (std::exception const& e)
  {
    LogError << "projected decal draw failed for '" << _model->file_key().stringRepr()
             << "': " << e.what() << std::endl;
    submitted = false;
  }

  gl.depthFunc(prev_depth_func);
  return submitted;
}

bool ModelRender::drawTerrainFollowMeshes(OpenGL::Scoped::use_program& m2_shader
    , OpenGL::M2RenderState& model_render_state
    , std::vector<glm::mat4x4> const& instances
    , World* world
    , M2PassFilter pass_filter
    , bool shadow_depth_pass
)
{
  if (!world || instances.empty() || !_has_terrain_follow_passes || shadow_depth_pass
      || _model->_vertices.empty())
  {
    return false;
  }

  bool any_pass = false;
  for (ModelRenderPass const& p : _render_passes)
  {
    if (p.terrain_follow && m2_render_pass_matches_filter(p, pass_filter))
    {
      any_pass = true;
      break;
    }
  }
  if (!any_pass)
  {
    return false;
  }

  bool submitted = false;
  OpenGL::Scoped::vao_binder const vao(_decal_vao);

  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const vb(_decal_vbo);
    m2_shader.attrib("pos", 3, GL_FLOAT, GL_FALSE, sizeof(ModelVertex), 0);
    m2_shader.attribi("bones_weight", 4, GL_UNSIGNED_BYTE, sizeof(ModelVertex)
                     , reinterpret_cast<void*>(sizeof(glm::vec3)));
    m2_shader.attribi("bones_indices", 4, GL_UNSIGNED_BYTE, sizeof(ModelVertex)
                     , reinterpret_cast<void*>(sizeof(glm::vec3) + 4));
    m2_shader.attrib("normal", 3, GL_FLOAT, GL_FALSE, sizeof(ModelVertex)
                    , reinterpret_cast<void*>(sizeof(glm::vec3) + 8));
    m2_shader.attrib("texcoord1", 2, GL_FLOAT, GL_FALSE, sizeof(ModelVertex)
                    , reinterpret_cast<void*>(sizeof(glm::vec3) * 2 + 8));
    m2_shader.attrib("texcoord2", 2, GL_FLOAT, GL_FALSE, sizeof(ModelVertex)
                    , reinterpret_cast<void*>(sizeof(glm::vec3) * 2 + 8 + sizeof(glm::vec2)));
  }
  {
    OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const tb(_transform_buffer);
    m2_shader.attrib("transform", 0, 1);
  }

  m2_shader.uniform("anim_bones", false);
  gl.enable(GL_POLYGON_OFFSET_FILL);
  gl.polygonOffset(-1.f, -1.f);

  OpenGL::Scoped::buffer_binder<GL_ELEMENT_ARRAY_BUFFER> const ib(_indices_buffer);

  for (glm::mat4x4 const& xform : instances)
  {
    glm::vec3 aabb_min(std::numeric_limits<float>::max());
    glm::vec3 aabb_max(std::numeric_limits<float>::lowest());
    for (ModelVertex const& v : _model->_vertices)
    {
      glm::vec3 const w = glm::vec3(xform * glm::vec4(v.position, 1.f));
      aabb_min = glm::min(aabb_min, w);
      aabb_max = glm::max(aabb_max, w);
    }

    ProjectedDecalCacheKey key;
    key.transform_hash = hash_transform_mat4(xform);
    key.index_start = 0;
    collect_projected_decal_chunk_key(world, aabb_min, aabb_max, key);

    MeshFollowCacheEntry* cached = nullptr;
    for (auto& entry : _follow_cache)
    {
      if (projected_decal_cache_hit(entry.key, key))
      {
        cached = &entry;
        break;
      }
    }

    if (!cached)
    {
      MeshFollowCacheEntry fresh;
      fresh.key = key;
      follow_m2_vertices_to_terrain(world, xform, _model->_vertices, fresh.verts, fresh.key);
      fresh.key.transform_hash = key.transform_hash;
      fresh.key.index_start = 0;
      if (fresh.verts.empty())
      {
        continue;
      }
      if (_follow_cache.size() >= 48)
      {
        _follow_cache.erase(_follow_cache.begin());
      }
      _follow_cache.push_back(std::move(fresh));
      cached = &_follow_cache.back();
    }

    {
      OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const vb(_decal_vbo);
      gl.bufferData(GL_ARRAY_BUFFER
                   , cached->verts.size() * sizeof(ModelVertex)
                   , cached->verts.data()
                   , GL_STREAM_DRAW);
    }
    {
      OpenGL::Scoped::buffer_binder<GL_ARRAY_BUFFER> const tb(_transform_buffer);
      gl.bufferData(GL_ARRAY_BUFFER, sizeof(glm::mat4x4), glm::value_ptr(xform), GL_DYNAMIC_DRAW);
    }

    for (ModelRenderPass& p : _render_passes)
    {
      if (!p.terrain_follow || !m2_render_pass_matches_filter(p, pass_filter))
      {
        continue;
      }
      if (static_cast<std::size_t>(p.index_start) + p.index_count > _model->_indices.size())
      {
        continue;
      }
      if (p.prepareDraw(m2_shader, _model, model_render_state, nullptr, shadow_depth_pass))
      {
        gl.enable(GL_POLYGON_OFFSET_FILL);
        gl.polygonOffset(-1.f, -1.f);
        gl.drawElementsInstanced(GL_TRIANGLES
                                , p.index_count
                                , GL_UNSIGNED_SHORT
                                , reinterpret_cast<void*>(p.index_start * sizeof(GLushort))
                                , 1);
        p.afterDraw(model_render_state);
        submitted = true;
      }
    }
  }

  gl.disable(GL_POLYGON_OFFSET_FILL);
  return submitted;
}

void ModelRender::updateBoneMatrices()
{
  {
    OpenGL::Scoped::buffer_binder<GL_TEXTURE_BUFFER> const binder (_bone_matrices_buffer);
    gl.bufferSubData(GL_TEXTURE_BUFFER, 0, _model->bone_matrices.size() * sizeof(glm::mat4x4), _model->bone_matrices.data());
  }
}

// ModelRenderPass


ModelRenderPass::ModelRenderPass(ModelTexUnit const& tex_unit, Model* m)
    : ModelTexUnit(tex_unit)
    , blend_mode(m->_render_flags[renderflag_index].blend)
{
}

bool ModelRenderPass::prepareDraw(OpenGL::Scoped::use_program& m2_shader, Model *m, OpenGL::M2RenderState& model_render_state, M2TerrainGroundBind const* terrain_ground, bool shadow_depth_pass)
{
  if (submesh < m->showGeosets.size() && !m->showGeosets[submesh])
  {
    return false;
  }
  if (!pixel_shader || renderflag_index >= m->_render_flags.size())
  {
    return false;
  }

  // COLOUR
  // Get the colour and transparency and check that we should even render
  glm::vec4 mesh_color = glm::vec4(1.0f, 1.0f, 1.0f, m->trans); // ??

  auto const& renderflag(m->_render_flags[renderflag_index]);

  // RGB and opacity are independent tracks. itk_lightning_exterior stores
  // static RGB on sequence 0 and the strike pulse on opacity of other Stand
  // variations — gating opacity on color.uses(seq) left the mesh at alpha 1.
  int const anim_seq = m->_current_anim_seq;
  if (color_index != -1 && color_index < static_cast<int>(m->_colors.size()))
  {
    auto& col = m->_colors[static_cast<std::size_t>(color_index)];
    bool const has_rgb = col.color.uses(anim_seq);
    bool const has_opacity = col.opacity.uses(anim_seq);
    if (has_rgb)
    {
      ::glm::vec3 c (col.color.getValue (anim_seq, m->_anim_time, m->_global_animtime));
      mesh_color.x = c.x; mesh_color.y = c.y; mesh_color.z = c.z;
    }
    if (has_opacity)
    {
      mesh_color.w = col.opacity.getValue (anim_seq, m->_anim_time, m->_global_animtime);
    }
  }

  // opacity. Same sequence as the colour track above: hardcoding slot 0 read the wrong
  // per-sequence track whenever the model was not playing its first sequence, so geosets
  // that should have faded out stayed fully opaque and every frame of a flipbook showed
  // at once. Global-sequence tracks still remap to slot 0 inside M2Value.
  if (transparency_combo_index != 0xFFFF && transparency_combo_index < m->_transparency_lookup.size())
  {
    auto& transparency (m->_transparency[m->_transparency_lookup[transparency_combo_index]].trans);
    if (transparency.uses (anim_seq))
    {
      mesh_color.w = mesh_color.w * transparency.getValue(anim_seq, m->_anim_time, m->_global_animtime);
    }
  }

  // Only skip when the combined opacity is actually zero. Requiring a live color
  // track (the old emissive_color.w test) dropped leaf/canopy batches whose
  // color_index points at empty or off-sequence tracks — they should render at
  // the default white/1.0 tint, which is how the client treats a missing track.
  if (mesh_color.w <= 0.f)
  {
    return false;
  }

  if (shadow_depth_pass && (m2_blend_is_transparent(renderflag.blend) || skin_projected))
  {
    return false;
  }


  if (model_render_state.blend != renderflag.blend)
  {
    if (!shadow_depth_pass)
    {
      switch (static_cast<M2Blend>(renderflag.blend))
      {
        default:
        case M2Blend::Opaque:
        case M2Blend::Alpha_Key:
          gl.disable(GL_BLEND);
          break;
        case M2Blend::Alpha:
          gl.enable(GL_BLEND);
          gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
          break;
        case M2Blend::No_Add_Alpha:
          gl.enable(GL_BLEND);
          gl.blendFunc(GL_ONE, GL_ONE);
          break;
        case M2Blend::Add:
          gl.enable(GL_BLEND);
          gl.blendFunc(GL_SRC_ALPHA, GL_ONE);
          break;
        case M2Blend::Mod:
          gl.enable(GL_BLEND);
          gl.blendFunc(GL_DST_COLOR, GL_ZERO);
          break;
        case M2Blend::Mod2x:
          gl.enable(GL_BLEND);
          gl.blendFunc(GL_DST_COLOR, GL_SRC_COLOR);
          break;
        case M2Blend::Blend_Add:
          gl.enable(GL_BLEND);
          gl.blendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
          break;
      }
    }

    m2_shader.uniform("blend_mode", static_cast<int>(renderflag.blend));

    // The depth-only pass applies no blend state, so recording the mode as applied
    // would let a later color pass with the same M2BLEND skip glEnable/glBlendFunc.
    model_render_state.blend = shadow_depth_pass ? OpenGL::m2_blend_state_unknown
                                                 : renderflag.blend;
  }

  if (model_render_state.backface_cull != !renderflag.flags.two_sided)
  {
    if (renderflag.flags.two_sided)
    {
      gl.disable(GL_CULL_FACE);
    }
    else
    {
      gl.enable(GL_CULL_FACE);
    }

    model_render_state.backface_cull = !renderflag.flags.two_sided;
  }

  // Always depth-test so doodads do not draw through terrain. Projected decals
  // skip depth *write* and share the transparent stage with fog; they must
  // test against the opaque z-buffer or every 0x4 card paints through hills.
  if (!shadow_depth_pass)
  {
    if (!model_render_state.depth_test)
    {
      gl.enable(GL_DEPTH_TEST);
      model_render_state.depth_test = true;
    }

    // Depth write: Opaque/Alpha_Key write so solid M2s occlude. Alpha+ does not,
    // except the kelp-through-water hack (force_alpha_depth_write) and only when
    // wowlib MaterialFlags::DepthWrite (0x10, z_buffered) is set.
    // Unlit + two-sided *transparent* (or tiny) cards are smoke/mist — never write z.
    bool const no_depth_write = [&]() {
      if (skin_projected || terrain_follow || sort_after_water)
      {
        return true;
      }
      if (renderflag.blend >= static_cast<uint16_t>(M2Blend::No_Add_Alpha))
      {
        return true;
      }
      if (renderflag.blend >= static_cast<uint16_t>(M2Blend::Alpha))
      {
        return !(model_render_state.force_alpha_depth_write && renderflag.flags.z_buffered);
      }
      return false;
    }();
    if (model_render_state.z_buffered != no_depth_write)
    {
      gl.depthMask(no_depth_write ? GL_FALSE : GL_TRUE);
      model_render_state.z_buffered = no_depth_write;
    }
  }

  if (!model_render_state.force_unfogged
      && model_render_state.unfogged != renderflag.flags.unfogged)
  {
    m2_shader.uniform("unfogged", (int)renderflag.flags.unfogged);
    model_render_state.unfogged = renderflag.flags.unfogged;
  }

  if (model_render_state.unlit != renderflag.flags.unlit)
  {
    m2_shader.uniform("unlit", (int)renderflag.flags.unlit);
    model_render_state.unlit = renderflag.flags.unlit;
  }

  // Descending so layer 0 is bound last and leaves GL_TEXTURE1 current, as before.
  int const bound_layers = std::min<int>(texture_count, ModelRenderPass::max_layers);

  for (int layer = bound_layers - 1; layer >= 0; --layer)
  {
    bindTexture(static_cast<std::size_t>(layer), m, model_render_state, m2_shader, terrain_ground);
  }

  static char const* const tu_uniform_names[ModelRenderPass::max_layers] =
    { "tex_unit_lookup_1", "tex_unit_lookup_2", "tex_unit_lookup_3", "tex_unit_lookup_4" };

  for (int layer = 0; layer < ModelRenderPass::max_layers; ++layer)
  {
    GLint const tu = static_cast<GLint>(tu_lookups[layer]);

    if (model_render_state.tex_unit_lookups[layer] != tu)
    {
      m2_shader.uniform(tu_uniform_names[layer], tu);
      model_render_state.tex_unit_lookups[layer] = tu;
    }
  }

  // No UV clamping from wowlib's M2Texture.flags (0x1 wrap X, 0x2 wrap Y). Emulating it
  // in the shader clamped roughly 60% of this client's M2 textures — flags 0 is by far
  // the most common value — and the model it was added for turned out to set every wrap
  // bit, so the clamp did nothing there. Noggit keeps BLPs in shared texture arrays and
  // cannot set per-texture sampler state, so honouring the flags properly needs the
  // sampler, not the fragment shader. _texture_flags is still parsed for the M2 dump.
  GLint const want_edge_fade = edge_fade ? 1 : 0;

  if (model_render_state.edge_fade != want_edge_fade)
  {
    m2_shader.uniform("edge_fade", want_edge_fade);
    model_render_state.edge_fade = want_edge_fade;
  }

  static const glm::mat4x4 unit(glm::mat4x4(1));
  auto lookup_tex_anim = [&](std::uint16_t combo) -> glm::mat4x4 const&
  {
    if (combo >= m->_texture_animation_lookups.size())
    {
      return unit;
    }
    int16_t const idx = m->_texture_animation_lookups[combo];
    if (idx < 0 || static_cast<std::size_t>(idx) >= m->_texture_animations.size())
    {
      return unit;
    }
    return m->_texture_animations[static_cast<std::size_t>(idx)].mat;
  };
  auto with_waterfall_fallback = [&](glm::mat4x4 const& src) -> glm::mat4x4 const&
  {
    if (!m->_has_waterfall_path)
    {
      return src;
    }
    // WFV models use a separate client shader; TextureAnim is often identity.
    if (std::abs(src[3][0]) > 1e-4f || std::abs(src[3][1]) > 1e-4f)
    {
      return src;
    }
    return m->_waterfall_uv_mat;
  };
  static char const* const tex_matrix_names[ModelRenderPass::max_layers] =
    { "tex_matrix_1", "tex_matrix_2", "tex_matrix_3", "tex_matrix_4" };

  for (int layer = 0; layer < ModelRenderPass::max_layers; ++layer)
  {
    m2_shader.uniform(tex_matrix_names[layer]
                     , layer < bound_layers
                         ? with_waterfall_fallback(lookup_tex_anim(uv_animations[layer]))
                         : unit);
  }


  GLint ps = static_cast<GLint>(pixel_shader.value());
  if (model_render_state.pixel_shader != ps)
  {
    m2_shader.uniform("pixel_shader", ps);
    model_render_state.pixel_shader = ps;
  }

  m2_shader.uniform("mesh_color_in", mesh_color);

  // Projected batches keep the model's own BLP/UVs.
  m2_shader.uniform("terrain_uv_mask", 0);

  if (skin_projected && !shadow_depth_pass)
  {
    // Projected glow cards (6fx_fire_grassline): disk M2BLEND is often Alpha
    // with a 2/3-tex combiner. Combiners_Mod_Mod * a black second layer paints
    // an opaque plate. One-tex Mod + Add makes black RGB add nothing.
    gl.enable(GL_BLEND);
    if (index_count <= 12)
    {
      // Small glow cards (6fx_fire_grassline): Add so a black second layer
      // does not paint an opaque plate.
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE);
      m2_shader.uniform("blend_mode", static_cast<int>(M2Blend::Add));
      model_render_state.blend = static_cast<uint16_t>(M2Blend::Add);
    }
    else
    {
      // Large projected sheets (8fx_decalblowingsand): Alpha over terrain.
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      m2_shader.uniform("blend_mode", static_cast<int>(M2Blend::Alpha));
      model_render_state.blend = static_cast<uint16_t>(M2Blend::Alpha);
    }
    m2_shader.uniform("pixel_shader", static_cast<int>(ModelPixelShader::Combiners_Mod));
    model_render_state.pixel_shader = static_cast<int>(ModelPixelShader::Combiners_Mod);

    gl.disable(GL_CULL_FACE);
    model_render_state.backface_cull = false;

    gl.enable(GL_POLYGON_OFFSET_FILL);
    gl.polygonOffset(-2.f, -2.f);
  }
  else if (sort_after_water && !shadow_depth_pass)
  {
    // Splash/waterfall/smoke cards are often Opaque or Combiners_Opaque on
    // disk. Use tex alpha so the liquid already in the color buffer shows
    // through; never write depth (that punches holes in the water plane).
    if (renderflag.blend <= static_cast<uint16_t>(M2Blend::Alpha_Key))
    {
      gl.enable(GL_BLEND);
      gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      m2_shader.uniform("blend_mode", static_cast<int>(M2Blend::Alpha));
      model_render_state.blend = static_cast<uint16_t>(M2Blend::Alpha);
    }
    if (!pixel_shader.has_value()
        || *pixel_shader == ModelPixelShader::Combiners_Opaque
        || *pixel_shader == ModelPixelShader::Combiners_Opaque_Opaque)
    {
      m2_shader.uniform("pixel_shader", static_cast<int>(ModelPixelShader::Combiners_Mod));
      model_render_state.pixel_shader = static_cast<int>(ModelPixelShader::Combiners_Mod);
    }

    gl.disable(GL_POLYGON_OFFSET_FILL);
  }
  else if (!shadow_depth_pass)
  {
    gl.disable(GL_POLYGON_OFFSET_FILL);
  }

  static int draw_states_logged = 0;
  if (!_draw_state_logged && m2_dump_matches(m) && ++draw_states_logged <= 2000)
  {
    _draw_state_logged = true;

    std::string const model_id = m->file_key().hasFilepath()
      ? m->file_key().filepath()
      : std::to_string(m->file_key().fileDataID());

    GLboolean blend_on = GL_FALSE;
    GLint src = 0;
    GLint dst = 0;
    gl.getBooleanv(GL_BLEND, &blend_on);
    gl.getIntegerv(GL_BLEND_SRC_ALPHA, &src);
    gl.getIntegerv(GL_BLEND_DST_ALPHA, &dst);

    // A flipbook card subdivides its atlas with the TextureAnim scale and steps through
    // cells with its translation. If these read as identity the whole sheet is on screen.
    auto const& uv1 = with_waterfall_fallback(lookup_tex_anim(uv_animations[0]));
    auto const& uv2 = texture_count > 1 ? with_waterfall_fallback(lookup_tex_anim(uv_animations[1])) : unit;

    // Does an identity matrix mean "the model asked for no transform" (lookup entry -1)
    // or "we failed to resolve one"? Print the combo index and what it resolves to.
    auto const resolved = [&](std::uint16_t combo) -> int
    {
      return combo < m->_texture_animation_lookups.size()
        ? m->_texture_animation_lookups[combo]
        : -99;
    };

    std::ostringstream anim_lookup;
    for (std::size_t i = 0; i < m->_texture_animation_lookups.size(); ++i)
    {
      anim_lookup << (i ? "," : "") << m->_texture_animation_lookups[i];
    }

    std::size_t billboard_bones = 0;
    for (auto const& bone : m->bones)
    {
      billboard_bones += bone.is_billboarded() ? 1 : 0;
    }

    std::ostringstream out;
    out << "M2 draw '" << model_id << "'"
        << " submesh=" << submesh
        << " layer=" << material_layer
        << " bones=" << m->bones.size()
        << " billboard_bones=" << billboard_bones
        << " tex_count=" << texture_count
        << " tex_anims=" << m->_texture_animations.size()
        << " anim_lookup=[" << anim_lookup.str() << "]"
        << " uv1=" << uv_animations[0] << "->" << resolved(uv_animations[0])
        << " uv2=" << uv_animations[1] << "->" << resolved(uv_animations[1])
        << " uv1_scale=(" << uv1[0][0] << "," << uv1[1][1] << ")"
        << " uv1_off=(" << uv1[3][0] << "," << uv1[3][1] << ")"
        << " uv2_scale=(" << uv2[0][0] << "," << uv2[1][1] << ")"
        << " uv2_off=(" << uv2[3][0] << "," << uv2[3][1] << ")"
        << " edge_fade=" << (edge_fade ? 1 : 0)
        << " disk_blend=" << renderflag.blend
        << " state_blend=" << model_render_state.blend
        << " GL_BLEND=" << static_cast<int>(blend_on)
        << " func=0x" << std::hex << src << "/0x" << dst << std::dec
        << " pixel_shader=" << model_render_state.pixel_shader
        << " mesh_alpha=" << mesh_color.w
        << " unlit=" << renderflag.flags.unlit
        << " unfogged=" << renderflag.flags.unfogged
        << " two_sided=" << renderflag.flags.two_sided
        << " projected=" << skin_projected
        << " after_water=" << sort_after_water
        << " shadow=" << shadow_depth_pass
        << "\n";

    m2_dump_write(out.str());
  }

  return true;
}

void ModelRenderPass::afterDraw(OpenGL::M2RenderState& model_render_state)
{
  gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  // The cached mode must not outlive the state it describes. Leaving it set here made
  // prepareDraw skip glBlendFunc for the next pass carrying the same M2BLEND, so an
  // additive batch (soul river, glow cards) drew alpha-blended and its black texels
  // painted an opaque plate instead of adding nothing.
  model_render_state.blend = OpenGL::m2_blend_state_unknown;
}

namespace
{
  char const* tex_index_uniform_name(std::size_t layer)
  {
    static char const* const names[ModelRenderPass::max_layers] =
      { "tex1_index", "tex2_index", "tex3_index", "tex4_index" };

    return names[std::min<std::size_t>(layer, ModelRenderPass::max_layers - 1)];
  }
}

void ModelRenderPass::bindTexture(size_t index, Model* m, OpenGL::M2RenderState& model_render_state, OpenGL::Scoped::use_program& m2_shader, M2TerrainGroundBind const* terrain_ground)
{
  (void)terrain_ground;

  if (index >= static_cast<std::size_t>(ModelRenderPass::max_layers) || textures[index] >= m->_texture_lookup.size())
  {
    return;
  }

  uint16_t tex = m->_texture_lookup[textures[index]];

  if (tex >= m->_specialTextures.size() || tex >= m->_textures.size())
  {
    return;
  }

  if (m->_specialTextures[tex] == -1)
  {
    auto& texture = m->_textures[tex];
    texture->upload();
    GLuint tex_array = texture->texture_array();
    int tex_index = texture->array_index();

    gl.activeTexture(static_cast<GLenum>(GL_TEXTURE0 + index + 1));
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, tex_array);
    /*
    if (model_render_state.tex_arrays[index] != tex_array)
    {
      gl.activeTexture(GL_TEXTURE0 + index + 1);
      gl.bindTexture(GL_TEXTURE_2D_ARRAY, tex_array);
      model_render_state.tex_arrays[index] = tex_array;
    }


    if (model_render_state.tex_indices[index] != tex_index)
    {
      m2_shader.uniform(tex_index_uniform_name(index), tex_index);
      model_render_state.tex_indices[index] = tex_index;
    }

          */

    m2_shader.uniform(tex_index_uniform_name(index), tex_index);
    model_render_state.tex_indices[index] = tex_index;

  }
  else
  {
    auto const repl_key = static_cast<std::size_t>(m->_specialTextures[tex]);
    auto const it = m->_replaceTextures.find(repl_key);
    if (it == m->_replaceTextures.end())
	{
	  LogError << "model: special texture replacement missing for type " << m->_specialTextures[tex] << " "
               << m->file_key().stringRepr() << std::endl;
	  return;
	}

    auto& texture = it->second;
    texture->upload();
    GLuint tex_array = texture->texture_array();
    int tex_index = texture->array_index();

    gl.activeTexture(static_cast<GLenum>(GL_TEXTURE0 + index + 1));
    gl.bindTexture(GL_TEXTURE_2D_ARRAY, tex_array);

    /*
    if (model_render_state.tex_arrays[index] != tex_array)
    {
      gl.activeTexture(GL_TEXTURE0 + index + 1);
      gl.bindTexture(GL_TEXTURE_2D_ARRAY, tex_array);
      model_render_state.tex_arrays[index] = tex_array;
    }

    if (model_render_state.tex_indices[index] != tex_index)
    {
      m2_shader.uniform(tex_index_uniform_name(index), tex_index);
      model_render_state.tex_indices[index] = tex_index;
    }

          */

    m2_shader.uniform(tex_index_uniform_name(index), tex_index);
    model_render_state.tex_indices[index] = tex_index;

  }
}

void ModelRenderPass::initUVTypes(Model* m, ModelGeoset const* /*geoset*/)
{
  // All four, not just the two that used to exist: prepareDraw uploads every slot, so a
  // layer this batch does not use still has to hold a defined value.
  for (auto& lookup : tu_lookups)
  {
    lookup = texture_unit_lookup::none;
  }

  sort_after_water = false;

  // Two sources for "this batch is a projected decal": wowlib documents flags2
  // (the u16 after skin_section_index) bit 0x2 since BfA, and wowdev documents
  // batch flags 0x4 and 0x20. wowlib only writes up 0x10 and 0x40 on the flags
  // byte, but 0x4 is real in shipped data — the Drustvar ground cracks carry
  // batch_flags 0x84 and nothing else marks them.
  // Pre-BfA geoset_index is an unused leftover (often 0,1,2,3). Bit 0x2 there
  // is not DrawBatchProj; gating flags2 keeps WoD meshes on their own triangles.
  bool const flags2_projected = m && m->_m2_geoset_index_is_flags2
    && (geoset_index & 0x2u) != 0;
  bool const flags_projected = (flags & 0x4u) != 0 || (flags & 0x20u) != 0;

  bool two_sided = false;
  bool unlit = false;
  uint16_t vcount = 0;

  if (m && renderflag_index < m->_render_flags.size())
  {
    two_sided = m->_render_flags[renderflag_index].flags.two_sided;
    unlit = m->_render_flags[renderflag_index].flags.unlit;
  }

  if (m)
  {
    vcount = static_cast<uint16_t>(vertex_end - vertex_start);
  }

  // Ground sheets are coplanar in bind pose (tiny Y). Fog/flame cards are tall and
  // keep billboard bones. wowlib/wowdev projected batches (flags2 0x2, flags 0x4/0x20)
  // are DrawBatchProj: stamp the M2 texture onto MCNK triangles.
  // Unflagged ground-hugging volumes (vj_vortexwind_04) keep their authored
  // triangles and only follow the heightmap in Y — they are not projectors.
  bool planar_sheet = false;
  bool ground_hug = false;
  if (m)
  {
    glm::vec3 mn(0.f);
    glm::vec3 mx(0.f);
    bool any = false;
    auto consider = [&](std::size_t i)
    {
      if (i >= m->_vertices.size())
      {
        return;
      }
      if (!any)
      {
        mn = mx = m->_vertices[i].position;
        any = true;
      }
      else
      {
        mn = glm::min(mn, m->_vertices[i].position);
        mx = glm::max(mx, m->_vertices[i].position);
      }
    };
    if (index_count >= 3
        && static_cast<std::size_t>(index_start) + index_count <= m->_indices.size())
    {
      for (std::uint16_t i = 0; i < index_count; ++i)
      {
        consider(m->_indices[index_start + i]);
      }
    }
    else if (vertex_end > vertex_start
             && static_cast<std::size_t>(vertex_end) <= m->_vertices.size())
    {
      for (uint16_t i = vertex_start; i < vertex_end; ++i)
      {
        consider(i);
      }
    }
    if (any)
    {
      glm::vec3 const e = mx - mn;
      float const xz = std::sqrt(e.x * e.x + e.z * e.z);
      planar_sheet = xz > 0.25f && e.y < 0.35f;
      ground_hug = xz > 1.f && e.y < 8.f && e.y < xz * 0.5f;
    }
  }

  bool const small_card = index_count <= 12 && vcount <= 8;

  bool const tiny_billboard = two_sided && small_card && !flags2_projected && !flags_projected && !planar_sheet;
  bool const fx_volume = unlit && two_sided && !planar_sheet && !ground_hug
    && (small_card || (m && renderflag_index < m->_render_flags.size()
                       && m2_blend_is_transparent(m->_render_flags[renderflag_index].blend)));

  bool const flagged_proj = flags2_projected || flags_projected;
  // DrawBatchProj is a batch flag. Do not MCNK-stamp unflagged FX (vortex wind).
  skin_projected = flagged_proj;
  terrain_follow = !flagged_proj && unlit && ground_hug && !tiny_billboard;
  sort_after_water = fx_volume || terrain_follow;

  if (m->_texture_unit_lookup.size() < texture_coord_combo_index + texture_count)
  {
    // wowlib texture_mapping_lookup_table: "second UV set unused since Cata". Cata+
    // models ship the table empty and let the shader effect pick UV sets, so an empty
    // table is normal — only a short, non-empty one is a genuine decode problem.
    if (!m->_texture_unit_lookup.empty())
    {
      LogError << "model: texture_coord_combo_index out of range " << m->file_key().stringRepr() << std::endl;
    }

    for (int i = 0; i < texture_count && i < max_layers; ++i)
    {
      switch (i)
      {
        case 0: tu_lookups[i] = texture_unit_lookup::t1; break;
        case 1: tu_lookups[i] = texture_unit_lookup::t2; break;
      }
    }

    return;
  }

  for (int i = 0; i < texture_count && i < max_layers; ++i)
  {
    int16_t const lid = m->_texture_unit_lookup[texture_coord_combo_index + i];

    if (lid == (int16_t)(-1))
    {
      tu_lookups[i] = texture_unit_lookup::environment;
    }
    else
    {
      switch (lid)
      {
        case 0: tu_lookups[i] = texture_unit_lookup::t1; break;
        case 1: tu_lookups[i] = texture_unit_lookup::t2; break;
        default: tu_lookups[i] = texture_unit_lookup::t1; break;
      }
    }
  }
}

bool ModelRenderPass::operator< (const ModelRenderPass& m) const
{
  if (priority_plane < m.priority_plane)
  {
    return true;
  }
  else if (priority_plane > m.priority_plane)
  {
    return false;
  }
  else
  {
    return blend_mode == m.blend_mode ? (ordering_thingy < m.ordering_thingy) : blend_mode < m.blend_mode;
  }
}
