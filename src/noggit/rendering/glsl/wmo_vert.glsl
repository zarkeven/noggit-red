// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 410 core

// Match MapHeaders.h / terrain_vert.glsl: ADT tile and MCNK outer size in world yards.
const float kWoWTilesize = 533.33333;
const float kWoWChunksize = kWoWTilesize / 16.0;

in vec4 position;
in vec3 normal;
in vec4 vertex_color;
in vec2 texcoord;
in vec2 texcoord_2;
in uint batch_mapping;

out vec3 f_position;
out vec3 f_normal;
out vec2 f_texcoord;
out vec2 f_texcoord_2;
out vec4 f_vertex_color;

flat out uint flags;
flat out uint wmo_batch_shader;
flat out uint tex_array0;
flat out uint tex_array1;
flat out uint tex0;
flat out uint tex1;
flat out uint alpha_test_mode;

uniform mat4 model_view;
uniform mat4 projection;

uniform mat4 transform;
uniform usamplerBuffer render_batches_tex;
uniform float animtime;

float makeNaN(float nonneg)
{
  return sqrt(-nonneg-1.0);
}

void main()
{
  float NaN = makeNaN(1);

  if (!bool(batch_mapping)) // discard
  {
    gl_Position = vec4(NaN, NaN, NaN, NaN);

    f_position = vec3(0);
    f_normal = vec3(0);
    f_texcoord = vec2(0);
    f_texcoord_2 = vec2(0);
    f_vertex_color = vec4(0);

    flags = 0;
    wmo_batch_shader = 0;
    tex_array0 = 0;
    tex_array1 = 0;
    tex0 = 0;
    tex1 = 0;
    alpha_test_mode = 0;
  }
  else
  {
    vec4 pos = transform * position;
    vec4 view_space_pos = model_view * pos;
    gl_Position = projection * view_space_pos;

    f_position = pos.xyz;
    f_normal = mat3(transform) * normal;

    uvec4 batch_first_half = texelFetch(render_batches_tex, int((batch_mapping - 1) * 3));
    uvec4 batch_second_half = texelFetch(render_batches_tex, int((batch_mapping - 1) * 3 + 1));
    uvec4 batch_uv_speed = texelFetch(render_batches_tex, int((batch_mapping - 1) * 3 + 2));

    flags = batch_first_half.r;
    wmo_batch_shader = batch_first_half.g;
    tex_array0 = batch_first_half.b;
    tex_array1 = batch_first_half.a;
    tex0 = batch_second_half.r;
    tex1 = batch_second_half.g;
    alpha_test_mode = batch_second_half.b;

    bool ground_proj = (flags & 32u) != 0u;

    // Env and EnvMetal
    if(wmo_batch_shader == 3 || wmo_batch_shader == 5)
    {
      f_texcoord = texcoord;
      f_texcoord_2 = reflect(normalize(view_space_pos.xyz), f_normal).xy;
    }
    else if (ground_proj)
    {
      // Same as m2_vert ground path: chunk-scale fract, minus instance origin so moving the WMO does not scroll UVs.
      vec2 origin_xz = transform[3].xz;
      f_texcoord = fract((pos.xz - origin_xz) / kWoWChunksize);
      f_texcoord_2 = texcoord_2;
    }
    else
    {
      f_texcoord = texcoord;
      f_texcoord_2 = texcoord_2;
    }

    // wowlib MOUV: per-material UV translation speeds (units per second).
    float t_sec = animtime * 0.001;
    f_texcoord += uintBitsToFloat(batch_uv_speed.xy) * t_sec;
    f_texcoord_2 += uintBitsToFloat(batch_uv_speed.zw) * t_sec;

    f_vertex_color = vertex_color;
  }
}
