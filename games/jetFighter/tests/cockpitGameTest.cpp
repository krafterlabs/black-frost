#include "session.h"
#include "view/chaseCamera.h"

namespace
{
    using namespace rimerun::testing;

    u32 CockpitMesh(const Session& session)
    {
        return session.MeshCount() - 1U;
    }

    u32 GhostMesh(const Session& session)
    {
        return session.MeshCount();
    }

    TEST_CASE("CockpitIsDrawnOnlyFromTheCockpit")
    {
        Session session;
        const f32 outside = session.Size(CockpitMesh(session));

        session.Tap(Button::C);

        CHECK(outside == 0.0F);
        CHECK(session.Size(CockpitMesh(session)) == 1.0F);
    }

    TEST_CASE("CockpitIsGoneOnTheStartScreen")
    {
        Session session;
        session.Tap(Button::C);
        session.Tap(Button::P);

        session.Tap(Button::Enter);

        CHECK(session.Shows("RIME RUN"));
        CHECK(session.Size(CockpitMesh(session)) == 0.0F);
    }

    TEST_CASE("CockpitViewKeyDuringTheCountdownShowsTheCockpitAtOnce")
    {
        Session session{true, false};
        session.Tap(Button::Enter);

        session.Tap(Button::C);

        CHECK(session.Size(CockpitMesh(session)) == 1.0F);
    }

    TEST_CASE("CockpitViewFliesTheWholeCourse")
    {
        Session session{true, false};
        session.Tap(Button::Enter);
        session.Tap(Button::C);

        session.FlyTheCourse(6000);

        CHECK(session.Shows("FINISH"));
    }

    TEST_CASE("GhostIsNotFlownOnTheFirstRun")
    {
        Session session{true, false};
        session.Tap(Button::Enter);

        session.Play(PAST_THE_COUNTDOWN + 60);

        CHECK(session.Size(GhostMesh(session)) == 0.0F);
    }

    TEST_CASE("GhostFliesTheBestRunOnTheNextOne")
    {
        Session session{true, false};
        session.Tap(Button::Enter);
        session.FlyTheCourse(6000);
        REQUIRE(session.Shows("FINISH"));
        session.Tap(Button::R);
        session.Window().Down.insert(Button::Space);

        session.Play(PAST_THE_COUNTDOWN + 60);

        CHECK(session.Size(GhostMesh(session)) == 1.0F);
    }

    TEST_CASE("CockpitEyeIsInsideTheCanopy")
    {
        const rimerun::Flight jet{{{0.0F, 600.0F, 0.0F}, 0.0F, 0.0F}};

        const bfrost::Vec3 eye = rimerun::CockpitEye(jet) - jet.Now().Position;

        CHECK(eye.y > 0.22F);
        CHECK(eye.y < 1.06F);
        CHECK(eye.z > -5.4F);
        CHECK(eye.z < -1.35F);
    }
}  // namespace
