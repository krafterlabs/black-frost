#include "view/surfaces.h"

#include <algorithm>
#include <cmath>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Quat;
    using bfrost::Transform;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 RESPONSE = 10.0F;
    }  // namespace

    const std::array<Surface, SURFACE_COUNT>& JetSurfaces()
    {
        static const std::array<Surface, SURFACE_COUNT> SURFACES{{
            {.Model = "jet-canard-left", .Hinge = {-1.2F, 0.235F, -2.1F}, .Pitch = 0.3F},
            {.Model = "jet-canard-right", .Hinge = {1.2F, 0.235F, -2.1F}, .Pitch = 0.3F},
            {.Model = "jet-elevon-inner-left", .Hinge = {-2.06F, 0.0F, 4.05F}, .Pitch = -0.35F, .Roll = -0.15F},
            {.Model = "jet-elevon-inner-right", .Hinge = {2.06F, 0.0F, 4.05F}, .Pitch = -0.35F, .Roll = 0.15F},
            {.Model = "jet-elevon-outer-left", .Hinge = {-3.95F, 0.0F, 3.93F}, .Pitch = -0.2F, .Roll = -0.3F},
            {.Model = "jet-elevon-outer-right", .Hinge = {3.95F, 0.0F, 3.93F}, .Pitch = -0.2F, .Roll = 0.3F},
            {.Model = "jet-slat-left",
             .Hinge = {-3.3F, 0.08F, 1.13F},
             .Axis = {0.68F, 0.0F, -0.73F},
             .Pitch = -0.4F,
             .High = 0.0F},
            {.Model = "jet-slat-right",
             .Hinge = {3.3F, 0.08F, 1.13F},
             .Axis = {0.68F, 0.0F, 0.73F},
             .Pitch = -0.4F,
             .High = 0.0F},
            {.Model = "jet-rudder", .Hinge = {0.0F, 1.95F, 5.36F}, .Axis = {0.0F, 0.98F, 0.2F}, .Yaw = -0.6F},
        }};
        return SURFACES;
    }

    Vec3 BodyRates(const Quat& before, const Quat& now, f32 seconds)
    {
        if (seconds <= 0.0F)
        {
            return Vec3{0.0F};
        }

        const Quat turn = glm::conjugate(before) * now;
        const f32 sign = turn.w < 0.0F ? -1.0F : 1.0F;
        return Vec3{turn.x, turn.y, turn.z} * (2.0F * sign / seconds);
    }

    f32 Deflection(const Surface& surface, const Vec3& rates)
    {
        const f32 wanted = surface.Pitch * rates.x + surface.Roll * rates.z + surface.Yaw * rates.y;
        return std::clamp(wanted, surface.Low, surface.High);
    }

    Transform HingedPose(const Transform& jet, const Surface& surface, f32 angle)
    {
        const Quat swing = glm::angleAxis(angle, glm::normalize(surface.Axis));
        return {jet.Position + jet.Rotation * (surface.Hinge - swing * surface.Hinge), jet.Rotation * swing, jet.Scale};
    }

    void ControlSurfaces::Start(bfrost::application::GameContext& context)
    {
        for (usize at = 0; at < SURFACE_COUNT; ++at)
        {
            Entities[at] = context.World.Create();
            context.World.Add<Transform>(Entities[at], {.Scale = Vec3{0.0F}});
            std::string name{JetSurfaces()[at].Model.substr(4)};
            std::ranges::replace(name, '-', ' ');
            context.World.Add<bfrost::world::Name>(Entities[at], {"Jet " + name});
            context.World.Add<bfrost::world::Shape>(
                Entities[at], {.Tint = {}, .Model = context.Models.Find(JetSurfaces()[at].Model)});
        }
    }

    void ControlSurfaces::Show(bfrost::world::World& world, const Transform& jet, Ticks now, bool isShown)
    {
        const f32 seconds = ToSeconds(now - LastTime);
        const Vec3 rates = BodyRates(Last, jet.Rotation, seconds);
        const f32 follow = 1.0F - std::exp(-RESPONSE * std::max(seconds, 0.0F));
        Last = jet.Rotation;
        LastTime = now;
        for (usize at = 0; at < SURFACE_COUNT; ++at)
        {
            const Surface& surface = JetSurfaces()[at];
            Angles[at] += (Deflection(surface, rates) - Angles[at]) * follow;
            *world.Find<Transform>(Entities[at]) = HingedPose(jet, surface, Angles[at]);
            world.Find<bfrost::world::Shape>(Entities[at])->IsHidden = !isShown;
        }
    }

    void ControlSurfaces::Hide(bfrost::world::World& world)
    {
        for (const bfrost::world::EntityId entity : Entities)
        {
            world.Find<bfrost::world::Shape>(entity)->IsHidden = true;
        }
    }

}  // namespace rimerun
