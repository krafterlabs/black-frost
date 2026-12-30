#include "race/ghost.h"

#include <doctest/doctest.h>

namespace
{
    using bfrost::f32;
    using rimerun::Ghost;
    using rimerun::GhostPose;

    GhostPose Along(f32 x)
    {
        return {.Position = {x, 0.0F, 0.0F}};
    }

    void Fly(Ghost& ghost, f32 pace, bool isBest)
    {
        ghost.Record(0.0F, Along(0.0F));
        ghost.Record(1.0F, Along(pace));
        ghost.Finish(2.0F, Along(pace * 2.0F), isBest);
    }

    TEST_CASE("GhostWithoutAFinishedRunIsNowhere")
    {
        Ghost ghost;

        ghost.Record(0.0F, Along(0.0F));

        CHECK_FALSE(ghost.At(0.0F).has_value());
    }

    TEST_CASE("GhostFliesTheBestRunBetweenItsSamples")
    {
        Ghost ghost;
        Fly(ghost, 10.0F, true);

        const auto pose = ghost.At(1.5F);

        REQUIRE(pose.has_value());
        CHECK(pose->Position.x == doctest::Approx(15.0F));
    }

    TEST_CASE("GhostIsGoneOnceItsRunIsOver")
    {
        Ghost ghost;
        Fly(ghost, 10.0F, true);

        const auto pose = ghost.At(2.5F);

        CHECK_FALSE(pose.has_value());
    }

    TEST_CASE("GhostKeepsTheBestRunOverASlowerOne")
    {
        Ghost ghost;
        Fly(ghost, 10.0F, true);

        Fly(ghost, 3.0F, false);

        CHECK(ghost.At(1.0F)->Position.x == doctest::Approx(10.0F));
    }

    TEST_CASE("GhostForgetsARunThatWasRestarted")
    {
        Ghost ghost;
        ghost.Record(0.0F, Along(0.0F));
        ghost.Record(5.0F, Along(500.0F));

        Fly(ghost, 10.0F, true);

        CHECK(ghost.At(1.0F)->Position.x == doctest::Approx(10.0F));
    }

    TEST_CASE("GhostIgnoresASecondFinishOfTheSameRun")
    {
        Ghost ghost;
        Fly(ghost, 10.0F, true);

        ghost.Finish(2.0F, Along(99.0F), true);

        CHECK(ghost.At(1.0F)->Position.x == doctest::Approx(10.0F));
    }
}  // namespace
