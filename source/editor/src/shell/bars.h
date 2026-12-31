#pragma once

#include "imgui/widgets.h"

#include <array>
#include <string>

namespace bfrost::editor
{

    using PanelSwitches = std::array<bool, PANEL_COUNT>;

    bool ShowMenuBar(const Look& look, const std::string& title, PanelSwitches& shown);
    bool ShowToolbar(const Look& look);
    void ShowStatusBar(const Look& look, const std::string& selected);

}  // namespace bfrost::editor
