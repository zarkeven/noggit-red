// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

in mat4 transform;
in vec3 position;
in vec3 offset;
in vec2 uv;
in vec4 color;
in float life;

out vec2 f_uv;
out vec4 f_color;
out float f_life;

uniform mat4 model_view_projection;
uniform int billboard;

void main()
{
  f_uv = uv;
  f_color = color;
  f_life = life;

  vec4 world = transform * vec4(position, 1.0);
  if (billboard == 1)
  {
    // Offset is a camera-facing quad in model yards. Scale it by the instance
    // so world doodads don't keep preview-sized sprites (or vice versa).
    float s = length(transform[0].xyz);
    world.xyz += offset * s;
  }

  if (any(isnan(world)) || any(isinf(world)) || abs(world.w) < 1e-8)
  {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    return;
  }

  gl_Position = model_view_projection * world;
}
