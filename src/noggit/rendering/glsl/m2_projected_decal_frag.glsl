// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

in vec2 f_uv;
in vec2 f_proj_uv;

out vec4 out_color;

uniform sampler2DArray tex;
uniform int tex_index;
uniform vec4 mesh_color;
uniform int premultiply;

void main()
{
  if (f_proj_uv.x < 0.0 || f_proj_uv.x > 1.0 || f_proj_uv.y < 0.0 || f_proj_uv.y > 1.0)
  {
    discard;
  }

  vec4 t = texture(tex, vec3(f_uv, tex_index));
  vec4 c = vec4(mesh_color.rgb * t.rgb, mesh_color.a * t.a);
  if (c.a < 0.01)
  {
    discard;
  }
  if (premultiply != 0)
  {
    c.rgb *= c.a;
  }

  out_color = c;
}
