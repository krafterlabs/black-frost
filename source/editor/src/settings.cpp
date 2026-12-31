#include <application/editorWindow.h>
#include <base/diagnostics/logMacros.h>

#include <algorithm>

namespace bfrost::application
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

        return {.LeftWidth = read("layout", "leftWidth", fallback.LeftWidth, 0.1F, 0.4F),
                .HierarchyHeight = read("layout", "hierarchyHeight", fallback.HierarchyHeight, 0.1F, 0.9F),
                .BottomHeight = read("layout", "bottomHeight", fallback.BottomHeight, 0.1F, 0.6F),
                .FontSize = read("text", "fontSize", fallback.FontSize, 8.0F, 32.0F),
                .LogLines = Within(settings.ReadU32("log", "lines", fallback.LogLines), 1U, 10'000U, "lines")};
    }

}  // namespace bfrost::application
