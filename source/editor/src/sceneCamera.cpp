#include "sceneCamera.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 STEEPEST = 89.0F;
        constexpr f32 AHEAD = 10.0F;
        constexpr f32 FAST = 4.0F;
        constexpr f32 WHEEL_STEP = 1.2F;
        constexpr f32 SLOWEST = 0.1F;
        constexpr f32 FASTEST = 1000.0F;
        constexpr f32 ROOM = 1.3F;
    }  // namespace

    SceneCamera::SceneCamera(const CameraSettings& settings) : Settings(settings) {}

    void SceneCamera::Follow(const renderer::Camera& game)
    {
        Shown.Clear = game.Clear;
        Shown.FieldOfView = game.FieldOfView;
        Shown.Near = game.Near;
        Shown.Far = game.Far;
        if (IsPlaced)
        {
            return;
        }

        const Vec3 towards = game.Target - game.Position;
        const Vec3 forward = glm::length(towards) > 0.0F ? glm::normalize(towards) : Vec3{0.0F, 0.0F, -1.0F};
        Shown.Position = game.Position;
        Yaw = glm::degrees(std::atan2(forward.x, -forward.z));
        Pitch = std::clamp(glm::degrees(std::asin(std::clamp(forward.y, -1.0F, 1.0F))), -STEEPEST, STEEPEST);
        IsPlaced = true;
        Aim();
    }

    void SceneCamera::Reset()
    {
        IsPlaced = false;
    }

    void SceneCamera::Look(Vec2 pixels)
    {
        Yaw = std::fmod(Yaw + pixels.x * Settings.LookSpeed, 360.0F);
        Pitch = std::clamp(Pitch - pixels.y * Settings.LookSpeed, -STEEPEST, STEEPEST);
        Aim();
    }

    void SceneCamera::Fly(const Vec3& move, f32 seconds, bool isFast)
    {
        const Vec3 forward = Forward();
        const Vec3 right = glm::normalize(glm::cross(forward, Shown.Up));
        const f32 step = Settings.FlySpeed * (isFast ? FAST : 1.0F) * seconds;
        Shown.Position += (right * move.x + Shown.Up * move.y + forward * move.z) * step;
        Aim();
    }

    void SceneCamera::Roll(f32 wheel)
    {
        Settings.FlySpeed = std::clamp(Settings.FlySpeed * std::pow(WHEEL_STEP, wheel), SLOWEST, FASTEST);
    }

    void SceneCamera::Dolly(f32 wheel)
    {
        Shown.Position += Forward() * (wheel * Settings.FlySpeed * 0.1F);
        Aim();
    }

    void SceneCamera::Frame(const Bounds& bounds)
    {
        const f32 half = std::sin(glm::radians(Shown.FieldOfView) * 0.5F);
        const f32 distance = std::max(bounds.Radius * ROOM / half, Shown.Near + bounds.Radius);
        Shown.Position = bounds.Centre - Forward() * distance;
        IsPlaced = true;
        Aim();
    }

    void SceneCamera::Set(const CameraSettings& settings)
    {
        Settings = settings;
    }

    const renderer::Camera& SceneCamera::View() const
    {
        return Shown;
    }

    f32 SceneCamera::Speed() const
    {
        return Settings.FlySpeed;
    }

    Vec3 SceneCamera::Forward() const
    {
        const f32 yaw = glm::radians(Yaw);
        const f32 pitch = glm::radians(Pitch);
        return {std::cos(pitch) * std::sin(yaw), std::sin(pitch), -std::cos(pitch) * std::cos(yaw)};
    }

    void SceneCamera::Aim()
    {
        Shown.Target = Shown.Position + Forward() * AHEAD;
    }

}  // namespace bfrost::editor
