#include "chaseCamera.h"

#include <algorithm>
#include <cmath>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 VIEW_DEGREES = 62.0F;
        constexpr f32 BOOST_VIEW_DEGREES = 76.0F;
        constexpr f32 VIEW_EASE = 3.0F;
        constexpr f32 TURN_EASE = 6.0F;
        constexpr f32 DISTANCE = 21.0F;
        constexpr f32 HEIGHT = 5.0F;
        constexpr f32 LOOK_AHEAD = 14.0F;
        constexpr f32 LOOK_UP = 1.5F;
        constexpr f32 LEAN = 0.35F;
        constexpr f32 GROUND_CLEARANCE = 2.0F;
        constexpr f32 SEAT_AHEAD = 3.0F;
        constexpr f32 SEAT_UP = 0.9F;
        constexpr f32 DRIFT_START = 1100.0F;
        constexpr f32 DRIFT_LENGTH = 2600.0F;
        constexpr f32 DRIFT_SPEED = 22.0F;
        constexpr f32 DRIFT_LOOK = 260.0F;
        constexpr f32 DRIFT_HEIGHT = 125.0F;
        constexpr f32 DRIFT_LOOK_HEIGHT = 40.0F;
        const Vec3 SKYWARD{0.0F, 1.0F, 0.0F};
    }  // namespace

    Vec3 CockpitEye(const Flight& jet)
    {
        return jet.Now().Position + jet.Attitude() * Vec3{0.0F, SEAT_UP, -SEAT_AHEAD};
    }

    void DriftAlongValley(bfrost::renderer::Camera& camera, f32 seconds)
    {
        const f32 z = DRIFT_START - std::fmod(seconds * DRIFT_SPEED, DRIFT_LENGTH);
        const f32 ahead = z - DRIFT_LOOK;
        camera.Position = {Terrain::ChannelCentre(z), DRIFT_HEIGHT, z};
        camera.Target = {Terrain::ChannelCentre(ahead), DRIFT_LOOK_HEIGHT, ahead};
        camera.Up = SKYWARD;
        camera.FieldOfView = VIEW_DEGREES;
    }

    void ShakeView(bfrost::renderer::Camera& camera, f32 amount, f32 time)
    {
        const Vec3 jolt{std::sin(time * 71.0F), std::sin(time * 89.0F + 1.0F), std::sin(time * 63.0F + 2.0F)};
        camera.Position += jolt * (amount * 0.6F);
        camera.Target += Vec3{jolt.y, jolt.z, jolt.x} * (amount * 0.9F);
    }

    void ChaseCamera::Update(bfrost::renderer::Camera& camera, const Flight& jet, const Terrain& land, f32 seconds)
    {
        const Vec3 at = jet.Now().Position;
        const bfrost::Quat attitude = jet.Attitude();
        const Vec3 ahead = Forward(attitude);
        const Vec3 up = attitude * SKYWARD;

        const f32 wanted = jet.IsBoosting() ? BOOST_VIEW_DEGREES : VIEW_DEGREES;
        if (seconds <= 0.0F)
        {
            camera.FieldOfView = wanted;
        }

        camera.FieldOfView += (wanted - camera.FieldOfView) * std::min(seconds * VIEW_EASE, 1.0F);

        if (IsInCockpit)
        {
            camera.Position = CockpitEye(jet);
            camera.Target = camera.Position + ahead * LOOK_AHEAD;
            camera.Up = up;
            Behind = ahead;
            return;
        }

        const f32 ease = seconds > 0.0F ? 1.0F - std::exp(-seconds * TURN_EASE) : 1.0F;
        Behind = glm::normalize(glm::mix(Behind, ahead, ease));
        const bool isOverTheTop = jet.Doing() == Manoeuvre::Loop || jet.Doing() == Manoeuvre::Reversal;
        const Vec3 lean = isOverTheTop ? up : glm::normalize(glm::mix(SKYWARD, up, LEAN));
        camera.Position = at - Behind * DISTANCE + lean * HEIGHT;
        camera.Position.y =
            std::max(camera.Position.y, land.Surface(camera.Position.x, camera.Position.z) + GROUND_CLEARANCE);
        camera.Target = at + ahead * LOOK_AHEAD + lean * LOOK_UP;
        camera.Up = lean;
    }

}  // namespace rimerun
