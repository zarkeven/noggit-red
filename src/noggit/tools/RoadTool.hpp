// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/Tool.hpp>
#include <noggit/roads/RoadStyleCatalog.hpp>

#include <glm/vec3.hpp>

#include <atomic>
#include <memory>
#include <vector>

class QThread;

namespace Noggit
{
  namespace Ui
  {
    class road_tool;
  }

  class RoadTool final : public Tool
  {
  public:
    explicit RoadTool(MapView* mapView);
    ~RoadTool() override;

    [[nodiscard]] char const* name() const override;
    [[nodiscard]] editing_mode editingMode() const override;
    [[nodiscard]] Ui::FontNoggit::Icons icon() const override;
    [[nodiscard]] QIcon toolbarIconOverride() const override;

    void setupUi(Ui::Tools::ToolPanel* toolPanel) override;

    [[nodiscard]] ToolDrawParameters drawParameters() const override;
    [[nodiscard]] float brushRadius() const override;

    void onTick(float deltaTime, TickParameters const& params) override;
    void onMousePress(MousePressParameters const& params) override;
    void onMouseMove(MouseMoveParameters const& params) override;

  private:
    struct Sample
    {
      glm::vec3 pos{};
      float radius = 0.f;
    };

    void addSample(glm::vec3 const& pos);
    void refreshPreview();
    void clearStroke();
    void requestGenerate();
    void generate();
    void startLearn();
    void finishLearn();

    Ui::road_tool* _ui = nullptr;
    Roads::RoadStyleCatalog _catalog;
    std::vector<Sample> _stroke;
    bool _generate_pending = false;

    class LearnThread;
    LearnThread* _learn = nullptr;
    std::atomic<bool> _cancel_learn{false};
    std::shared_ptr<std::atomic<bool>> _alive = std::make_shared<std::atomic<bool>>(true);
  };
}
