// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

in vec2 f_uv;
in vec4 f_color;
in float f_life;

out vec4 out_color;

uniform sampler2DArray tex;
uniform sampler2DArray tex1;
uniform sampler2DArray tex2;
uniform int tex_index;
uniform int tex_index1;
uniform int tex_index2;
uniform int layer_count;
uniform int modx4;
uniform float multi_scale0;
uniform float multi_scale1;
uniform vec2 scroll_mid0;
uniform vec2 scroll_mid1;
uniform vec2 scroll_range0;
uniform vec2 scroll_range1;

uniform float alpha_test;

void main()
{
  vec4 t = texture(tex, vec3(f_uv, tex_index));

  if (layer_count >= 2)
  {
    float k = (modx4 != 0) ? 4.0 : 2.0;
    vec2 uv1 = f_uv * multi_scale0 + scroll_mid0 + scroll_range0 * sin(f_life * 6.2831853);
    vec4 t1 = texture(tex1, vec3(uv1, tex_index1));
    t.rgb *= t1.rgb * k;
    t.a *= t1.a;

    if (layer_count >= 3)
    {
      vec2 uv2 = f_uv * multi_scale1 + scroll_mid1 + scroll_range1 * sin(f_life * 6.2831853);
      vec4 t2 = texture(tex2, vec3(uv2, tex_index2));
      t.rgb *= t2.rgb * k;
      t.a *= t2.a;
    }
  }

  vec4 c = vec4(f_color.rgb * t.rgb, t.a * f_color.a);

  if (alpha_test >= 0.0)
  {
    // Additive BLPs put coverage in RGB (alpha often 1). Test both so
    // AlphaKey does not stamp a black card over the scene.
    float coverage = max(c.a, max(c.r, max(c.g, c.b)));
    if (coverage < alpha_test)
    {
      discard;
    }
  }
  else if (c.a > 0.99 && dot(c.rgb, c.rgb) < 1.0e-4)
  {
    discard;
  }

  out_color = c;
}
