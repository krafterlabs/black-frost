#pragma once

#include "moveGizmo.h"
#include "sceneCamera.h"

#include <application/debugReport.h>

namespace bfrost::editor
{

    struct PictureInput
    {
    public:
        bool IsHovered = false;
        bool IsOnGizmo = false;
        bool IsTyping = false;
        Vec2 From{0.0F, 0.0F};
        Vec2 Size{1.0F, 1.0F};
    };

    struct Look;
    struct FrameFigures;
    class Hierarchy;

    struct SceneParts
    {
    public:
        world::World& World;
        const application::DebugReport& Report;
        const application::DebugPointer& Pointer;
        Hierarchy& Entities;
        MoveGizmo& Mover;
        application::Commands& Commands;
        bool IsTyping = false;
    };

    class SceneView
    {
    public:
        explicit SceneView(const CameraSettings& settings = {});

        bool Show(const Look& look, const SceneParts& parts, u32 picture, const FrameFigures& figures);
        void Frame(world::World& world, const application::ModelLibrary* models, world::EntityId entity);
        std::optional<Vec2> Steer(const application::DebugPointer& pointer, const PictureInput& picture, f32 seconds);
        SceneCamera& Camera() [[clang::lifetimebound]];

    private:
        SceneCamera Eye;
        Vec2 LastAt{0.0F, 0.0F};
        Vec2 PressedAt{0.0F, 0.0F};
        bool WasLook = false;
        bool WasDown = false;
        bool WasFrame = false;
        bool Looking = false;
        bool IsPressed = false;
        bool IsFrameAsked = false;
    };

}  // namespace bfrost::editor
