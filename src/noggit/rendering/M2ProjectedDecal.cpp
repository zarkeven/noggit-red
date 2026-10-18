// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include "M2ProjectedDecal.hpp"

#include <noggit/MapChunk.h>
#include <noggit/MapHeaders.h>
#include <noggit/Model.h>
#include <noggit/World.h>

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace Noggit::Rendering
{
  namespace
  {
    bool fit_uv_on_axes(
        glm::vec3 const& p0, glm::vec3 const& p1, glm::vec3 const& p2
      , glm::vec2 const& uv0, glm::vec2 const& uv1, glm::vec2 const& uv2
      , int axis_a, int axis_b
      , ProjectedDecalUvMap& out
    )
    {
      auto comp = [](glm::vec3 const& p, int axis) -> float
      {
        return (axis == 0) ? p.x : ((axis == 1) ? p.y : p.z);
      };

      glm::mat3 M(
          glm::vec3(comp(p0, axis_a), comp(p1, axis_a), comp(p2, axis_a))
        , glm::vec3(comp(p0, axis_b), comp(p1, axis_b), comp(p2, axis_b))
        , glm::vec3(1.f, 1.f, 1.f)
      );
      float const det = glm::determinant(M);
      if (!std::isfinite(det) || std::abs(det) < 1e-8f)
      {
        return false;
      }

      glm::mat3 const inv = glm::inverse(M);
      out.u_row = inv * glm::vec3(uv0.x, uv1.x, uv2.x);
      out.v_row = inv * glm::vec3(uv0.y, uv1.y, uv2.y);
      out.axis_a = axis_a;
      out.axis_b = axis_b;
      out.valid = true;
      return true;
    }

    float triangle_area2(float ax, float ay, float bx, float by, float cx, float cy)
    {
      return std::abs((bx - ax) * (cy - ay) - (cx - ax) * (by - ay));
    }

    // Skin geoset vstart is a local lookup index. Draw uses remapped global
    // _indices; those are the verts the projector actually covers.
    template<typename Fn>
    void for_each_pass_global_index(
        Model const* model
      , std::uint32_t index_start
      , std::uint16_t index_count
      , std::uint16_t vertex_start
      , std::uint16_t vertex_end
      , Fn&& fn
    )
    {
      if (!model)
      {
        return;
      }
      if (index_count >= 3
          && static_cast<std::size_t>(index_start) + index_count <= model->_indices.size())
      {
        for (std::uint16_t i = 0; i < index_count; ++i)
        {
          fn(static_cast<std::size_t>(model->_indices[index_start + i]));
        }
        return;
      }
      for (std::uint16_t i = vertex_start; i < vertex_end; ++i)
      {
        fn(static_cast<std::size_t>(i));
      }
    }

    bool uv_map_matches_mesh(
        Model const* model
      , ProjectedDecalUvMap const& map
      , std::uint32_t index_start
      , std::uint16_t index_count
      , std::uint16_t vertex_start
      , std::uint16_t vertex_end
    )
    {
      if (!map.valid)
      {
        return false;
      }
      int checked = 0;
      bool ok = true;
      for_each_pass_global_index(model, index_start, index_count, vertex_start, vertex_end
        , [&](std::size_t i)
      {
        if (!ok || i >= model->_vertices.size())
        {
          return;
        }
        glm::vec2 const got = map.apply(model->_vertices[i].position);
        glm::vec2 const want = model->_vertices[i].texcoords[0];
        if (glm::length(got - want) > 0.12f)
        {
          ok = false;
        }
        ++checked;
      });
      return ok && checked >= 3;
    }
  }

  glm::vec2 ProjectedDecalUvMap::apply(glm::vec3 const& model_pos) const
  {
    auto comp = [](glm::vec3 const& p, int axis) -> float
    {
      return (axis == 0) ? p.x : ((axis == 1) ? p.y : p.z);
    };
    glm::vec3 const h(comp(model_pos, axis_a), comp(model_pos, axis_b), 1.f);
    return glm::vec2(glm::dot(u_row, h), glm::dot(v_row, h));
  }

  std::uint64_t hash_transform_mat4(glm::mat4x4 const& m)
  {
    std::uint64_t h = 14695981039346656037ull;
    float const* p = glm::value_ptr(m);
    for (int i = 0; i < 16; ++i)
    {
      std::uint32_t bits = 0;
      std::memcpy(&bits, p + i, sizeof(bits));
      h ^= bits;
      h *= 1099511628211ull;
    }
    return h;
  }

  ProjectedDecalUvMap make_projected_uv_map(
      Model const* model
    , std::uint32_t index_start
    , std::uint16_t index_count
    , std::uint16_t vertex_start
    , std::uint16_t vertex_end
  )
  {
    ProjectedDecalUvMap map;
    if (!model || model->_vertices.empty())
    {
      return map;
    }

    auto pick = [&](std::size_t i0, std::size_t i1, std::size_t i2) -> bool
    {
      if (i0 >= model->_vertices.size() || i1 >= model->_vertices.size()
          || i2 >= model->_vertices.size())
      {
        return false;
      }
      ModelVertex const& a = model->_vertices[i0];
      ModelVertex const& b = model->_vertices[i1];
      ModelVertex const& c = model->_vertices[i2];
      if (fit_uv_on_axes(a.position, b.position, c.position
                        , a.texcoords[0], b.texcoords[0], c.texcoords[0]
                        , 0, 2, map)
          && uv_map_matches_mesh(model, map, index_start, index_count, vertex_start, vertex_end))
      {
        return true;
      }
      if (fit_uv_on_axes(a.position, b.position, c.position
                        , a.texcoords[0], b.texcoords[0], c.texcoords[0]
                        , 0, 1, map)
          && uv_map_matches_mesh(model, map, index_start, index_count, vertex_start, vertex_end))
      {
        return true;
      }
      return fit_uv_on_axes(a.position, b.position, c.position
                           , a.texcoords[0], b.texcoords[0], c.texcoords[0]
                           , 2, 1, map)
          && uv_map_matches_mesh(model, map, index_start, index_count, vertex_start, vertex_end);
    };

    float best_area = -1.f;
    std::size_t best[3] = {0, 0, 0};
    bool found = false;

    auto consider = [&](std::size_t i0, std::size_t i1, std::size_t i2)
    {
      if (i0 >= model->_vertices.size() || i1 >= model->_vertices.size()
          || i2 >= model->_vertices.size())
      {
        return;
      }
      glm::vec3 const& a = model->_vertices[i0].position;
      glm::vec3 const& b = model->_vertices[i1].position;
      glm::vec3 const& c = model->_vertices[i2].position;
      float const area = triangle_area2(a.x, a.z, b.x, b.z, c.x, c.z);
      if (area > best_area)
      {
        best_area = area;
        best[0] = i0;
        best[1] = i1;
        best[2] = i2;
        found = true;
      }
    };

    if (index_count >= 3
        && static_cast<std::size_t>(index_start) + index_count <= model->_indices.size())
    {
      for (std::uint16_t i = 0; i + 2 < index_count; i += 3)
      {
        consider(model->_indices[index_start + i]
               , model->_indices[index_start + i + 1]
               , model->_indices[index_start + i + 2]);
      }
    }
    else
    {
      for (std::uint16_t i = vertex_start; i + 2 < vertex_end; i += 3)
      {
        consider(i, i + 1, i + 2);
      }
    }

    if (found && pick(best[0], best[1], best[2]))
    {
      return map;
    }

    map = {};
    glm::vec3 mn(0.f);
    glm::vec3 mx(0.f);
    glm::vec2 uvn(0.f);
    glm::vec2 uvx(0.f);
    bool any = false;
    for_each_pass_global_index(model, index_start, index_count, vertex_start, vertex_end
      , [&](std::size_t i)
    {
      if (i >= model->_vertices.size())
      {
        return;
      }
      if (!any)
      {
        mn = mx = model->_vertices[i].position;
        uvn = uvx = model->_vertices[i].texcoords[0];
        any = true;
      }
      else
      {
        mn = glm::min(mn, model->_vertices[i].position);
        mx = glm::max(mx, model->_vertices[i].position);
        uvn = glm::min(uvn, model->_vertices[i].texcoords[0]);
        uvx = glm::max(uvx, model->_vertices[i].texcoords[0]);
      }
    });
    if (!any)
    {
      return map;
    }
    float const dx = mx.x - mn.x;
    float const dz = mx.z - mn.z;
    if (std::abs(dx) < 1e-5f || std::abs(dz) < 1e-5f)
    {
      return map;
    }
    glm::vec2 const duv = uvx - uvn;
    map.u_row = glm::vec3(duv.x / dx, 0.f, uvn.x - (duv.x / dx) * mn.x);
    map.v_row = glm::vec3(0.f, duv.y / dz, uvn.y - (duv.y / dz) * mn.z);
    map.axis_a = 0;
    map.axis_b = 2;
    map.valid = true;
    return map;
  }

  void projected_decal_world_aabb(
      Model const* model
    , glm::mat4x4 const& world_from_model
    , std::uint32_t index_start
    , std::uint16_t index_count
    , std::uint16_t vertex_start
    , std::uint16_t vertex_end
    , glm::vec3& aabb_min
    , glm::vec3& aabb_max
  )
  {
    aabb_min = glm::vec3(std::numeric_limits<float>::max());
    aabb_max = glm::vec3(std::numeric_limits<float>::lowest());
    if (!model)
    {
      return;
    }
    for_each_pass_global_index(model, index_start, index_count, vertex_start, vertex_end
      , [&](std::size_t i)
    {
      if (i >= model->_vertices.size())
      {
        return;
      }
      glm::vec3 const w = glm::vec3(world_from_model * glm::vec4(model->_vertices[i].position, 1.f));
      aabb_min = glm::min(aabb_min, w);
      aabb_max = glm::max(aabb_max, w);
    });
  }

  namespace
  {
    template<typename Fn>
    void visit_chunks_in_aabb(
        World* world
      , glm::vec3 const& world_aabb_min
      , glm::vec3 const& world_aabb_max
      , ProjectedDecalCacheKey& key_out
      , Fn&& fn
    )
    {
      float const mid_y = 0.5f * (world_aabb_min.y + world_aabb_max.y);
      float const minx = std::min(world_aabb_min.x, world_aabb_max.x) - 0.25f;
      float const maxx = std::max(world_aabb_min.x, world_aabb_max.x) + 0.25f;
      float const minz = std::min(world_aabb_min.z, world_aabb_max.z) - 0.25f;
      float const maxz = std::max(world_aabb_min.z, world_aabb_max.z) + 0.25f;

      if (!std::isfinite(minx) || !std::isfinite(maxx)
          || !std::isfinite(minz) || !std::isfinite(maxz))
      {
        return;
      }
      // A bogus projector AABB (unskinned verts, inverted bounds) used to walk
      // the whole continent. Ground sheets are a couple of tiles at most.
      constexpr float kMaxSpan = TILESIZE * 3.f;
      if ((maxx - minx) > kMaxSpan || (maxz - minz) > kMaxSpan)
      {
        return;
      }

      for (float z = minz; z <= maxz + CHUNKSIZE; z += CHUNKSIZE)
      {
        for (float x = minx; x <= maxx + CHUNKSIZE; x += CHUNKSIZE)
        {
          MapChunk* chunk = world->getChunkAt(glm::vec3(x, mid_y, z));
          if (!chunk)
          {
            continue;
          }

          bool seen = false;
          for (std::size_t i = 0; i + 1 < key_out.chunk_xz.size(); i += 2)
          {
            if (std::abs(key_out.chunk_xz[i] - chunk->xbase) < 0.01f
                && std::abs(key_out.chunk_xz[i + 1] - chunk->zbase) < 0.01f)
            {
              seen = true;
              break;
            }
          }
          if (seen)
          {
            continue;
          }
          key_out.chunk_xz.push_back(chunk->xbase);
          key_out.chunk_xz.push_back(chunk->zbase);
          key_out.serials.push_back(chunk->heightSerial());
          fn(chunk);
        }
      }
    }
  }

  void collect_projected_decal_chunk_key(
      World* world
    , glm::vec3 const& world_aabb_min
    , glm::vec3 const& world_aabb_max
    , ProjectedDecalCacheKey& key_out
  )
  {
    key_out.chunk_xz.clear();
    key_out.serials.clear();
    if (!world)
    {
      return;
    }
    visit_chunks_in_aabb(world, world_aabb_min, world_aabb_max, key_out, [](MapChunk*) {});
  }

  void stamp_projected_decal_on_terrain(
      World* world
    , glm::mat4x4 const& world_from_model
    , ProjectedDecalUvMap const& uv_map
    , glm::vec3 const& world_aabb_min
    , glm::vec3 const& world_aabb_max
    , std::vector<ProjectedDecalVert>& verts
    , std::vector<std::uint32_t>& indices
    , ProjectedDecalCacheKey& key_out
  )
  {
    verts.clear();
    indices.clear();
    key_out.chunk_xz.clear();
    key_out.serials.clear();

    if (!world || !uv_map.valid)
    {
      return;
    }

    glm::mat4x4 const model_from_world = glm::inverse(world_from_model);

    auto push_tri = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c)
    {
      glm::vec3 n = glm::cross(b - a, c - a);
      float const n2 = glm::dot(n, n);
      if (n2 < 1e-12f)
      {
        return;
      }
      n *= 1.f / std::sqrt(n2);
      if (n.y < 0.f)
      {
        n = -n;
      }

      auto uv_of = [&](glm::vec3 const& w) -> glm::vec2
      {
        glm::vec3 const local = glm::vec3(model_from_world * glm::vec4(w, 1.f));
        return uv_map.apply(local);
      };

      glm::vec2 const uva = uv_of(a);
      glm::vec2 const uvb = uv_of(b);
      glm::vec2 const uvc = uv_of(c);

      auto inside = [](glm::vec2 const& uv)
      {
        return uv.x >= -0.05f && uv.x <= 1.05f && uv.y >= -0.05f && uv.y <= 1.05f;
      };
      if (!inside(uva) && !inside(uvb) && !inside(uvc))
      {
        return;
      }

      constexpr float kBias = 0.04f;
      std::uint32_t const base = static_cast<std::uint32_t>(verts.size());
      verts.push_back({a + n * kBias, n, uva});
      verts.push_back({b + n * kBias, n, uvb});
      verts.push_back({c + n * kBias, n, uvc});
      indices.push_back(base);
      indices.push_back(base + 1);
      indices.push_back(base + 2);
    };

    float const minx = std::min(world_aabb_min.x, world_aabb_max.x) - UNITSIZE;
    float const maxx = std::max(world_aabb_min.x, world_aabb_max.x) + UNITSIZE;
    float const minz = std::min(world_aabb_min.z, world_aabb_max.z) - UNITSIZE;
    float const maxz = std::max(world_aabb_min.z, world_aabb_max.z) + UNITSIZE;

    visit_chunks_in_aabb(world, world_aabb_min, world_aabb_max, key_out, [&](MapChunk* chunk)
    {
        for (int cz = 0; cz < 8; ++cz)
        {
          for (int cx = 0; cx < 8; ++cx)
          {
            float const x0 = chunk->xbase + static_cast<float>(cx) * UNITSIZE;
            float const z0 = chunk->zbase + static_cast<float>(cz) * UNITSIZE;
            if (x0 + UNITSIZE < minx || x0 > maxx || z0 + UNITSIZE < minz || z0 > maxz)
            {
              continue;
            }
            if (chunk->isHole(cx / 2, cz / 2))
            {
              continue;
            }

            glm::vec3 const& a = chunk->mVertices[MapChunk::indexNoLoD(cz, cx)];
            glm::vec3 const& b = chunk->mVertices[MapChunk::indexNoLoD(cz, cx + 1)];
            glm::vec3 const& c = chunk->mVertices[MapChunk::indexNoLoD(cz + 1, cx)];
            glm::vec3 const& d = chunk->mVertices[MapChunk::indexNoLoD(cz + 1, cx + 1)];
            glm::vec3 const& m = chunk->mVertices[MapChunk::indexLoD(cz, cx)];

            push_tri(m, a, c);
            push_tri(m, c, d);
            push_tri(m, d, b);
            push_tri(m, b, a);
          }
        }
    });
  }

  bool projected_decal_cache_hit(
      ProjectedDecalCacheKey const& a
    , ProjectedDecalCacheKey const& b
  )
  {
    if (a.transform_hash != b.transform_hash
        || a.index_start != b.index_start
        || a.serials.size() != b.serials.size()
        || a.chunk_xz.size() != b.chunk_xz.size())
    {
      return false;
    }
    return a.serials == b.serials && a.chunk_xz == b.chunk_xz;
  }

  bool projected_decal_cache_hit(
      ProjectedDecalCacheEntry const& entry
    , ProjectedDecalCacheKey const& key
  )
  {
    return projected_decal_cache_hit(entry.key, key);
  }

  void follow_m2_vertices_to_terrain(
      World* world
    , glm::mat4x4 const& world_from_model
    , std::vector<ModelVertex> const& src
    , std::vector<ModelVertex>& dst
    , ProjectedDecalCacheKey& key_out
  )
  {
    dst = src;
    key_out.chunk_xz.clear();
    key_out.serials.clear();
    if (!world || src.empty())
    {
      return;
    }

    float min_y = src[0].position.y;
    glm::vec3 aabb_min(std::numeric_limits<float>::max());
    glm::vec3 aabb_max(std::numeric_limits<float>::lowest());
    for (ModelVertex const& v : src)
    {
      min_y = std::min(min_y, v.position.y);
      glm::vec3 const w = glm::vec3(world_from_model * glm::vec4(v.position, 1.f));
      aabb_min = glm::min(aabb_min, w);
      aabb_max = glm::max(aabb_max, w);
    }
    collect_projected_decal_chunk_key(world, aabb_min, aabb_max, key_out);

    glm::mat4x4 const model_from_world = glm::inverse(world_from_model);
    constexpr float kBias = 0.05f;
    float const mid_y = 0.5f * (aabb_min.y + aabb_max.y);

    for (ModelVertex& v : dst)
    {
      glm::vec3 w = glm::vec3(world_from_model * glm::vec4(v.position, 1.f));
      MapChunk* chunk = world->getChunkAt(glm::vec3(w.x, mid_y, w.z));
      float ground = w.y;
      if (chunk && chunk->sampleTerrainHeightAt(w.x, w.z, ground))
      {
        w.y = ground + (v.position.y - min_y) + kBias;
        v.position = glm::vec3(model_from_world * glm::vec4(w, 1.f));
      }
    }
  }
}
