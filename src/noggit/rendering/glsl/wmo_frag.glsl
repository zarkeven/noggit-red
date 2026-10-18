// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 410 core

// flags
#define eWMOBatch_ExteriorLit 0x1u
#define eWMOBatch_HasMOCV 0x2u
#define eWMOBatch_Unlit 0x4u
#define eWMOBatch_Unfogged 0x8u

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

uniform vec3 camera;
uniform sampler2DArray texture_samplers[15];
uniform vec3 ambient_color;
uniform sampler2D terrain_blend_color;
uniform vec2 terrain_blend_origin_xz;
uniform float terrain_blend_inv_size;
uniform int wmo_terrain_blend_enabled;

uniform sampler2DShadow sun_shadow_depth;
uniform mat4 sun_shadow_matrix;
uniform vec3 sun_shadow_light_dir;
uniform float shadow_darkness;
uniform float sun_shadow_texel_size;
uniform int realtime_shadows_enabled;

in vec3 f_position;
in vec3 f_normal;
in vec2 f_texcoord;
in vec2 f_texcoord_2;
in vec4 f_vertex_color;

flat in uint flags;
flat in uint wmo_batch_shader;
flat in uint tex_array0;
flat in uint tex_array1;
flat in uint tex0;
flat in uint tex1;
flat in uint alpha_test_mode;

out vec4 out_color;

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

vec4 get_tex_color(vec2 tex_coord, uint tex_sampler, int array_index)
{
  if (tex_sampler == 0)
  {
    return texture(texture_samplers[0], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 1)
  {
    return texture(texture_samplers[1], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 2)
  {
    return texture(texture_samplers[2], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 3)
  {
    return texture(texture_samplers[3], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 4)
  {
    return texture(texture_samplers[4], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 5)
  {
    return texture(texture_samplers[5], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 6)
  {
    return texture(texture_samplers[6], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 7)
  {
    return texture(texture_samplers[7], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 8)
  {
    return texture(texture_samplers[8], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 9)
  {
    return texture(texture_samplers[9], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 10)
  {
    return texture(texture_samplers[10], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 11)
  {
    return texture(texture_samplers[11], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 12)
  {
    return texture(texture_samplers[12], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 13)
  {
    return texture(texture_samplers[13], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 14)
  {
    return texture(texture_samplers[14], vec3(tex_coord, array_index)).rgba;
  }

  return vec4(0);
}

vec3 apply_lighting(vec3 material)
{
  vec3 ambient_term;
  vec3 diffuse_term;
  vec3 vertex_color = bool(flags & eWMOBatch_HasMOCV) ? f_vertex_color.rgb : vec3(0.);

  if(bool(flags & eWMOBatch_Unlit))
  {
    ambient_term = vec3(0.0);
    diffuse_term = vec3(0.0);
  }
  else if(bool(flags & eWMOBatch_ExteriorLit))
  {
    ambient_term = AmbientColor_FogEnd.xyz;
    diffuse_term = DiffuseColor_FogStart.xyz;
  }
  else
  {
    ambient_term = ambient_color;
    diffuse_term = vec3(0.0);
  }

  // apply world lighting
  vec3 currColor;
  vec3 lDiffuse = vec3(0.0, 0.0, 0.0);
  vec3 accumlatedLight = vec3(1.0, 1.0, 1.0);
  float nDotL = 0.0;

  if(!bool(flags & eWMOBatch_Unlit))
  {
    nDotL = clamp(dot(normalize(f_normal), normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y))), 0.0, 1.0);

    vec3 ambientColor = ambient_term + vertex_color;

    vec3 skyColor = (ambientColor * 1.10000002);
    vec3 groundColor = (ambientColor * 0.699999988);

    currColor = mix(groundColor, skyColor, 0.5 + (0.5 * nDotL));
    vec3 sun_diffuse = diffuse_term * nDotL;
    lDiffuse = sun_diffuse;

    if (meta.y != 0)
    {
      vec3 N = normalize(f_normal);
      for (int i = 0; i < 32; ++i)
      {
        if (i >= meta.x)
          break;
        vec3 L = position_radius[i].xyz - f_position;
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
    currColor = ambient_color + vertex_color;
    accumlatedLight = vec3(0.0f, 0.0f, 0.0f);
  }

  vec3 albedo = material.rgb;
  vec3 ambient_lit = albedo * currColor;
  float shadow_mul = 1.0;
  if (realtime_shadows_enabled != 0)
  {
    shadow_mul = sample_gpu_sun_shadow(f_position, f_normal);
  }

  if(bool(flags & eWMOBatch_Unlit))
  {
    return clamp(ambient_lit * shadow_mul, 0.0, 1.0);
  }

  vec3 sun_diffuse = diffuse_term * nDotL;
  vec3 point_diffuse = lDiffuse - sun_diffuse;
  return clamp(ambient_lit + albedo * sun_diffuse * shadow_mul + albedo * point_diffuse, 0.0, 1.0);
}

void main()
{

  float dist_from_camera = distance(camera, f_position);
  bool fog = (FogColor_FogOn.w != 0 || mf_meta.x != 0) && !bool(flags & eWMOBatch_Unfogged);

  vec4 tex = get_tex_color(f_texcoord, tex_array0, int(tex0));
  vec4 tex_2 = get_tex_color(f_texcoord_2, tex_array1, int(tex1));

  float alpha_test = !bool(alpha_test_mode) ? -1.f : (alpha_test_mode < 2 ? 0.878431372 : 0.003921568);

  if(tex.a < alpha_test)
  {
    discard;
  }

  vec4 vertex_color = vec4(0., 0., 0., 1.f);
  vec3 light_color = vec3(1.);

  if(bool(flags & eWMOBatch_HasMOCV))
  {
    vertex_color = f_vertex_color;
  }


  // see: https://github.com/Deamon87/WebWowViewerCpp/blob/master/wowViewerLib/src/glsl/wmoShader.glsl
  float sun_shadow_mul = (realtime_shadows_enabled != 0 && !bool(flags & eWMOBatch_Unlit))
                       ? sample_gpu_sun_shadow(f_position, f_normal)
                       : 1.0;

  if(wmo_batch_shader == 3) // Env
  {
    vec3 env = tex_2.rgb * tex.rgb * sun_shadow_mul;
    out_color = vec4(apply_lighting(tex.rgb) + env, 1.);
  }
  else if(wmo_batch_shader == 5) // EnvMetal
  {
    vec3 env = tex_2.rgb * tex.rgb * tex.a * sun_shadow_mul;
    out_color = vec4(apply_lighting(tex.rgb) + env, 1.);
  }
  else if(wmo_batch_shader == 6) // TwoLayerDiffuse
  {
    vec3 layer2 = mix(tex.rgb, tex_2.rgb, tex_2.a);
    out_color = vec4(apply_lighting(mix(layer2, tex.rgb, vertex_color.a)), 1.);
  }
  else if(wmo_batch_shader == 8) // TwoLayerTerrain (MapObjTwoLayerTerrain; vertex projects tex layer 1 onto world XZ)
  {
    vec3 layer2 = mix(tex.rgb, tex_2.rgb, tex_2.a);
    out_color = vec4(apply_lighting(mix(layer2, tex.rgb, vertex_color.a)), 1.);
  }
  else if (wmo_batch_shader == 21 || wmo_batch_shader == 23)
  {
    // Atlas albedo lives on layer 2. Single-MOTV groups often only have mesh UVs;
    // sampling a missing atlas fetch is black.
    vec3 albedo = tex_2.rgb;
    if (dot(albedo, albedo) < 1e-8)
    {
      albedo = tex.rgb;
    }
    out_color = vec4(apply_lighting(albedo), 1.);
  }
  else if (wmo_batch_shader == 16) // DiffuseTerrain (blend WMO with terrain)
  {
    vec3 wmo_albedo = tex.rgb;

    // Blend mask from vertex color alpha (often sourced from MOCV2 alpha).
    float blend = clamp(vertex_color.a, 0.0, 1.0);

    if (wmo_terrain_blend_enabled != 0 && terrain_blend_inv_size > 0.0 && blend > 0.0001)
    {
      vec2 uv = (f_position.xz - terrain_blend_origin_xz) * terrain_blend_inv_size;
      // Outside the baked terrain region: fall back to plain WMO.
      if (all(greaterThanEqual(uv, vec2(0.0))) && all(lessThanEqual(uv, vec2(1.0))))
      {
        vec3 terrain_albedo = texture(terrain_blend_color, uv).rgb;
        wmo_albedo = mix(wmo_albedo, terrain_albedo, blend);
      }
    }

    out_color = vec4(apply_lighting(wmo_albedo), 1.);
  }
  else // default shader, used for shader 0,1,2,4 (Diffuse, Specular, Metal, Opaque)
  {
    out_color = vec4(apply_lighting(tex.rgb), 1.);
  }

  if(fog)
  {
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
      float fogExp = max(LightDir_FogRate.w, 1.0);
      float f1 = (dist_from_camera * (-1.0 / range)) + (end / range);
      fogFactor = 1.0 - min(pow(max(f1, 0.0), fogExp), 1.0);
    }

    float layer = 0.0;
    if (mf_meta.x != 0)
    {
      float scaler = fog_density_end_height.w;
      float fogH = fog_density_end_height.z;
      float hWorld = (fogH - f_position.y) * scaler + glow_pad.y;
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
        float path = dist_from_camera;
        float y0 = camera.y;
        float y1 = f_position.y;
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
            path = dist_from_camera * abs(camBelow ? tPlane : (1.0 - tPlane));
        }
        path = clamp(path, 0.0, dist_from_camera);
        path = max(path - start, 0.0);
        float hf = 1.0 - exp(-densH * path / distScale);
        fogFactor = max(fogFactor, clamp(hf, 0.0, 1.0));
      }

      float endDist = fog_density_end_height.y;
      if (endDist > 1.0 && length(end_fog_color.rgb) > 0.05)
        fogCol = mix(fogCol, end_fog_color.rgb, clamp(dist_from_camera / endDist, 0.0, 1.0));
      if (layer > 1e-4 && length(fog_height_color_density.rgb) > 0.05)
        fogCol = mix(fogCol, fog_height_color_density.rgb, layer);
    }

    vec3 fogged = mix(out_color.rgb, fogCol, clamp(fogFactor, 0.0, 1.0));

    if (mf_meta.x != 0 && mf_meta.w != 0 && sun_fog_color_strength.w > 0.0
        && length(sun_fog_color_strength.rgb) > 1e-5)
    {
      vec3 viewDir = normalize(f_position - camera);
      vec3 sunDir = normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y));
      float sunAlign = pow(max(dot(viewDir, sunDir), 0.0), 4.0);
      float sunAmt = sunAlign * sun_fog_color_strength.w * fogFactor;
      fogged = mix(fogged, sun_fog_color_strength.rgb, clamp(sunAmt, 0.0, 1.0));
    }

    out_color.rgb = fogged;
  }

  // VFOG: ray optical depth through oriented ellipsoid (see terrain_frag).
  if (mf_meta.y > 0 && !bool(flags & eWMOBatch_Unfogged))
  {
    vec3 fogged = out_color.rgb;
    for (int i = 0; i < 8; ++i)
    {
      if (i >= mf_meta.y)
        break;
      vec3 center = vfog_pos_radius[i].xyz;
      vec4 q = vfog_rotation[i];
      vec3 radii = max(vfog_radius_xyz[i].xyz, vec3(0.05));

      vec3 ro = vec3(-(camera.z - center.z), -(camera.x - center.x), (camera.y - center.y));
      vec3 to_frag_s = vec3(-(f_position.z - camera.z), -(f_position.x - camera.x), (f_position.y - camera.y));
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
      fogged = mix(fogged, vfog_color_intensity[i].rgb, clamp(vf, 0.0, 1.0));
    }
    out_color.rgb = fogged;
  }

  if(out_color.a < alpha_test)
  {
    discard;
  }
}
