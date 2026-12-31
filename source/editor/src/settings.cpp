#include "settings.h"

#include <base/diagnostics/logMacros.h>

#include <algorithm>
#include <string>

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

        return {.LeftWidth = read("layout", "leftWidth", fallback.LeftWidth, 0.1F, 0.4F),
                .HierarchyHeight = read("layout", "hierarchyHeight", fallback.HierarchyHeight, 0.1F, 0.9F),
                .BottomHeight = read("layout", "bottomHeight", fallback.BottomHeight, 0.1F, 0.6F),
                .FontSize = read("text", "fontSize", fallback.FontSize, 8.0F, 32.0F),
                .LogLines = Within(settings.ReadU32("log", "lines", fallback.LogLines), 1U, 10'000U, "lines"),
                .UndoSteps =
                    Within(settings.ReadU32("edit", "undoSteps", fallback.UndoSteps), 1U, 10'000U, "undoSteps"),
                .UiScale = read("look", "uiScale", fallback.UiScale, 0.5F, 4.0F),
                .Colours = theme == "light" ? Theme::Light : Theme::Dark};
    }

}  // namespace bfrost::editor
