#include "view/scenery.h"

#include "flight/terrain.h"
#include "view/kit.h"
#include "view/landmarks.h"
#include "view/models.h"
#include "view/plants.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <set>

namespace
{
    using bfrost::f32;
    using bfrost::Vec3;
    using rimerun::Plant;
    using rimerun::Terrain;

    constexpr std::array<Plant, 5> PLANTS{Plant::Spruce, Plant::Pine, Plant::Birch, Plant::Shrub, Plant::Rock};

    std::set<Plant> Grown(rimerun::Site site)
    {
        std::set<Plant> grown;
        for (int step = 0; step < 100; ++step)
        {
            site.Pick = static_cast<f32>(step) / 100.0F;
            grown.insert(rimerun::ChoosePlant(site));
        }

        return grown;
    }

    TEST_CASE("SceneryNothingGrowsInWaterOrOnCliffs")
    {
        const rimerun::Site sea{.Height = -3.0F, .Slope = 0.1F, .Cover = 1.0F};
        const rimerun::Site cliff{.Height = 80.0F, .Slope = 1.4F, .Cover = 1.0F};

        const std::set<Plant> inSea = Grown(sea);
        const std::set<Plant> onCliff = Grown(cliff);

        CHECK(inSea == std::set<Plant>{Plant::None});
        CHECK(onCliff == std::set<Plant>{Plant::None});
    }

    TEST_CASE("SceneryTreesStopAtTheTreeLine")
    {
        const rimerun::Site near{.Height = 200.0F, .Slope = 0.2F, .Cover = 1.0F};
        const rimerun::Site above{.Height = 290.0F, .Slope = 0.2F, .Cover = 1.0F};

        const std::set<Plant> nearLine = Grown(near);
        const std::set<Plant> aboveLine = Grown(above);

        CHECK(nearLine == std::set<Plant>{Plant::None, Plant::Shrub});
        CHECK(aboveLine == std::set<Plant>{Plant::None, Plant::Rock});
    }

    TEST_CASE("SceneryThickCoverGrowsEveryKindAndClearingsStayOpen")
    {
        const rimerun::Site wood{.Height = 60.0F, .Slope = 0.2F, .Cover = 1.0F};
        const rimerun::Site shore{.Height = 12.0F, .Slope = 0.2F, .Cover = 1.0F};
        const rimerun::Site clearing{.Height = 60.0F, .Slope = 0.2F, .Cover = 0.0F};

        std::set<Plant> kinds = Grown(wood);
        kinds.merge(Grown(shore));
        const std::set<Plant> open = Grown(clearing);

        CHECK(std::ranges::all_of(PLANTS, [&kinds](Plant plant) { return kinds.contains(plant); }));
        CHECK_FALSE(open.contains(Plant::Spruce));
        CHECK_FALSE(open.contains(Plant::Pine));
    }

    TEST_CASE("PlantsAreWholeTrianglesStandingOnTheirFoot")
    {
        const Vec3 foot{10.0F, 20.0F, 30.0F};
        bool isEachStanding = true;

        for (const Plant plant : PLANTS)
        {
            rimerun::Model model;
            rimerun::AddPlant(model, plant, foot, 10.0F, 0.5F);
            const auto [low, high] = std::ranges::minmax(model.Corners, {}, &Vec3::y);
            isEachStanding = isEachStanding && model.Corners.size() % 3 == 0 &&
                             model.Tints.size() == model.Corners.size() && low.y >= foot.y - 2.0F &&
                             high.y > foot.y + 1.0F && high.y <= foot.y + 12.0F;
        }

        CHECK(isEachStanding);
    }

    TEST_CASE("PlantsNoneAddsNothing")
    {
        rimerun::Model model;

        rimerun::AddPlant(model, Plant::None, Vec3{0.0F}, 10.0F, 0.5F);

        CHECK(model.Corners.empty());
    }

    TEST_CASE("LandmarksStandOnDryLandOffTheCourse")
    {
        const Terrain terrain{1};

        const auto landmarks = rimerun::Landmarks(terrain);

        CHECK(std::ranges::all_of(landmarks,
                                  [&terrain](const rimerun::Landmark& landmark)
                                  {
                                      const Vec3& foot = landmark.Foot;
                                      return terrain.Height(foot.x, foot.z) > 2.0F &&
                                             std::abs(foot.x - Terrain::ChannelCentre(foot.z)) > 80.0F;
                                  }));
    }

    TEST_CASE("TerrainHasPeaksOnBothSidesOfTheFjord")
    {
        const Terrain terrain{1};
        std::array<f32, 4> highest{};

        for (int column = -63; column <= 63; ++column)
        {
            for (int row = -63; row <= 63; ++row)
            {
                const f32 x = static_cast<f32>(column) * 50.0F;
                const f32 z = static_cast<f32>(row) * 50.0F;
                const auto quarter = static_cast<bfrost::usize>((column < 0 ? 0 : 1) + (row < 0 ? 0 : 2));
                highest.at(quarter) = std::max(highest.at(quarter), terrain.Height(x, z));
            }
        }

        CHECK(std::ranges::all_of(highest, [](f32 height) { return height > 300.0F; }));
        CHECK(std::ranges::all_of(highest, [](f32 height) { return height < 560.0F; }));
    }

    rimerun::Kit StandIns()
    {
        rimerun::Kit kit;
        for (bfrost::usize at = 0; at < rimerun::PROP_COUNT; ++at)
        {
            const bool isPlant = at <= static_cast<bfrost::usize>(rimerun::Prop::RockB);
            const bfrost::usize corners = (isPlant ? 260U : 4'000U) * 3U;
            kit.Props[at].Corners.assign(corners, Vec3{0.0F, 1.0F, 0.0F});
            kit.Props[at].Tints.assign(corners, bfrost::Color{1, 2, 3});
        }

        return kit;
    }

    TEST_CASE("LandModelStaysWithinItsTriangleBudget")
    {
        const Terrain terrain{1};

        const rimerun::Model land = rimerun::LandModel(terrain, StandIns());

        CHECK(land.Corners.size() / 3 > 1'200'000);
        CHECK(land.Corners.size() / 3 < 3'000'000);
    }
}  // namespace
