#include "sceneView.h"

#include "hierarchy.h"
#include "viewport.h"

#include <glm/glm.hpp>
#include <imgui.h>

#include <utility>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 CLICK_SLACK = 4.0F;
    }  // namespace

    SceneView::SceneView(const CameraSettings& settings) : Eye(settings) {}

    std::optional<Vec2> SceneView::Steer(const application::DebugPointer& pointer, const PictureInput& picture,
                                         f32 seconds)
    {
        const bool isOver = pointer.IsAvailable && picture.IsHovered;
        Looking = pointer.IsLookDown && (Looking || (isOver && !WasLook));
        if (Looking)
        {
            if (WasLook)
            {
                Eye.Look(pointer.At - LastAt);
            }

            Eye.Fly(pointer.Fly, seconds, pointer.IsShiftDown);
            Eye.Roll(pointer.Wheel);
        }
        else if (isOver && pointer.Wheel != 0.0F)
        {
            Eye.Dolly(pointer.Wheel);
        }

        const bool isFrame = pointer.IsFrameDown && !pointer.IsCommandDown && !picture.IsTyping;
        IsFrameAsked = IsFrameAsked || (isFrame && !WasFrame);
        std::optional<Vec2> clicked;
        if (pointer.IsDown && !WasDown)
        {
            IsPressed = isOver && !picture.IsOnGizmo && !Looking;
            PressedAt = pointer.At;
        }
        else if (!pointer.IsDown && std::exchange(IsPressed, false) &&
                 glm::length(pointer.At - PressedAt) <= CLICK_SLACK)
        {
            clicked = (PressedAt - picture.From) / picture.Size;
        }

        LastAt = pointer.At;
        WasLook = pointer.IsLookDown;
        WasDown = pointer.IsDown;
        WasFrame = pointer.IsFrameDown;
        return clicked;
    }

    SceneCamera& SceneView::Camera()
    {
        return Eye;
    }

    void SceneView::Frame(world::World& world, const application::ModelLibrary* models, world::EntityId entity)
    {
        if (const std::optional<Bounds> bounds = BoundsOf(world, models, entity))
        {
            Eye.Frame(*bounds);
        }
    }

    bool SceneView::Show(const Look& look, const SceneParts& parts, u32 picture, const FrameFigures& figures)
    {
        const application::DebugReport& report = parts.Report;
        SceneBar bar{.Speed = Eye.Speed()};
        const bool isHovered = ShowViewport(look, picture, figures, &bar);
        const ImVec2 from = ImGui::GetItemRectMin();
        const ImVec2 size = ImGui::GetItemRectSize();
        const bool isOnGizmo = parts.Mover.Show(report, parts.World, parts.Entities.Selected(), parts.Commands);
        const PictureInput input{.IsHovered = isHovered,
                                 .IsOnGizmo = isOnGizmo,
                                 .IsTyping = parts.IsTyping,
                                 .From = {from.x, from.y},
                                 .Size = {size.x, size.y}};
        if (const std::optional<Vec2> at = Steer(parts.Pointer, input, report.FrameSeconds))
        {
            const renderer::Camera view{.Position = report.Camera,
                                        .Target = report.CameraTarget,
                                        .Up = report.CameraUp,
                                        .FieldOfView = report.FieldOfView,
                                        .Clear = {}};
            parts.Entities.Select(Pick(parts.World, report.Models, RayThrough(view, *at, size.x / size.y)));
        }

        if (bar.IsResetAsked)
        {
            Eye.Reset();
        }

        if (std::exchange(IsFrameAsked, false))
        {
            Frame(parts.World, report.Models, parts.Entities.Selected());
        }

        return isOnGizmo;
    }

}  // namespace bfrost::editor
