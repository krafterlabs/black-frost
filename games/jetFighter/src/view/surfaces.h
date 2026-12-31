#pragma once

#include "flight/flight.h"

#include <engine.h>

#include <array>
#include <string_view>

namespace rimerun
{

    struct Surface
    {
    public:
        std::string_view Model;
        bfrost::Vec3 Hinge{0.0F};
        bfrost::Vec3 Axis{1.0F, 0.0F, 0.0F};
        bfrost::f32 Pitch = 0.0F;
        bfrost::f32 Roll = 0.0F;
        bfrost::f32 Yaw = 0.0F;
        bfrost::f32 Low = -0.45F;
        bfrost::f32 High = 0.45F;
    };

    constexpr bfrost::usize SURFACE_COUNT = 9;

    const std::array<Surface, SURFACE_COUNT>& JetSurfaces();
    bfrost::Vec3 BodyRates(const bfrost::Quat& before, const bfrost::Quat& now, bfrost::f32 seconds);
    bfrost::f32 Deflection(const Surface& surface, const bfrost::Vec3& rates);
    bfrost::Transform HingedPose(const bfrost::Transform& jet, const Surface& surface, bfrost::f32 angle);

    class ControlSurfaces
    {
    public:
        void Start(bfrost::application::GameContext& context);
        void Show(bfrost::world::World& world, const bfrost::Transform& jet, Ticks now, bool isShown);
        void Hide(bfrost::world::World& world);

    private:
        std::array<bfrost::world::EntityId, SURFACE_COUNT> Entities{};
        std::array<bfrost::f32, SURFACE_COUNT> Angles{};
        bfrost::Quat Last{1.0F, 0.0F, 0.0F, 0.0F};
        Ticks LastTime{0};
    };

}  // namespace rimerun
