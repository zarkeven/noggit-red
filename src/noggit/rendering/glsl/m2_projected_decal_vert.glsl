// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

in vec3 position;
in vec2 uv;

uniform mat4 model_view;
uniform mat4 projection;
uniform mat4 tex_matrix;

out vec2 f_uv;
out vec2 f_proj_uv;

void main()
{
  // Projector clip uses the sheet's authored UV; sampling can scroll after that.
  f_proj_uv = uv;
  f_uv = (tex_matrix * vec4(uv, 0.0, 1.0)).xy;

  vec4 view = model_view * vec4(position, 1.0);
  if (any(isnan(view)) || any(isinf(view)))
  {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    return;
  }
  gl_Position = projection * view;
}
