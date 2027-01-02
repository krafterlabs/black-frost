#include "settings.h"

#include "panelPlaces.h"

#include <base/diagnostics/logMacros.h>

#include <algorithm>
#include <string>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        template <typename T>
        T Within(T value, T lowest, T highest, std::string_view key)
        {
            const T inside = std::clamp(value, lowest, highest);
            if (inside != value)
            {
                BFROST_LOG_WARN(Engine, "editor setting out of range key={} min={} max={}", key, lowest, highest);
            }

            return inside;
        }
    }  // namespace

    namespace
    {
        struct Size
        {
        public:
            std::string_view Section;
            std::string_view Key;
            f32 LayoutSettings::* Value;
            f32 Lowest;
            f32 Highest;
        };

        constexpr std::array<Size, 16> SIZES{
            {{"layout", "leftWidth", &LayoutSettings::LeftWidth, 0.1F, 0.4F},
             {"layout", "hierarchyHeight", &LayoutSettings::HierarchyHeight, 0.1F, 0.9F},
             {"layout", "bottomHeight", &LayoutSettings::BottomHeight, 0.1F, 0.6F},
             {"layout", "consoleWidth", &LayoutSettings::ConsoleWidth, 0.2F, 0.8F},
             {"bars", "menuHeight", &LayoutSettings::MenuHeight, 24.0F, 60.0F},
             {"bars", "toolbarHeight", &LayoutSettings::ToolbarHeight, 36.0F, 80.0F},
             {"bars", "statusHeight", &LayoutSettings::StatusHeight, 20.0F, 60.0F},
             {"sizes", "tabHeight", &LayoutSettings::TabHeight, 22.0F, 48.0F},
             {"sizes", "panelGap", &LayoutSettings::PanelGap, 0.0F, 16.0F},
             {"sizes", "panelRounding", &LayoutSettings::PanelRounding, 0.0F, 16.0F},
             {"sizes", "padding", &LayoutSettings::Padding, 0.0F, 24.0F},
             {"sizes", "rowHeight", &LayoutSettings::RowHeight, 16.0F, 40.0F},
             {"sizes", "propertyRowHeight", &LayoutSettings::PropertyRowHeight, 22.0F, 44.0F},
             {"sizes", "consoleRowHeight", &LayoutSettings::ConsoleRowHeight, 16.0F, 40.0F},
             {"sizes", "folderTreeWidth", &LayoutSettings::FolderTreeWidth, 80.0F, 400.0F},
             {"sizes", "tileWidth", &LayoutSettings::TileWidth, 86.0F, 200.0F}}};

        LayoutSettings ReadSizes(const Config& settings)
        {
            LayoutSettings layout;
            for (const Size& size : SIZES)
            {
                f32& value = layout.*size.Value;
                value = Within(settings.ReadF32(size.Section, size.Key, value), size.Lowest, size.Highest, size.Key);
            }

            layout.HasToolbar = settings.ReadBool("bars", "toolbar", layout.HasToolbar);
            layout.HasStatusBar = settings.ReadBool("bars", "statusBar", layout.HasStatusBar);
            layout.HasShadows = settings.ReadBool("look", "shadows", layout.HasShadows);
            return layout;
        }
    }  // namespace

    EditorSettings ReadEditorSettings(const Config& settings)
    {
        const EditorSettings fallback;
        const auto read =
            [&settings](std::string_view section, std::string_view key, f32 usual, f32 lowest, f32 highest)
        {
            return Within(settings.ReadF32(section, key, usual), lowest, highest, key);
        };

        const std::string theme = settings.Find("look", "theme").value_or("dark");
        if (theme != "dark" && theme != "light")
        {
            BFROST_LOG_WARN(Engine, "editor setting unknown key=theme value={} allowed=dark,light", theme);
        }

        LayoutSettings layout = ReadSizes(settings);
        ReadPanelPlaces(settings, layout);
        return {
            .Layout = std::move(layout),
            .Camera = {.FlySpeed = read("camera", "flySpeed", fallback.Camera.FlySpeed, 0.1F, 1000.0F),
                       .LookSpeed = read("camera", "lookSpeed", fallback.Camera.LookSpeed, 0.01F, 2.0F)},
            .Steps = {.Move = read("gizmo", "moveStep", fallback.Steps.Move, 0.01F, 1000.0F),
                      .Turn = read("gizmo", "turnStep", fallback.Steps.Turn, 1.0F, 90.0F),
                      .Scale = read("gizmo", "scaleStep", fallback.Steps.Scale, 0.01F, 10.0F)},
            .FontSize = read("text", "fontSize", fallback.FontSize, 8.0F, 32.0F),
            .LogLines = Within(settings.ReadU32("log", "lines", fallback.LogLines), 1U, 10'000U, "lines"),
            .UndoSteps = Within(settings.ReadU32("edit", "undoSteps", fallback.UndoSteps), 1U, 10'000U, "undoSteps"),
            .SceneMegabytes =
                Within(settings.ReadU32("edit", "sceneMegabytes", fallback.SceneMegabytes), 1U, 256U, "sceneMegabytes"),
            .UiScale = read("look", "uiScale", fallback.UiScale, 0.5F, 4.0F),
            .Colours = theme == "light" ? Theme::Light : Theme::Dark};
    }

}  // namespace bfrost::editor
