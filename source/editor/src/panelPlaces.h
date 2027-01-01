#pragma once

#include "settings.h"

#include <string_view>

namespace bfrost::editor
{

    std::string_view PanelName(PanelId panel);
    std::string_view AreaName(Area area);
    void ReadPanelPlaces(const Config& settings, LayoutSettings& layout);

}  // namespace bfrost::editor
