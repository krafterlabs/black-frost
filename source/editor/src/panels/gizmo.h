#pragma once

#include "command.h"

#include <application/commands.h>
#include <application/debugReport.h>

#include <string_view>

namespace bfrost::editor
{

    enum class Tool : u8
    {
        Select,
        Move,
        Rotate,
        Scale
    };

    struct GizmoSteps
    {
    public:
        f32 Move = 1.0F;
        f32 Turn = 15.0F;
        f32 Scale = 0.1F;
    };

    struct GizmoState
    {
    public:
        Tool Active = Tool::Move;
        bool IsLocal = false;
        bool IsSnapping = false;
    };

    Mat4 GizmoMatrix(const Transform& transform, Tool tool);
    Transform Dragged(const Transform& before, const Mat4& after, Tool tool);

    class Gizmo
    {
    public:
        explicit Gizmo(const GizmoSteps& steps = {});

        void Set(const GizmoSteps& steps);
        void Run(Command command);
        void ReadKeys(std::u32string_view typed);
        const GizmoState& State() const [[clang::lifetimebound]];
        bool Show(const application::DebugReport& report, world::World& world, world::EntityId entity,
                  application::Commands& commands);

    private:
        GizmoSteps Steps;
        GizmoState Chosen;
        bool HasMoved = false;
    };

}  // namespace bfrost::editor
