// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 410 core

in vec2 vary_uv1;
in vec2 vary_uv2;
in vec2 vary_uv3;
in vec2 vary_uv4;
in float edge_fade_factor;
in float camera_dist;
in vec3 norm;
in vec3 world_pos;

out vec4 out_color;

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

layout (std140) uniform point_lights
{
  ivec4 meta; // x: count, y: enabled
  vec4 position_radius[32];
  vec4 color_intensity[32];
  vec4 attenuation[32];
  vec4 spot_dir_cos_inner[32];
  vec4 spot_cos_outer_kind[32];
  vec4 cookie_layer[32];
  vec4 cookie_quat[32];
};

#ifdef M2_SHADOW_DEPTH_PASS
vec3 sample_point_light_cookie(int i, vec3 ldir)
{
  return vec3(1.0);
}
#else
uniform sampler2DArray point_light_cookies;

vec3 quat_rotate_vec(vec4 q, vec3 v)
{
  return v + 2.0 * cross(q.xyz, cross(q.xyz, v) + q.w * v);
}

vec2 cookie_cubemap_uv(vec3 dir, out float face)
{
  vec3 a = abs(dir);
  vec2 st;
  if (a.x >= a.y && a.x >= a.z)
  {
    if (dir.x >= 0.0) { face = 0.0; st = vec2(-dir.z, -dir.y); }
    else              { face = 1.0; st = vec2( dir.z, -dir.y); }
    st /= max(a.x, 1e-6);
  }
  else if (a.y >= a.z)
  {
    if (dir.y >= 0.0) { face = 2.0; st = vec2(dir.x,  dir.z); }
    else              { face = 3.0; st = vec2(dir.x, -dir.z); }
    st /= max(a.y, 1e-6);
  }
  else
  {
    if (dir.z >= 0.0) { face = 4.0; st = vec2( dir.x, -dir.y); }
    else              { face = 5.0; st = vec2(-dir.x, -dir.y); }
    st /= max(a.z, 1e-6);
  }
  return st * 0.5 + 0.5;
}

vec3 sample_point_light_cookie(int i, vec3 ldir)
{
  vec3 dir = normalize(quat_rotate_vec(cookie_quat[i], -ldir));
  float face = 0.0;
  vec2 uv = cookie_cubemap_uv(dir, face);
  float slice = cookie_layer[i].x * 6.0 + face;
  vec4 c = texture(point_light_cookies, vec3(uv, slice));
  float lum = dot(c.rgb, vec3(0.299, 0.587, 0.114));
  return (lum > 0.98) ? vec3(c.a) : c.rgb * max(c.a, 0.001);
}
#endif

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

uniform vec4 mesh_color_in;
uniform int blend_mode;

uniform sampler2DArray tex1;
uniform sampler2DArray tex2;
uniform sampler2DArray tex3;
uniform sampler2DArray tex4;
uniform int tex1_index;
uniform int tex2_index;
uniform int tex3_index;
uniform int tex4_index;

//! Position in the day cycle for the crossfade combiners, 0 at midnight through 1.
//! Sky models carry day/dusk/night variants of the same cloud sheet as consecutive
//! layers and the client fades between them; this is what picks the pair and the mix.
uniform float day_night_blend;

uniform int unfogged;
uniform int unlit;
uniform vec3 camera;
uniform float sky_atmos_amount;
uniform vec3 sky_atmos_color;

uniform sampler2DShadow sun_shadow_depth;
uniform mat4 sun_shadow_matrix;
uniform vec3 sun_shadow_light_dir;
uniform float shadow_darkness;
uniform float sun_shadow_texel_size;
uniform int realtime_shadows_enabled;

uniform int pixel_shader;

float sample_gpu_sun_shadow(vec3 world_pos, vec3 world_normal)
{
  if (realtime_shadows_enabled == 0)
  {
    return 1.0;
  }

  vec3 n = normalize(world_normal);
  vec3 light_dir = normalize(sun_shadow_light_dir);
  float ndotl = abs(dot(n, -light_dir));
  vec3 offset_pos = world_pos + n * (0.08 + 0.12 * (1.0 - ndotl));

  vec4 light = sun_shadow_matrix * vec4(offset_pos, 1.0);
  vec3 proj = light.xyz / light.w;
  if (proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0 || proj.z < 0.0 || proj.z > 1.0)
  {
    return 1.0;
  }

  float bias = max(0.0006, 0.0025 * (1.0 - ndotl));
  float ref_depth = proj.z - bias;
  vec2 uv = proj.xy;
  vec2 texel = vec2(max(sun_shadow_texel_size, 0.0005));

  float lit = texture(sun_shadow_depth, vec3(uv, ref_depth));
  lit += texture(sun_shadow_depth, vec3(uv + vec2(texel.x, 0.0), ref_depth));
  lit += texture(sun_shadow_depth, vec3(uv - vec2(texel.x, 0.0), ref_depth));
  lit += texture(sun_shadow_depth, vec3(uv + vec2(0.0, texel.y), ref_depth));
  lit += texture(sun_shadow_depth, vec3(uv - vec2(0.0, texel.y), ref_depth));
  lit *= 0.2;
  return mix(shadow_darkness, 1.0, lit);
}

//! Fade across three layers laid out day -> dusk -> night, wrapping back to day. `t` runs
//! 0..1 over the cycle. Chaining two mixes is what the client's shader name calls a
//! "dual crossfade".
vec4 dual_crossfade(vec4 day, vec4 dusk, vec4 night, float t)
{
  float c = fract(clamp(t, 0.0, 1.0));

  if (c < (1.0 / 3.0))
  {
    return mix(day, dusk, c * 3.0);
  }
  else if (c < (2.0 / 3.0))
  {
    return mix(dusk, night, (c - (1.0 / 3.0)) * 3.0);
  }

  return mix(night, day, (c - (2.0 / 3.0)) * 3.0);
}

void main()
{
  vec2 uv1 = vary_uv1;
  vec2 uv2 = vary_uv2;
  vec2 uv3 = vary_uv3;
  vec2 uv4 = vary_uv4;

  // The client's EdgeFade vertex shaders scale the vertex diffuse alpha, which is what
  // the combiners below consume as `in.a`. 1.0 for every other batch.
  vec4 mesh_color = vec4(mesh_color_in.rgb, mesh_color_in.a * edge_fade_factor);

  float alpha_test;
  int fog_mode;

  switch (blend_mode)
  {
      default:
      case 0: // Opaque
      {
          alpha_test = -1.0;
          fog_mode = 1;
          break;
      }
      case 1: // Alpha_key
      {
          alpha_test = (224.f / 255.f) * mesh_color.w;
          fog_mode = 1;
          break;
      }
      case 2: // Alpha
      {
          alpha_test = (1.f / 255.f) * mesh_color.w;
          fog_mode = 1;
          break;
      }
      case 3: // No_Add_Alpha
      case 4: // Add
      {
          alpha_test = (1.f / 255.f) * mesh_color.w;
          fog_mode = 2; // Warning: wiki is unsure on that for No_Add_Alpha
          break;
      }
      case 5: // Mod
      {
          alpha_test = (1.f / 255.f) * mesh_color.w;
          fog_mode = 3;
          break;
      }
      case 6: // Mod2X
      {
          alpha_test = (1.f / 255.f) * mesh_color.w;
          fog_mode = 4;
          break;
      }
      case 7: // BlendAdd: premultiplied alpha, GL_ONE / GL_ONE_MINUS_SRC_ALPHA
      {
          alpha_test = (1.f / 255.f) * mesh_color.w;
          fog_mode = 1;
          break;
      }
  }

  vec4 color = vec4(0.0);

  if(mesh_color.a < alpha_test)
  {
    discard;
  }
  
  // code from Deamon87 and https://wowdev.wiki/M2/Rendering#Pixel_Shaders
  if (pixel_shader == 0) //Combiners_Opaque
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      color.rgb = texture1.rgb * mesh_color.rgb;
      color.a = mesh_color.a;
  } 
  else if (pixel_shader == 1) // Combiners_Decal
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      color.rgb = mix(mesh_color.rgb, texture1.rgb, mesh_color.a);
      color.a = mesh_color.a;
  } 
  else if (pixel_shader == 2) // Combiners_Add
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      color.rgba = texture1.rgba + mesh_color.rgba;
  } 
  else if (pixel_shader == 3) // Combiners_Mod2x
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      color.rgb = texture1.rgb * mesh_color.rgb * vec3(2.0);
      color.a = texture1.a * mesh_color.a * 2.0;
  } 
  else if (pixel_shader == 4) // Combiners_Fade
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      color.rgb = mix(texture1.rgb, mesh_color.rgb, mesh_color.a);
      color.a = mesh_color.a;
  } 
  else if (pixel_shader == 5) // Combiners_Mod
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      color.rgba = texture1.rgba * mesh_color.rgba;
  } 
  else if (pixel_shader == 6) // Combiners_Opaque_Opaque
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture1.rgb * texture2.rgb * mesh_color.rgb;
      color.a = mesh_color.a;
  } 
  else if (pixel_shader == 7) // Combiners_Opaque_Add
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture2.rgb + texture1.rgb * mesh_color.rgb;
      color.a = mesh_color.a + texture1.a;
  } 
  else if (pixel_shader == 8) // Combiners_Opaque_Mod2x
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture1.rgb * mesh_color.rgb * texture2.rgb * vec3(2.0);
      color.a  = texture2.a * mesh_color.a * 2.0;
  } 
  else if (pixel_shader == 9)  // Combiners_Opaque_Mod2xNA
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture1.rgb * mesh_color.rgb * texture2.rgb * vec3(2.0);
      color.a  = mesh_color.a;
  } 
  else if (pixel_shader == 10) // Combiners_Opaque_AddNA
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture2.rgb + texture1.rgb * mesh_color.rgb;
      color.a = mesh_color.a;
  } 
  else if (pixel_shader == 11) // Combiners_Opaque_Mod
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture1.rgb * texture2.rgb * mesh_color.rgb;
      color.a = texture2.a * mesh_color.a;
  } 
  else if (pixel_shader == 12) // Combiners_Mod_Opaque
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture1.rgb * texture2.rgb * mesh_color.rgb;
      color.a = texture1.a;
  } 
  else if (pixel_shader == 13) // Combiners_Mod_Add
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgba = texture2.rgba + texture1.rgba * mesh_color.rgba;
  } 
  else if (pixel_shader == 14) // Combiners_Mod_Mod2x
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgba = texture1.rgba * texture2.rgba * mesh_color.rgba * vec4(2.0);
  } 
  else if (pixel_shader == 15) // Combiners_Mod_Mod2xNA
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture1.rgb * texture2.rgb * mesh_color.rgb * vec3(2.0);
      color.a = texture1.a * mesh_color.a;
  } 
  else if (pixel_shader == 16) // Combiners_Mod_AddNA
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = texture2.rgb + texture1.rgb * mesh_color.rgb;
      color.a = texture1.a * mesh_color.a;
  } 
  else if (pixel_shader == 17) // Combiners_Mod_Mod
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgba = texture1.rgba * texture2.rgba * mesh_color.rgba;
  } 
  else if (pixel_shader == 18) // Combiners_Add_Mod
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgb = (texture1.rgb + mesh_color.rgb) * texture2.a;
      color.a = (texture1.a + mesh_color.a) * texture2.a;
  } 
  else if (pixel_shader == 19) // Combiners_Mod2x_Mod2x
  {
      vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
      vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
      color.rgba = texture1.rgba * texture2.rgba * mesh_color.rgba * vec4(4.0);
  }
  else if (pixel_shader == 20)  // Combiners_Opaque_Mod2xNA_Alpha
  {
    vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
    vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
    color.rgb = (mesh_color.rgb * texture1.rgb) * mix(texture2.rgb * 2.0, vec3(1.0), texture1.a);
    color.a = mesh_color.a;
  }
  else if (pixel_shader == 21)   //Combiners_Opaque_AddAlpha
  {
    vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
    vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
    color.rgb = (mesh_color.rgb * texture1.rgb) + (texture2.rgb * texture2.a);
    color.a = mesh_color.a;
  }
  else if (pixel_shader == 22)   // Combiners_Opaque_AddAlpha_Alpha
  {
    vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
    vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
    color.rgb = (mesh_color.rgb * texture1.rgb) + (texture2.rgb * texture2.a * texture1.a);
    color.a = mesh_color.a;
  }
  // Layer order differs between the two crossfade combiners, going by what the sky
  // models actually ship (see 8ZUL_SKY01 and 8DES_SKY01):
  //   3 layers -> DAY, DUSK, NIGHT      so temporal order is the layer order
  //   4 layers -> DAY, NIGHT, SUNSET, MOD2X   so night and sunset are swapped
  else if (pixel_shader == 23)   // Combiners_Mod_Dual_Crossfade
  {
    vec4 day   = texture(tex1, vec3(uv1, tex1_index));
    vec4 dusk  = texture(tex2, vec3(uv2, tex2_index));
    vec4 night = texture(tex3, vec3(uv3, tex3_index));
    color = dual_crossfade(day, dusk, night, day_night_blend) * mesh_color;
  }
  else if (pixel_shader == 24)   // Combiners_Mod_Masked_Dual_Crossfade
  {
    vec4 day    = texture(tex1, vec3(uv1, tex1_index));
    vec4 night  = texture(tex2, vec3(uv2, tex2_index));
    vec4 sunset = texture(tex3, vec3(uv3, tex3_index));
    // The fourth layer is a *_MOD2X sheet whose wrap flags are 0 so it covers the mesh
    // exactly once: a modulation gradient, not an alpha cutout. Mod2x is neutral at mid
    // grey, and it is what takes the cloud sheet down to nothing at its borders.
    vec4 mask   = texture(tex4, vec3(uv4, tex4_index));

    vec4 sky = dual_crossfade(day, sunset, night, day_night_blend);
    color.rgb = sky.rgb * mesh_color.rgb * mask.rgb * 2.0;
    color.a = sky.a * mesh_color.a * mask.a;
  }
  else if (pixel_shader == 25)   // Combiners_Mod_Mod_Mod_Const
  {
    vec4 texture1 = texture(tex1, vec3(uv1, tex1_index));
    vec4 texture2 = texture(tex2, vec3(uv2, tex2_index));
    vec4 texture3 = texture(tex3, vec3(uv3, tex3_index));
    color = texture1 * texture2 * texture3 * mesh_color;
  }

  if(color.a < alpha_test)
  {
    discard;
  }

#ifdef M2_SHADOW_DEPTH_PASS
  return;
#endif

  // apply world lighting
  vec3 currColor;
  vec3 lDiffuse = vec3(0.0, 0.0, 0.0);
  vec3 accumlatedLight = vec3(1.0, 1.0, 1.0);
  float nDotL = clamp(dot(normalize(norm), normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y))), 0.0, 1.0);

  if(unlit == 0 && blend_mode != 3 && blend_mode != 4)
  {

      vec3 ambientColor = AmbientColor_FogEnd.xyz;

      vec3 skyColor = (ambientColor * 1.10000002);
      vec3 groundColor = (ambientColor * 0.699999988);

      currColor = mix(groundColor, skyColor, 0.5 + (0.5 * nDotL));
      vec3 sun_diffuse = DiffuseColor_FogStart.xyz * nDotL;
      lDiffuse = sun_diffuse;

      if (meta.y != 0)
      {
        vec3 N = normalize(norm);
        for (int i = 0; i < 32; ++i)
        {
          if (i >= meta.x)
            break;
          vec3 L = position_radius[i].xyz - world_pos;
          float dist = length(L);
          float radius = position_radius[i].w;
          float start = max(0.0, attenuation[i].x);
          float end = attenuation[i].y > 0.0 ? attenuation[i].y : radius;
          if (dist > end)
            continue;

          float att = (end > start) ? (1.0 - smoothstep(start, end, dist)) : 1.0;
          vec3 ldir = normalize(L);
          float spot_mask = 1.0;
          if (spot_cos_outer_kind[i].y > 0.5)
          {
            vec3 forward = spot_dir_cos_inner[i].xyz;
            float cosTheta = dot(forward, -ldir);
            float ci = spot_dir_cos_inner[i].w;
            float co = spot_cos_outer_kind[i].x;
            if (cosTheta < co)
              continue;
            spot_mask = smoothstep(co, ci, cosTheta);
          }
          float ndotl2 = max(dot(N, ldir), 0.0);
          vec3 cookie = sample_point_light_cookie(i, ldir);
          lDiffuse += color_intensity[i].xyz * (color_intensity[i].w * att * ndotl2 * spot_mask * cookie);
        }
      }
  }
  else
  {
      // Unlit (M2Material flag 0x1): skip world lighting. Multiplying by ambient
      // made emissive/celestial doodads pure black in dark Light zones (Ardenweald).
      currColor = vec3(1.0);
      accumlatedLight = vec3(0.0f, 0.0f, 0.0f);
  }

  vec3 albedo = color.rgb;
  bool additive = (blend_mode == 3 || blend_mode == 4);
  // BlendAdd is premultiplied: rgb is already scaled by alpha, so anything mixed into
  // it has to be scaled the same way, or texels that should add nothing (alpha 0) pick
  // up an opaque plate of fog or tint colour.
  float fog_premul = (blend_mode == 7) ? color.a : 1.0;
  float shadow_mul = 1.0;
  if (realtime_shadows_enabled != 0 && unlit == 0 && !additive)
  {
    shadow_mul = sample_gpu_sun_shadow(world_pos, norm);
  }

  vec3 lit = albedo * currColor;
  if (unlit == 0 && !additive)
  {
    vec3 sun_diffuse = DiffuseColor_FogStart.xyz * nDotL;
    vec3 point_diffuse = lDiffuse - sun_diffuse;
    lit += albedo * sun_diffuse * shadow_mul + albedo * point_diffuse;
  }
  // Additive light-rays / glows: do not clamp or light — the client composites them unlit.
  color.rgb = additive ? albedo : clamp(lit, 0.0, 1.0);

  // Camera-centered skyboxes have ~0 camera_dist so world fog cannot reach them.
  // Additive shafts stay un-tinted so they don't become a solid fog quad.
  if (sky_atmos_amount > 0.0 && !additive)
  {
    color.rgb = mix(color.rgb, sky_atmos_color, clamp(sky_atmos_amount, 0.0, 1.0));
  }

  if((FogColor_FogOn.w != 0 || mf_meta.x != 0) && unfogged == 0 && !additive)
  {
    float fogFactor = 0.0;
    vec3 fogCol = FogColor_FogOn.rgb;
    if(fog_mode == 2) fogCol = vec3(0.);
    else if(fog_mode == 3) fogCol = vec3(1.);
    else if(fog_mode == 4) fogCol = vec3(0.5);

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
      float fogExp = max(LightDir_FogRate.w, 1.0);
      float f1 = (camera_dist * (-1.0 / range)) + (end / range);
      fogFactor = 1.0 - min(pow(max(f1, 0.0), fogExp), 1.0);
    }

    float layer = 0.0;
    if (mf_meta.x != 0)
    {
      float scaler = fog_density_end_height.w;
      float fogH = fog_density_end_height.z;
      float hWorld = (fogH - world_pos.y) * scaler + glow_pad.y;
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
        float path = camera_dist;
        float y0 = camera.y;
        float y1 = world_pos.y;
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
            path = camera_dist * abs(camBelow ? tPlane : (1.0 - tPlane));
        }
        path = clamp(path, 0.0, camera_dist);
        path = max(path - start, 0.0);
        float hf = 1.0 - exp(-densH * path / distScale);
        fogFactor = max(fogFactor, clamp(hf, 0.0, 1.0));
      }

      float endDist = fog_density_end_height.y;
      if (endDist > 1.0 && length(end_fog_color.rgb) > 0.05)
        fogCol = mix(fogCol, end_fog_color.rgb, clamp(camera_dist / endDist, 0.0, 1.0));
      if (layer > 1e-4 && length(fog_height_color_density.rgb) > 0.05)
        fogCol = mix(fogCol, fog_height_color_density.rgb, layer);
    }

    vec3 fogged = mix(color.rgb, fogCol * fog_premul, clamp(fogFactor, 0.0, 1.0));

    if (mf_meta.x != 0 && mf_meta.w != 0 && sun_fog_color_strength.w > 0.0
        && length(sun_fog_color_strength.rgb) > 1e-5)
    {
      vec3 viewDir = normalize(world_pos - camera);
      vec3 sunDir = normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y));
      float sunAlign = pow(max(dot(viewDir, sunDir), 0.0), 4.0);
      float sunAmt = sunAlign * sun_fog_color_strength.w * fogFactor;
      fogged = mix(fogged, sun_fog_color_strength.rgb * fog_premul, clamp(sunAmt, 0.0, 1.0));
    }

    color.rgb = fogged;
  }

  // VFOG: ray optical depth through oriented ellipsoid (see terrain_frag).
  if (mf_meta.y > 0 && unfogged == 0 && !additive)
  {
    vec3 fogged = color.rgb;
    for (int i = 0; i < 8; ++i)
    {
      if (i >= mf_meta.y)
        break;
      vec3 center = vfog_pos_radius[i].xyz;
      vec4 q = vfog_rotation[i];
      vec3 radii = max(vfog_radius_xyz[i].xyz, vec3(0.05));

      vec3 ro = vec3(-(camera.z - center.z), -(camera.x - center.x), (camera.y - center.y));
      vec3 to_frag_s = vec3(-(world_pos.z - camera.z), -(world_pos.x - camera.x), (world_pos.y - camera.y));
      float max_t = length(to_frag_s);
      if (max_t < 1e-3)
        continue;
      vec3 rd = to_frag_s / max_t;

      vec3 u = -q.xyz;
      float s = q.w;
      ro = (2.0 * dot(u, ro) * u + (s * s - dot(u, u)) * ro + 2.0 * s * cross(u, ro)) / radii;
      rd = (2.0 * dot(u, rd) * u + (s * s - dot(u, u)) * rd + 2.0 * s * cross(u, rd)) / radii;

      float a = dot(rd, rd);
      float b = 2.0 * dot(ro, rd);
      float c = dot(ro, ro) - 1.0;
      float disc = b * b - 4.0 * a * c;
      if (disc <= 0.0 || a < 1e-8)
        continue;
      float sdisc = sqrt(disc);
      float t0 = (-b - sdisc) / (2.0 * a);
      float t1 = (-b + sdisc) / (2.0 * a);
      float t_enter = max(min(t0, t1), 0.0);
      float t_exit = min(max(t0, t1), max_t);
      if (t_exit <= t_enter)
        continue;

      vec3 p0 = (ro + rd * t_enter) * radii;
      vec3 p1 = (ro + rd * t_exit) * radii;
      float path = length(p1 - p0);
      float mean_r = max((radii.x + radii.y + radii.z) * (1.0 / 3.0), 0.05);
      float density = (1.75 * clamp(vfog_color_intensity[i].w, 0.0, 1.0)) / mean_r;
      float vf = 1.0 - exp(-path * density);
      fogged = mix(fogged, vfog_color_intensity[i].rgb * fog_premul, clamp(vf, 0.0, 1.0));
    }
    color.rgb = fogged;
  }

  out_color = color;
}
