#include "session.h"

namespace
{
    using namespace rimerun::testing;

    TEST_CASE("GameEnterOnNewGameStartsTheGateRun")
    {
        Session session{true, false};

        session.Tap(Button::Enter);

        CHECK(session.Shows("GATES 0/10"));
        CHECK(session.Shows("00:00"));
        CHECK(session.Size(BODY) == 1.0F);
        CHECK(session.Size(NEXT_GATE) == 1.0F);
        CHECK(session.Size(OTHER_GATE) == 1.0F);
    }

    TEST_CASE("GameFreeFlightHasNoGates")
    {
        Session session;

        session.Play(1);

        CHECK_FALSE(session.Shows("GATES"));
        CHECK(session.Size(NEXT_GATE) == 0.0F);
        CHECK(session.Size(OTHER_GATE) == 0.0F);
    }

    TEST_CASE("GameRunStartsAimedAtTheFirstGate")
    {
        Session session{true, false};
        session.Tap(Button::Enter);

        session.PlayUntilShown("GATES 1/10", 600);

        CHECK(session.Shows("GATES 1/10"));
    }

    TEST_CASE("GameFlyingEveryGateShowsTheTimeAndTheBest")
    {
        Session session{true, false};
        session.Tap(Button::Enter);

        session.FlyTheCourse(6000);
        const bfrost::Vec3 held = session.JetPosition();
        session.Play(60);

        CHECK(session.Shows("FINISH"));
        CHECK(session.Shows("TIME 00:"));
        CHECK(session.Shows("BEST 00:"));
        CHECK(session.JetPosition() == held);
        CHECK(session.Audio().Looped.at(1).Volume == 0.0F);
    }

    TEST_CASE("GameRestartAfterTheFinishRunsTheCourseAgain")
    {
        Session session{true, false};
        session.Tap(Button::Enter);
        session.FlyTheCourse(6000);
        REQUIRE(session.Shows("FINISH"));

        session.Tap(Button::R);

        CHECK(session.Shows("GATES 0/10"));
        CHECK(session.Shows("00:00"));
        CHECK_FALSE(session.Shows("FINISH"));
    }

    TEST_CASE("GameEnterAfterTheFinishReturnsToTheStartScreen")
    {
        Session session{true, false};
        session.Tap(Button::Enter);
        session.FlyTheCourse(6000);
        REQUIRE(session.Shows("FINISH"));

        session.Tap(Button::Enter);

        CHECK(session.Shows("RIME RUN"));
    }
}  // namespace
