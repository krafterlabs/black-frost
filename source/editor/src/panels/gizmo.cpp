#include "gizmo.h"

#include "entityEdit.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on

#include <array>
#include <cmath>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 SMALLEST = 0.001F;

        ImGuizmo::OPERATION OperationOf(Tool tool)
        {
            if (tool == Tool::Rotate)
            {
                return ImGuizmo::ROTATE;
            }

            return tool == Tool::Scale ? ImGuizmo::SCALE : ImGuizmo::TRANSLATE;
        }

        f32 StepOf(const GizmoSteps& steps, Tool tool)
        {
            if (tool == Tool::Rotate)
            {
                return steps.Turn;
            }

            return tool == Tool::Scale ? steps.Scale : steps.Move;
        }
    }  // namespace

    Mat4 GizmoMatrix(const Transform& transform, Tool tool)
    {
        const Vec3 scale = tool == Tool::Scale ? glm::max(glm::abs(transform.Scale), Vec3{SMALLEST}) : Vec3{1.0F};
        return ToMatrix({.Position = transform.Position, .Rotation = transform.Rotation, .Scale = scale});
    }

    Transform Dragged(const Transform& before, const Mat4& after, Tool tool)
    {
        Transform moved = before;
        const Vec3 lengths{glm::length(Vec3{after[0]}), glm::length(Vec3{after[1]}), glm::length(Vec3{after[2]})};
        if (tool == Tool::Move)
        {
            for (int axis = 0; axis < 3; ++axis)
            {
                moved.Position[axis] = Sane(after[3][axis], before.Position[axis]);
            }
        }
        else if (tool == Tool::Scale)
        {
            for (int axis = 0; axis < 3; ++axis)
            {
                moved.Scale[axis] =
                    std::copysign(Sane(lengths[axis], std::abs(before.Scale[axis])), before.Scale[axis]);
            }
        }
        else if (tool == Tool::Rotate)
        {
            const glm::mat3 turned{Vec3{after[0]} / lengths.x, Vec3{after[1]} / lengths.y, Vec3{after[2]} / lengths.z};
            const Quat rotation = glm::normalize(glm::quat_cast(turned));
            if (std::isfinite(glm::dot(rotation, rotation)))
            {
                moved.Rotation = rotation;
            }
        }

        return moved;
    }

    Gizmo::Gizmo(const GizmoSteps& steps) : Steps(steps) {}

    void Gizmo::Set(const GizmoSteps& steps)
    {
        Steps = steps;
    }

    void Gizmo::Run(Command command)
    {
        switch (command)
        {
        case Command::ToolSelect:
            Chosen.Active = Tool::Select;
            break;
        case Command::ToolMove:
            Chosen.Active = Tool::Move;
            break;
        case Command::ToolRotate:
            Chosen.Active = Tool::Rotate;
            break;
        case Command::ToolScale:
            Chosen.Active = Tool::Scale;
            break;
        case Command::ToggleSpace:
            Chosen.IsLocal = !Chosen.IsLocal;
            break;
        case Command::ToggleSnap:
            Chosen.IsSnapping = !Chosen.IsSnapping;
            break;
        default:
            break;
        }
    }

    void Gizmo::ReadKeys(std::u32string_view typed)
    {
        constexpr std::u32string_view keys = U"qwer";
        constexpr std::array<Command, 4> commands{Command::ToolSelect, Command::ToolMove, Command::ToolRotate,
                                                  Command::ToolScale};
        for (const char32_t character : typed)
        {
            if (const usize at = keys.find(character); at != std::u32string_view::npos)
            {
                Run(commands[at]);
            }
        }
    }

    const GizmoState& Gizmo::State() const
    {
        return Chosen;
    }

    bool Gizmo::Show(const application::DebugReport& report, world::World& world, world::EntityId entity,
                     application::Commands& commands)
    {
        const Transform* transform = world.Find<Transform>(entity);
        const Tool tool = Chosen.Active;
        if (transform == nullptr || tool == Tool::Select)
        {
            HasMoved = false;
            return false;
        }

        const ImVec2 from = ImGui::GetItemRectMin();
        const ImVec2 size = ImGui::GetItemRectSize();
        const glm::mat4 view = glm::lookAt(report.Camera, report.CameraTarget, report.CameraUp);
        const glm::mat4 projection =
            glm::perspective(glm::radians(report.FieldOfView), size.x / size.y, report.Near, report.Far);
        Mat4 model = GizmoMatrix(*transform, tool);
        const Vec3 step{StepOf(Steps, tool)};

        ImGuizmo::BeginFrame();
        ImGuizmo::PushID(static_cast<int>(entity.Index));
        ImGuizmo::SetDrawlist();
        ImGuizmo::SetRect(from.x, from.y, size.x, size.y);
        if (ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), OperationOf(tool),
                                 Chosen.IsLocal ? ImGuizmo::LOCAL : ImGuizmo::WORLD, glm::value_ptr(model), nullptr,
                                 Chosen.IsSnapping ? glm::value_ptr(step) : nullptr))
        {
            commands.Post({.Entity = entity, .Value = Dragged(*transform, model, tool), .IsContinuing = HasMoved});
            HasMoved = true;
        }

        HasMoved = HasMoved && ImGuizmo::IsUsing();
        const bool isHeld = ImGuizmo::IsUsing() || ImGuizmo::IsOver();
        ImGuizmo::PopID();
        return isHeld;
    }

}  // namespace bfrost::editor
