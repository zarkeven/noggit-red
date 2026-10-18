// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

in vec2 f_uv;

out vec4 out_color;

uniform sampler2DArray tex;
uniform int tex_index;
uniform vec4 color;

void main()
{
  vec4 t = texture(tex, vec3(f_uv, tex_index));
  // Ribbon BLPs put the glow shape in RGB and/or alpha. Using color.a alone
  // (and skipping the bind) made the whole strip add as a solid plate.
  vec4 outc = color * t;
  if (outc.a < 0.01 && dot(outc.rgb, vec3(0.333)) < 0.01)
  {
    discard;
  }
  out_color = outc;
}
