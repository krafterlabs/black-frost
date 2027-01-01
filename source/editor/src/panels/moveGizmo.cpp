#include "moveGizmo.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
// clang-format off
#include <imgui.h>
#include <ImGuizmo.h>
// clang-format on

namespace bfrost::editor
{

    bool MoveGizmo::Show(const application::DebugReport& report, world::World& world, world::EntityId entity,
                         application::Commands& commands)
    {
        const Transform* transform = world.Find<Transform>(entity);
        if (transform == nullptr)
        {
            return false;
        }

        const ImVec2 from = ImGui::GetItemRectMin();
        const ImVec2 size = ImGui::GetItemRectSize();
        const glm::mat4 view = glm::lookAt(report.Camera, report.CameraTarget, report.CameraUp);
        const glm::mat4 projection =
            glm::perspective(glm::radians(report.FieldOfView), size.x / size.y, report.Near, report.Far);
        Mat4 model = ToMatrix({.Position = transform->Position});

        ImGuizmo::BeginFrame();
        ImGuizmo::PushID(static_cast<int>(entity.Index));
        ImGuizmo::SetDrawlist();
        ImGuizmo::SetRect(from.x, from.y, size.x, size.y);
        if (ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), ImGuizmo::TRANSLATE, ImGuizmo::WORLD,
                                 glm::value_ptr(model)))
        {
            Transform moved = *transform;
            moved.Position = Vec3{model[3]};
            commands.Post({.Entity = entity, .Value = moved, .IsContinuing = HasMoved});
            HasMoved = true;
        }

        HasMoved = HasMoved && ImGuizmo::IsUsing();
        const bool isHeld = ImGuizmo::IsUsing() || ImGuizmo::IsOver();
        ImGuizmo::PopID();
        return isHeld;
    }

}  // namespace bfrost::editor
