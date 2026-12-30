#include "race/race.h"

#include <doctest/doctest.h>

#include <algorithm>

namespace
{
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;
    using rimerun::Gate;
    using rimerun::Race;
    using rimerun::Terrain;

    constexpr rimerun::Ticks SECOND = std::chrono::seconds(1);

    void FlyThrough(Race& race, usize gate, Vec3 off = Vec3{0.0F})
    {
        const Gate& at = race.Gates().at(gate);
        const Vec3 step = at.Forward() * 5.0F;
        race.Step(at.Centre + off - step, at.Centre + off + step, SECOND);
    }

    void FlyAll(Race& race)
    {
        for (usize gate = 0; gate < rimerun::GATE_COUNT; ++gate)
        {
            FlyThrough(race, gate);
        }
    }

    TEST_CASE("RaceNextGateFlownThroughCounts")
    {
        Race race;

        FlyThrough(race, 0);

        CHECK(race.Passed() == 1);
    }

    TEST_CASE("RaceGateOutOfOrderDoesNotCount")
    {
        Race race;

        FlyThrough(race, 1);

        CHECK(race.Passed() == 0);
    }

    TEST_CASE("RaceFlyingPastTheRingDoesNotCount")
    {
        Race race;

        FlyThrough(race, 0, {0.0F, rimerun::GATE_RADIUS + 1.0F, 0.0F});

        CHECK(race.Passed() == 0);
    }

    TEST_CASE("RaceFlyingBackwardsThroughDoesNotCount")
    {
        Race race;
        const Gate gate = race.Gates().at(0);

        race.Step(gate.Centre + gate.Forward() * 5.0F, gate.Centre - gate.Forward() * 5.0F, SECOND);

        CHECK(race.Passed() == 0);
    }

    TEST_CASE("RaceStandingStillOnTheGateDoesNotCount")
    {
        Race race;
        const Vec3 centre = race.Gates().at(0).Centre;

        race.Step(centre, centre, SECOND);

        CHECK(race.Passed() == 0);
    }

    TEST_CASE("RaceLastGateFinishesAndStopsTheClock")
    {
        Race race;
        FlyAll(race);

        race.Step({}, {}, SECOND);

        CHECK(race.IsFinished());
        CHECK(race.Seconds() == doctest::Approx(10.0F));
        CHECK(race.Best().value_or(0.0F) == doctest::Approx(10.0F));
    }

    TEST_CASE("RaceRestartClearsTheRunAndKeepsTheBest")
    {
        Race race;
        FlyAll(race);

        race.Restart();

        CHECK(race.Passed() == 0);
        CHECK(race.Seconds() == 0.0F);
        CHECK_FALSE(race.IsFinished());
        CHECK(race.Best().value_or(0.0F) == doctest::Approx(10.0F));
    }

    TEST_CASE("RaceSlowerRunKeepsTheBest")
    {
        Race race;
        FlyAll(race);
        race.Restart();
        race.Step({}, {}, SECOND);

        FlyAll(race);

        CHECK(race.Seconds() == doctest::Approx(11.0F));
        CHECK(race.Best().value_or(0.0F) == doctest::Approx(10.0F));
    }

    TEST_CASE("RaceEveryGateClearsTheWaterAndTheLand")
    {
        const Terrain terrain{1};
        const Race race;

        const bool isClear =
            std::ranges::all_of(race.Gates(),
                                [&terrain](const Gate& gate)
                                {
                                    return gate.Centre.y - rimerun::GATE_RADIUS > rimerun::SEA_LEVEL + 2.0F &&
                                           terrain.Height(gate.Centre.x, gate.Centre.z) < rimerun::SEA_LEVEL;
                                });

        CHECK(isClear);
    }
}  // namespace
