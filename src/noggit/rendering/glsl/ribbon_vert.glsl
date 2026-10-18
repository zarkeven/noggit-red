// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

in mat4 transform;
in vec3 position;
in vec2 uv;

out vec2 f_uv;

uniform mat4 model_view_projection;

void main()
{
  f_uv = uv;
  vec4 world = transform * vec4(position, 1.0);
  if (any(isnan(world)) || any(isinf(world)) || abs(world.w) < 1e-8)
  {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    return;
  }
  gl_Position = model_view_projection * world;
}
