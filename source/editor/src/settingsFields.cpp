#include "settingsForm.h"

#include <array>

namespace bfrost::editor
{
    namespace
    {
        constexpr std::array<const char*, 5> LEVELS{"trace", "info", "warn", "error", "critical"};
        constexpr std::array<const char*, 2> THEMES{"dark", "light"};

        constexpr Field Toggle(std::string_view section, std::string_view key, const char* label)
        {
            return {section, key, label, FieldKind::Toggle, "true"};
        }

        constexpr Field Whole(std::string_view section, std::string_view key, const char* label, std::string_view usual,
                              f32 lowest, f32 highest)
        {
            return {section, key, label, FieldKind::Whole, usual, lowest, highest};
        }

        constexpr Field Number(std::string_view section, std::string_view key, const char* label,
                               std::string_view usual, f32 lowest, f32 highest)
        {
            return {section, key, label, FieldKind::Number, usual, lowest, highest};
        }

        constexpr Field Level(std::string_view channel, const char* label)
        {
            return {"logLevels", channel, label, FieldKind::Choice, "trace", 0.0F, 1.0F, LEVELS};
        }

        constexpr std::array ENGINE{Whole("window", "width", "Window width", "1280", 1.0F, 16384.0F),
                                    Whole("window", "height", "Window height", "720", 1.0F, 16384.0F),
                                    Whole("window", "fps", "Frame cap (0 adds none)", "0", 0.0F, 100000.0F),
                                    Toggle("window", "vsync", "Wait for the screen"),
                                    Toggle("window", "antiAliasing", "Smooth edges (4x)"),
                                    Toggle("window", "highDpi", "High-density drawing"),
                                    Number("time", "maxFrameSeconds", "Longest step (s)", "0.1", 0.001F, 10.0F),
                                    Number("audio", "volume", "Volume", "1", 0.0F, 1.0F),
                                    Whole("log", "fileMegabytes", "Log file size (MB)", "5", 0.0F, 4096.0F),
                                    Whole("log", "fileCount", "Old log files kept", "3", 0.0F, 100.0F),
                                    Level("engine", "Engine log level"),
                                    Level("base", "Base log level"),
                                    Level("game", "Game log level")};

        constexpr std::array EDITOR{Field{"look", "theme", "Theme", FieldKind::Choice, "dark", 0.0F, 1.0F, THEMES},
                                    Number("look", "uiScale", "Scale", "1", 0.5F, 4.0F),
                                    Toggle("look", "shadows", "Soft shadows"),
                                    Field{"code", "program", "Code editor program", FieldKind::Text, ""},
                                    Field{"code", "arguments", "Code editor arguments", FieldKind::Text, "{file}"},
                                    Number("text", "fontSize", "Text size", "13", 8.0F, 32.0F),
                                    Whole("log", "lines", "Console lines", "500", 1.0F, 10000.0F),
                                    Number("bars", "menuHeight", "Menu bar height", "30", 24.0F, 60.0F),
                                    Number("bars", "toolbarHeight", "Toolbar height", "46", 36.0F, 80.0F),
                                    Number("bars", "statusHeight", "Status bar height", "24", 20.0F, 60.0F),
                                    Number("sizes", "rowHeight", "Row height", "22", 16.0F, 40.0F),
                                    Number("sizes", "panelGap", "Panel gap", "4", 0.0F, 16.0F),
                                    Number("sizes", "panelRounding", "Panel rounding", "7", 0.0F, 16.0F),
                                    Number("sizes", "padding", "Padding", "8", 0.0F, 24.0F),
                                    Number("sizes", "tileWidth", "Asset tile width", "94", 86.0F, 200.0F),
                                    Number("camera", "flySpeed", "Camera fly speed", "30", 0.1F, 1000.0F),
                                    Number("camera", "lookSpeed", "Camera look speed", "0.2", 0.01F, 2.0F),
                                    Number("gizmo", "moveStep", "Snap step to move", "1", 0.01F, 1000.0F),
                                    Number("gizmo", "turnStep", "Snap step to turn (deg)", "15", 1.0F, 90.0F),
                                    Number("gizmo", "scaleStep", "Snap step to scale", "0.1", 0.01F, 10.0F)};
    }  // namespace

    std::span<const Field> FieldsOf(FormKind kind)
    {
        return kind == FormKind::Engine ? std::span<const Field>(ENGINE) : std::span<const Field>(EDITOR);
    }

}  // namespace bfrost::editor
