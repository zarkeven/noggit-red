// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/tools/RoadTool.hpp>

#include <noggit/Action.hpp>
#include <noggit/MapChunk.h>
#include <noggit/ActionManager.hpp>
#include <noggit/Brush.h>
#include <noggit/Input.hpp>
#include <noggit/MapTile.h>
#include <noggit/MapView.h>
#include <noggit/World.h>
#include <noggit/World.inl>
#include <noggit/roads/RoadStyleMiner.hpp>
#include <noggit/scoped_blp_texture_reference.hpp>
#include <noggit/ui/FontAwesome.hpp>
#include <noggit/ui/road_tool.hpp>
#include <noggit/ui/tools/ToolPanel/ToolPanel.hpp>

#include <QtCore/QMetaObject>
#include <QtCore/QPointer>
#include <QtCore/QThread>
#include <QtWidgets/QProgressDialog>

#include <glm/geometric.hpp>

#include <unordered_set>

namespace Noggit
{
  class RoadTool::LearnThread : public QThread
  {
  public:
    Roads::MineResult result;
    std::vector<Roads::MapJob> maps;
    std::unordered_map<std::uint32_t, Roads::AreaSnap> areas;
    QPointer<Ui::road_tool> widget;
    std::atomic<bool>* cancel = nullptr;

  protected:
    void run() override
    {
      result = Roads::mine_road_styles(maps, areas, [&](int done, int total, std::string const& status) {
        if (cancel && cancel->load())
        {
          return false;
        }
        if (widget)
        {
          QString text = QString::fromStdString(status);
          QMetaObject::invokeMethod(widget, "onLearnProgress", Qt::QueuedConnection,
                                    Q_ARG(int, done), Q_ARG(int, total),
                                    Q_ARG(QString, text));
        }
        return !(cancel && cancel->load());
      });
    }
  };

  namespace
  {
    QString file_tail(std::string const& path)
    {
      auto const slash = path.find_last_of("\\/");
      std::string const tail = slash == std::string::npos ? path : path.substr(slash + 1);
      return QString::fromStdString(tail);
    }

    QString describe(Roads::RoadStyle const& style)
    {
      return QStringLiteral("%1 (%2 samples)\ncenter: %3\nedge: %4\nshoulder: %5")
        .arg(QString::fromStdString(style.zone_name.empty() ? style.map_name : style.zone_name))
        .arg(style.samples)
        .arg(file_tail(style.center))
        .arg(style.edge.empty() ? QStringLiteral("(none)") : file_tail(style.edge))
        .arg(style.shoulder.empty() ? QStringLiteral("(none)") : file_tail(style.shoulder));
    }

    void ensure_tile(World* world, glm::vec3 const& pos)
    {
      TileIndex const index(pos);
      if (!world->mapIndex.hasTile(index))
      {
        return;
      }
      MapTile* tile = world->mapIndex.getTile(index);
      if (!tile)
      {
        tile = world->mapIndex.loadTile(index, false, false, true);
      }
      if (tile && !tile->finishedLoading())
      {
        tile->wait_until_loaded();
      }
    }

    bool paint_layer(World* world
                    , glm::vec3 const& pos
                    , float radius
                    , float hardness
                    , float strength
                    , float pressure
                    , std::string const& path
                    , Noggit::NoggitRenderContext context
                    , std::unordered_set<MapChunk*>& skipped)
    {
      if (path.empty() || radius <= 0.f)
      {
        return false;
      }
      scoped_blp_texture_reference texture(path, context);
      world->for_all_chunks_in_range(pos, radius, [&](MapChunk* chunk) {
        if (chunk->texture_set && !chunk->texture_set->canPaintTexture(texture))
        {
          skipped.insert(chunk);
        }
        return false;
      });
      Brush brush;
      brush.setRadius(radius);
      brush.setHardness(hardness);
      return world->paintTexture(pos, &brush, strength, pressure, texture);
    }
  }

  RoadTool::RoadTool(MapView* mapView)
    : Tool(mapView)
  {
  }

  RoadTool::~RoadTool()
  {
    _alive->store(false);
    _cancel_learn.store(true);
    if (_learn)
    {
      QObject::disconnect(_learn, nullptr, nullptr, nullptr);
      _learn->wait();
      delete _learn;
      _learn = nullptr;
    }
    delete _ui;
  }

  char const* RoadTool::name() const
  {
    return "Road";
  }

  editing_mode RoadTool::editingMode() const
  {
    return editing_mode::road;
  }

  Ui::FontNoggit::Icons RoadTool::icon() const
  {
    return Ui::FontNoggit::TOOL_STAMP;
  }

  QIcon RoadTool::toolbarIconOverride() const
  {
    return Ui::FontAwesomeIcon(Ui::FontAwesome::road);
  }

  void RoadTool::setupUi(Ui::Tools::ToolPanel* toolPanel)
  {
    _ui = new Ui::road_tool(mapView());
    toolPanel->registerTool(this, _ui);

    auto const path = Roads::catalog_path();
    if (!path.empty() && _catalog.load(path))
    {
      _ui->setLearnStatus(QObject::tr("Loaded %1 styles from road_styles.json.").arg(_catalog.styles().size()));
    }
    else
    {
      _ui->setLearnStatus(QObject::tr("No road_styles.json yet. Learn scans the client continents."));
    }
    refreshPreview();

    QObject::connect(_ui, &Ui::road_tool::promptChanged, [this] { refreshPreview(); });
    QObject::connect(_ui, &Ui::road_tool::radiusChanged, [this] { refreshPreview(); });
    QObject::connect(_ui, &Ui::road_tool::clearRequested, [this] { clearStroke(); });
    QObject::connect(_ui, &Ui::road_tool::generateRequested, [this] { requestGenerate(); });
    QObject::connect(_ui, &Ui::road_tool::learnRequested, [this] { startLearn(); });
  }

  ToolDrawParameters RoadTool::drawParameters() const
  {
    float const radius = _ui ? _ui->radius() : 6.f;
    return {
      .radius = radius,
      .inner_radius = 0.45f,
      .cursor_type = CursorType::CIRCLE,
      .cursor_color = {0.72f, 0.55f, 0.32f, 1.f},
    };
  }

  float RoadTool::brushRadius() const
  {
    return _ui ? _ui->radius() : 6.f;
  }

  void RoadTool::onTick(float, TickParameters const& params)
  {
    if (_generate_pending)
    {
      _generate_pending = false;
      generate();
    }

    if (!params.left_mouse || params.mod_alt_down || params.underMap)
    {
      return;
    }
    if (!mapView()->getWorld()->has_selection())
    {
      return;
    }
    addSample(mapView()->cursorPosition());
  }

  void RoadTool::onMousePress(MousePressParameters const& params)
  {
    if (params.button != Qt::LeftButton || params.mod_alt_down)
    {
      return;
    }
    auto* world = mapView()->getWorld();
    if (!world->has_selection() || world->isUnderMap(mapView()->cursorPosition()))
    {
      return;
    }
    addSample(mapView()->cursorPosition());
  }

  void RoadTool::onMouseMove(MouseMoveParameters const& params)
  {
    if (params.left_mouse && params.mod_alt_down && !params.mod_ctrl_down)
    {
      _ui->changeRadius(static_cast<float>(params.relative_movement.dx()) / XSENS);
    }
  }

  void RoadTool::addSample(glm::vec3 const& pos)
  {
    float const radius = _ui->radius();
    if (!_stroke.empty())
    {
      glm::vec3 delta = pos - _stroke.back().pos;
      delta.y = 0.f;
      if (glm::length(delta) < std::max(1.f, radius * 0.35f))
      {
        return;
      }
    }
    _stroke.push_back(Sample{pos, radius});
    refreshPreview();
  }

  void RoadTool::refreshPreview()
  {
    if (!_ui)
    {
      return;
    }
    _ui->setStrokeStatus(QObject::tr("Stroke: %1 sample(s). Overlay only until Generate.")
                           .arg(static_cast<int>(_stroke.size())));

    auto* world = mapView()->getWorld();
    std::uint32_t area = 0;
    if (!_stroke.empty())
    {
      area = world->getAreaID(_stroke.front().pos);
    }
    else if (world->has_selection())
    {
      area = world->getAreaID(mapView()->cursorPosition());
    }

    auto const match = _catalog.match(_ui->prompt().toStdString(), area, world->getMapID());
    if (!match)
    {
      _ui->setMatchStatus(_catalog.styles().empty()
                            ? QObject::tr("No catalog loaded.")
                            : QObject::tr("No style matched this prompt or area."));
      return;
    }
    _ui->setMatchStatus(describe(*match));
  }

  void RoadTool::clearStroke()
  {
    _stroke.clear();
    refreshPreview();
  }

  void RoadTool::requestGenerate()
  {
    _generate_pending = true;
  }

  void RoadTool::generate()
  {
    if (_stroke.empty() || !_ui)
    {
      return;
    }
    auto* world = mapView()->getWorld();
    std::uint32_t const area = world->getAreaID(_stroke.front().pos);
    auto const match = _catalog.match(_ui->prompt().toStdString(), area, world->getMapID());
    if (!match)
    {
      _ui->setLearnStatus(QObject::tr("Generate needs a matching style. Learn the catalog or change the prompt."));
      return;
    }
    if (NOGGIT_CUR_ACTION)
    {
      return;
    }

    for (Sample const& sample : _stroke)
    {
      ensure_tile(world, sample.pos);
    }

    auto const context = mapView()->getRenderContext();
    std::unordered_set<MapChunk*> skipped;
    NOGGIT_ACTION_MGR->beginAction(mapView(), Noggit::ActionFlags::eCHUNKS_TEXTURE);
    try
    {
      std::string const edge = match->edge == match->shoulder ? std::string{} : match->edge;
      for (Sample const& sample : _stroke)
      {
        paint_layer(world, sample.pos, sample.radius, 0.2f, 180.f, 0.65f, match->shoulder, context, skipped);
        paint_layer(world, sample.pos, sample.radius * 0.75f, 0.45f, 230.f, 0.9f, edge, context, skipped);
        paint_layer(world, sample.pos, sample.radius * 0.45f, 0.65f, 255.f, 1.f, match->center, context, skipped);
      }
      NOGGIT_ACTION_MGR->endAction();
    }
    catch (std::exception const& ex)
    {
      NOGGIT_ACTION_MGR->endAction();
      _ui->setLearnStatus(QObject::tr("Generate failed: %1").arg(QString::fromUtf8(ex.what())));
      return;
    }

    _ui->setLearnStatus(QObject::tr("Generated %1. Skipped %2 chunk(s) that already had 4 textures.")
                          .arg(QString::fromStdString(match->zone_name))
                          .arg(static_cast<int>(skipped.size())));
    _stroke.clear();
    refreshPreview();
  }

  void RoadTool::startLearn()
  {
    if (_learn)
    {
      return;
    }
    _cancel_learn.store(false);
    _learn = new LearnThread();
    _learn->maps = Roads::training_maps();
    _learn->areas = Roads::snapshot_areas();
    _learn->widget = _ui;
    _learn->cancel = &_cancel_learn;
    _ui->setBusy(true);
    _ui->setLearnStatus(QObject::tr("Learning road styles..."));

    auto alive = _alive;
    QObject::connect(_learn, &QThread::finished, _ui, [this, alive] {
      if (!alive->load())
      {
        return;
      }
      finishLearn();
    });
    _learn->start();
  }

  void RoadTool::finishLearn()
  {
    if (!_learn)
    {
      return;
    }
    Roads::MineResult result = std::move(_learn->result);
    _learn->deleteLater();
    _learn = nullptr;
    if (_ui)
    {
      _ui->setBusy(false);
    }

    _catalog.set_styles(std::move(result.styles));
    auto const path = Roads::catalog_path();
    bool const saved = !path.empty() && _catalog.save(path);

    QString text = QObject::tr("Learned %1 styles.").arg(_catalog.styles().size());
    if (!saved)
    {
      text += QObject::tr(" Could not write road_styles.json.");
    }
    if (result.cancelled)
    {
      text += QObject::tr(" Scan was cancelled; partial results were kept.");
    }
    for (auto const& note : result.notes)
    {
      text += QStringLiteral("\n");
      text += QString::fromStdString(note);
    }
    if (_ui)
    {
      _ui->setLearnStatus(text);
    }
    refreshPreview();
  }
}
