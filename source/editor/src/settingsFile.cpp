#include "settingsFile.h"

#include "panelPlaces.h"

#include <base/diagnostics/logMacros.h>

#include <algorithm>
#include <format>
#include <fstream>
#include <system_error>
#include <vector>

namespace bfrost::editor
{
    namespace
    {
        constexpr const char* SHARED_FILE = "editor.ini";
        constexpr const char* USER_FILE = "editorUser.ini";
        constexpr const char* LAYOUT_FILE = "editorLayout.ini";

        struct IniEntry
        {
        public:
            std::string_view Section;
            std::string Key;
            std::string Value;
        };

        std::string Names(const std::vector<PanelId>& panels)
        {
            std::string names;
            for (const PanelId panel : panels)
            {
                names += std::format("{}{}", names.empty() ? "" : ", ", PanelName(panel));
            }

            return names;
        }

        std::vector<IniEntry> Entries(const LayoutSettings& layout)
        {
            const auto share = [](f32 value)
            {
                return std::format("{:.3f}", value);
            };

            std::vector<IniEntry> entries{{"layout", "leftWidth", share(layout.LeftWidth)},
                                          {"layout", "hierarchyHeight", share(layout.HierarchyHeight)},
                                          {"layout", "bottomHeight", share(layout.BottomHeight)},
                                          {"layout", "consoleWidth", share(layout.ConsoleWidth)},
                                          {"bars", "toolbar", layout.HasToolbar ? "true" : "false"},
                                          {"bars", "statusBar", layout.HasStatusBar ? "true" : "false"},
                                          {"panels", "hidden", Names(layout.Hidden)}};
            for (usize area = 0; area < AREA_COUNT; ++area)
            {
                entries.push_back(
                    {"panels", std::string(AreaName(static_cast<Area>(area))), Names(layout.Areas[area])});
            }

            return entries;
        }
    }  // namespace

    EditorSettings LoadEditorSettings(const std::filesystem::path& folder)
    {
        Config settings;
        if (!settings.Load((folder / SHARED_FILE).string()))
        {
            BFROST_LOG_WARN(Engine, "editor settings are missing or have a bad line");
        }

        for (const char* file : {USER_FILE, LAYOUT_FILE})
        {
            std::error_code unreadable;
            if (std::filesystem::exists(folder / file, unreadable) && !settings.Load((folder / file).string()))
            {
                BFROST_LOG_WARN(Engine, "editor settings have a bad line file={}", file);
            }
        }

        EditorSettings read = ReadEditorSettings(settings);
        read.Folder = folder;
        return read;
    }

    bool SaveLayout(const std::filesystem::path& folder, const LayoutSettings& layout)
    {
        std::error_code failed;
        std::filesystem::create_directories(folder, failed);
        const std::filesystem::path draft = folder / "editorLayout.ini.tmp";
        {
            std::ofstream out(draft, std::ios::binary | std::ios::trunc);
            std::string_view section;
            for (const IniEntry& entry : Entries(layout))
            {
                if (entry.Section != section)
                {
                    section = entry.Section;
                    out << std::format("[{}]\n", section);
                }

                out << std::format("{} = {}\n", entry.Key, entry.Value);
            }

            if (!out.flush())
            {
                BFROST_LOG_WARN(Engine, "editor layout not saved: the settings folder cannot be written");
                return false;
            }
        }

        std::filesystem::rename(draft, folder / LAYOUT_FILE, failed);
        if (failed)
        {
            BFROST_LOG_WARN(Engine, "editor layout not saved: the saved layout cannot be replaced");
            return false;
        }

        BFROST_LOG_INFO(Engine, "editor layout saved file={}", LAYOUT_FILE);
        return true;
    }

    bool ForgetLayout(const std::filesystem::path& folder)
    {
        std::error_code failed;
        std::filesystem::remove(folder / LAYOUT_FILE, failed);
        if (failed)
        {
            BFROST_LOG_WARN(Engine, "editor saved layout not removed");
        }

        return !failed;
    }

}  // namespace bfrost::editor
