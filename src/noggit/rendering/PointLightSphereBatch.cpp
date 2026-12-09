// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/rendering/PointLightSphereBatch.hpp>

#include <opengl/context.hpp>
#include <opengl/context.inl>
#include <opengl/scoped.hpp>
#include <opengl/shader.hpp>

#include <glm/glm.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace Noggit::Rendering
{
  namespace
  {
    int midpoint_index(std::vector<glm::vec3>& verts
                      , std::map<std::pair<int, int>, int>& cache
                      , int a
                      , int b)
    {
      if (a > b)
      {
        std::swap(a, b);
      }
      auto const key = std::make_pair(a, b);
      auto it = cache.find(key);
      if (it != cache.end())
      {
        return it->second;
      }

      glm::vec3 const mid = glm::normalize(verts[static_cast<std::size_t>(a)] + verts[static_cast<std::size_t>(b)]);
      int const idx = static_cast<int>(verts.size());
      verts.push_back(mid);
      cache.emplace(key, idx);
      return idx;
    }

    void build_icosphere(std::vector<glm::vec3>& verts, std::vector<std::uint16_t>& indices)
    {
      verts.clear();
      indices.clear();

      float const t = (1.f + std::sqrt(5.f)) * 0.5f;
      glm::vec3 raw[] = {
        {-1.f,  t, 0.f}, { 1.f,  t, 0.f}, {-1.f, -t, 0.f}, { 1.f, -t, 0.f},
        { 0.f, -1.f,  t}, { 0.f,  1.f,  t}, { 0.f, -1.f, -t}, { 0.f,  1.f, -t},
        { t, 0.f, -1.f}, { t, 0.f,  1.f}, {-t, 0.f, -1.f}, {-t, 0.f,  1.f},
      };
      verts.reserve(42);
      for (auto const& v : raw)
      {
        verts.push_back(glm::normalize(v));
      }

      int faces[][3] = {
        {0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},
        {1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},
        {3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},
        {4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1},
      };

      std::vector<std::array<int, 3>> tris;
      tris.reserve(80);
      for (auto const& f : faces)
      {
        tris.push_back({f[0], f[1], f[2]});
      }

      std::map<std::pair<int, int>, int> cache;
      std::vector<std::array<int, 3>> next;
      next.reserve(80);
      for (auto const& tri : tris)
      {
        int const a = midpoint_index(verts, cache, tri[0], tri[1]);
        int const b = midpoint_index(verts, cache, tri[1], tri[2]);
        int const c = midpoint_index(verts, cache, tri[2], tri[0]);
        next.push_back({tri[0], a, c});
        next.push_back({tri[1], b, a});
        next.push_back({tri[2], c, b});
        next.push_back({a, b, c});
      }

      indices.reserve(next.size() * 3);
      for (auto const& tri : next)
      {
        indices.push_back(static_cast<std::uint16_t>(tri[0]));
        indices.push_back(static_cast<std::uint16_t>(tri[1]));
        indices.push_back(static_cast<std::uint16_t>(tri[2]));
      }
    }
  }

  void PointLightSphereBatch::setup()
  {
    if (_ready)
    {
      return;
    }

    _vao.upload();
    _buffers.upload();

    std::vector<glm::vec3> verts;
    std::vector<std::uint16_t> indices;
    build_icosphere(verts, indices);
    _index_count = static_cast<int>(indices.size());

    _program.reset(new OpenGL::program({
      { GL_VERTEX_SHADER, OpenGL::shader::src_from_qrc("point_light_sphere_instanced_vs") },
      { GL_FRAGMENT_SHADER, OpenGL::shader::src_from_qrc("point_light_sphere_instanced_fs") },
    }));

    gl.bufferData<GL_ARRAY_BUFFER, glm::vec3>(_vertices_vbo, verts, GL_STATIC_DRAW);
    gl.bufferData<GL_ELEMENT_ARRAY_BUFFER, std::uint16_t>(_indices_vbo, indices, GL_STATIC_DRAW);

    OpenGL::Scoped::index_buffer_manual_binder indices_binder(_indices_vbo);
    OpenGL::Scoped::use_program shader(*_program.get());
    OpenGL::Scoped::vao_binder const vao(_vao[0]);

    shader.attrib("position", _vertices_vbo, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    shader.attrib_divisor("position", 0, 1);

    shader.attrib("instance_pos_radius", _instance_vbo, 4, GL_FLOAT, GL_FALSE
                 , sizeof(PointLightSphereInstance), nullptr);
    shader.attrib_divisor("instance_pos_radius", 1, 1);

    shader.attrib("instance_color", _instance_vbo, 4, GL_FLOAT, GL_FALSE
                 , sizeof(PointLightSphereInstance)
                 , reinterpret_cast<void*>(sizeof(glm::vec4)));
    shader.attrib_divisor("instance_color", 1, 1);

    indices_binder.bind();
    _ready = true;
  }

  void PointLightSphereBatch::unload()
  {
    _program.reset();
    _vao.unload();
    _buffers.unload();
    _ready = false;
    _index_count = 0;
  }

  void PointLightSphereBatch::draw(glm::mat4x4 const& mvp
                                  , std::vector<PointLightSphereInstance> const& instances
                                  , bool wireframe)
  {
    if (instances.empty())
    {
      return;
    }

    if (!_ready)
    {
      setup();
    }

    gl.bufferData<GL_ARRAY_BUFFER>(_instance_vbo
                                  , static_cast<GLsizeiptr>(instances.size() * sizeof(PointLightSphereInstance))
                                  , instances.data()
                                  , GL_DYNAMIC_DRAW);

    OpenGL::Scoped::use_program shader(*_program.get());
    shader.uniform("model_view_projection", mvp);

    if (wireframe)
    {
      gl.polygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    OpenGL::Scoped::vao_binder const vao(_vao[0]);
    gl.drawElementsInstanced(GL_TRIANGLES
                            , _index_count
                            , GL_UNSIGNED_SHORT
                            , nullptr
                            , static_cast<GLsizei>(instances.size()));

    if (wireframe)
    {
      gl.polygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
  }
}
