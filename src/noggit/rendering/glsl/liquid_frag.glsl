// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 410 core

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

layout (std140) uniform modern_fog
{
  ivec4 mf_meta;
  vec4 fog_density_end_height;
  vec4 end_fog_color;
  vec4 fog_height_color_density;
  vec4 height_coeff_01;
  vec4 height_coeff_23;
  vec4 sun_fog_color_strength;
  vec4 glow_pad;
  vec4 vfog_pos_radius[8];
  vec4 vfog_color_intensity[8];
  vec4 vfog_radius_xyz[8];
  vec4 vfog_rotation[8];
};

uniform float animtime;
uniform vec3 camera;
uniform sampler2DArray texture_samplers[6];
uniform sampler2D scene_depth;
uniform sampler2D scene_color;
uniform int material_id;
uniform int slot_mask;
uniform int slot_n_frames[6];
uniform int use_albedo_tint;
uniform vec3 liquid_tint;
uniform int use_scene_depth;
uniform int use_scene_color;
uniform vec2 anim2;
uniform vec3 param345;
uniform vec4 depth_viewport;
uniform mat4 inv_view_proj;

in float depth_;
in float foam_;
in vec2 tex_coord_;
in float dist_from_camera_;
in vec3 world_pos_;
in vec2 wave_xz_;
flat in uint type;
flat in vec2 anim_uv;

out vec4 out_color;

vec3 g_wave_n = vec3(0.0, 1.0, 0.0);

vec4 get_tex_color(vec2 tex_coord, int slot, int array_index)
{
  if (slot == 0)
    return texture(texture_samplers[0], vec3(tex_coord, array_index)).rgba;
  else if (slot == 1)
    return texture(texture_samplers[1], vec3(tex_coord, array_index)).rgba;
  else if (slot == 2)
    return texture(texture_samplers[2], vec3(tex_coord, array_index)).rgba;
  else if (slot == 3)
    return texture(texture_samplers[3], vec3(tex_coord, array_index)).rgba;
  else if (slot == 4)
    return texture(texture_samplers[4], vec3(tex_coord, array_index)).rgba;
  else if (slot == 5)
    return texture(texture_samplers[5], vec3(tex_coord, array_index)).rgba;
  return vec4(0);
}

int slot_frame(int slot)
{
  int n = slot_n_frames[slot];
  if (n <= 1)
    return 0;
  return int(ceil(animtime / 60.0)) % n;
}

vec4 sample_slot(int slot, vec2 uv)
{
  if ((slot_mask & (1 << slot)) == 0)
    return vec4(0.0);
  return get_tex_color(uv, slot, slot_frame(slot));
}

vec2 rot2(vec2 p, float degree)
{
  float a = radians(degree);
  return mat2(cos(a), -sin(a), sin(a), cos(a)) * p;
}

// Magma/slime layer UV: scroll (AnimationX/Y) or tile+rotate when |y| looks like degrees.
vec2 layer_uv(vec2 base, vec2 param)
{
  if (abs(param.y) >= 10.0)
    return rot2(base * max(abs(param.x), 0.01), param.y);
  return base + param * animtime / 2880.0;
}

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

vec3 sun_dir()
{
  return normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y));
}

float wave_amp_scale()
{
  if (type == 2u || type == 3u)
    return 0.0;
  if (material_id == 13 || material_id == 14 || material_id == 18)
    return 0.0;
  float amp = (type == 1u) ? 1.0 : 0.55;
  return amp * smoothstep(0.0, 0.22, depth_);
}

vec3 water_wave_normal()
{
  vec3 disp;
  vec3 nrm;
  eval_waves(wave_xz_, animtime, wave_amp_scale(), disp, nrm);
  return nrm;
}

// Client foam/shore is multiplied by procedural*DepthTex (slot 1). Vertex depth_
// is that stand-in: 0 at shoreline, 1 a few yards out. Steep so open water is clean.
float shallows_mask()
{
  return pow(clamp(1.0 - depth_, 0.0, 1.0), 4.0);
}

void apply_fog()
{
  if (FogColor_FogOn.w == 0 && mf_meta.x == 0)
    return;

  float fogFactor = 0.0;
  vec3 fogCol = FogColor_FogOn.rgb;

  float start = DiffuseColor_FogStart.w;
  float end = AmbientColor_FogEnd.w;
  if (end < start)
  {
    float tmp = start;
    start = end;
    end = tmp;
  }
  float range = end - start;
  if (FogColor_FogOn.w != 0 && abs(range) > 1e-3)
  {
    vec3 fogParams;
    fogParams.x = -(1.0 / range);
    fogParams.y = (1.0 / range) * end;
    fogParams.z = LightDir_FogRate.w;
    float f1 = (dist_from_camera_ * fogParams.x) + fogParams.y;
    fogFactor = 1.0 - min(pow(max(f1, 0.0), fogParams.z), 1.0);
  }

  if (mf_meta.x != 0)
  {
    float scaler = fog_density_end_height.w;
    float fogH = fog_density_end_height.z;
    float hWorld = (fogH - world_pos_.y) * scaler + glow_pad.y;
    float layer = 0.0;
    float hCoeffSum = abs(height_coeff_01.x) + abs(height_coeff_01.y)
                    + abs(height_coeff_01.z) + abs(height_coeff_01.w);
    if (hCoeffSum > 1e-5)
    {
      vec4 hc = height_coeff_01;
      layer = clamp(((hc.x * hWorld + hc.y) * hWorld + hc.z) * hWorld + hc.w, 0.0, 1.0);
    }
    else if (abs(scaler) > 1e-8)
      layer = clamp(hWorld, 0.0, 1.0);

    float densH = fog_height_color_density.w;
    if (densH > 1e-5)
    {
      float distScale = AmbientColor_FogEnd.w;
      if (distScale < 10.0)
        distScale = 10000.0;
      float path = dist_from_camera_;
      float y0 = camera.y;
      float y1 = world_pos_.y;
      float dy = y1 - y0;
      if (abs(dy) < 1e-4)
      {
        if (y0 > fogH)
          path = 0.0;
      }
      else
      {
        float tPlane = (fogH - y0) / dy;
        bool camBelow = y0 <= fogH;
        bool fragBelow = y1 <= fogH;
        if (!camBelow && !fragBelow)
          path = 0.0;
        else if (camBelow != fragBelow)
          path = dist_from_camera_ * abs(camBelow ? tPlane : (1.0 - tPlane));
      }
      path = clamp(path, 0.0, dist_from_camera_);
      path = max(path - start, 0.0);
      float hf = 1.0 - exp(-densH * path / distScale);
      fogFactor = max(fogFactor, clamp(hf, 0.0, 1.0));
    }

    float endDist = fog_density_end_height.y;
    if (endDist > 1.0 && length(end_fog_color.rgb) > 0.05)
      fogCol = mix(fogCol, end_fog_color.rgb, clamp(dist_from_camera_ / endDist, 0.0, 1.0));
    if (layer > 1e-4 && length(fog_height_color_density.rgb) > 0.05)
      fogCol = mix(fogCol, fog_height_color_density.rgb, layer);
  }

  vec3 fogged = mix(out_color.rgb, fogCol, clamp(fogFactor, 0.0, 1.0));
  if (mf_meta.x != 0 && mf_meta.w != 0 && sun_fog_color_strength.w > 0.0
      && length(sun_fog_color_strength.rgb) > 1e-5)
  {
    vec3 viewDir = normalize(world_pos_ - camera);
    vec3 sunDir = normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y));
    float sunAlign = pow(max(dot(viewDir, sunDir), 0.0), 4.0);
    float sunAmt = sunAlign * sun_fog_color_strength.w * fogFactor;
    fogged = mix(fogged, sun_fog_color_strength.rgb, clamp(sunAmt, 0.0, 1.0));
  }
  out_color.rgb = fogged;
}

vec4 water_swatch()
{
  return (type == 1u)
    ? mix(OceanColorLight, OceanColorDark, depth_)
    : mix(RiverColorLight, RiverColorDark, depth_);
}

// CMaterialWater / Water 2.0 / Mercury (LiquidMaterial 1, 3, 5).
// LiquidType.texture[]: [0] lake_a/ocean_h flow, [1] procedural*DepthTex (unbound),
// [2] bump, [3] waterchop. Light.dbc tints the flow map; waterchop is a chop mask
// (wowlib: MCLQ ocean foam is SLVert.flow0, not waterchop as albedo).
void shade_client_water()
{
  vec2 uv = rot2(tex_coord_ * max(anim_uv.x, 0.001), anim_uv.y);

  vec3 Wn = g_wave_n;
  float bump_tile = (abs(param345.x) > 0.05) ? param345.x : 2.5;
  vec2 buv = rot2(tex_coord_ * bump_tile, param345.y);
  vec2 bscroll = vec2(animtime * 0.00007, animtime * 0.000045);
  vec2 nxy = vec2(0.0);
  if ((slot_mask & 4) != 0)
  {
    vec4 bump_a = sample_slot(2, buv + bscroll);
    vec4 bump_b = sample_slot(2, buv * 0.73 - bscroll);
    nxy = (bump_a.rg + bump_b.rg) - 1.0;
  }
  vec3 N = normalize(Wn + vec3(nxy.x, 0.0, nxy.y) * 0.22);
  vec3 L = sun_dir();
  vec3 V = normalize(camera - world_pos_);
  vec3 H = normalize(V + L);
  float nh = max(dot(N, H), 0.0);
  float spec = pow(nh, 48.0) * 0.10 + pow(nh, 8.0) * 0.04;
  float fres = pow(clamp(1.0 - max(dot(N, V), 0.0), 0.0, 1.0), 2.5);
  spec *= mix(0.35, 0.85, fres);

  vec4 swatch = water_swatch();
  // Client multiplies the flow map by LightData river/ocean close/far.
  // Some SL lights store near-black close colors; only then keep a muted
  // volume so the sheet does not collapse to a pit.
  vec3 shallow = vec3(0.055, 0.125, 0.185);
  vec3 deep_blue = vec3(0.038, 0.090, 0.145);
  vec3 fallback = mix(shallow, deep_blue, clamp(depth_, 0.0, 1.0));
  float swatch_luma = dot(swatch.rgb, vec3(0.30, 0.59, 0.11));
  vec3 deep = (swatch_luma > 0.05) ? swatch.rgb : fallback;

  if ((slot_mask & 1) != 0)
  {
    vec4 detail = sample_slot(0, uv + nxy * 0.03);
    vec4 detail2 = sample_slot(0, uv * 2.17 + nxy * 0.05);
    vec3 flow = mix(detail.rgb, detail2.rgb, 0.35);
    deep *= mix(vec3(1.0), max(flow, vec3(0.70)), 0.12);
  }

  vec3 sky = vec3(0.16, 0.24, 0.30);
  vec3 body = mix(deep, sky, fres * 0.18);
  body += spec * vec3(0.38, 0.48, 0.58);
  out_color = vec4(clamp(body, 0.0, 1.0), clamp(swatch.a, 0.45, 1.0));
}

// CMaterial 14 (8KUL/8SWA swamp): slots 0-3 algae/shore. Slot 4 is fast_a, used
// as the Gerstner stand-in (wave normals + chop), not as the body albedo.
void shade_swamp()
{
  vec2 nxy = vec2(0.0);
  float chop = 0.0;
  if ((slot_mask & 16) != 0)
  {
    vec2 scroll = anim_uv * animtime / 2880.0;
    vec2 wuv = wave_xz_ * 0.085 + tex_coord_ * 0.55 + scroll;
    vec4 fa = sample_slot(4, wuv);
    vec4 fb = sample_slot(4, wuv * 0.67 + vec2(0.19, -0.13) - scroll * 0.65);
    nxy = (fa.rg + fb.rg) - 1.0;
    chop = max(max(max(fa.r, fa.g), fa.b), max(max(fb.r, fb.g), fb.b));
    chop = smoothstep(0.12, 0.55, chop);
  }
  g_wave_n = normalize(vec3(nxy.x * 0.70, 1.0, nxy.y * 0.70));

  vec2 duv = nxy * 0.045;
  vec4 s0 = sample_slot(0, tex_coord_ + duv);
  vec4 s1 = sample_slot(1, tex_coord_ + duv * 0.70);
  vec4 s2 = sample_slot(2, tex_coord_ + duv * 0.45);
  vec4 shore = sample_slot(3, tex_coord_);
  vec3 body = mix(s0.rgb, s1.rgb, clamp(depth_, 0.0, 1.0));
  body = mix(body, s2.rgb, clamp(depth_ * depth_, 0.0, 1.0));
  body = mix(body, shore.rgb, shallows_mask());
  if ((slot_mask & 32) != 0)
    body += sample_slot(5, layer_uv(tex_coord_, anim_uv)).rgb * 0.08;

  vec3 N = g_wave_n;
  vec3 L = sun_dir();
  vec3 V = normalize(camera - world_pos_);
  vec3 H = normalize(V + L);
  float nh = max(dot(N, H), 0.0);
  float spec = pow(nh, 64.0) * 0.85 + pow(nh, 12.0) * 0.18;
  float fres = pow(clamp(1.0 - max(dot(N, V), 0.0), 0.0, 1.0), 2.5);
  spec *= mix(0.40, 1.15, fres);
  body += spec * mix(vec3(0.70, 0.82, 0.98), vec3(1.0), 0.35);
  body += vec3(chop) * 0.10;

  float alpha = mix(0.78, 0.96, clamp(depth_, 0.0, 1.0));
  out_color = vec4(clamp(body, 0.0, 1.0), alpha);
}

// CMaterialMagma (materials 2 and 4): slot0 body strip, slots 1-3 Magma0/1/2 or Slime0/1/2.
void shade_client_magma()
{
  vec2 uv = tex_coord_;
  vec4 a = sample_slot(0, layer_uv(uv, anim_uv));
  vec4 b = sample_slot(1, layer_uv(uv, anim2));
  vec4 c = sample_slot(2, layer_uv(uv, vec2(anim2.x * 0.65, (abs(anim2.y) >= 10.0) ? anim2.y : -anim2.y)));
  vec4 d = sample_slot(3, layer_uv(uv, anim_uv * 0.45 + ((abs(anim2.y) >= 10.0) ? vec2(0.0) : anim2 * 0.25)));

  vec3 rgb = a.rgb;
  float w0 = param345.x;
  float w1 = param345.y;
  float w2 = param345.z;
  if (w0 < 0.01 && w1 < 0.01 && w2 < 0.01)
  {
    w0 = 0.55;
    w1 = 0.45;
    w2 = 0.35;
  }

  if ((slot_mask & 2) != 0)
    rgb = mix(rgb, rgb * (0.35 + b.rgb * 1.35), clamp(w0, 0.0, 1.0));
  if ((slot_mask & 4) != 0)
    rgb = clamp(rgb + c.rgb * (0.22 * clamp(w1, 0.0, 2.5)), 0.0, 1.0);
  if ((slot_mask & 8) != 0)
    rgb = clamp(rgb + d.rgb * (0.18 * clamp(w2, 0.0, 2.5)), 0.0, 1.0);

  out_color = vec4(rgb, 1.0);
}

// LiquidMaterial 13 (SL plague/toxic/fel slime): slots are albedo, not water
// flow. Specular is a lighting mask (often blue-grey); adding it as colour
// washed the body toward cyan. Flow is a scrolled detail multiply.
void shade_layered_slime()
{
  vec2 uv = tex_coord_;
  vec2 uv_anim = layer_uv(tex_coord_, anim_uv);
  vec4 deep = sample_slot(0, uv);
  vec4 shallow = sample_slot(1, uv);
  vec4 spec_tex = sample_slot(2, uv);
  vec4 shore = sample_slot(3, uv);
  vec4 emissive = sample_slot(4, uv);
  vec4 flow = sample_slot(5, uv_anim);

  vec3 body = mix(shallow.rgb, deep.rgb, clamp(depth_, 0.0, 1.0));
  if ((slot_mask & 3) == 0 && (slot_mask & 32) != 0)
    body = flow.rgb;
  body = mix(body, shore.rgb, shallows_mask());

  if ((slot_mask & 32) != 0 && (slot_mask & 3) != 0)
  {
    float flow_luma = max(dot(flow.rgb, vec3(0.333)), 0.08);
    body *= mix(vec3(1.0), flow.rgb / flow_luma, 0.22);
  }

  body += emissive.rgb * 0.35;

  vec3 N = g_wave_n;
  vec3 L = sun_dir();
  vec3 V = normalize(camera - world_pos_);
  vec3 H = normalize(V + L);
  float spec_mask = max(max(spec_tex.r, spec_tex.g), spec_tex.b);
  float spec = pow(max(dot(N, H), 0.0), 40.0) * mix(0.08, 0.35, spec_mask);
  body += spec * vec3(0.55, 0.70, 0.40);

  if (use_albedo_tint != 0 && dot(liquid_tint, liquid_tint) > 0.01)
  {
    float luma = max(dot(body, vec3(0.30, 0.59, 0.11)), 0.02);
    float tint_luma = max(dot(liquid_tint, vec3(0.30, 0.59, 0.11)), 0.02);
    vec3 tinted = liquid_tint * (luma / tint_luma);
    body = mix(body, tinted, 0.55);
  }

  out_color = vec4(clamp(body, 0.0, 1.0), 1.0);
}

void shade_fog()
{
  vec2 uv = rot2(tex_coord_ * max(anim_uv.x, 0.001), anim_uv.y);
  vec4 dens = sample_slot(0, uv);
  vec4 swatch = water_swatch();
  vec3 rgb = mix(swatch.rgb, dens.rgb, 0.40);
  if ((slot_mask & 4) != 0)
    rgb += sample_slot(2, uv * 2.0).rgb * 0.08;
  float alpha = clamp(0.10 + max(dens.r, dens.a) * 0.35, 0.08, 0.50);
  out_color = vec4(clamp(rgb, 0.0, 1.0), alpha);
}

vec3 world_from_depth(vec2 uv, float win_z)
{
  vec4 ndc = vec4(uv * 2.0 - 1.0, win_z * 2.0 - 1.0, 1.0);
  vec4 w = inv_view_proj * ndc;
  return w.xyz / max(abs(w.w), 1e-6);
}

// Screen-space refraction from Gerstner normals (Ultra rippleDetail 2/3)
// plus the bump map. Volume extinction is exponential over several yards so
// the seafloor fades instead of hitting an opaque wall at ~20 cm.
void apply_refraction()
{
  if ((type == 2u || type == 3u) && material_id != 14)
    return;
  if (material_id == 2 || material_id == 4 || material_id == 8
      || material_id == 10 || material_id == 13
      || material_id == 18)
    return;

  vec3 Wn = g_wave_n;
  vec2 nxy = vec2(0.0);
  // Slot 2 is bump on water, algae-mid on swamp — only sample it as a normal on water.
  if (material_id != 14 && (slot_mask & 4) != 0)
  {
    float bump_tile = (abs(param345.x) > 0.05) ? param345.x : 2.5;
    vec2 buv = rot2(tex_coord_ * bump_tile, param345.y);
    vec2 bscroll = vec2(animtime * 0.00007, animtime * 0.000045);
    vec4 bump_a = sample_slot(2, buv + bscroll);
    vec4 bump_b = sample_slot(2, buv * 0.73 - bscroll);
    nxy = (bump_a.rg + bump_b.rg) - 1.0;
  }

  vec3 V = normalize(camera - world_pos_);
  float ray_y = max(abs(V.y), 0.16);
  float vert_path = mix(0.40, 9.0, clamp(depth_, 0.0, 1.0)) / ray_y;

  vec2 vp = max(depth_viewport.zw, vec2(1.0));
  vec2 uv = (gl_FragCoord.xy - depth_viewport.xy) / vp;
  float dist_scale = clamp(12.0 / max(dist_from_camera_, 4.0), 0.45, 1.50);
  vec2 duv = Wn.xz * (0.070 * dist_scale) + nxy * (0.028 * dist_scale);

  vec3 bed = out_color.rgb;
  bool have_bed = false;
  if (use_scene_color != 0)
  {
    bed = textureLod(scene_color, clamp(uv + duv, 0.0, 1.0), 0.0).rgb;
    have_bed = true;
  }

  float below = -1.0;
  if (use_scene_depth != 0)
  {
    float scene_z = textureLod(scene_depth, clamp(uv, 0.0, 1.0), 0.0).r;
    if (scene_z > 0.001 && scene_z < 0.9995)
    {
      vec3 pos_w = world_from_depth(uv, gl_FragCoord.z);
      vec3 pos_s = world_from_depth(uv, scene_z);
      if (!any(isnan(pos_w)) && !any(isnan(pos_s)) && !any(isinf(pos_w)) && !any(isinf(pos_s)))
        below = max(pos_w.y - pos_s.y, 0.0);
    }
  }

  float path = (below >= 0.0) ? (below / ray_y) : vert_path;
  // Swamp is denser; harbor ocean stays readable a few yards down.
  float k = (material_id == 14) ? 0.55 : 0.38;
  float absorb = clamp(1.0 - exp(-k * path), 0.0, 0.97);
  float fres = pow(clamp(1.0 - max(dot(normalize(Wn), V), 0.0), 0.0, 1.0), 2.2);
  absorb = max(absorb, fres * 0.40);

  if (have_bed)
  {
    vec3 under = bed * mix(vec3(1.0), out_color.rgb, 0.28);
    out_color.rgb = mix(under, out_color.rgb, absorb);
  }

  float lip_src = (below >= 0.0) ? below : (depth_ * 4.0);
  float lip = smoothstep(0.0, 0.40, lip_src);
  out_color.a = mix(0.38, 1.0, max(lip, absorb));
  out_color.rgb = clamp(out_color.rgb, 0.0, 1.0);
}

// Foam: slow simmer warped by the same wave normals. Do not scroll at
// azerite speed, and do not strobe lake_a's 30-frame strip into the rim.
void apply_contact_foam()
{
  if (use_scene_depth == 0)
    return;

  vec2 vp = max(depth_viewport.zw, vec2(1.0));
  vec2 uv = (gl_FragCoord.xy - depth_viewport.xy) / vp;
  float scene_z = textureLod(scene_depth, clamp(uv, 0.0, 1.0), 0.0).r;

  if (scene_z <= 0.001 || scene_z >= 0.999)
    return;

  vec3 pos_w = world_from_depth(uv, gl_FragCoord.z);
  vec3 pos_s = world_from_depth(uv, scene_z);
  if (any(isnan(pos_w)) || any(isnan(pos_s)) || any(isinf(pos_w)) || any(isinf(pos_s)))
    return;

  float below = max(pos_w.y - pos_s.y, 0.0);
  if (below > 1.0)
    return;

  float amt = 1.0 - smoothstep(0.06, 0.90, below);
  float contact = 1.0 - smoothstep(0.0, 0.22, below);
  if (amt < 0.03 && contact < 0.03)
    return;

  vec3 Wn = g_wave_n;
  float t = animtime * 0.001;
  vec2 uv_a = tex_coord_ * 1.12 + Wn.xz * 0.28 + vec2(t * 0.016, t * 0.011);
  vec2 uv_b = tex_coord_ * 0.86 - Wn.xz * 0.18 + vec2(-t * 0.009, t * 0.013);
  vec4 foam_a = vec4(0.0);
  vec4 foam_b = vec4(0.0);
  if (material_id == 18 && (slot_mask & 32) != 0)
  {
    foam_a = sample_slot(5, uv_a);
    foam_b = sample_slot(5, uv_b);
  }
  else if (material_id == 14 && (slot_mask & 16) != 0)
  {
    foam_a = sample_slot(4, uv_a);
    foam_b = sample_slot(4, uv_b);
  }
  else if ((slot_mask & 8) != 0)
  {
    foam_a = sample_slot(3, uv_a);
    foam_b = sample_slot(3, uv_b);
  }

  vec3 energy = max(foam_a.rgb, foam_b.rgb);
  energy = max(energy - vec3(0.22), vec3(0.0));
  float cover = max(max(energy.r, energy.g), energy.b);
  cover = smoothstep(0.06, 0.32, cover);
  float w = clamp(max(amt * cover, contact * 0.40 * max(cover, 0.25)), 0.0, 1.0);
  if (w < 0.03)
    return;

  out_color.rgb = out_color.rgb * mix(vec3(1.0), energy, 0.30 * w) + energy * (0.48 * w);
  out_color.a = max(out_color.a, mix(out_color.a, 1.0, w * 0.18));
  out_color.rgb = clamp(out_color.rgb, 0.0, 1.0);
}

void main()
{
  g_wave_n = water_wave_normal();
  vec2 uv = tex_coord_;
  vec2 uv_anim = layer_uv(tex_coord_, anim_uv);

  if (material_id == 18)
  {
    vec4 deep = sample_slot(0, uv);
    vec4 center = sample_slot(1, uv);
    vec4 blend = sample_slot(2, uv);
    vec4 trans = sample_slot(4, uv);
    vec4 flow = sample_slot(5, uv_anim);
    float m = clamp(blend.r, 0.0, 1.0);
    vec3 body = mix(deep.rgb, center.rgb, m);
    body = mix(body, trans.rgb, 0.22);
    body = clamp(body * mix(vec3(1.0), flow.rgb, 0.35) + flow.rgb * 0.40, 0.0, 1.0);
    out_color = vec4(body, 1.0);
  }
  else if (material_id == 13)
  {
    shade_layered_slime();
  }
  else if (material_id == 14)
  {
    shade_swamp();
  }
  else if (material_id == 12)
  {
    vec2 layered_uv = rot2(tex_coord_ * anim_uv.x, anim_uv.y);
    vec4 diffuse = sample_slot(2, layered_uv);
    if ((slot_mask & 4) == 0)
      diffuse = sample_slot(0, layered_uv);
    vec4 sparkle = sample_slot(0, layered_uv);
    vec4 detail = sample_slot(1, layered_uv);
    vec4 bump = sample_slot(3, layered_uv * 2.0);
    vec4 shore = sample_slot(4, layered_uv);
    vec4 lerp = water_swatch();
    float alpha = max(mix(RiverColorLight.a, RiverColorDark.a, depth_), 0.55);
    vec3 tint = vec3(0.82, 0.90, 0.98);
    vec3 body = clamp(diffuse.rgb * tint + sparkle.rgb * 0.18 + detail.rgb * 0.12, 0.0, 1.0);
    if ((slot_mask & 8) != 0)
      body += bump.rgb * 0.08;
    body = mix(body, shore.rgb, shallows_mask());
    out_color = vec4(clamp(body, 0.0, 1.0), alpha);
  }
  else if (material_id == 10)
  {
    shade_fog();
  }
  else if (material_id == 8)
  {
    out_color = vec4(1.0, 0.0, 1.0, 0.45);
  }
  else if (material_id == 2 || material_id == 4)
  {
    shade_client_magma();
  }
  else if ((material_id == 0 || material_id == 1) && (type == 2u || type == 3u))
  {
    shade_client_magma();
  }
  else
  {
    shade_client_water();
  }

  // Client procedural*DepthTex is scene vs water. MH2O's depth byte is not a
  // shoreline mask, so foam has to come from the depth buffer (terrain, M2, WMO).
  if (material_id != 8)
  {
    apply_refraction();
    apply_contact_foam();
  }

  apply_fog();
}
