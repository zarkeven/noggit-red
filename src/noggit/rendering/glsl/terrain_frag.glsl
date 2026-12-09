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

layout (std140) uniform overlay_params
{
  int draw_shadows;
  int draw_lines;
  int draw_hole_lines;
  int draw_areaid_overlay;
  int draw_terrain_height_contour;
  int draw_wireframe;
  int wireframe_type;
  float wireframe_radius;
  float wireframe_width;
  int draw_impass_overlay;
  int draw_paintability_overlay;
  int draw_selection_overlay;
  vec4 wireframe_color;
  int draw_impassible_climb;
  int climb_use_output_angle;
  int climb_use_smooth_interpolation;
  float climb_value;
  int draw_vertex_color;
  int draw_tileset;
  int draw_groundeffectid_overlay;
  int draw_groundeffect_layerid_overlay;
  int draw_noeffectdoodad_overlay;
  int draw_only_normals;
  int point_normals_up;
  int draw_sea_level_plane;
};

struct ChunkInstanceData
{
  ivec4 ChunkTextureSamplers;
  ivec4 ChunkTextureArrayIDs;
  ivec4 ChunkHoles_DrawImpass_TexLayerCount_CantPaint;
  ivec4 ChunkTexDoAnim;
  ivec4 ChunkTexAnimSpeed;
  ivec4 AreaIDColor_Pad2_DrawSelection;
  ivec4 ChunkXZ_TileXZ;
  ivec4 ChunkTexAnimDir;

  // Mists Heightmapping

  ivec4 ChunkHeightTextureSamplers;
  ivec4 ChunkTextureUVScale;
  vec4 ChunkTextureHeightScale;
  vec4 ChunkTextureHeightOffset;

  vec4 ChunkGroundEffectColor;
  // pack 8x8 bools in two ints. Simplified ChunksLayerEnabled to a bool instead of 2 bits id.
  // If those modes are mutually exclusive, we can do it in ChunkGroundEffectColor for now.
  ivec4 ChunkDoodadsEnabled2_ChunksLayerEnabled2;
};

layout (std140) uniform chunk_instances
{
  ChunkInstanceData instances[256];
};

uniform sampler2DArray shadowmap;
uniform sampler2DArray alphamap;
uniform sampler2D stamp_brush;
uniform sampler2DArray textures[11];
uniform vec3 camera;

uniform int draw_cursor_circle;
uniform vec3 cursor_position;
uniform float cursorRotation;
uniform float outer_cursor_radius;
uniform float inner_cursor_ratio;
uniform vec4 cursor_color;
uniform vec4 inner_cursor_color;
uniform vec4 outer_cursor_color;
uniform bool enable_mists_heightmapping;

in vec3 vary_position;
in vec2 vary_texcoord;
in vec2 vary_t0_uv;
in vec2 vary_t1_uv;
in vec2 vary_t2_uv;
in vec2 vary_t3_uv;
in vec3 vary_normal;
in vec3 vary_mccv;
flat in int instanceID;
flat in vec3 triangle_normal;

out vec4 out_color;

// Chunk Manipulator preview pass:
// - preview_pass == 1: only draw chunks flagged as preview footprint (.g != 0)
// - preview_alpha scales output alpha for blending (e.g. 0.5)
uniform int preview_pass;
uniform float preview_alpha;
uniform int albedo_only;
uniform sampler2DShadow sun_shadow_depth;
uniform mat4 sun_shadow_matrix;
uniform vec3 sun_shadow_light_dir;
uniform float shadow_darkness;
uniform float sun_shadow_texel_size;
uniform int realtime_shadows_enabled;

// WoD+ WMO MOPL terrain-cut volumes (wowlib can_cut_terrain). Fragment discard
// keeps a smooth plane cut instead of MCNK hole stair-steps.
uniform int terrain_cut_enabled;
uniform int terrain_cut_volume_count;
uniform int terrain_cut_volume_start[16];
uniform int terrain_cut_volume_nplanes[16];
uniform vec4 terrain_cut_planes[128];

bool terrainCutPointInsideVolume(vec3 p, int start, int nplanes)
{
  if (nplanes <= 0)
  {
    return false;
  }
  for (int i = 0; i < nplanes; ++i)
  {
    vec4 pl = terrain_cut_planes[start + i];
    if (dot(pl.xyz, p) + pl.w > 0.0)
    {
      return false;
    }
  }
  return true;
}

bool terrainCutDiscard(vec3 p)
{
  if (terrain_cut_enabled == 0 || terrain_cut_volume_count <= 0)
  {
    return false;
  }
  int nvol = min(terrain_cut_volume_count, 16);
  for (int v = 0; v < nvol; ++v)
  {
    if (terrainCutPointInsideVolume(p, terrain_cut_volume_start[v], terrain_cut_volume_nplanes[v]))
    {
      return true;
    }
  }
  return false;
}

const float TILESIZE  = 533.33333;
const float CHUNKSIZE = TILESIZE / 16.0;
const float HOLESIZE  = CHUNKSIZE * 0.25;
const float UNITSIZE = HOLESIZE * 0.5;
const float PI = 3.14159265358979323846;

vec3 random_color(float areaID)
{
  float r = fract(sin(dot(vec2(areaID), vec2(12.9898, 78.233))) * 43758.5453);
  float g = fract(sin(dot(vec2(areaID), vec2(11.5591, 70.233))) * 43569.5451);
  float b = fract(sin(dot(vec2(areaID), vec2(13.1234, 76.234))) * 43765.5452);

  return vec3(r, g, b);
}

vec4 get_tex_color(vec2 tex_coord, int tex_sampler, int array_index)
{
  if (tex_sampler == 0)
  {
    return texture(textures[0], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 1)
  {
    return texture(textures[1], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 2)
  {
    return texture(textures[2], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 3)
  {
    return texture(textures[3], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 4)
  {
    return texture(textures[4], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 5)
  {
    return texture(textures[5], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 6)
  {
    return texture(textures[6], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 7)
  {
    return texture(textures[7], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 8)
  {
    return texture(textures[8], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 9)
  {
    return texture(textures[9], vec3(tex_coord, array_index)).rgba;
  }
  else if (tex_sampler == 10)
  {
    return texture(textures[10], vec3(tex_coord, array_index)).rgba;
  }

  return vec4(0);


  /*
  // This should be more compliant to the GLSL standard, but seems to be slower :(
  vec2 uvDx = dFdx(tex_coord);
  vec2 uvDy = dFdy(tex_coord);
  vec3 uv = vec3(tex_coord, array_index);
  
  switch(tex_sampler) 
  {
    case 0:
      return textureGrad(textures[0], uv, uvDx, uvDy);
    case 1:
      return textureGrad(textures[1], uv, uvDx, uvDy);
    case 2:
      return textureGrad(textures[2], uv, uvDx, uvDy);
    case 3:
      return textureGrad(textures[3], uv, uvDx, uvDy);
    case 4:
      return textureGrad(textures[4], uv, uvDx, uvDy);
    case 5:
      return textureGrad(textures[5], uv, uvDx, uvDy);
    case 6:
      return textureGrad(textures[6], uv, uvDx, uvDy);
    case 7:
      return textureGrad(textures[7], uv, uvDx, uvDy);
    case 8:
      return textureGrad(textures[8], uv, uvDx, uvDy);
    case 9:
      return textureGrad(textures[9], uv, uvDx, uvDy);
    case 10:
      return textureGrad(textures[10], uv, uvDx, uvDy);
    default:
      return vec4(0.0);
  }

  */

}

const int numChunks = 16;
const int numTiles = 64;

vec2 getAdjustedUV(vec2 uv, int textureScale) {
    vec2 worldOffset = (numChunks * instances[instanceID].ChunkXZ_TileXZ.zw) + instances[instanceID].ChunkXZ_TileXZ.xy;

    // Scale the UV coordinates. Wow Interprets texture scaling this way.
    vec2 combinedUV = fract((uv + worldOffset) / ((1 << textureScale) / 8.0f));

    return combinedUV;
}

vec4 mists_texture_blend()
{
  vec3 alpha = texture(alphamap, vec3(vary_texcoord / 8.0, instanceID)).rgb;

  int layer_count = instances[instanceID].ChunkHoles_DrawImpass_TexLayerCount_CantPaint.b;

  alpha.r = mix(alpha.r, 0.0, float(layer_count < 2));
  alpha.g = mix(alpha.g, 0.0, float(layer_count < 3));
  alpha.b = mix(alpha.b, 0.0, float(layer_count < 4));


  vec2 worldScaled_vary_t0_uv = getAdjustedUV(vary_t0_uv/8.0, instances[instanceID].ChunkTextureUVScale.x);
  vec2 worldScaled_vary_t1_uv = getAdjustedUV(vary_t1_uv/8.0, instances[instanceID].ChunkTextureUVScale.y);
  vec2 worldScaled_vary_t2_uv = getAdjustedUV(vary_t2_uv/8.0, instances[instanceID].ChunkTextureUVScale.z);
  vec2 worldScaled_vary_t3_uv = getAdjustedUV(vary_t3_uv/8.0, instances[instanceID].ChunkTextureUVScale.w);

  // Mists HeightMapping: Multi Layer Blending.
  vec4 layer_weights = vec4(1.0 - clamp(dot(vec3(1.0),alpha), 0, 1), alpha);

  vec4 t0h = get_tex_color(worldScaled_vary_t0_uv, instances[instanceID].ChunkHeightTextureSamplers.x, abs(instances[instanceID].ChunkTextureArrayIDs.x));
  vec4 t1h = get_tex_color(worldScaled_vary_t1_uv, instances[instanceID].ChunkHeightTextureSamplers.y, abs(instances[instanceID].ChunkTextureArrayIDs.y));
  vec4 t2h = get_tex_color(worldScaled_vary_t2_uv, instances[instanceID].ChunkHeightTextureSamplers.z, abs(instances[instanceID].ChunkTextureArrayIDs.z));
  vec4 t3h = get_tex_color(worldScaled_vary_t3_uv, instances[instanceID].ChunkHeightTextureSamplers.w, abs(instances[instanceID].ChunkTextureArrayIDs.w));

  vec4 layer_pct = vec4 ( layer_weights.x * ( t0h.a * instances[instanceID].ChunkTextureHeightScale.x + instances[instanceID].ChunkTextureHeightOffset.x)
					 , layer_weights.y * ( t1h.a * instances[instanceID].ChunkTextureHeightScale.y + instances[instanceID].ChunkTextureHeightOffset.y)
					 , layer_weights.z * ( t2h.a * instances[instanceID].ChunkTextureHeightScale.z + instances[instanceID].ChunkTextureHeightOffset.z)
					 , layer_weights.w * ( t3h.a * instances[instanceID].ChunkTextureHeightScale.w + instances[instanceID].ChunkTextureHeightOffset.w)
					 );
  vec4 layer_pct_max = vec4( max( max(layer_pct.x, layer_pct.y) , max(layer_pct.z, layer_pct.w) ) );
  layer_pct = layer_pct * (vec4(1.0) - clamp(layer_pct_max - layer_pct, 0, 1));
  layer_pct = layer_pct / vec4( dot(vec4(1.0),layer_pct) );    

  vec4 t0 = get_tex_color(worldScaled_vary_t0_uv, instances[instanceID].ChunkTextureSamplers.x, 
                          abs(instances[instanceID].ChunkTextureArrayIDs.x)) * layer_pct.x;
  t0.a = mix(t0.a, 0.f, int(instances[instanceID].ChunkTextureArrayIDs.x < 0));

  vec4 t1 = get_tex_color(worldScaled_vary_t1_uv, instances[instanceID].ChunkTextureSamplers.y, 
                        abs(instances[instanceID].ChunkTextureArrayIDs.y)) * layer_pct.y;
  //vec4 t1 = get_tex_color(vary_t1_uv / 5 , instances[instanceID].ChunkTextureSamplers.y, abs(instances[instanceID].ChunkTextureArrayIDs.y));
  t1.a = mix(t1.a, 0.f, int(instances[instanceID].ChunkTextureArrayIDs.y < 0));

  vec4 t2 = get_tex_color(worldScaled_vary_t2_uv, instances[instanceID].ChunkTextureSamplers.z, 
                        abs(instances[instanceID].ChunkTextureArrayIDs.z)) * layer_pct.z;
  t2.a = mix(t2.a, 0.f, int(instances[instanceID].ChunkTextureArrayIDs.z < 0));

  vec4 t3 =get_tex_color(worldScaled_vary_t3_uv, instances[instanceID].ChunkTextureSamplers.w,
                         abs(instances[instanceID].ChunkTextureArrayIDs.w)) * layer_pct.w;
  t3.a = mix(t3.a, 0.f, int(instances[instanceID].ChunkTextureArrayIDs.w < 0));

  return vec4 (t0 + t1 + t2 + t3);//(t0 * (1.0 - (a0 + a1 + a2)) + t1 * a0 + t2 * a1 + t3 * a2);
}

vec4 texture_blend()
{
  vec3 alpha = texture(alphamap, vec3(vary_texcoord / 8.0, instanceID)).rgb;

  int layer_count = instances[instanceID].ChunkHoles_DrawImpass_TexLayerCount_CantPaint.b;

  alpha.r = mix(alpha.r, 0.0, float(layer_count < 2));
  alpha.g = mix(alpha.g, 0.0, float(layer_count < 3));
  alpha.b = mix(alpha.b, 0.0, float(layer_count < 4));

  float a0 = alpha.r;
  float a1 = alpha.g;
  float a2 = alpha.b;

  vec4 t0 = get_tex_color(vary_t0_uv, instances[instanceID].ChunkTextureSamplers.x, abs(instances[instanceID].ChunkTextureArrayIDs.x));
  t0.a = mix(t0.a, 0.f, int(instances[instanceID].ChunkTextureArrayIDs.x < 0));

  vec4 t1 = get_tex_color(vary_t1_uv, instances[instanceID].ChunkTextureSamplers.y, abs(instances[instanceID].ChunkTextureArrayIDs.y));
  t1.a = mix(t1.a, 0.f, int(instances[instanceID].ChunkTextureArrayIDs.y < 0));

  vec4 t2 = get_tex_color(vary_t2_uv, instances[instanceID].ChunkTextureSamplers.z, abs(instances[instanceID].ChunkTextureArrayIDs.z));
  t2.a = mix(t2.a, 0.f, int(instances[instanceID].ChunkTextureArrayIDs.z < 0));

  vec4 t3 = get_tex_color(vary_t3_uv, instances[instanceID].ChunkTextureSamplers.w, abs(instances[instanceID].ChunkTextureArrayIDs.w));
  t3.a = mix(t3.a, 0.f, int(instances[instanceID].ChunkTextureArrayIDs.w < 0));

  return vec4 (t0 * (1.0 - (a0 + a1 + a2)) + t1 * a0 + t2 * a1 + t3 * a2);
}

float contour_alpha(float unit_size, float pos, float line_width)
{
  float f = abs(fract((pos + unit_size*0.5) / unit_size) - 0.5);
  float df = abs(line_width / unit_size);
  return smoothstep(0.0, df, f);
}

float contour_alpha(float unit_size, vec2 pos, vec2 line_width)
{
  return 1.0 - min( contour_alpha(unit_size, pos.x, line_width.x)
                  , contour_alpha(unit_size, pos.y, line_width.y)
                  );
}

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

void main()
{
  if (terrainCutDiscard(vary_position))
  {
    discard;
  }

  float dist_from_camera = distance(camera, vary_position);

  vec3 fw = fwidth(vary_position.xyz);

  if (albedo_only != 0)
  {
    vec4 base = enable_mists_heightmapping ? mists_texture_blend() : texture_blend();
    out_color = vec4(base.rgb, 1.0);
    return;
  }

  // calc world lighting
  vec3 currColor;
  vec3 lDiffuse = vec3(0.0, 0.0, 0.0);
  // vec3 accumlatedLight = vec3(1.0, 1.0, 1.0);

  vec3 normalized_normal = normalize(vary_normal);
  if(point_normals_up == 1)
  {
    normalized_normal = vec3(0, 1, 0);
  }
  float nDotL = clamp(dot(normalized_normal, normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y))), 0.0, 1.0);

  vec3 skyColor = (AmbientColor_FogEnd.xyz * 1.10000002);
  vec3 groundColor = (AmbientColor_FogEnd.xyz * 0.699999988);

  currColor = mix(groundColor, skyColor, 0.5 + (0.5 * nDotL));
  lDiffuse = DiffuseColor_FogStart.xyz * nDotL;

  vec3 reflection = normalize(normalized_normal - normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y)));
  float specularFactor = max(dot(reflection, normalize(camera - vary_position)), 0.0);

  // blend textures
  if(enable_mists_heightmapping)
  {
	  out_color = mix(vec4(1.0, 1.0, 1.0, 0.0), mists_texture_blend(), int(instances[instanceID].ChunkHoles_DrawImpass_TexLayerCount_CantPaint.b > 0));
  }
  else
  {
	  out_color = mix(vec4(1.0, 1.0, 1.0, 0.0), texture_blend(), int(instances[instanceID].ChunkHoles_DrawImpass_TexLayerCount_CantPaint.b > 0));
  }

  if (draw_tileset == 0)
  {
    out_color = vec4(1.0, 1.0, 1.0, 1.0);
  }

  vec3 spc = out_color.a * out_color.rgb * pow(specularFactor, 8);
  out_color.a = 1.0;

  // apply vertex color
  if (draw_vertex_color != 0)
  {
    out_color.rgb *= vary_mccv;
  }

  // apply world lighting
  if (meta.y != 0)
  {
    for (int i = 0; i < 32; ++i)
    {
      if (i >= meta.x)
        break;
      vec3 L = position_radius[i].xyz - vary_position;
      float dist = length(L);
      float radius = position_radius[i].w;
      float start = max(0.0, attenuation[i].x);
      float end = attenuation[i].y > 0.0 ? attenuation[i].y : radius;
      if (dist > end)
        continue;

      // Single smoothstep (no extra square): squaring made falloff very tight near attenuation_end.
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
      float ndotl = max(dot(normalized_normal, ldir), 0.0);
      vec3 cookie = sample_point_light_cookie(i, ldir);
      lDiffuse += color_intensity[i].xyz * (color_intensity[i].w * att * ndotl * spot_mask * cookie);
    }
  }

  vec3 lit = out_color.rgb * (currColor + lDiffuse + spc);
  if (realtime_shadows_enabled != 0)
  {
    lit *= sample_gpu_sun_shadow(vary_position, vary_normal);
  }

  out_color.rgb = clamp(lit, 0.0, 1.0);

  // apply overlays
  if(draw_paintability_overlay != 0 && instances[instanceID].ChunkHoles_DrawImpass_TexLayerCount_CantPaint.a != 0)
  {
    out_color *= vec4(1.0, 0.0, 0.0, 1.0);
  }

  if(draw_areaid_overlay != 0)
  {
    out_color.rgb = out_color.rgb * 0.3 + random_color(instances[instanceID].AreaIDColor_Pad2_DrawSelection.r);
  }



  if(draw_groundeffectid_overlay != 0)
  {
    out_color.rgb = out_color.rgb * 0.3 + instances[instanceID].ChunkGroundEffectColor.rgb;
  }

  if(draw_groundeffect_layerid_overlay != 0)
  {
    // if chuck does not have our texture it is set as black color
    if (instances[instanceID].ChunkGroundEffectColor.rgb == vec3(0.0, 0.0, 0.0))
    {
      out_color.rgb = out_color.rgb * 0.3 + instances[instanceID].ChunkGroundEffectColor.rgb;
    }
    else
    {
      uint is_active = 0;

      uvec2 tile_index = uvec2(uint(floor(vary_position.x / TILESIZE)), uint(floor(vary_position.z / TILESIZE)));
      vec2 tile_base_pos = vec2(float(tile_index.x * TILESIZE), float(tile_index.y * TILESIZE));
      uvec2 chunk_index = uvec2(uint(floor(instanceID / 16)), uint(floor(instanceID % 16)));
      vec2 chunk_base_pos = vec2(float(chunk_index.x * CHUNKSIZE), float(chunk_index.y * CHUNKSIZE));
      uint unit_x = uint(floor((vary_position.x - (tile_base_pos.x + chunk_base_pos.x)) / UNITSIZE));
      uint unit_z = uint(floor((vary_position.z - (tile_base_pos.y + chunk_base_pos.y)) / UNITSIZE));

      // x and y aren't swapped because getDoodadActiveLayerIdAt() already does it in code
      if (unit_x < 4)
      {
        is_active =  uint(instances[instanceID].ChunkDoodadsEnabled2_ChunksLayerEnabled2.b) & (1 << ((unit_x * 8) + unit_z) );
      }
      else
      {
        is_active =  uint(instances[instanceID].ChunkDoodadsEnabled2_ChunksLayerEnabled2.a) & (1 << ((unit_x * 8) + unit_z) - 32 ); // (unit_x-4) * 8 + unit_z)
      }

      if (is_active != 0)
      {
        // if set, draw chunk in green
        out_color.rgb = mix(vec3(0.0, 1.0, 0.0), out_color.rgb, 0.7);
      }
      else
      {
        // else, draw in red
        out_color.rgb = mix(vec3(1.0, 0.0, 0.0), out_color.rgb, 0.7);
      }
    }
  }

  // render mode for ge doodads enabled on chunk unit. no_render set = white
  if(draw_noeffectdoodad_overlay != 0)
  {
    uint no_doodad = 0;
  
    uvec2 tile_index = uvec2(uint(floor(vary_position.x / TILESIZE)), uint(floor(vary_position.z / TILESIZE)));
    vec2 tile_base_pos = vec2(float(tile_index.x * TILESIZE), float(tile_index.y * TILESIZE));
    uvec2 chunk_index = uvec2(uint(floor(instanceID / 16)), uint(floor(instanceID % 16)));
    // uint chunk_x = uint(floor( (vary_position.x - tile_base_pos.x) / CHUNKSIZE));
    // uint chunk_y = uint(floor( (vary_position.z - tile_base_pos.y) / CHUNKSIZE));
    vec2 chunk_base_pos = vec2(float(chunk_index.x * CHUNKSIZE), float(chunk_index.y * CHUNKSIZE));
    uint unit_x = uint(floor((vary_position.x - (tile_base_pos.x + chunk_base_pos.x)) / UNITSIZE));
    uint unit_z = uint(floor((vary_position.z - (tile_base_pos.y + chunk_base_pos.y)) / UNITSIZE));
  
    // swapped x and y order, the data is wrongly ordered when loaded
    if (unit_z < 4)
    {
      no_doodad =  uint(instances[instanceID].ChunkDoodadsEnabled2_ChunksLayerEnabled2.r) & (1 << ((unit_z * 8) + unit_x) );
    }
    else
    {
      no_doodad =  uint(instances[instanceID].ChunkDoodadsEnabled2_ChunksLayerEnabled2.g) & (1 << ((unit_z * 8) + unit_x) - 32 ); // (unit_x-4) * 8 + unit_z)
    }
  
    if (no_doodad != 0)
    {
      // if set, draw chunk in white
      out_color.rgb = mix(vec3(1.0), out_color.rgb, 0.5);
    }
    else
    {
      // else, draw in black(default)
      out_color.rgb = mix(vec3(0.0), out_color.rgb, 0.5);
    }
  }

  if(draw_impass_overlay != 0 && instances[instanceID].ChunkHoles_DrawImpass_TexLayerCount_CantPaint.g != 0)
  {
    out_color.rgb = mix(vec3(1.0), out_color.rgb, 0.5);
  }

  // Chunk selection / preview overlays. Chunk flags are stored in the instance UBO:
  // - .a (w): selected chunks (Chunk Manipulator quick selection, plus tile selection)
  // - .g (y): paste preview footprint (Chunk Manipulator cached paste at cursor)
  if (draw_selection_overlay != 0)
  {
    if (instances[instanceID].AreaIDColor_Pad2_DrawSelection.a != 0)
    {
      vec3 sel_col = vec3(0.20, 1.00, 0.45);
      out_color.rgb = mix(out_color.rgb, sel_col, 0.45);
    }

    if (instances[instanceID].AreaIDColor_Pad2_DrawSelection.g != 0)
    {
      vec3 prev_col = vec3(0.20, 1.00, 0.45);
      out_color.rgb = mix(out_color.rgb, prev_col, 0.30);
    }
  }

  if (draw_shadows != 0)
  {
    float shadow_alpha = texture(shadowmap, vec3(vary_texcoord / 8.0, instanceID)).r;
    out_color = vec4 (out_color.rgb * (1.0 - shadow_alpha), 1.0);
  }

  if (draw_terrain_height_contour != 0)
  {
    out_color = vec4(out_color.rgb * contour_alpha(4.0, vary_position.y+0.1, fw.y), 1.0);
  }

  bool lines_drawn = false;
  if(draw_lines != 0)
  {
    vec4 color = vec4(0.0, 0.0, 0.0, 0.0);

    // fwidth scales screen-space line thickness; half multipliers = half as thick on screen
    color.a = contour_alpha(TILESIZE, vary_position.xz, fw.xz * 0.75);
    color.r = color.a > 0.0 ? 0.8 : 0.0;

    if(color.a == 0.0)
    {
      color.a = contour_alpha(CHUNKSIZE, vary_position.xz, fw.xz * 0.5);
      color.b = color.a > 0.0 ? 0.8 : 0.0;
    }
    if(draw_hole_lines != 0 && color.a == 0.0)
    {
      color.a = contour_alpha(UNITSIZE, vary_position.xz, fw.xz * 0.75);
      color.g = 0.8;
    }

    lines_drawn = color.a > 0.0;
    out_color.rgb = mix(out_color.rgb, color.rgb, color.a);
  }


  if(FogColor_FogOn.w != 0 || mf_meta.x != 0)
  {
    // LightData: classic FogEnd*FogScaler when authored; otherwise FogHeight plane.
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
      float hWorld = (fogH - vary_position.y) * scaler + glow_pad.y;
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
        float y1 = vary_position.y;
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
      vec3 viewDir = normalize(vary_position - camera);
      vec3 sunDir = normalize(vec3(LightDir_FogRate.x, -LightDir_FogRate.z, LightDir_FogRate.y));
      float sunAlign = pow(max(dot(viewDir, sunDir), 0.0), 4.0);
      float sunAmt = sunAlign * sun_fog_color_strength.w * fogFactor;
      fogged = mix(fogged, sun_fog_color_strength.rgb, clamp(sunAmt, 0.0, 1.0));
    }

    out_color.rgb = fogged;
  }

  // Local volumetric fog (VFOG). Client draws an M2 fog-volume mesh; approximate by
  // integrating optical depth of the camera→surface ray through each oriented ellipsoid
  // (not "is the surface point inside?" — that paints a blurry stain on terrain).
  if (mf_meta.y > 0)
  {
    vec3 fogged = out_color.rgb;
    for (int i = 0; i < 8; ++i)
    {
      if (i >= mf_meta.y)
        break;
      vec3 center = vfog_pos_radius[i].xyz;
      vec4 q = vfog_rotation[i];
      vec3 radii = max(vfog_radius_xyz[i].xyz, vec3(0.05));

      // Client → server direction (inverse of to_client linear map, no zeropoint).
      vec3 ro = vec3(-(camera.z - center.z), -(camera.x - center.x), (camera.y - center.y));
      vec3 to_frag_s = vec3(-(vary_position.z - camera.z), -(vary_position.x - camera.x), (vary_position.y - camera.y));
      float max_t = length(to_frag_s);
      if (max_t < 1e-3)
        continue;
      vec3 rd = to_frag_s / max_t;

      // Inverse-rotate into ellipsoid local, then scale to unit sphere.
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

  if(draw_wireframe != 0 && !lines_drawn)
  {
    // true by default => type 0
	  bool draw_wire = true;
      float real_wireframe_radius = max(outer_cursor_radius * wireframe_radius, 2.0 * UNITSIZE);

	  if(wireframe_type == 1)
	  {
		  draw_wire = (length(vary_position.xz - cursor_position.xz) < real_wireframe_radius);
	  }

	  if(draw_wire)
	  {
		  float alpha = contour_alpha(UNITSIZE, vary_position.xz, fw.xz * wireframe_width);
		  float xmod = mod(vary_position.x, UNITSIZE);
		  float zmod = mod(vary_position.z, UNITSIZE);
		  float d = length(fw.xz) * wireframe_width;
		  float diff = min( min(abs(xmod - zmod), abs(xmod - UNITSIZE + zmod))
                      , min(abs(zmod - xmod), abs(zmod + UNITSIZE - zmod))
                      );

		  alpha = max(alpha, 1.0 - smoothstep(0.0, d, diff));
          out_color.rgb = mix(out_color.rgb, wireframe_color.rgb, wireframe_color.a *alpha);
	  }
  }

  if (preview_pass != 0)
  {
    // Only draw the preview footprint (destination chunks).
    if (instances[instanceID].AreaIDColor_Pad2_DrawSelection.g == 0)
    {
      discard;
    }
    out_color.a *= preview_alpha;
  }

  if (draw_impassible_climb != 0)
  {
      vec4 color = vec4(out_color.r, out_color.g, out_color.b, 0.5);
      vec3 use_normal;

      if (climb_use_smooth_interpolation != 0)
      {
          use_normal = vary_normal;
      }
      else
      {
          use_normal = triangle_normal;
      }

      float d1 = use_normal.y;
      float d2 = sqrt(use_normal.x * use_normal.x +
                      use_normal.y * use_normal.y +
                      use_normal.z * use_normal.z);

      if (d2 > 0.0)
      {
          float normal_angle = acos(d1/d2);

          if (climb_use_output_angle != 0)
          {
              color.r = normal_angle;
          }
          else
          {
              if (normal_angle > climb_value)
              {
                  color.r = 1.0;
              }
          }
      }


      out_color.rgb = mix(out_color.rgb, color.rgb, color.a);
  }

  if(draw_cursor_circle == 1)
  {
    float diff = length(vary_position.xz - cursor_position.xz);
    diff = min(abs(diff - outer_cursor_radius), abs(diff - outer_cursor_radius * inner_cursor_ratio));
    float alpha = smoothstep(0.0, length(fw.xz), diff);

    out_color.rgb = mix(cursor_color.rgb, out_color.rgb, alpha);
  }
  else if(draw_cursor_circle == 3)
  {
    float dist = length(vary_position.xz - cursor_position.xz);
    float inner_radius = outer_cursor_radius * inner_cursor_ratio;
    float at_outer = abs(dist - outer_cursor_radius);
    float at_inner = abs(dist - inner_radius);
    float line_width = length(fw.xz);

    float angle = atan(vary_position.z - cursor_position.z, vary_position.x - cursor_position.x);
    const float dash_count = 48.0;
    float dash = step(0.5, fract(angle / (2.0 * PI) * dash_count));

    float outer_alpha = (1.0 - smoothstep(0.0, line_width, at_outer)) * dash;
    float inner_alpha = (1.0 - smoothstep(0.0, line_width, at_inner)) * dash;

    if (at_outer <= at_inner)
    {
      out_color.rgb = mix(outer_cursor_color.rgb, out_color.rgb, 1.0 - outer_alpha);
    }
    else
    {
      out_color.rgb = mix(inner_cursor_color.rgb, out_color.rgb, 1.0 - inner_alpha);
    }
  }
  else if(draw_cursor_circle == 2)
  {
    float angle = cursorRotation * 2.0 * PI;
    vec2 topleft = cursor_position.xz;
    topleft.x -= outer_cursor_radius;
    topleft.y -= outer_cursor_radius;
    vec2 texcoord = (vary_position.xz - topleft) / outer_cursor_radius * 0.5 - 0.5;
    vec2 rotatedTexcoord;
    rotatedTexcoord.x = texcoord.x * cos(angle) + texcoord.y * sin(angle) + 0.5;
    rotatedTexcoord.y = texcoord.y * cos(angle) - texcoord.x * sin(angle) + 0.5;
    /*out_color.rgb = mix(out_color.rgb, texture(stampBrush, rotatedTexcoord).rgb
    , 1.0 * (int(length(vary_position.xz - cursor_position.xz) / outer_cursor_radius < 1.0))
    * (1.0 - length(vary_position.xz - cursor_position.xz) / outer_cursor_radius));*/
    out_color.rgb = mix(out_color.rgb, cursor_color.rgb, texture(stamp_brush, rotatedTexcoord).r
    * int(abs(vary_position.x - cursor_position.x) <= outer_cursor_radius
    && abs(vary_position.z - cursor_position.z) <= outer_cursor_radius));
    /*vec2 posRel = vary_position.xz - cursor_position.xz;
    float pos_x = posRel.x * sin(angle) - posRel.y * cos(angle);
    float pos_z = posRel.y * sin(angle) + posRel.x * cos(angle);
    float diff_x = abs(pos_x);
    float diff_z = abs(pos_z);
    float inner_radius = outer_cursor_radius * inner_cursor_ratio;
    float d = length(fw);
    float alpha = 1.0 * (1 - int((diff_x < outer_cursor_radius && diff_z < outer_cursor_radius
    && (outer_cursor_radius - diff_x <= d || outer_cursor_radius - diff_z <= d)) || (diff_x < inner_radius
    && diff_z < inner_radius && (inner_radius - diff_x <= d || inner_radius - diff_z <= d))));
    out_color.rgb = mix(cursor_color.rgb, out_color.rgb, alpha);*/
  }

  if(draw_only_normals != 0)
  {
    out_color.rgb = vec3(vary_normal.z * -1, vary_normal.y, vary_normal.x * -1) * 0.5 + 0.5;
  }

}
