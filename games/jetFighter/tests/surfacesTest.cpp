#include "view/surfaces.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string_view>

namespace
{
    using bfrost::f32;
    using bfrost::Quat;
    using bfrost::Vec3;

    constexpr f32 RIGHT_ANGLE = 1.5707963F;

    const rimerun::Surface& Named(std::string_view name)
    {
        return *std::ranges::find(rimerun::JetSurfaces(), name, &rimerun::Surface::Model);
    }

    f32 Moved(std::string_view name, const Vec3& rates)
    {
        return rimerun::Deflection(Named(name), rates);
    }

    TEST_CASE("SurfacesBodyRatesFollowTheTurnOfTheAircraft")
    {
        const Quat before{1.0F, 0.0F, 0.0F, 0.0F};
        const Quat now = glm::angleAxis(0.1F, Vec3{1.0F, 0.0F, 0.0F});

        const Vec3 rates = rimerun::BodyRates(before, now, 0.5F);
        const Vec3 still = rimerun::BodyRates(before, now, 0.0F);

        CHECK(rates.x == doctest::Approx(0.2F).epsilon(0.01));
        CHECK(rates.y == doctest::Approx(0.0F));
        CHECK(still.x == 0.0F);
    }

    TEST_CASE("SurfacesPitchUpRaisesTheElevonsAndTheCanardNoses")
    {
        const Vec3 pitchUp{0.8F, 0.0F, 0.0F};

        CHECK(Moved("jet-elevon-inner-left", pitchUp) < 0.0F);
        CHECK(Moved("jet-elevon-inner-right", pitchUp) < 0.0F);
        CHECK(Moved("jet-canard-right", pitchUp) > 0.0F);
        CHECK(Moved("jet-rudder", pitchUp) == 0.0F);
    }

    TEST_CASE("SurfacesRollMovesTheTwoSidesOppositeWays")
    {
        const Vec3 rollRight{0.0F, 0.0F, -1.0F};

        CHECK(Moved("jet-elevon-outer-right", rollRight) < 0.0F);
        CHECK(Moved("jet-elevon-outer-left", rollRight) > 0.0F);
    }

    TEST_CASE("SurfacesYawMovesTheRudderAndStopsAtItsLimit")
    {
        const Vec3 turnRight{0.0F, -50.0F, 0.0F};

        const f32 angle = Moved("jet-rudder", turnRight);

        CHECK(angle == doctest::Approx(Named("jet-rudder").High));
    }

    TEST_CASE("SurfacesTheHingeStaysPutWhileTheSurfaceTurns")
    {
        const rimerun::Surface surface{.Model = "flap", .Hinge = {2.0F, 0.0F, 4.0F}};
        const bfrost::Transform jet{.Position = {10.0F, 20.0F, 30.0F}};

        const bfrost::Transform pose = rimerun::HingedPose(jet, surface, RIGHT_ANGLE);

        const Vec3 hinge = pose.Position + pose.Rotation * surface.Hinge;
        CHECK(glm::length(hinge - Vec3{12.0F, 20.0F, 34.0F}) < 0.001F);
    }
}  // namespace
