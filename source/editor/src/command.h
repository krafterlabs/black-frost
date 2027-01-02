#pragma once

#include <base/types.h>

namespace bfrost::editor
{

    enum class Command : u8
    {
        None,
        Undo,
        Redo,
        Play,
        Pause,
        Step,
        ReloadSettings,
        SaveLayout,
        ForgetLayout,
        CopyAssetsPath,
        Quit,
        CopyEntityName,
        CopyTransform,
        CopyMeshName,
        ResetLayout,
        ShowAllPanels,
        ShowStatistics,
        FindEntity,
        SelectNext,
        SelectPrevious,
        CreateEntity,
        DuplicateEntity,
        DeleteEntity,
        ToggleVisibility,
        ShowControls,
        ShowAbout,
        ShowSettings,
        WideLayout,
        BuildScreen,
        BuildAndTest,
        Package,
        RunPackaged,
        StopBuild,
        OpenProjectCode,
        FrameSelection,
        ToggleEditorCamera,
        ToolSelect,
        ToolMove,
        ToolRotate,
        ToolScale,
        ToggleSpace,
        ToggleSnap,
        SaveScene,
        OpenScene,
        Stop,
        Unparent
    };

}  // namespace bfrost::editor
