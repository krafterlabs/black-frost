#pragma once

#include "imgui/widgets.h"

#include <array>
#include <string>

namespace bfrost::editor
{

    using PanelSwitches = std::array<bool, PANEL_COUNT>;

    enum class Action : u8
    {
        None,
        Undo,
        Redo,
        Resume,
        Pause,
        Step,
        ResetLayout
    };

    struct BarState
    {
    public:
        bool IsPaused = false;
        bool CanUndo = false;
        bool CanRedo = false;
    };

    Action ShowMenuBar(const Look& look, const std::string& title, PanelSwitches& shown, const BarState& state);
    Action ShowToolbar(const Look& look, const BarState& state);
    void ShowStatusBar(const Look& look, const std::string& selected, bool isPaused);

}  // namespace bfrost::editor
