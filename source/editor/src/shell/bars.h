#pragma once

#include "command.h"
#include "imgui/widgets.h"

#include <array>
#include <string>

namespace bfrost::editor
{

    using PanelSwitches = std::array<bool, PANEL_COUNT>;

    struct MenuState
    {
    public:
        PanelSwitches& Shown;
        LayoutSettings& Layout;
        f32& Volume;
        bool HasEntity = false;
        bool HasTransform = false;
        bool HasMesh = false;
        bool IsMadeHere = false;
        bool HasProject = false;
    };

    Command ShowMenuBar(const Look& look, const std::string& title, const MenuState& state);
    bool ShowToolbar(const Look& look);
    void ShowStatusBar(const Look& look, const std::string& selected);

}  // namespace bfrost::editor
