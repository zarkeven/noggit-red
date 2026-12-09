// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

layout (std140) uniform lighting
{
  vec4 DiffuseColor_FogStart;
  vec4 AmbientColor_FogEnd;
  vec4 FogColor_FogOn;
  vec4 LightDir_FogRate;
  vec4 OceanColorLight;
  vec4 OceanColorDark;
  vec4 RiverColorLight;
  vec4 RiverColorDark;
};

uniform sampler2D maptexture;
uniform int has_maptexture;
uniform vec3 fallback_color;

in vec2 v_uv;
in float v_height;
in vec3 v_view_pos;

out vec4 out_color;

void main()
{
  vec3 albedo = fallback_color;
  if (has_maptexture != 0)
  {
    albedo = texture(maptexture, clamp(v_uv, 0.0, 1.0)).rgb;
  }
  else
  {
    float t = clamp(v_height / 400.0, -0.25, 1.0);
    albedo = mix(vec3(0.16, 0.28, 0.14), vec3(0.46, 0.42, 0.36), t);
  }

  float fog_on = FogColor_FogOn.w;
  float fog_start = DiffuseColor_FogStart.w;
  float fog_end = AmbientColor_FogEnd.w;
  float dist = length(v_view_pos);
  float f = 0.0;
  if (fog_on > 0.0 && fog_end > fog_start)
  {
    f = clamp((dist - fog_start) / (fog_end - fog_start), 0.0, 1.0);
  }

  out_color = vec4(mix(albedo, FogColor_FogOn.rgb, f), 1.0);
}
