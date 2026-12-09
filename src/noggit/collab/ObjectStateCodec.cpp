// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/collab/ObjectStateCodec.hpp>

#include <noggit/Log.h>
#include <noggit/ModelInstance.h>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/SceneObject.hpp>
#include <noggit/WMOInstance.h>
#include <noggit/World.h>

#include <blizzard-archive-library/include/Listfile.hpp>

namespace Noggit::Collab
{
  namespace
  {
    BlizzardArchive::Listfile::FileKey makeKey(ObjectState const& o)
    {
      std::string const path = o.file_path.toStdString();
      if (!path.empty() && o.file_data_id)
        return BlizzardArchive::Listfile::FileKey(path, o.file_data_id);

      BlizzardArchive::Listfile::FileKey key = !path.empty()
        ? BlizzardArchive::Listfile::FileKey(path)
        : BlizzardArchive::Listfile::FileKey(o.file_data_id);

      // The sender may know the model only by FileDataID (or only by path). Model loading
      // and the model cache need the path, so fill the other half from our listfile, the same
      // way M2Loader resolves keys.
      auto* app = Noggit::Application::NoggitApplication::instance();
      if (app && app->hasClientData() && app->clientData()->listfile())
        key.deduceOtherComponent(app->clientData()->listfile());
      return key;
    }

    bool sameFile(BlizzardArchive::Listfile::FileKey const& key, ObjectState const& o)
    {
      if (o.file_data_id && key.hasFileDataID())
        return key.fileDataID() == o.file_data_id;
      if (!o.file_path.isEmpty() && key.hasFilepath())
        return QString::fromStdString(key.filepath()).compare(o.file_path, Qt::CaseInsensitive) == 0;
      return false;
    }

    void applyTransform(SceneObject* obj, ObjectState const& o)
    {
      obj->pos = o.pos;
      obj->dir = o.dir;
      obj->scale = o.scale;
      if (obj->which() == eWMO)
        static_cast<WMOInstance*>(obj)->restore_doodad_state(o.wmo_flags, o.doodadset, o.mwds_sets);
      obj->recalcExtents();
    }
  }

  ObjectState ObjectState::capture(SceneObject* obj)
  {
    ObjectState o;
    o.uid = obj->uid;
    o.is_wmo = obj->which() == eWMO;
    auto const& key = obj->instance_model()->file_key();
    o.file_data_id = key.fileDataID();
    if (key.hasFilepath())
      o.file_path = QString::fromStdString(key.filepath());
    o.pos = obj->pos;
    o.dir = obj->dir;
    o.scale = obj->scale;
    if (o.is_wmo)
    {
      auto* wmo = static_cast<WMOInstance*>(obj);
      o.doodadset = wmo->doodadset();
      o.wmo_flags = wmo->mFlags;
      o.mwds_sets = wmo->mwds_doodad_sets();
    }
    return o;
  }

  QDataStream& operator<<(QDataStream& s, ObjectState const& o)
  {
    s << o.uid << o.is_wmo << o.file_data_id << o.file_path
      << o.pos.x << o.pos.y << o.pos.z << o.dir.x << o.dir.y << o.dir.z << o.scale
      << o.doodadset << o.wmo_flags << static_cast<quint32>(o.mwds_sets.size());
    for (auto v : o.mwds_sets)
      s << static_cast<quint16>(v);
    return s;
  }

  QDataStream& operator>>(QDataStream& s, ObjectState& o)
  {
    quint32 n = 0;
    s >> o.uid >> o.is_wmo >> o.file_data_id >> o.file_path
      >> o.pos.x >> o.pos.y >> o.pos.z >> o.dir.x >> o.dir.y >> o.dir.z >> o.scale
      >> o.doodadset >> o.wmo_flags >> n;
    o.mwds_sets.clear();
    for (quint32 i = 0; i < n && i < 4096 && s.status() == QDataStream::Ok; ++i)
    {
      quint16 v = 0;
      s >> v;
      o.mwds_sets.push_back(v);
    }
    return s;
  }

  bool ObjectStateCodec::upsert(ObjectState const& o, World* world)
  {
    if (!world || (!o.file_data_id && o.file_path.isEmpty()))
      return false;

    if (SceneObject* existing = world->getObjectInstance(o.uid))
    {
      bool const same_type = (existing->which() == eWMO) == o.is_wmo;
      if (same_type && sameFile(existing->instance_model()->file_key(), o))
      {
        world->updateTilesEntry(existing, model_update::remove);
        applyTransform(existing, o);
        world->updateTilesEntry(existing, model_update::add);
        world->need_model_updates = true;
        return true;
      }
      world->deleteInstance(o.uid, false);
    }

    auto const key = makeKey(o);
    if (!key.hasFilepath() && !key.hasFileDataID())
      return false;

    try
    {
      // same loading steps as World::addM2/addWMOAndGetInstance and the undo system
      if (o.is_wmo)
      {
        WMOInstance instance(key, world->renderContext());
        instance.uid = o.uid;
        instance.wmo->wait_until_loaded();
        instance.wmo->waitForChildrenLoaded();
        applyTransform(&instance, o);
        world->add_wmo_instance(std::move(instance), true, false);
      }
      else
      {
        ModelInstance instance(key, world->renderContext());
        instance.uid = o.uid;
        instance.model->wait_until_loaded();
        instance.model->waitForChildrenLoaded();
        applyTransform(&instance, o);
        world->add_model_instance(std::move(instance), true, false);
      }
    }
    catch (std::exception const& e)
    {
      LogError << "Live Session: could not place " << (o.is_wmo ? "WMO " : "M2 ")
               << (key.hasFilepath() ? key.filepath() : std::to_string(key.fileDataID()))
               << " (uid " << o.uid << "): " << e.what() << std::endl;
      return false;
    }

    Log << "Live Session: placed " << (o.is_wmo ? "WMO " : "M2 ")
        << (key.hasFilepath() ? key.filepath() : std::to_string(key.fileDataID()))
        << " uid " << o.uid << std::endl;
    world->need_model_updates = true;
    return true;
  }

  void ObjectStateCodec::remove(quint32 uid, World* world)
  {
    if (world && world->getObjectInstance(uid))
      world->deleteInstance(static_cast<int>(uid), false);
  }
}
