// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

layout(location = 0) in vec3 position;

uniform mat4 model_view;
uniform mat4 projection;
uniform vec2 tile_origin_xz;
uniform float tile_size;

out vec2 v_uv;
out float v_height;
out vec3 v_view_pos;

void main()
{
  v_uv = (position.xz - tile_origin_xz) / max(tile_size, 1.0);
  v_height = position.y;
  vec4 view = model_view * vec4(position, 1.0);
  v_view_pos = view.xyz;
  gl_Position = projection * view;
}
