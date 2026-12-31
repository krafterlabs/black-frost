#include "view/effects.h"
#include "view/instruments.h"

#include <doctest/doctest.h>

namespace
{
    using bfrost::Vec3;
    using rimerun::Particles;
    using rimerun::Spark;
    using rimerun::Terrain;

    constexpr float STEP = 1.0F / 60.0F;

    void Run(Particles& cloud, float seconds)
    {
        const Terrain terrain{1};
        for (int frame = 0; frame < static_cast<int>(seconds / STEP); ++frame)
        {
            cloud.Step(terrain, STEP);
        }
    }

    TEST_CASE("BurstThrowsFireSmokeAndDebrisThatDie")
    {
        Particles cloud;
        cloud.Burst({0.0F, 900.0F, 0.0F}, 1.0F);
        const bool hasAll = cloud.CountOf(Spark::Fire) > 0 && cloud.CountOf(Spark::Smoke) > 0 &&
                            cloud.CountOf(Spark::Debris) > 0;

        Run(cloud, 4.0F);

        CHECK(hasAll);
        CHECK(cloud.CountOf(Spark::Smoke) == 0);
        CHECK(cloud.CountOf(Spark::Debris) == 0);
    }

    TEST_CASE("FullPoolKeepsTheNewestBurst")
    {
        Particles cloud;
        for (int burst = 0; burst < 20; ++burst)
        {
            cloud.Burst({0.0F, 900.0F, 0.0F}, 1.0F);
        }

        cloud.Splash({0.0F, 0.0F, 0.0F}, 1.0F);

        CHECK(cloud.CountOf(Spark::Spray) == 24);
    }

    TEST_CASE("WreckFallsSmokingAndBurstsOnTheGround")
    {
        Particles cloud;
        cloud.Emit({.Position = {0.0F, 1000.0F, 0.0F}, .Life = 20.0F, .Size = 1.0F, .Kind = Spark::Wreck});
        Run(cloud, 0.5F);
        const bool isSmoking = cloud.CountOf(Spark::Smoke) > 0;

        for (int frame = 0; frame < 1200 && cloud.CountOf(Spark::Wreck) > 0; ++frame)
        {
            Run(cloud, STEP * 1.5F);
        }

        CHECK(isSmoking);
        CHECK(cloud.CountOf(Spark::Wreck) == 0);
    }

    TEST_CASE("PointAheadOfTheCameraIsAtTheCentre")
    {
        const bfrost::renderer::Camera camera{
            .Position = {0.0F, 0.0F, 0.0F}, .Target = {0.0F, 0.0F, -10.0F}, .Up = {0.0F, 1.0F, 0.0F}};

        const auto ahead = rimerun::RowsFromCentre(camera, {0.0F, 0.0F, -100.0F});
        const auto above = rimerun::RowsFromCentre(camera, {10.0F, 10.0F, -100.0F});

        REQUIRE(ahead.has_value());
        CHECK(glm::length(*ahead) < 0.001F);
        REQUIRE(above.has_value());
        CHECK(above->x > 0.0F);
        CHECK(above->y < 0.0F);
        CHECK_FALSE(rimerun::RowsFromCentre(camera, {0.0F, 0.0F, 100.0F}).has_value());
    }
}  // namespace
