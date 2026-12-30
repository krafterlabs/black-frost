#include "view/landmarks.h"

#include "view/plants.h"

#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::Vec3;

    namespace
    {
        constexpr Color WHITE{232, 226, 214};
        constexpr Color RED{176, 58, 44};
        constexpr Color DARK{56, 52, 56};
        constexpr Color LAMP{255, 214, 120};
        constexpr Color MASONRY{150, 136, 122};
        constexpr Color MENHIR{156, 150, 152};

        Vec3 Shore(const Terrain& terrain, f32 z, f32 side, f32 from)
        {
            constexpr f32 REACH = 700.0F;
            Vec3 found{Terrain::ChannelCentre(z) + side * REACH, 0.0F, z};
            for (f32 out = from; out < REACH; out += 8.0F)
            {
                const f32 x = Terrain::ChannelCentre(z) + side * out;
                if (terrain.Height(x, z) > 7.0F)
                {
                    found.x = x;
                    break;
                }
            }

            found.y = terrain.Height(found.x, z);
            return found;
        }

        Vec3 Summit(const Terrain& terrain, f32 z, f32 side)
        {
            Vec3 best = Shore(terrain, z, side, 150.0F);
            for (f32 out = 150.0F; out < 420.0F; out += 16.0F)
            {
                const f32 x = Terrain::ChannelCentre(z) + side * out;
                const f32 height = terrain.Height(x, z);
                if (height > best.y)
                {
                    best = {x, height, z};
                }
            }

            return best;
        }

        void Lighthouse(Model& model, const Vec3& foot)
        {
            constexpr f32 RISE = 9.0F;
            constexpr f32 TAPER = 0.8F;
            for (int band = 0; band < 4; ++band)
            {
                const f32 low = static_cast<f32>(band) * RISE;
                const f32 radius = 7.0F - static_cast<f32>(band) * TAPER;
                Frustum(model, foot,
                        {.Low = low - 2.0F,
                         .High = low + RISE,
                         .LowRadius = radius,
                         .HighRadius = radius - TAPER,
                         .Sides = 8},
                        band % 2 == 0 ? WHITE : RED);
            }

            Frustum(model, foot, {.Low = 36.0F, .High = 41.0F, .LowRadius = 3.2F, .HighRadius = 3.2F, .Sides = 8},
                    LAMP);
            Frustum(model, foot, {.Low = 41.0F, .High = 47.0F, .LowRadius = 5.0F, .Sides = 8}, DARK);
        }

        void Watchtower(Model& model, const Vec3& foot)
        {
            Frustum(model, foot, {.Low = -8.0F, .High = 48.0F, .LowRadius = 15.0F, .HighRadius = 11.0F, .Sides = 6},
                    MASONRY);
            for (int stump = 0; stump < 6; stump += 2)
            {
                const f32 angle = static_cast<f32>(stump) * std::numbers::pi_v<f32> / 3.0F;
                const Vec3 at = foot + Vec3{std::cos(angle) * 8.5F, 47.0F, std::sin(angle) * 8.5F};
                Frustum(model, at,
                        {.High = 7.0F + static_cast<f32>(stump), .LowRadius = 4.0F, .HighRadius = 3.0F, .Sides = 4},
                        MASONRY);
            }
        }

        void Stones(Model& model, const Terrain& terrain, const Vec3& foot)
        {
            constexpr int COUNT = 9;
            for (int stone = 0; stone < COUNT; ++stone)
            {
                const f32 angle = static_cast<f32>(stone) * 2.0F * std::numbers::pi_v<f32> / static_cast<f32>(COUNT);
                Vec3 at = foot + Vec3{std::cos(angle) * 34.0F, 0.0F, std::sin(angle) * 34.0F};
                at.y = terrain.Surface(at.x, at.z) - 1.0F;
                Frustum(model, at,
                        {.High = 18.0F + static_cast<f32>(stone % 3) * 3.0F,
                         .LowRadius = 5.0F,
                         .HighRadius = 3.0F,
                         .Sides = 4},
                        MENHIR);
            }

            Frustum(model, foot, {.Low = -2.0F, .High = 38.0F, .LowRadius = 7.0F, .HighRadius = 2.0F, .Sides = 4},
                    MENHIR);
        }
    }  // namespace

    std::array<Landmark, 3> Landmarks(const Terrain& terrain)
    {
        return {{{LandmarkKind::Lighthouse, Shore(terrain, 500.0F, 1.0F, 90.0F)},
                 {LandmarkKind::Watchtower, Summit(terrain, -450.0F, -1.0F)},
                 {LandmarkKind::Stones, Shore(terrain, 850.0F, -1.0F, 130.0F)}}};
    }

    void AddLandmarks(Model& model, const Terrain& terrain)
    {
        for (const Landmark& mark : Landmarks(terrain))
        {
            switch (mark.Kind)
            {
            case LandmarkKind::Lighthouse:
                Lighthouse(model, mark.Foot);
                break;
            case LandmarkKind::Watchtower:
                Watchtower(model, mark.Foot);
                break;
            case LandmarkKind::Stones:
                Stones(model, terrain, mark.Foot);
                break;
            }
        }
    }

}  // namespace rimerun
