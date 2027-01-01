#pragma once

#include "command.h"
#include "imgui/widgets.h"
#include "panels/gizmo.h"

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
        bool HasParent = false;
        bool HasProject = false;
        bool IsBuilding = false;
        bool IsPaused = false;
        bool IsStopped = false;
        bool CanUndo = false;
        bool CanRedo = false;
        bool IsSceneShown = false;
        GizmoState Tools{};
    };

    Command ShowMenuBar(const Look& look, const std::string& title, const MenuState& state);
    Command ShowToolbar(const Look& look, const MenuState& state);
    void ShowStatusBar(const Look& look, const std::string& selected, bool isPaused, bool isStopped);

}  // namespace bfrost::editor
