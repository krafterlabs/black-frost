#include "panelPlaces.h"

#include <base/diagnostics/logMacros.h>

#include <algorithm>
#include <string_view>

namespace bfrost::editor
{
    namespace
    {
        constexpr std::array<std::string_view, PANEL_COUNT> PANEL_NAMES{"hierarchy", "properties", "scene",     "game",
                                                                        "content",   "console",    "statistics"};

        struct AreaKey
        {
        public:
            std::string_view Setting;
            std::string_view Usual;
        };

        constexpr std::array<AreaKey, AREA_COUNT> AREAS{{{.Setting = "leftTop", .Usual = "hierarchy"},
                                                         {.Setting = "leftBottom", .Usual = "properties"},
                                                         {.Setting = "centre", .Usual = "scene, game"},
                                                         {.Setting = "bottomLeft", .Usual = "content"},
                                                         {.Setting = "bottomRight", .Usual = "console, statistics"}}};

        std::vector<PanelId> PanelsIn(std::string_view list, std::string_view key)
        {
            std::vector<PanelId> found;
            while (!list.empty())
            {
                const usize comma = std::min(list.find(','), list.size());
                std::string_view name = list.substr(0, comma);
                list.remove_prefix(std::min(comma + 1, list.size()));
                const usize first = name.find_first_not_of(' ');
                name = first == std::string_view::npos ? std::string_view{}
                                                       : name.substr(first, name.find_last_not_of(' ') - first + 1);
                if (name.empty())
                {
                    continue;
                }

                const auto at = static_cast<usize>(
                    std::ranges::distance(PANEL_NAMES.begin(), std::ranges::find(PANEL_NAMES, name)));
                if (at == PANEL_NAMES.size())
                {
                    BFROST_LOG_WARN(Engine, "editor setting unknown panel key={} value={}", key, name);
                    continue;
                }

                found.push_back(static_cast<PanelId>(at));
            }

            return found;
        }

        bool IsPlaced(const LayoutSettings& layout, PanelId panel)
        {
            return std::ranges::any_of(layout.Areas, [panel](const std::vector<PanelId>& area)
                                       { return std::ranges::find(area, panel) != area.end(); });
        }

        void Place(LayoutSettings& layout, usize area, std::string_view list)
        {
            for (const PanelId panel : PanelsIn(list, AREAS[area].Setting))
            {
                if (IsPlaced(layout, panel))
                {
                    BFROST_LOG_WARN(Engine, "editor setting names a panel twice key={} panel={}", AREAS[area].Setting,
                                    PANEL_NAMES[static_cast<usize>(panel)]);
                    continue;
                }

                layout.Areas[area].push_back(panel);
            }
        }

        void PlaceTheRest(LayoutSettings& layout)
        {
            for (usize area = 0; area < AREA_COUNT; ++area)
            {
                for (const PanelId panel : PanelsIn(AREAS[area].Usual, AREAS[area].Setting))
                {
                    if (!IsPlaced(layout, panel))
                    {
                        BFROST_LOG_WARN(Engine, "editor setting leaves a panel out panel={} area={}",
                                        PANEL_NAMES[static_cast<usize>(panel)], AREAS[area].Setting);
                        layout.Areas[area].push_back(panel);
                    }
                }
            }
        }
    }  // namespace

    std::string_view PanelName(PanelId panel)
    {
        return PANEL_NAMES[static_cast<usize>(panel)];
    }

    std::string_view AreaName(Area area)
    {
        return AREAS[static_cast<usize>(area)].Setting;
    }

    void ReadPanelPlaces(const Config& settings, LayoutSettings& layout)
    {
        layout.Areas = {};
        for (usize area = 0; area < AREA_COUNT; ++area)
        {
            const std::string list =
                settings.Find("panels", AREAS[area].Setting).value_or(std::string(AREAS[area].Usual));
            Place(layout, area, list);
        }

        PlaceTheRest(layout);
        layout.Hidden = PanelsIn(settings.Find("panels", "hidden").value_or(""), "hidden");
        layout.Front = PanelsIn(settings.Find("panels", "front").value_or("console, game"), "front");
    }

}  // namespace bfrost::editor
