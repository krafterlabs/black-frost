#pragma once

#include "picking.h"

namespace bfrost::editor
{

    struct CameraSettings
    {
    public:
        f32 FlySpeed = 30.0F;
        f32 LookSpeed = 0.2F;
    };

    class SceneCamera
    {
    public:
        explicit SceneCamera(const CameraSettings& settings = {});

        void Follow(const renderer::Camera& game);
        void Reset();
        void Look(Vec2 pixels);
        void Fly(const Vec3& move, f32 seconds, bool isFast);
        void Roll(f32 wheel);
        void Dolly(f32 wheel);
        void Frame(const Bounds& bounds);
        void Set(const CameraSettings& settings);
        const renderer::Camera& View() const [[clang::lifetimebound]];
        f32 Speed() const;

    private:
        Vec3 Forward() const;
        void Aim();

    private:
        CameraSettings Settings;
        renderer::Camera Shown;
        f32 Yaw = 0.0F;
        f32 Pitch = 0.0F;
        bool IsPlaced = false;
    };

}  // namespace bfrost::editor
