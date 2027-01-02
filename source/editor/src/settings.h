#pragma once

#include "panels/gizmo.h"
#include "problems.h"
#include "sceneCamera.h"

#include <base/config/config.h>
#include <base/types.h>

#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace bfrost::editor
{

    enum class Theme : u8
    {
        Dark,
        Light
    };

    enum class PanelId : u8
    {
        Hierarchy,
        Properties,
        Scene,
        Game,
        Content,
        Console,
        Statistics
    };

    enum class Area : u8
    {
        LeftTop,
        LeftBottom,
        Centre,
        BottomLeft,
        BottomRight
    };

    inline constexpr usize PANEL_COUNT = 7;
    inline constexpr usize AREA_COUNT = 5;

    struct LayoutSettings
    {
    public:
        f32 LeftWidth = 0.219F;
        f32 HierarchyHeight = 0.472F;
        f32 BottomHeight = 0.338F;
        f32 ConsoleWidth = 0.424F;
        std::array<std::vector<PanelId>, AREA_COUNT> Areas{{{PanelId::Hierarchy},
                                                            {PanelId::Properties},
                                                            {PanelId::Scene, PanelId::Game},
                                                            {PanelId::Content},
                                                            {PanelId::Console, PanelId::Statistics}}};
        std::vector<PanelId> Hidden{};
        std::vector<PanelId> Front{PanelId::Console, PanelId::Game};
        f32 MenuHeight = 30.0F;
        f32 ToolbarHeight = 46.0F;
        f32 StatusHeight = 24.0F;
        f32 TabHeight = 30.0F;
        f32 PanelGap = 4.0F;
        f32 PanelRounding = 7.0F;
        f32 Padding = 8.0F;
        f32 RowHeight = 22.0F;
        f32 PropertyRowHeight = 26.0F;
        f32 ConsoleRowHeight = 24.0F;
        f32 FolderTreeWidth = 138.0F;
        f32 TileWidth = 94.0F;
        bool HasToolbar = true;
        bool HasStatusBar = true;
        bool HasShadows = true;
    };

    struct EditorSettings
    {
    public:
        LayoutSettings Layout{};
        CameraSettings Camera{};
        GizmoSteps Steps{};
        f32 FontSize = 13.0F;
        u32 LogLines = 500;
        u32 UndoSteps = 256;
        u32 SceneMegabytes = 16;
        f32 UiScale = 1.0F;
        f32 Volume = 1.0F;
        Theme Colours = Theme::Dark;
        std::string Title = "Blackfrost";
        std::filesystem::path Folder = "config";
        CodeProgram Code{};
    };

    EditorSettings ReadEditorSettings(const Config& settings);

}  // namespace bfrost::editor
