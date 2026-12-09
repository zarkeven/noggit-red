// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <opengl/scoped.hpp>
#include <opengl/shader.hpp>

#include <external/glm/glm.hpp>

#include <memory>
#include <vector>

namespace Noggit::Rendering
{
  struct PointLightSphereInstance
  {
    glm::vec4 pos_radius;
    glm::vec4 color;
  };

  //! One low-poly icosphere, instanced. Replaces per-light Primitives::Sphere draws
  //! for point-light markers.
  class PointLightSphereBatch
  {
  public:
    void setup();
    void unload();

    void draw(glm::mat4x4 const& mvp
             , std::vector<PointLightSphereInstance> const& instances
             , bool wireframe);

  private:
    bool _ready = false;
    int _index_count = 0;

    OpenGL::Scoped::deferred_upload_vertex_arrays<1> _vao;
    OpenGL::Scoped::deferred_upload_buffers<3> _buffers;
    GLuint const& _vertices_vbo = _buffers[0];
    GLuint const& _indices_vbo = _buffers[1];
    GLuint const& _instance_vbo = _buffers[2];
    std::unique_ptr<OpenGL::program> _program;
  };
}
