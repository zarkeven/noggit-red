// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 410 core

const float TILESIZE = 533.33333f;
const float CHUNKSIZE = ((TILESIZE) / 16.0f);
const float UNITSIZE = (CHUNKSIZE / 8.0f);

in vec2 position;

uniform vec3 camera;
uniform float animtime;

struct LiquidChunkInstanceDataUniformBlock
{
  uint texture_array;
  uint type;
  float xbase;
  float zbase;
  float anim_u;
  float anim_v;
  uint subchunks_1;
  uint subchunks_2;
  uint n_tex_frames;
  uint overlay_array;
  uint overlay_frames;
  uint color0;
  uint vertex_flags;
  uint _pad5;
  uint _pad6;
  uint _pad7;
};

layout (std140) uniform matrices
{
  mat4 model_view;
  mat4 projection;
};

layout (std140) uniform liquid_layers_params
{
  LiquidChunkInstanceDataUniformBlock[256] layer_params;
};

uniform sampler2DArray vertex_data;

uniform mat4 transform;

uniform int use_transform = int(0);

out float depth_;
out float foam_;
out vec2 tex_coord_;
out float dist_from_camera_;
out vec3 world_pos_;
out vec2 wave_xz_;
flat out uint type;
flat out vec2 anim_uv;

bool hasSubchunk(uint x, uint z, uint subchunks_first, uint subchunks_second)
{
  return bool(((subchunks_second * uint(z >= 4) + subchunks_first * uint(z < 4)) >> (z * 8 + x - 32 * uint(z >= 4))) & 1u);
}

float makeNaN(float nonneg)
{
  return sqrt(-nonneg-1.0);
}

// Client Ultra (rippleDetail 2/3): Gerstner sum. Same function as liquid_frag.
void eval_waves(vec2 xz, float t_ms, float amp_scale, out vec3 disp, out vec3 nrm)
{
  disp = vec3(0.0);
  nrm = vec3(0.0, 1.0, 0.0);
  if (amp_scale < 0.002)
    return;

  float t = t_ms * 0.001;
  vec2 dirs[4];
  dirs[0] = vec2(0.82, 0.57);
  dirs[1] = vec2(-0.35, 0.94);
  dirs[2] = vec2(0.60, -0.80);
  dirs[3] = vec2(-0.90, 0.20);
  float Ls[4];
  Ls[0] = 18.0; Ls[1] = 9.5; Ls[2] = 5.2; Ls[3] = 2.8;
  float As[4];
  As[0] = 0.24 * amp_scale;
  As[1] = 0.14 * amp_scale;
  As[2] = 0.07 * amp_scale;
  As[3] = 0.032 * amp_scale;
  float Ss[4];
  Ss[0] = 1.10; Ss[1] = 1.35; Ss[2] = 1.70; Ss[3] = 2.05;

  for (int i = 0; i < 4; ++i)
  {
    vec2 d = normalize(dirs[i]);
    float k = 6.2831853 / Ls[i];
    float A = As[i];
    float w = Ss[i] * sqrt(9.81 * k) * 0.45;
    float qi = min(0.70, 0.85 / max(k * A * 4.0, 0.001));
    float theta = k * dot(d, xz) - w * t;
    float s = sin(theta);
    float c = cos(theta);
    disp.x += qi * A * d.x * c;
    disp.z += qi * A * d.y * c;
    disp.y += A * s;
    nrm.x -= d.x * k * A * c;
    nrm.z -= d.y * k * A * c;
    nrm.y -= qi * k * A * s;
  }
  nrm = normalize(nrm);
}

void main()
{
  LiquidChunkInstanceDataUniformBlock params = layer_params[gl_InstanceID];

  uint schunk_x = min(uint(position.x / UNITSIZE), 7u);
  uint schunk_z = min(uint(position.y / UNITSIZE), 7u);

  vec4 final_pos;

  if (hasSubchunk(schunk_x, schunk_z, params.subchunks_1, params.subchunks_2))
  {
    vec2 grid = vec2(position.x, position.y) / UNITSIZE;
    vec2 vuv = (grid + 0.5) / 9.0;
    vec4 v_data = texture(vertex_data, vec3(vuv, float(gl_InstanceID)));
    final_pos = vec4(position.x + params.xbase, v_data.r, position.y + params.zbase, 1.0);

    depth_ = v_data.g;
    if ((params.vertex_flags & 1u) != 0u)
    {
      tex_coord_ = v_data.ba;
      foam_ = 1.0 - depth_;
    }
    else
    {
      tex_coord_ = vec2(position.x + params.xbase, position.y + params.zbase) / (UNITSIZE * 4.0);
      foam_ = v_data.a;
    }

    wave_xz_ = final_pos.xz;
    world_pos_ = final_pos.xyz;
    if (params.type != 2u && params.type != 3u)
    {
      float amp = (params.type == 1u) ? 1.0 : 0.55;
      amp *= smoothstep(0.0, 0.22, depth_);
      vec3 disp;
      vec3 nrm;
      eval_waves(wave_xz_, animtime, amp, disp, nrm);
      final_pos.xyz += disp;
      world_pos_ = final_pos.xyz;
    }
  }
  else
  {
    float NaN = makeNaN(1);
    final_pos = vec4(NaN, NaN, NaN, NaN);
    depth_ = 0.0;
    foam_ = 0.0;
    tex_coord_ = vec2(0.0);
    wave_xz_ = vec2(0.0);
    world_pos_ = vec3(0.0);
  }

  dist_from_camera_ = distance(camera, final_pos.xyz);
  type = params.type;
  anim_uv = vec2(params.anim_u, params.anim_v);

  if(use_transform == 1)
  {
    gl_Position = projection * model_view * transform * final_pos;
  }
  else
  {
    gl_Position = projection * model_view * final_pos;
  }
}
