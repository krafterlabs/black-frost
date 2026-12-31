#include "view/kit.h"

#include "flight/terrain.h"
#include "view/village.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <set>

namespace
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::Vec3;
    using rimerun::Prop;
    using rimerun::Terrain;

    rimerun::Kit OneTriangle()
    {
        rimerun::Kit kit;
        kit.Of(Prop::Boat).Corners = {{0.0F, 0.0F, -1.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 2.0F, 0.0F}};
        kit.Of(Prop::Boat).Tints.assign(3, Color{100, 100, 100});
        return kit;
    }

    bool IsHouse(const rimerun::Placement& placed)
    {
        return placed.Of == Prop::HouseRed || placed.Of == Prop::HouseYellow || placed.Of == Prop::HouseWhite;
    }

    bool IsAfloat(const rimerun::Placement& placed)
    {
        return placed.Of == Prop::Boat;
    }

    TEST_CASE("KitStampTurnsScalesMovesAndLightsAModel")
    {
        const rimerun::Kit kit = OneTriangle();
        rimerun::Model model;

        const bool isStamped = rimerun::Stamp(model, kit,
                                              {.Of = Prop::Boat,
                                               .Foot = {10.0F, 5.0F, 20.0F},
                                               .Yaw = std::numbers::pi_v<f32> / 2.0F,
                                               .Scale = 3.0F,
                                               .Light = 1.5F});

        REQUIRE(isStamped);
        CHECK(model.Corners[0].x == doctest::Approx(7.0F));
        CHECK(model.Corners[0].z == doctest::Approx(20.0F));
        CHECK(model.Corners[2].y == doctest::Approx(11.0F));
        CHECK(model.Tints[0].R == 150);
    }

    TEST_CASE("KitStampOfAMissingModelAddsNothing")
    {
        const rimerun::Kit kit = OneTriangle();
        rimerun::Model model;

        const bool isStamped = rimerun::Stamp(model, kit, {.Of = Prop::Dock});

        CHECK_FALSE(isStamped);
        CHECK(model.Corners.empty());
    }

    TEST_CASE("KitEveryPropHasItsOwnName")
    {
        std::set<std::string_view> names;

        for (bfrost::usize at = 0; at < rimerun::PROP_COUNT; ++at)
        {
            names.insert(rimerun::NameOf(static_cast<Prop>(at)));
        }

        CHECK(names.size() == rimerun::PROP_COUNT);
        CHECK_FALSE(names.contains(""));
    }

    TEST_CASE("VillageHousesStandOnDryLandAndBoatsLieOnTheWater")
    {
        const Terrain terrain{1};

        const auto village = rimerun::Village(terrain);

        CHECK(std::ranges::count_if(village, IsHouse) >= 8);
        CHECK(std::ranges::count_if(village, IsAfloat) >= 4);
        CHECK(std::ranges::all_of(village,
                                  [&](const rimerun::Placement& placed)
                                  {
                                      const f32 ground = terrain.Height(placed.Foot.x, placed.Foot.z);
                                      const f32 off = std::abs(placed.Foot.x - Terrain::ChannelCentre(placed.Foot.z));
                                      return (!IsHouse(placed) || (ground > 2.0F && off > 60.0F)) &&
                                             (!IsAfloat(placed) || (ground < 0.0F && off > 20.0F));
                                  }));
    }
}  // namespace
