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
        constexpr f32 SEAT_AHEAD = 4.0F;
        constexpr f32 SEAT_UP = 1.2F;
        const Vec3 SKYWARD{0.0F, 1.0F, 0.0F};
    }  // namespace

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
            camera.Position = at + ahead * SEAT_AHEAD + up * SEAT_UP;
            camera.Target = camera.Position + ahead * LOOK_AHEAD;
            camera.Up = up;
            Behind = ahead;
            return;
        }

        const f32 ease = seconds > 0.0F ? 1.0F - std::exp(-seconds * TURN_EASE) : 1.0F;
        Behind = glm::normalize(glm::mix(Behind, ahead, ease));
        const Vec3 lean = glm::normalize(glm::mix(SKYWARD, up, LEAN));
        camera.Position = at - Behind * DISTANCE + lean * HEIGHT;
        camera.Position.y =
            std::max(camera.Position.y, land.Surface(camera.Position.x, camera.Position.z) + GROUND_CLEARANCE);
        camera.Target = at + ahead * LOOK_AHEAD + lean * LOOK_UP;
        camera.Up = lean;
    }

}  // namespace rimerun
