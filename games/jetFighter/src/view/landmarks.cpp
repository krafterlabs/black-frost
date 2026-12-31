#include "view/landmarks.h"

#include "view/kit.h"

#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Vec3;

    namespace
    {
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

        void Stones(Model& model, const Terrain& terrain, const Kit& kit, const Vec3& foot,
                    std::vector<Obstacle>* solids)
        {
            constexpr int COUNT = 9;
            for (int stone = 0; stone < COUNT; ++stone)
            {
                const f32 angle = static_cast<f32>(stone) * 2.0F * std::numbers::pi_v<f32> / static_cast<f32>(COUNT);
                Vec3 at = foot + Vec3{std::cos(angle) * 34.0F, 0.0F, std::sin(angle) * 34.0F};
                at.y = terrain.Surface(at.x, at.z) - 1.0F;
                const Placement placed{
                    .Of = Prop::Menhir, .Foot = at, .Yaw = angle, .Scale = 1.8F + static_cast<f32>(stone % 3) * 0.3F};
                Stamp(model, kit, placed);
                Solidify(solids, kit, placed);
            }

            const Placement middle{.Of = Prop::Menhir, .Foot = foot, .Scale = 3.8F};
            Stamp(model, kit, middle);
            Solidify(solids, kit, middle);
        }
    }  // namespace

    std::array<Landmark, 3> Landmarks(const Terrain& terrain)
    {
        return {{{LandmarkKind::Lighthouse, Shore(terrain, 500.0F, 1.0F, 90.0F)},
                 {LandmarkKind::Watchtower, Summit(terrain, -450.0F, -1.0F)},
                 {LandmarkKind::Stones, Shore(terrain, 850.0F, -1.0F, 130.0F)}}};
    }

    void AddLandmarks(Model& model, const Terrain& terrain, const Kit& kit, std::vector<Obstacle>* solids)
    {
        const auto place = [&model, &kit, solids](const Placement& placed)
        {
            Stamp(model, kit, placed);
            Solidify(solids, kit, placed);
        };

        for (const Landmark& mark : Landmarks(terrain))
        {
            switch (mark.Kind)
            {
            case LandmarkKind::Lighthouse:
                place({.Of = Prop::Lighthouse, .Foot = mark.Foot});
                break;
            case LandmarkKind::Watchtower:
                place({.Of = Prop::Watchtower, .Foot = mark.Foot});
                break;
            case LandmarkKind::Stones:
                Stones(model, terrain, kit, mark.Foot, solids);
                break;
            }
        }
    }

}  // namespace rimerun
