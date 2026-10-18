// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/rendering/LodAdtRender.hpp>

#include <noggit/adt/LodAdt.hpp>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/MapHeaders.h>
#include <noggit/map_index.hpp>
#include <noggit/scoped_blp_texture_reference.hpp>
#include <noggit/TextureManager.h>
#include <noggit/World.h>

#include <ClientData.hpp>

#include <opengl/context.hpp>
#include <opengl/context.inl>
#include <opengl/scoped.hpp>
#include <opengl/shader.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <sstream>
#include <utility>

namespace Noggit::Rendering
{
namespace
{
  [[nodiscard]] int tile_key(int x, int z)
  {
    return z * 64 + x;
  }

  [[nodiscard]] std::string maptexture_path(std::string const& basename, int x, int z)
  {
    std::ostringstream ss;
    ss << "textures/maptextures/" << basename << "_" << x << "_" << z << ".blp";
    return ss.str();
  }
}

  void LodAdtRenderer::upload()
  {
    if (_ready)
    {
      return;
    }

    _program.reset(new OpenGL::program{
      { GL_VERTEX_SHADER, OpenGL::shader::src_from_qrc("lod_adt_vs") },
      { GL_FRAGMENT_SHADER, OpenGL::shader::src_from_qrc("lod_adt_fs") },
    });

    {
      OpenGL::Scoped::use_program shader{ *_program };
      shader.bind_uniform_block("lighting", 1);
      shader.uniform("maptexture", 0);
    }

    _ready = true;
  }

  void LodAdtRenderer::unload()
  {
    _program.reset();
    _tiles.clear();
    _covers = {};
    _ready = false;
  }

  void LodAdtRenderer::invalidate_tile(TileIndex const& tile)
  {
    if (!tile.is_valid())
    {
      return;
    }
    _tiles.erase(tile_key(static_cast<int>(tile.x), static_cast<int>(tile.z)));
  }

  void LodAdtRenderer::invalidate_all()
  {
    _tiles.clear();
    _covers = {};
  }

  int LodAdtRenderer::pick_level(float dist_xz, std::size_t level_count)
  {
    if (level_count == 0)
    {
      return 0;
    }
    float const t = dist_xz / TILESIZE;
    int band = 0;
    if (t < 3.f) { band = 4; }
    else if (t < 5.f) { band = 3; }
    else if (t < 8.f) { band = 2; }
    else if (t < 12.f) { band = 1; }
    else { band = 0; }
    return std::min(band, static_cast<int>(level_count) - 1);
  }

  void LodAdtRenderer::walk_nodes(GpuTile const& gpu
                                , std::uint16_t node_idx
                                , int x0
                                , int z0
                                , int size
                                , glm::vec3 const& camera
                                , std::vector<std::pair<std::uint32_t, std::uint32_t>>& ranges)
  {
    if (node_idx == noggit::adt::kLodNoChild || node_idx >= gpu.nodes.size())
    {
      return;
    }

    auto const& node = gpu.nodes[node_idx];
    float const cx = gpu.origin.x + (static_cast<float>(x0) + static_cast<float>(size) * 0.5f) * UNITSIZE;
    float const cz = gpu.origin.z + (static_cast<float>(z0) + static_cast<float>(size) * 0.5f) * UNITSIZE;
    float const dx = camera.x - cx;
    float const dz = camera.z - cz;
    float const dist = std::sqrt(dx * dx + dz * dz);
    float const world_size = static_cast<float>(size) * UNITSIZE;

    bool has_child = false;
    for (auto c : node.children)
    {
      if (c != noggit::adt::kLodNoChild)
      {
        has_child = true;
        break;
      }
    }

    if (!has_child || dist > world_size * 1.75f)
    {
      if (node.length > 0)
      {
        ranges.emplace_back(node.index, node.length);
      }
      return;
    }

    int const half = size / 2;
    if (half < 1)
    {
      if (node.length > 0)
      {
        ranges.emplace_back(node.index, node.length);
      }
      return;
    }

    walk_nodes(gpu, node.children[0], x0, z0, half, camera, ranges);
    walk_nodes(gpu, node.children[1], x0 + half, z0, half, camera, ranges);
    walk_nodes(gpu, node.children[2], x0, z0 + half, half, camera, ranges);
    walk_nodes(gpu, node.children[3], x0 + half, z0 + half, half, camera, ranges);
  }

  LodAdtRenderer::GpuTile* LodAdtRenderer::ensure_tile(World* world, TileIndex const& tile)
  {
    int const key = tile_key(static_cast<int>(tile.x), static_cast<int>(tile.z));
    auto it = _tiles.find(key);
    if (it != _tiles.end())
    {
      return it->second.get();
    }

    auto gpu = std::make_unique<GpuTile>();
    auto* client_data = Noggit::Application::NoggitApplication::instance()->clientData();
    noggit::adt::LodAdt lod;
    if (!noggit::adt::LodAdt::load_from_client(client_data, world->basename, tile, lod)
        || lod.empty())
    {
      gpu->missing = true;
      GpuTile* raw = gpu.get();
      _tiles.emplace(key, std::move(gpu));
      return raw;
    }

    float const origin_x = TILESIZE * static_cast<float>(tile.x);
    float const origin_z = TILESIZE * static_cast<float>(tile.z);
    float const step = UNITSIZE;

    gpu->vertices.resize(lod.heights.size(), glm::vec3(0.f));
    std::size_t const n_h = lod.heights.size();
    std::size_t const n_corner = std::min(n_h, static_cast<std::size_t>(noggit::adt::kLodCornerCount));
    for (std::size_t i = 0; i < n_corner; ++i)
    {
      int const gx = static_cast<int>(i % noggit::adt::kLodGrid);
      int const gz = static_cast<int>(i / noggit::adt::kLodGrid);
      gpu->vertices[i] = glm::vec3(
        origin_x + static_cast<float>(gx) * step
      , lod.heights[i]
      , origin_z + static_cast<float>(gz) * step);
    }

    std::size_t const inner_base = static_cast<std::size_t>(noggit::adt::kLodCornerCount);
    std::size_t const n_inner = std::min(
      n_h > inner_base ? n_h - inner_base : 0
    , static_cast<std::size_t>(noggit::adt::kLodInnerCount));
    for (std::size_t i = 0; i < n_inner; ++i)
    {
      int const gx = static_cast<int>(i % noggit::adt::kLodInner);
      int const gz = static_cast<int>(i / noggit::adt::kLodInner);
      gpu->vertices[inner_base + i] = glm::vec3(
        origin_x + (static_cast<float>(gx) + 0.5f) * step
      , lod.heights[inner_base + i]
      , origin_z + (static_cast<float>(gz) + 0.5f) * step);
    }

    std::size_t const skirt_base = inner_base + static_cast<std::size_t>(noggit::adt::kLodInnerCount);
    if (n_h > skirt_base)
    {
      for (std::size_t i = 0; i < lod.skirt_source.size() && skirt_base + i < n_h; ++i)
      {
        std::uint16_t const src = lod.skirt_source[i];
        glm::vec3 p = (src < gpu->vertices.size()) ? gpu->vertices[src] : glm::vec3(origin_x, 0.f, origin_z);
        p.y = lod.heights[skirt_base + i];
        gpu->vertices[skirt_base + i] = p;
      }
    }
    else if (!lod.skirt_source.empty())
    {
      gpu->vertices.reserve(gpu->vertices.size() + lod.skirt_source.size());
      for (std::uint16_t src : lod.skirt_source)
      {
        glm::vec3 p = (src < gpu->vertices.size()) ? gpu->vertices[src] : glm::vec3(origin_x, 0.f, origin_z);
        p.y -= noggit::adt::kLodSkirtDropYards;
        gpu->vertices.push_back(p);
      }
    }

    gpu->origin = glm::vec3(origin_x, 0.f, origin_z);
    gpu->all_indices = lod.indices;
    gpu->nodes = lod.nodes;
    if (!lod.levels.empty())
    {
      for (auto const& lvl : lod.levels)
      {
        gpu->level_ranges.emplace_back(lvl.height_index, lvl.height_length);
        gpu->skirt_ranges.emplace_back(lvl.map_area_low_index, lvl.map_area_low_length);
      }
    }
    else
    {
      gpu->level_ranges.emplace_back(0u, static_cast<std::uint32_t>(gpu->all_indices.size()));
      gpu->skirt_ranges.emplace_back(0u, 0u);
    }

    glm::vec3 bmin(std::numeric_limits<float>::max());
    glm::vec3 bmax(std::numeric_limits<float>::lowest());
    for (auto const& v : gpu->vertices)
    {
      bmin = glm::min(bmin, v);
      bmax = glm::max(bmax, v);
    }
    gpu->center = (bmin + bmax) * 0.5f;
    gpu->radius = glm::length(bmax - bmin) * 0.5f;

    std::string const tex_path = maptexture_path(world->basename, static_cast<int>(tile.x), static_cast<int>(tile.z));
    BlizzardArchive::Listfile::FileKey const tex_key(tex_path);
    if (client_data && client_data->exists(tex_key))
    {
      gpu->maptex = std::make_unique<scoped_blp_texture_reference>(tex_key, world->renderContext());
    }

    gpu->vaos.upload();
    gpu->buffers.upload();

    gl.bindVertexArray(gpu->vaos[0]);
    gl.bindBuffer(GL_ARRAY_BUFFER, gpu->buffers[0]);
    gl.bufferData(GL_ARRAY_BUFFER
                , static_cast<GLsizeiptr>(gpu->vertices.size() * sizeof(glm::vec3))
                , gpu->vertices.data()
                , GL_STATIC_DRAW);
    gl.enableVertexAttribArray(0);
    gl.vertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);

    gl.bindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu->buffers[1]);
    gl.bufferData(GL_ELEMENT_ARRAY_BUFFER
                , static_cast<GLsizeiptr>(gpu->all_indices.size() * sizeof(std::uint16_t))
                , gpu->all_indices.data()
                , GL_STATIC_DRAW);

    gl.bindVertexArray(0);
    gpu->uploaded = true;

    GpuTile* raw = gpu.get();
    _tiles.emplace(key, std::move(gpu));
    return raw;
  }

  void LodAdtRenderer::draw(World* world
                           , glm::mat4x4 const& model_view
                           , glm::mat4x4 const& projection
                           , glm::vec3 const& camera
                           , math::frustum const& frustum
                           , float view_distance
                           , display_mode /*display*/)
  {
    _covers = {};
    if (!world || !_ready || !_program)
    {
      return;
    }

    TileIndex const cam_tile(camera);
    int const load_r = world->mapIndex.loadingRadius();
    int lod_r = static_cast<int>(std::ceil(view_distance / TILESIZE)) + 1;
    lod_r = std::clamp(lod_r, load_r + 1, 16);

    OpenGL::Scoped::use_program shader{ *_program };
    shader.uniform("model_view", model_view);
    shader.uniform("projection", projection);
    shader.uniform("tile_size", TILESIZE);
    shader.uniform("fallback_color", glm::vec3(0.22f, 0.32f, 0.18f));

    gl.activeTexture(GL_TEXTURE0);

    int const cam_x = static_cast<int>(cam_tile.x);
    int const cam_z = static_cast<int>(cam_tile.z);

    for (int z = cam_z - lod_r; z <= cam_z + lod_r; ++z)
    {
      for (int x = cam_x - lod_r; x <= cam_x + lod_r; ++x)
      {
        TileIndex const idx(static_cast<std::size_t>(x), static_cast<std::size_t>(z));
        if (!idx.is_valid() || !world->mapIndex.hasTile(idx))
        {
          continue;
        }
        if (world->mapIndex.tileLoaded(idx) || world->mapIndex.tileAwaitingLoading(idx))
        {
          continue;
        }

        float const origin_x = TILESIZE * static_cast<float>(x);
        float const origin_z = TILESIZE * static_cast<float>(z);
        glm::vec3 const center(origin_x + TILESIZE * 0.5f, camera.y, origin_z + TILESIZE * 0.5f);
        if (!frustum.intersectsSphere(center, static_cast<float>(TILE_RADIUS)))
        {
          continue;
        }

        GpuTile* gpu = ensure_tile(world, idx);
        if (!gpu || gpu->missing || !gpu->uploaded || gpu->all_indices.empty())
        {
          continue;
        }

        float const dx = camera.x - gpu->center.x;
        float const dz = camera.z - gpu->center.z;
        float const dist = std::sqrt(dx * dx + dz * dz);
        std::vector<std::pair<std::uint32_t, std::uint32_t>> ranges;
        if (!gpu->nodes.empty())
        {
          walk_nodes(*gpu, 0, 0, 0, 128, camera, ranges);
        }
        if (ranges.empty())
        {
          int const level = pick_level(dist, gpu->level_ranges.size());
          auto const range = gpu->level_ranges[static_cast<std::size_t>(level)];
          if (range.second > 0)
          {
            ranges.push_back(range);
          }
        }
        if (ranges.empty())
        {
          continue;
        }

        shader.uniform("tile_origin_xz", glm::vec2(origin_x, origin_z));

        bool has_tex = false;
        if (gpu->maptex && gpu->maptex->get() && gpu->maptex->get()->finishedLoading())
        {
          if (!gpu->maptex->get()->is_uploaded())
          {
            gpu->maptex->get()->upload();
          }
          gpu->maptex->get()->bind();
          has_tex = true;
        }
        shader.uniform("has_maptexture", has_tex ? 1 : 0);

        gl.bindVertexArray(gpu->vaos[0]);
        shader.attrib("position", gpu->buffers[0], 3, GL_FLOAT, GL_FALSE, 0, 0);
        gl.bindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu->buffers[1]);

        for (auto const& range : ranges)
        {
          gl.drawElements(GL_TRIANGLES
                        , static_cast<GLsizei>(range.second)
                        , GL_UNSIGNED_SHORT
                        , reinterpret_cast<void*>(static_cast<std::uintptr_t>(range.first) * sizeof(std::uint16_t)));
        }

        int const skirt_level = pick_level(dist, gpu->skirt_ranges.size());
        if (skirt_level < static_cast<int>(gpu->skirt_ranges.size()))
        {
          auto const skirt = gpu->skirt_ranges[static_cast<std::size_t>(skirt_level)];
          if (skirt.second > 0)
          {
            gl.drawElements(GL_TRIANGLES
                          , static_cast<GLsizei>(skirt.second)
                          , GL_UNSIGNED_SHORT
                          , reinterpret_cast<void*>(static_cast<std::uintptr_t>(skirt.first) * sizeof(std::uint16_t)));
          }
        }

        _covers[static_cast<std::size_t>(z)][static_cast<std::size_t>(x)] = 1;
      }
    }

    gl.bindVertexArray(0);
  }

  bool LodAdtRenderer::covers_tile(int tile_x, int tile_z) const
  {
    if (tile_x < 0 || tile_z < 0 || tile_x > 63 || tile_z > 63)
    {
      return false;
    }
    return _covers[static_cast<std::size_t>(tile_z)][static_cast<std::size_t>(tile_x)] != 0;
  }
}
