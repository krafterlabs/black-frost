#include "vapourTrail.h"

#include <cmath>
#include <format>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Transform;
    using bfrost::Vec3;

    namespace
    {
        constexpr bfrost::Color VAPOUR{226, 232, 240};
        constexpr f32 HARD_BANK = 0.35F;
        constexpr f32 WIDTH = 0.05F;
        constexpr f32 FADE = 0.86F;
        constexpr f32 LONGEST = 24.0F;
    }  // namespace

    void VapourTrail::Start(bfrost::world::World& world)
    {
        bfrost::u32 number = 0;
        for (Wing& wing : Wings)
        {
            for (bfrost::world::EntityId& piece : wing.Pieces)
            {
                piece = world.Create();
                world.Add<Transform>(piece, {.Scale = Vec3{0.0F}});
                world.Add<bfrost::world::Name>(piece, {std::format("Trail piece {}", ++number)});
                world.Add<bfrost::world::Shape>(piece, {.Tint = VAPOUR});
            }
        }
    }

    void VapourTrail::Clear(bfrost::world::World& world)
    {
        for (const Wing& wing : Wings)
        {
            for (const bfrost::world::EntityId piece : wing.Pieces)
            {
                world.Find<Transform>(piece)->Scale = Vec3{0.0F};
            }
        }
    }

    void VapourTrail::Update(bfrost::world::World& world, const Flight& jet, f32 seconds)
    {
        const bfrost::Quat attitude = jet.Attitude();
        const bool isHard = std::abs((attitude * Vec3{1.0F, 0.0F, 0.0F}).y) > HARD_BANK || jet.IsBoosting();
        const f32 fade = std::pow(FADE, seconds * 60.0F);
        for (Wing& wing : Wings)
        {
            const Vec3 tip = jet.Now().Position + attitude * Vec3{wing.Side, -0.1F, 2.6F};
            const f32 length = glm::length(tip - wing.Last);
            for (const bfrost::world::EntityId old : wing.Pieces)
            {
                Transform& aged = *world.Find<Transform>(old);
                aged.Scale.x *= fade;
                aged.Scale.y *= fade;
            }

            Transform& piece = *world.Find<Transform>(wing.Pieces[Next]);
            piece.Scale = Vec3{0.0F};
            if (isHard && !jet.IsCrashed() && length > 0.01F && length < LONGEST)
            {
                piece = {(tip + wing.Last) * 0.5F, attitude, {WIDTH, WIDTH, length}};
            }

            wing.Last = tip;
        }

        Next = (Next + 1) % PIECES;
    }

}  // namespace rimerun
