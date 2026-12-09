// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/application/Configuration/NoggitApplicationConfiguration.hpp>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/Log.h>
#include <noggit/MapHeaders.h>
#include <noggit/MapTile.h>
#include <noggit/ModelInstance.h>
#include <noggit/rendering/Primitives.hpp>
#include <noggit/scoped_blp_texture_reference.hpp>
#include <noggit/TextureManager.h>
#include <noggit/WMO.h> // WMO
#include <noggit/WMOInstance.h>

#include <opengl/shader.hpp>

#include <math/bounding_box.hpp>
#include <math/frustum.hpp>
#include <math/ray.hpp>

#include <algorithm>
#include <sstream>

#include <QtCore/QSettings>

#include <ClientData.hpp>

WMOInstance::WMOInstance(BlizzardArchive::Listfile::FileKey const& file_key, ENTRY_MODF const* d, Noggit::NoggitRenderContext context)
  : SceneObject(SceneObjectTypes::eWMO, context)
  , wmo(file_key, context)
  , mFlags(d->flags)
  , mNameset(d->nameSet)
  , _doodadset(d->doodadSet)
{
  pos = glm::vec3(d->pos[0], d->pos[1], d->pos[2]);
  dir = math::degrees::vec3{math::degrees(d->rot[0])._, math::degrees(d->rot[1])._, math::degrees(d->rot[2])._ };

  uid = d->uniqueID;

  bool modern_features = Noggit::Application::NoggitApplication::instance()->getConfiguration()->modern_features;

  if (modern_features)
  {
      scale = static_cast<float>(d->scale) / 1024.0f;
  }
  else
  {
      scale = 1.0f;
  }

  extents[0] = glm::vec3(d->extents[0][0], d->extents[0][1], d->extents[0][2]);
  extents[1] = glm::vec3(d->extents[1][0], d->extents[1][1], d->extents[1][2]);

  _need_recalc_extents = true;
  updateTransformMatrix();
  rebuild_doodads_from_sets();
}

WMOInstance::WMOInstance(BlizzardArchive::Listfile::FileKey const& file_key, Noggit::NoggitRenderContext context)
  : SceneObject(SceneObjectTypes::eWMO, context)
  , wmo(file_key, context)
  , mFlags(0)
  , mNameset(0)
  , _doodadset(0)
{
  change_doodadset(_doodadset);
  pos = glm::vec3(0.0f, 0.0f, 0.0f);
  dir = math::degrees::vec3(math::degrees(0)._, math::degrees(0)._, math::degrees(0)._);
  uid = 0;
  _context = context;

  _need_recalc_extents = true;
  updateTransformMatrix();
}

WMOInstance::WMOInstance(WMOInstance&& other) noexcept
  : SceneObject(other._type, other._context)
  , wmo(std::move(other.wmo))
  , group_extents(other.group_extents)
  , mFlags(other.mFlags)
  , mNameset(other.mNameset)
  , _doodadset(other._doodadset)
  , _mwds_set_indices(other._mwds_set_indices)
  , _doodads_per_group(other._doodads_per_group)
  , _need_doodadset_update(other._need_doodadset_update)
  , _need_recalc_extents(other._need_recalc_extents)
{
  std::swap(extents, other.extents);
  pos = other.pos;
  scale = other.scale;
  dir = other.dir;
  _context = other._context;
  uid = other.uid;

  _transform_mat = other._transform_mat;
  _transform_mat_inverted = other._transform_mat_inverted;
}

WMOInstance& WMOInstance::operator= (WMOInstance&& other) noexcept
{
  std::swap(wmo, other.wmo);
  std::swap(pos, other.pos);
  std::swap(extents, other.extents);
  std::swap(group_extents, other.group_extents);
  std::swap(dir, other.dir);
  std::swap(uid, other.uid);
  std::swap(scale, other.scale);
  std::swap(mFlags, other.mFlags);
  std::swap(mNameset, other.mNameset);
  std::swap(_doodadset, other._doodadset);
  std::swap(_mwds_set_indices, other._mwds_set_indices);
  std::swap(_doodads_per_group, other._doodads_per_group);
  std::swap(_need_doodadset_update, other._need_doodadset_update);
  std::swap(_transform_mat, other._transform_mat);
  std::swap(_transform_mat_inverted, other._transform_mat_inverted);
  std::swap(_context, other._context);
  std::swap(_need_recalc_extents, other._need_recalc_extents);
  return *this;
}

void WMOInstance::draw ( OpenGL::Scoped::use_program& wmo_shader
                       , const glm::mat4x4 const& model_view
                       , const glm::mat4x4 const& projection
                       , math::frustum const& frustum
                       , const float& cull_distance
                       , const glm::vec3& camera
                       , bool force_box
                       , bool draw_doodads
                       , bool draw_fog
                       , bool is_selected
                       , int animtime
                       , bool world_has_skies
                       , display_mode display
                       , bool no_cull
                       , bool draw_exterior
                       , bool render_selection_aabb
                       , bool render_group_bounds
                       , bool shadow_depth_pass
                       , bool draw_missing_placeholder
                       )
{
  if (!wmo->finishedLoading())
  {
    return;
  }

  ensureExtents();

  // Missing client file: draw a magenta placeholder box at the instance extents instead of nothing.
  if (wmo->loading_failed())
  {
    if (shadow_depth_pass || !draw_missing_placeholder)
    {
      return;
    }

    if (!no_cull && !frustum.intersects(extents[1], extents[0]))
    {
      return;
    }

    gl.enable(GL_BLEND);
    gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glm::vec4 const color = is_selected ? glm::vec4(0.0f, 1.0f, 0.0f, 1.0f)
                                        : glm::vec4(1.0f, 0.0f, 1.0f, 1.0f);

    Noggit::Rendering::Primitives::WireBox::getInstance(_context).draw(model_view
       , projection
       , glm::mat4x4(glm::mat4x4(1))
       , color
       , extents[0]
       , extents[1]);
    return;
  }

  {
    unsigned region_visible = 0;

    if (!no_cull)
    {
      for (auto& tile : getTiles())
      {
        if (tile->renderer()->objectsFrustumCullTest() && !tile->renderer()->isOccluded())
        {
          region_visible = tile->renderer()->objectsFrustumCullTest();

          if (tile->renderer()->objectsFrustumCullTest() > 1)
            break;
        }
      }
    }

    if (!no_cull && (!region_visible || (region_visible <= 1 && !frustum.intersects(extents[1], extents[0]))))
    {
      return;
    }

    wmo_shader.uniform("transform", _transform_mat);

    wmo->renderer()->draw( wmo_shader
              , model_view
              , projection
              , _transform_mat
              , is_selected || _grouped
              , frustum
              , cull_distance
              , camera
              , draw_doodads
              , draw_fog
              , animtime
              , world_has_skies
              , display
              , !draw_exterior
              , render_group_bounds
              , _grouped
              , shadow_depth_pass
              );
  }

  // axis aligned bounding box (extents)
  if (render_selection_aabb && (force_box || is_selected) && !_grouped)
  {
    gl.enable(GL_BLEND);
    gl.blendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glm::vec4 color = force_box || _grouped ? glm::vec4(0.5f, 0.5f, 1.0f, 0.5f) // light purple-blue
        : glm::vec4(0.0f, 1.0f, 0.0f, 1.0f); // green

    Noggit::Rendering::Primitives::WireBox::getInstance(_context).draw(model_view
       , projection
       , glm::mat4x4(glm::mat4x4(1))
       , color
       , extents[0]
       , extents[1]);
  }
}

void WMOInstance::intersect (math::ray const& ray, selection_result* results, bool do_exterior)
{
  if (!finishedLoading())
    return;

  ensureExtents();

  if (!ray.intersect_bounds (extents[0], extents[1]))
  {
    return;
  }

  if (wmo->loading_failed())
  {
    if (auto const dist = ray.intersect_bounds (extents[0], extents[1]))
    {
      results->emplace_back (*dist, this);
    }
    return;
  }

  math::ray subray(_transform_mat_inverted, ray);

  for (auto&& result : wmo->intersect(subray, do_exterior))
  {
    results->emplace_back (result, this);
  }
}

std::array<glm::vec3, 2> const& WMOInstance::getExtents()
{
  ensureExtents();

  return extents;
}

std::array<glm::vec3, 2> const& WMOInstance::getLocalExtents() const
{

  return { wmo->extents[0], wmo->extents[1] };
}

std::array<glm::vec3, 8> WMOInstance::getBoundingBox()
{
  // auto extents = getExtents();
  if (_need_recalc_extents)
    updateTransformMatrix();

  // note, doesn't include group bounds like recalcExtents(), this just trusts blizzard.

  math::aabb const relative_to_model(wmo->extents[0], wmo->extents[1]);

  return relative_to_model.rotated_corners(_transform_mat, true);
}

// not axis aligned
bool WMOInstance::extentsDirty() const
{
  return _need_recalc_extents || !wmo->finishedLoading();
}

void WMOInstance::ensureExtents()
{
  if ( (_need_recalc_extents || _update_group_extents) && wmo->finishedLoading())
  {
    recalcExtents();
  }
}

bool WMOInstance::finishedLoading()
{
  return wmo->finishedLoading();
}

void WMOInstance::updateDetails(Noggit::Ui::detail_infos* detail_widget)
{
  std::stringstream select_info;

  select_info << "<b>filename: </b>" << wmo->file_key().filepath()
    // << "<br><b>FileDataID: </b>" << wmo->file_key().fileDataID() not in wrath
    << "<br><b>unique ID: </b>" << uid
    << "<br><b>position X/Y/Z: </b>{" << pos.x << ", " << pos.y << ", " << pos.z << "}"
    << "<br><b>rotation X/Y/Z: </b>{" << dir.x << ", " << dir.y << ", " << dir.z << "}"
    << "<br><b>WMO Id: </b>" << wmo->WmoId
    << "<br><b>doodad set: </b>";

  if (wmo->finishedLoading())
  {
    auto const exclusive = exclusive_doodad_sets();
    if (exclusive.empty())
    {
      if (!wmo->doodadsets.empty())
      {
        select_info << wmo->doodadsets[0].name << " (always on)";
      }
      else
      {
        select_info << "0";
      }
    }
    else
    {
      if (!wmo->doodadsets.empty())
      {
        select_info << wmo->doodadsets[0].name << " + ";
      }
      for (std::size_t i = 0; i < exclusive.size(); ++i)
      {
        if (i != 0)
        {
          select_info << ", ";
        }
        uint16_t const idx = exclusive[i];
        if (idx < wmo->doodadsets.size())
        {
          select_info << wmo->doodadsets[idx].name;
        }
        else
        {
          select_info << idx;
        }
      }
      if (uses_mwds())
      {
        select_info << " (MWDS)";
      }
    }
  }
  else
  {
    select_info << doodadset();
  }

  select_info << "<br><b>name set: </b>" << mNameset

    << "<br><b>server position X/Y/Z: </b>{" << (ZEROPOINT - pos.z) << ", " << (ZEROPOINT - pos.x) << ", " << pos.y << "}"
    << "<br><b>server orientation:  </b>" << fabs(2 * glm::pi<float>() - glm::pi<float>() / 180.0 * (float(dir.y) < 0 ? fabs(float(dir.y)) + 180.0 : fabs(float(dir.y) - 180.0)))

    << "<br><b>textures used: </b>" << wmo->textures.size()
    << "<span>";

  for (unsigned j = 0; j < wmo->textures.size(); j++)
  {
    bool stuck = !wmo->textures[j]->finishedLoading();
    bool error = wmo->textures[j]->finishedLoading() && !wmo->textures[j]->is_uploaded();

    select_info << "<br> ";

    if (stuck)
      select_info << "<font color=\"Orange\">";

    if (error)
      select_info << "<font color=\"Red\">";

    select_info  << "<b>" << (j + 1) << ":</b> " << wmo->textures[j]->file_key().stringRepr();

    if (stuck || error)
      select_info << "</font>";
  }

  select_info << "<br></span>";

  detail_widget->setText(select_info.str());
}

[[nodiscard]]
AsyncObject* WMOInstance::instance_model() const
{
  return wmo.get();
}

void WMOInstance::recalcExtents()
{
  // keep the old extents since they are saved in the adt
  if (!wmo->finishedLoading())
  {
      _need_recalc_extents = true;
      return;
  }

  updateTransformMatrix();

  if (wmo->loading_failed())
  {
    auto const aabb_valid = [](glm::vec3 const& mn, glm::vec3 const& mx)
    {
      return mn.x <= mx.x && mn.y <= mx.y && mn.z <= mx.z
          && glm::length(mx - mn) > 0.05f;
    };

    glm::vec3 const placeholder_min(-5.f, -5.f, -5.f);
    glm::vec3 const placeholder_max( 5.f,  5.f,  5.f);
    bool const local_is_placeholder =
         glm::length(wmo->extents[0] - placeholder_min) < 0.01f
      && glm::length(wmo->extents[1] - placeholder_max) < 0.01f;

    // Bake MODF world extents into shared local space once so later moves follow.
    if (local_is_placeholder && aabb_valid(extents[0], extents[1]))
    {
      std::vector<glm::vec3> local_file;
      local_file.reserve(8);
      for (auto const& corner : math::aabb(extents[0], extents[1]).all_corners())
      {
        glm::vec3 const local_noggit = _transform_mat_inverted * glm::vec4(corner, 1.f);
        // inverse of misc::transform_model_box_coords ({x, z, -y})
        local_file.emplace_back(local_noggit.x, -local_noggit.z, local_noggit.y);
      }
      math::aabb const local(local_file);
      wmo->extents[0] = local.min;
      wmo->extents[1] = local.max;
    }

    std::array<glm::vec3, 8> const rotated
      = math::aabb(wmo->extents[0], wmo->extents[1]).rotated_corners(_transform_mat, true);
    math::aabb const world(std::vector<glm::vec3>(rotated.begin(), rotated.end()));
    extents[0] = world.min;
    extents[1] = world.max;
    bounding_radius = glm::distance(extents[1], extents[0]) * 0.5f;
    _need_recalc_extents = false;
    return;
  }

  update_doodads();

  std::vector<glm::vec3> points;

  std::array<glm::vec3, 8> const adjustedPoints = math::aabb(wmo->extents[0], wmo->extents[1]).rotated_corners(_transform_mat, true);

  points.insert(points.end(), adjustedPoints.begin(), adjustedPoints.end());

  for (int i = 0; i < (int)wmo->groups.size(); ++i)
  {
    auto const& group = wmo->groups[i];

    const auto&& group_points = math::aabb(group.BoundingBoxMin, group.BoundingBoxMax).all_corners();
    std::array<glm::vec3, 8> adjustedGroupPoints;

    for (int i = 0; i < 8; ++i)
    {
      adjustedGroupPoints[i] = _transform_mat * glm::vec4(group_points[i], 1.f);
    }

    points.insert(points.end(), adjustedGroupPoints.begin(), adjustedGroupPoints.end());

    if (group.has_skybox() || _update_group_extents)
    {
      math::aabb const group_aabb(std::vector<glm::vec3>(adjustedGroupPoints.begin()
                                  , adjustedGroupPoints.end()));

      group_extents[i] = {group_aabb.min, group_aabb.max};
    }
  }

  // Clear after the full group pass so every group gets extents when requested
  // (previously cleared after the first group and left later entries missing).
  _update_group_extents = false;

  math::aabb const wmo_aabb(points);

  extents[0] = wmo_aabb.min;
  extents[1] = wmo_aabb.max;

  bounding_radius = glm::distance(wmo->extents[1], wmo->extents[0]) * scale / 2.0f;

  _need_recalc_extents = false;
}

void WMOInstance::change_nameset(uint16_t name_set)
{
    mNameset = name_set;
}

uint16_t WMOInstance::doodadset() const
{
  return _doodadset;
}

bool WMOInstance::uses_mwds() const
{
  return !_mwds_set_indices.empty()
      || (mFlags & k_modf_use_sets_from_mwds) != 0;
}

std::vector<uint16_t> WMOInstance::exclusive_doodad_sets() const
{
  std::vector<uint16_t> out;
  auto add = [&](uint16_t set)
  {
    if (set == 0)
    {
      return;
    }
    if (std::find(out.begin(), out.end(), set) == out.end())
    {
      out.push_back(set);
    }
  };

  if (!_mwds_set_indices.empty())
  {
    for (uint16_t const set : _mwds_set_indices)
    {
      add(set);
    }
  }
  else if (_doodadset != 0 && (mFlags & k_modf_use_sets_from_mwds) == 0)
  {
    add(_doodadset);
  }

  return out;
}

std::vector<uint16_t> const& WMOInstance::mwds_doodad_sets() const
{
  return _mwds_set_indices;
}

void WMOInstance::change_doodadset(uint16_t doodad_set)
{
  _doodadset = doodad_set;
  _mwds_set_indices.clear();
  mFlags = static_cast<uint16_t>(mFlags & ~k_modf_use_sets_from_mwds);
  rebuild_doodads_from_sets();
}

void WMOInstance::set_mwds_doodad_sets(std::vector<uint16_t> sets)
{
  _mwds_set_indices = std::move(sets);
  mFlags |= k_modf_use_sets_from_mwds;
  rebuild_doodads_from_sets();
}

void WMOInstance::set_exclusive_doodad_sets(std::vector<uint16_t> sets)
{
  std::vector<uint16_t> exclusive;
  exclusive.reserve(sets.size());
  for (uint16_t const set : sets)
  {
    if (set == 0)
    {
      continue;
    }
    if (std::find(exclusive.begin(), exclusive.end(), set) == exclusive.end())
    {
      exclusive.push_back(set);
    }
  }

  bool allow_mwds = false;
  if (auto* app = Noggit::Application::NoggitApplication::instance())
  {
    if (auto* client_data = app->clientData())
    {
      allow_mwds = client_data->version() != BlizzardArchive::ClientVersion::WOTLK;
    }
  }

  bool const keep_mwds = uses_mwds() || (allow_mwds && exclusive.size() > 1);
  if (keep_mwds)
  {
    mFlags |= k_modf_use_sets_from_mwds;
    _mwds_set_indices = exclusive;
    _doodadset = exclusive.empty() ? 0 : exclusive.front();
    rebuild_doodads_from_sets();
  }
  else
  {
    change_doodadset(exclusive.empty() ? 0 : exclusive.front());
  }
}

void WMOInstance::restore_doodad_state(uint16_t flags, uint16_t doodadset, std::vector<uint16_t> mwds)
{
  mFlags = flags;
  _doodadset = doodadset;
  _mwds_set_indices = std::move(mwds);
  rebuild_doodads_from_sets();
}

void WMOInstance::apply_suggested_doodad_set()
{
  if (!wmo->finishedLoading())
  {
    return;
  }
  if (!exclusive_doodad_sets().empty())
  {
    return;
  }
  std::uint16_t const suggested = wmo->suggested_doodad_set_index();
  if (suggested == 0)
  {
    return;
  }
  change_doodadset(suggested);
}

void WMOInstance::rebuild_doodads_from_sets()
{
  if (!wmo->finishedLoading())
  {
    _need_doodadset_update = true;
    return;
  }

  if (!_mwds_set_indices.empty())
  {
    _doodads_per_group = wmo->doodads_per_groups(_mwds_set_indices);
  }
  else if ((mFlags & k_modf_use_sets_from_mwds) != 0)
  {
    // Flag 0x80 with no resolved MWDS (missing/unparsed tables): still show the
    // first non-empty exclusive set so SL trees are not bald trunks.
    std::uint16_t const suggested = wmo->suggested_doodad_set_index();
    _doodads_per_group = suggested != 0
      ? wmo->doodads_per_group(suggested)
      : wmo->doodads_per_groups({});
  }
  else if (_doodadset >= wmo->doodadsets.size())
  {
    LogError << "Invalid doodadset for instance of wmo " << wmo->file_key().stringRepr() << std::endl;
    _doodads_per_group.clear();
  }
  else
  {
    _doodads_per_group = wmo->doodads_per_group(_doodadset);
  }

  _need_doodadset_update = false;

  ensureExtents();
  update_doodads();
}

[[nodiscard]]
std::map<int, std::pair<glm::vec3, glm::vec3>> const& WMOInstance::getGroupExtents()
{
  _update_group_extents = true;
  ensureExtents();
  return group_extents;
}

void WMOInstance::update_doodads()
{
  for (auto& group_doodads : _doodads_per_group)
  {
    for (auto& doodad : group_doodads.second)
    {
      // if (!doodad.need_matrix_update())
      //   continue;

      doodad.update_transform_matrix_wmo(this);
    }
  }
}

std::vector<wmo_doodad_instance*> WMOInstance::get_visible_doodads
  ( math::frustum const& frustum
  , float const& cull_distance
  , glm::vec3 const& camera
  , bool draw_hidden_models
  , display_mode display
  )
{
  std::vector<wmo_doodad_instance*> doodads;

  if (!wmo->finishedLoading() || wmo->loading_failed())
  {
    return doodads;
  }

  if (_need_doodadset_update)
  {
    rebuild_doodads_from_sets();
  }

  if (!wmo->is_hidden() || draw_hidden_models)
  {
    for (int i = 0; i < wmo->groups.size(); ++i)
    {
      if (wmo->groups[i].is_visible(_transform_mat, frustum, cull_distance, camera, display))
      {
        for (auto& doodad : _doodads_per_group[i])
        {
          if (doodad.need_matrix_update())
          {
            doodad.update_transform_matrix_wmo(this);
          }

          doodads.push_back(&doodad);
        }
      }
    }
  } 

  return doodads;
}

std::map<uint32_t, std::vector<wmo_doodad_instance>>* WMOInstance::get_doodads(bool draw_hidden_models)
{

  if (!wmo->finishedLoading() || wmo->loading_failed())
  {
    return nullptr;
  }

  if (_need_doodadset_update)
  {
    rebuild_doodads_from_sets();
  }

  if (wmo->is_hidden() && !draw_hidden_models)
  {
    return nullptr;
  }
  else
  {
    for (int i = 0; i < wmo->groups.size(); ++i)
    {
      for (auto& doodad : _doodads_per_group[i])
      {
        if (doodad.need_matrix_update())
        {
          doodad.update_transform_matrix_wmo(this);
        }
      }
    }
  }

  return &_doodads_per_group;
}
