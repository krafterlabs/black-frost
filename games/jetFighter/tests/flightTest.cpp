#include "flight/flight.h"

#include <doctest/doctest.h>

#include <cmath>

namespace
{
    using rimerun::Controls;
    using rimerun::Flight;
    using rimerun::Pose;
    using rimerun::Terrain;

    constexpr float STEP = 1.0F / 60.0F;

    void Fly(Flight& flight, const Controls& controls, float seconds)
    {
        const Terrain terrain{1};
        const int frames = static_cast<int>(seconds / STEP) + 1;
        for (int frame = 0; frame < frames; ++frame)
        {
            flight.Step(controls, terrain, STEP);
        }
    }

    const Pose HIGH{{0.0F, 600.0F, 0.0F}, 0.0F, 0.0F};

    TEST_CASE("FlightWithoutInputFliesStraightAndLevel")
    {
        Flight flight{HIGH};

        Fly(flight, {}, 1.0F);

        CHECK(flight.Now().Position.z == doctest::Approx(-rimerun::CRUISE_SPEED).epsilon(0.05));
        CHECK(flight.Now().Position.x == doctest::Approx(0.0F));
        CHECK(flight.Now().Position.y == doctest::Approx(600.0F));
    }

    TEST_CASE("FlightTurnRightTurnsRightAndLowersTheRightWing")
    {
        Flight flight{HIGH};

        Fly(flight, {.Turn = 1.0F}, 1.0F);

        CHECK(flight.Now().Heading > 0.3F);
        CHECK(flight.Now().Position.x > 0.0F);
        CHECK((flight.Attitude() * bfrost::Vec3{1.0F, 0.0F, 0.0F}).y < -0.3F);
    }

    TEST_CASE("FlightMouseMovedDownLowersTheNose")
    {
        Flight flight{HIGH};

        Fly(flight, {.Aim = {0.0F, 4.0F}}, 0.5F);

        CHECK(flight.Now().Pitch < -0.1F);
        CHECK(flight.Now().Position.y < 600.0F);
    }

    TEST_CASE("FlightClimbHeldNeverGoesPastThePitchLimit")
    {
        Flight flight{HIGH};

        Fly(flight, {.Climb = 1.0F}, 5.0F);

        CHECK(flight.Now().Pitch <= 1.3F);
    }

    TEST_CASE("FlightBoostGoesFasterAndUsesTheMeter")
    {
        Flight flight{HIGH};

        Fly(flight, {.IsBoosting = true}, 2.0F);

        CHECK(flight.Speed() > rimerun::CRUISE_SPEED + 40.0F);
        CHECK(flight.Boost() < 0.6F);
        CHECK(flight.IsBoosting());
    }

    TEST_CASE("FlightBoostWithAnEmptyMeterStopsBoosting")
    {
        Flight flight{HIGH};

        Fly(flight, {.IsBoosting = true}, 6.0F);

        CHECK_FALSE(flight.IsBoosting());
        CHECK(flight.Speed() < rimerun::CRUISE_SPEED + 20.0F);
    }

    TEST_CASE("FlightFlownLowFillsTheBoostMeterFast")
    {
        Flight flight{{{Terrain::ChannelCentre(1200.0F), 40.0F, 1200.0F}, 0.0F, 0.0F}};
        Fly(flight, {.IsBoosting = true}, 1.0F);
        const float spent = flight.Boost();

        Fly(flight, {}, 1.0F);

        CHECK_FALSE(flight.IsCrashed());
        CHECK(flight.Boost() - spent > 0.2F);
    }

    TEST_CASE("FlightBrakeGoesSlower")
    {
        Flight flight{HIGH};

        Fly(flight, {.IsBraking = true}, 2.0F);

        CHECK(flight.Speed() < rimerun::CRUISE_SPEED - 25.0F);
    }

    TEST_CASE("FlightFlownIntoTheWaterCrashesAndStops")
    {
        Flight flight{{{0.0F, 5.0F, 0.0F}, 0.0F, -0.8F}};
        Fly(flight, {}, 0.2F);
        REQUIRE(flight.IsCrashed());
        const bfrost::Vec3 wreck = flight.Now().Position;

        Fly(flight, {.Turn = 1.0F}, 0.5F);

        CHECK(flight.Now().Position == wreck);
    }

    TEST_CASE("FlightAfterACrashComesBackInTheAir")
    {
        Flight flight{HIGH};
        const Terrain terrain{1};
        while (!flight.IsCrashed())
        {
            flight.Step({.Climb = -1.0F}, terrain, STEP);
        }

        Fly(flight, {}, rimerun::RESPAWN_SECONDS);

        CHECK_FALSE(flight.IsCrashed());
        CHECK(flight.Now().Position.y > rimerun::LOW_HEIGHT);
    }

    TEST_CASE("FlightComesBackOnTheStepThatReachesTheRespawnTime")
    {
        Flight flight{{{0.0F, 5.0F, 0.0F}, 0.0F, -0.8F}};
        const Terrain terrain{1};
        while (!flight.IsCrashed())
        {
            flight.Step({}, terrain, STEP);
        }

        const auto steps = static_cast<int>(std::lround(rimerun::RESPAWN_SECONDS / STEP));

        for (int step = 1; step < steps; ++step)
        {
            flight.Step({}, terrain, STEP);
        }

        CHECK_FALSE(flight.IsCrashed());
    }

    void FlyUntilBack(Flight& flight)
    {
        const Terrain terrain{1};
        while (!flight.IsCrashed())
        {
            flight.Step({}, terrain, STEP);
        }

        while (flight.IsCrashed())
        {
            flight.Step({}, terrain, STEP);
        }
    }

    TEST_CASE("FlightCrashingAgainRightAfterComingBackStartsHigher")
    {
        Flight flight{{{0.0F, 5.0F, 0.0F}, 0.0F, -0.8F}};
        FlyUntilBack(flight);
        const float first = flight.Now().Position.y;

        FlyUntilBack(flight);

        CHECK(flight.Now().Position.y > first);
    }

    TEST_CASE("FlightBoostHeldOnAnEmptyMeterDoesNotFlicker")
    {
        Flight flight{HIGH};
        Fly(flight, {.IsBoosting = true}, 6.0F);
        const Terrain terrain{1};
        bool hasRestarted = false;

        for (int frame = 0; frame < 120; ++frame)
        {
            flight.Step({.IsBoosting = true}, terrain, STEP);
            hasRestarted = hasRestarted || flight.IsBoosting();
        }

        CHECK_FALSE(hasRestarted);
    }

    TEST_CASE("FlightPastTheMapEdgeTurnsBack")
    {
        Flight flight{{{0.0F, 900.0F, -rimerun::MAP_HALF}, 0.0F, 0.0F}};

        Fly(flight, {}, 6.0F);

        CHECK(rimerun::Forward(flight.Attitude()).z > 0.0F);
    }

    TEST_CASE("FlightPastTheEastEdgeTurnsBack")
    {
        Flight flight{{{rimerun::MAP_HALF, 900.0F, 0.0F}, 1.5707963F, 0.0F}};

        Fly(flight, {}, 6.0F);

        CHECK(rimerun::Forward(flight.Attitude()).x < 0.0F);
    }

    TEST_CASE("TerrainValleyIsNarrowBetweenHighWalls")
    {
        const Terrain terrain{1};
        bool isNarrowAndWalled = true;

        for (float z = -2400.0F; z <= 2400.0F; z += 100.0F)
        {
            const float centre = Terrain::ChannelCentre(z);
            for (const float side : {-1.0F, 1.0F})
            {
                const float shore = terrain.Height(centre + side * 90.0F, z);
                const float wall = terrain.Height(centre + side * 450.0F, z);
                isNarrowAndWalled = isNarrowAndWalled && shore > 0.0F && shore < 60.0F && wall > 220.0F;
            }
        }

        CHECK(isNarrowAndWalled);
    }

    TEST_CASE("TerrainOutsideTheMapIsTheSeaBed")
    {
        const Terrain terrain{1};
        constexpr float out = rimerun::MAP_HALF + 500.0F;

        const bfrost::Vec4 heights{terrain.Height(out, 0.0F), terrain.Height(-out, 0.0F), terrain.Height(0.0F, out),
                                   terrain.Height(0.0F, -out)};

        CHECK(heights == bfrost::Vec4{-25.0F});
    }

    TEST_CASE("TerrainSameSeedGivesTheSameLandAndAnotherDoesNot")
    {
        const Terrain first{7};
        const Terrain again{7};
        const Terrain other{8};

        const float height = first.Height(900.0F, -400.0F);

        CHECK(again.Height(900.0F, -400.0F) == height);
        CHECK(other.Height(900.0F, -400.0F) != height);
    }

    TEST_CASE("TerrainChannelIsWaterAllTheWayAlong")
    {
        const Terrain terrain{1};
        bool isWater = true;

        for (int step = -32; step <= 32; ++step)
        {
            const float z = static_cast<float>(step) * 100.0F;
            isWater = isWater && terrain.Height(Terrain::ChannelCentre(z), z) < rimerun::SEA_LEVEL;
        }

        CHECK(isWater);
    }

    TEST_CASE("FlightThrottleUpCruisesFasterAndStaysThere")
    {
        Flight flight{HIGH};
        Fly(flight, {.Throttle = 1.0F}, 2.0F);

        Fly(flight, {}, 3.0F);

        CHECK(flight.Speed() == doctest::Approx(rimerun::FAST_SPEED).epsilon(0.02));
    }

    TEST_CASE("FlightThrottleDownCruisesSlower")
    {
        Flight flight{HIGH};

        Fly(flight, {.Throttle = -1.0F}, 4.0F);

        CHECK(flight.Speed() == doctest::Approx(rimerun::SLOW_SPEED).epsilon(0.02));
    }

    TEST_CASE("FlightClimbingLosesSpeed")
    {
        Flight flight{HIGH};

        Fly(flight, {.Climb = 1.0F}, 2.0F);

        CHECK(flight.Speed() < rimerun::CRUISE_SPEED - 20.0F);
    }

    TEST_CASE("FlightAirbrakeTurnsTighter")
    {
        Flight open{HIGH};
        Flight braked{HIGH};
        Fly(open, {.Turn = 1.0F}, 1.0F);

        Fly(braked, {.Turn = 1.0F, .IsBraking = true}, 1.0F);

        CHECK(braked.Now().Heading > open.Now().Heading + 0.2F);
    }

    TEST_CASE("FlightBarrelRollSlidesSidewaysAndEndsLevel")
    {
        Flight flight{HIGH};
        flight.Step({.IsRolling = true}, Terrain{1}, STEP);

        Fly(flight, {}, 1.5F);

        CHECK(flight.Doing() == rimerun::Manoeuvre::None);
        CHECK(flight.Now().Position.x > 15.0F);
        CHECK((flight.Attitude() * bfrost::Vec3{0.0F, 1.0F, 0.0F}).y > 0.99F);
    }

    TEST_CASE("FlightLoopGoesOverTheTopAndLeavesTheSameHeading")
    {
        Flight flight{HIGH};
        flight.Step({.IsLooping = true}, Terrain{1}, STEP);

        Fly(flight, {}, 2.2F);
        const float top = flight.Now().Position.y;
        Fly(flight, {}, 3.0F);

        CHECK(top > 700.0F);
        CHECK(flight.Doing() == rimerun::Manoeuvre::None);
        CHECK(flight.Now().Heading == doctest::Approx(0.0F).epsilon(0.01));
        CHECK(flight.Now().Pitch == doctest::Approx(0.0F).epsilon(0.01));
    }

    TEST_CASE("FlightReversalEndsHigherFlyingTheOtherWay")
    {
        Flight flight{HIGH};
        flight.Step({.IsReversing = true}, Terrain{1}, STEP);

        Fly(flight, {}, 4.0F);

        CHECK(std::abs(flight.Now().Heading) > 3.1F);
        CHECK(flight.Now().Position.y > 700.0F);
        CHECK((flight.Attitude() * bfrost::Vec3{0.0F, 1.0F, 0.0F}).y > 0.95F);
    }

    TEST_CASE("FlightIntoAnObstacleCrashes")
    {
        Flight flight{HIGH};
        rimerun::Obstacles obstacles;
        obstacles.Add({{0.0F, 560.0F, -50.0F}, 5.0F, 60.0F});
        const Terrain terrain{1};

        for (int frame = 0; frame < 60; ++frame)
        {
            flight.Step({}, terrain, STEP, &obstacles);
        }

        CHECK(flight.IsCrashed());
        CHECK(flight.Now().Position.z > -55.0F);
    }

    TEST_CASE("ObstaclesAreMissedAboveAndBeside")
    {
        rimerun::Obstacles obstacles;
        obstacles.Add({{100.0F, 0.0F, 100.0F}, 5.0F, 20.0F});

        const bool isAbove = obstacles.Hits({100.0F, 30.0F, 100.0F}, 3.0F);

        CHECK_FALSE(isAbove);
        CHECK_FALSE(obstacles.Hits({120.0F, 10.0F, 100.0F}, 3.0F));
        CHECK(obstacles.Hits({106.0F, 10.0F, 100.0F}, 3.0F));
        CHECK(obstacles.Count() == 1);
    }
}  // namespace
