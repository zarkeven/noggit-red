// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <noggit/MinimapRenderSettings.hpp>
#include <noggit/TileIndex.hpp>
#include <noggit/Tool.hpp>

#include <QImage>

#include <cstddef>
#include <optional>
#include <vector>

class QProgressBar;
class QPushButton;
class World;

namespace Noggit
{
    namespace Ui
    {
        class MinimapCreator;
    }

    class MinimapTool final : public Tool
    {
    public:
        MinimapTool(MapView* mapView);
        ~MinimapTool();

        [[nodiscard]]
        virtual char const* name() const override;

        [[nodiscard]]
        virtual editing_mode editingMode() const override;

        [[nodiscard]]
        virtual Ui::FontNoggit::Icons icon() const override;

        void setupUi(Ui::Tools::ToolPanel* toolPanel) override;

        [[nodiscard]]
        ToolDrawParameters drawParameters() const override;

        void onSelected() override;

        void onTick(float deltaTime, TickParameters const& params) override;

        bool preRender() override;

        void onMouseMove(MouseMoveParameters const& params) override;

        void saveSettings() override;

        //! After a map save: render these ADTs one per frame (full map if none existed).
        void queueAutoGenerate(std::vector<TileIndex> tiles);
        //! Returns false while a queued job still needs the GL context this frame.
        bool processAutoGenerate();

    private:
        Ui::MinimapCreator* _minimapTool = nullptr;

        unsigned _mmap_async_index = 0;
        unsigned _mmap_render_index = 0;
        std::optional<QImage> _mmap_combined_image;

        bool saving_minimap = false;

        bool _auto_generate = false;
        std::vector<TileIndex> _auto_tiles;
        std::size_t _auto_index = 0;
        MinimapRenderSettings _auto_settings;
        QProgressBar* _auto_progress = nullptr;
        QPushButton* _auto_cancel = nullptr;

        void finishSaving(QProgressBar* progress, QPushButton* cancel_btn, World* world, MinimapRenderSettings* settings);
        void finishAutoGenerate(World* world);
    };
}