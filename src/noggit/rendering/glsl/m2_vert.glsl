// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#version 330 core

// Match MapHeaders.h / terrain_vert.glsl: ADT tile and MCNK outer size in world yards.
const float kWoWTilesize = 533.33333;
const float kWoWChunksize = kWoWTilesize / 16.0;

in vec3 pos;
in vec3 normal;
in vec2 texcoord1;
in vec2 texcoord2;
in uvec4 bones_weight;
in uvec4 bones_indices;

#ifdef instanced
  in mat4 transform;
#else
  uniform mat4 transform;
#endif

uniform samplerBuffer bone_matrices;

out vec2 vary_uv1;
out vec2 vary_uv2;
out vec2 vary_uv3;
out vec2 vary_uv4;
out float camera_dist;
out vec3 norm;
out vec3 world_pos;
out float edge_fade_factor;

uniform mat4 model_view;
uniform mat4 projection;


uniform int tex_unit_lookup_1;
uniform int tex_unit_lookup_2;
uniform int tex_unit_lookup_3;
uniform int tex_unit_lookup_4;

uniform mat4 tex_matrix_1;
uniform mat4 tex_matrix_2;
uniform mat4 tex_matrix_3;
uniform mat4 tex_matrix_4;

uniform bool anim_bones;

// The batch's shader table entry uses a Diffuse_EdgeFade_* vertex shader.
uniform int edge_fade;

// Bit 0: apply chunk UV to texcoord path for texture unit 1; bit 1: for unit 2 (see ModelRender / terrain bind).
uniform int terrain_uv_mask;
uniform vec2 terrain_chunk_corner_xz;

// code from https://wowdev.wiki/M2/.skin#Environment_mapping
vec2 sphere_map(vec3 vert, vec3 norm)
{
  vec3 normPos = -(normalize(vert));
  vec3 temp = (normPos - (norm * (2.0 * dot(normPos, norm))));
  temp = vec3(temp.x, temp.y, temp.z + 1.0);
 
  return ((normalize(temp).xy * 0.5) + vec2(0.5));
}

// The client's edgeScan: fades a batch out as it turns edge-on to the viewer. Both
// arguments are in view space, where the camera sits at the origin, so -normalize(pos)
// points back at it. Faces more than ~67 degrees off-axis reach zero.
float edge_scan(vec3 view_pos, vec3 view_normal)
{
  float facing = clamp(dot(-normalize(view_pos), view_normal), 0.0, 1.0);
  return clamp(2.7 * facing * facing - 0.4, 0.0, 1.0);
}

vec2 chunk_terrain_uv(vec3 world_pos)
{
  return clamp((world_pos.xz - terrain_chunk_corner_xz) / vec2(kWoWChunksize), vec2(0.0), vec2(1.0));
}

// `tex_matrix` is the layer's own UV animation; `tex_unit_lookup` only chooses which of
// the two vertex UV sets feeds it. Layers 2 and 3 exist for the crossfade combiners,
// whose client vertex shader is Diffuse_T1_T1_T1_T2 — three layers sharing UV set 1 with
// different matrices, then one on UV set 2.
vec2 get_texture_uv(int tex_unit_lookup, mat4 tex_matrix, vec3 vert, vec3 norm, vec3 world_pos, mat4 inst_transform)
{
  if(tex_unit_lookup == 0)
  {
    return sphere_map(vert, norm);
  }
  else if(tex_unit_lookup == 1)
  {
    if ((terrain_uv_mask & 1) != 0)
    {
      return chunk_terrain_uv(world_pos);
    }
    // glm::translate stores the offset in column 3. Extra transpose moved it
    // into the unused 4th row, so TextureAnim UV scrolls (waterfalls, etc.) froze.
    return (tex_matrix * vec4(texcoord1, 0.0, 1.0)).xy;
  }
  else if(tex_unit_lookup == 2)
  {
    if ((terrain_uv_mask & 2) != 0)
    {
      return chunk_terrain_uv(world_pos);
    }
    return (tex_matrix * vec4(texcoord2, 0.0, 1.0)).xy;
  }
  else if(tex_unit_lookup == 4)
  {
    // Match prepareDraw: bit 0 = layer 0 uses chunk UV, bit 1 = layer 1. Ground lookup must honor either bit
    // (e.g. env + projected terrain on T2 with mask 0b10 only).
    if ((terrain_uv_mask & 3) != 0)
    {
      return chunk_terrain_uv(world_pos);
    }
    // Chunk-period tiling; subtract instance translation so UVs do not slide when the whole doodad is moved.
    vec2 origin_xz = inst_transform[3].xz;
    return fract((world_pos.xz - origin_xz) / kWoWChunksize);
  }
  else
  {
    return vec2(0.0);
  }
}

mat4 get_bone_matrix(uint bone_index)
{
  mat4 matrix;
  int pixel_start = int(bone_index) * 4;
  matrix[0] = texelFetch(bone_matrices, pixel_start).rgba;
  matrix[1] = texelFetch(bone_matrices, pixel_start + 1).rgba;
  matrix[2] = texelFetch(bone_matrices, pixel_start + 2).rgba;
  matrix[3] = texelFetch(bone_matrices, pixel_start + 3).rgba;

  return matrix;
}

void main()
{
  mat4 boneTransformMat = mat4(1.0);

  if (anim_bones)
  {
    // wowlib: the four weights sum to 255. Unweighted verts (common on static
    // canopy geosets of otherwise skinned trees) must stay in bind pose — a
    // zero matrix makes clip-space w=0 and the vertex shader throws them off
    // screen. Remainder goes to bone 0, matching the client.
    float wx = float(bones_weight.x);
    float wy = float(bones_weight.y);
    float wz = float(bones_weight.z);
    float ww = float(bones_weight.w);
    float wsum = wx + wy + wz + ww;
    if (wsum >= 0.5)
    {
      boneTransformMat = mat4(0.0);
      boneTransformMat += (wx / 255.0) * get_bone_matrix(bones_indices.x);
      boneTransformMat += (wy / 255.0) * get_bone_matrix(bones_indices.y);
      boneTransformMat += (wz / 255.0) * get_bone_matrix(bones_indices.z);
      boneTransformMat += (ww / 255.0) * get_bone_matrix(bones_indices.w);
      float rem = 255.0 - wsum;
      if (rem > 0.5)
      {
        boneTransformMat += (rem / 255.0) * get_bone_matrix(0u);
      }
    }
  }

  mat4 worldMatrix = transform * boneTransformMat;
  mat4 cameraMatrix = model_view * worldMatrix;
  mat3 normMatrix = mat3(worldMatrix);

  vec4 world_vertex = worldMatrix * vec4(pos, 1.0);

  if (any(isnan(world_vertex)) || any(isinf(world_vertex)) || abs(world_vertex.w) < 1e-8)
  {
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
    norm = vec3(0.0, 1.0, 0.0);
    world_pos = vec3(0.0);
    vary_uv1 = vec2(0.0);
    vary_uv2 = vec2(0.0);
    vary_uv3 = vec2(0.0);
    vary_uv4 = vec2(0.0);
    camera_dist = 0.0;
    edge_fade_factor = 1.0;
    return;
  }

  vec4 vertex = model_view * world_vertex;

  // important to normalize because of the scaling !!
  norm = normalize(normMatrix * normal);
  world_pos = world_vertex.xyz;

  vary_uv1 = get_texture_uv(tex_unit_lookup_1, tex_matrix_1, vertex.xyz, norm, world_pos, transform);
  vary_uv2 = get_texture_uv(tex_unit_lookup_2, tex_matrix_2, vertex.xyz, norm, world_pos, transform);
  vary_uv3 = get_texture_uv(tex_unit_lookup_3, tex_matrix_3, vertex.xyz, norm, world_pos, transform);
  vary_uv4 = get_texture_uv(tex_unit_lookup_4, tex_matrix_4, vertex.xyz, norm, world_pos, transform);

  // `norm` stays in world space for lighting; edgeScan needs the view-space normal.
  edge_fade_factor = edge_fade != 0
    ? edge_scan(vertex.xyz, normalize(mat3(cameraMatrix) * normal))
    : 1.0;

  camera_dist = -vertex.z;
  gl_Position = projection * vertex;
}
