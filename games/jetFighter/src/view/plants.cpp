#include "view/plants.h"

#include "view/scenery.h"
#include "view/shapes.h"

#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::Vec3;

    namespace
    {
        constexpr Color BARK{92, 68, 52};
        constexpr Color PALE_BARK{196, 188, 172};
        constexpr Color SPRUCE{44, 96, 70};
        constexpr Color PINE{70, 118, 62};
        constexpr Color GOLD{214, 156, 52};
        constexpr Color RUST{184, 92, 40};
        constexpr Color HEATH{122, 104, 52};
        constexpr Color STONE{128, 118, 112};

        void Trunk(Model& model, const Vec3& foot, f32 size, f32 height, Color tint)
        {
            Frustum(model, foot, {.High = size * height, .LowRadius = size * 0.06F, .Sides = 3}, tint);
        }

        void Spruce(Model& model, const Vec3& foot, f32 size, Color tint)
        {
            Frustum(model, foot, {.High = size * 0.68F, .LowRadius = size * 0.34F}, tint);
            Frustum(model, foot, {.Low = size * 0.44F, .High = size, .LowRadius = size * 0.25F}, Shade(tint, 1.12F));
        }

        void Pine(Model& model, const Vec3& foot, f32 size, Color tint)
        {
            Trunk(model, foot, size, 0.7F, BARK);
            Frustum(model, foot, {.Low = size * 0.62F, .High = size, .LowRadius = size * 0.3F}, tint);
            Frustum(model, foot,
                    {.Low = size * 0.48F, .High = size * 0.62F, .LowRadius = 0.0F, .HighRadius = size * 0.3F},
                    Shade(tint, 0.8F));
        }

        void Birch(Model& model, const Vec3& foot, f32 size, Color tint)
        {
            Trunk(model, foot, size, 0.3F, PALE_BARK);
            Frustum(model, foot, {.Low = size * 0.52F, .High = size, .LowRadius = size * 0.27F}, tint);
            Frustum(model, foot,
                    {.Low = size * 0.18F, .High = size * 0.52F, .LowRadius = 0.0F, .HighRadius = size * 0.27F},
                    Shade(tint, 0.82F));
        }

        void Rock(Model& model, const Vec3& foot, f32 size, f32 pick)
        {
            constexpr int SIDES = 5;
            constexpr f32 TURN = 2.0F * std::numbers::pi_v<f32> / static_cast<f32>(SIDES);
            const Vec3 tip = foot + Vec3{size * (pick - 0.5F) * 0.3F, size * (0.25F + pick * 0.2F), 0.0F};
            const auto corner = [&foot, size, pick](int side)
            {
                const f32 angle = static_cast<f32>(side % SIDES) * TURN + pick * 9.0F;
                const f32 radius = size * (0.35F + 0.2F * std::abs(std::sin(angle * 3.0F + pick * 17.0F)));
                return foot + Vec3{std::cos(angle) * radius, -size * 0.12F, std::sin(angle) * radius};
            };

            for (int side = 0; side < SIDES; ++side)
            {
                Triangle(model, corner(side + 1), corner(side), tip, Shade(STONE, 0.9F + pick * 0.2F));
            }
        }
    }  // namespace

    void Frustum(Model& model, const Vec3& foot, const Band& band, Color tint)
    {
        const f32 turn = 2.0F * std::numbers::pi_v<f32> / static_cast<f32>(band.Sides);
        const auto corner = [&foot, turn](int side, f32 radius, f32 height)
        {
            const f32 angle = static_cast<f32>(side) * turn;
            return foot + Vec3{std::cos(angle) * radius, height, std::sin(angle) * radius};
        };

        for (int side = 0; side < band.Sides; ++side)
        {
            const Vec3 a = corner(side + 1, band.LowRadius, band.Low);
            const Vec3 b = corner(side, band.LowRadius, band.Low);
            const Vec3 c = corner(side, band.HighRadius, band.High);
            const Vec3 d = corner(side + 1, band.HighRadius, band.High);
            if (band.LowRadius > 0.0F)
            {
                Triangle(model, a, b, c, tint);
            }

            if (band.HighRadius > 0.0F)
            {
                Triangle(model, a, c, d, tint);
            }
        }
    }

    void AddPlant(Model& model, Plant plant, const Vec3& foot, f32 size, f32 pick)
    {
        const f32 light = 0.85F + pick * 0.3F;
        switch (plant)
        {
        case Plant::Spruce:
            Spruce(model, foot, size, Shade(SPRUCE, light));
            break;
        case Plant::Pine:
            Pine(model, foot, size, Shade(PINE, light));
            break;
        case Plant::Birch:
            Birch(model, foot, size, Shade(pick > 0.6F ? RUST : GOLD, light));
            break;
        case Plant::Shrub:
            Frustum(model, foot, {.Low = -size * 0.05F, .High = size * 0.42F, .LowRadius = size * 0.45F},
                    Shade(pick > 0.75F ? RUST : HEATH, light));
            break;
        case Plant::Rock:
            Rock(model, foot, size, pick);
            break;
        case Plant::None:
            break;
        }
    }

}  // namespace rimerun
