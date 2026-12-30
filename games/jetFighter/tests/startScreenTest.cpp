#include "session.h"

namespace
{
    using namespace rimerun::testing;

    TEST_CASE("GameStartsOnTheStartScreen")
    {
        Session session{true, false};

        session.Play(1);

        CHECK(session.Shows("RIME RUN"));
        CHECK(session.Shows("> New game"));
        CHECK(session.Shows("Free flight"));
        CHECK_FALSE(session.Shows("km/h"));
        CHECK(session.Size(BODY) == 0.0F);
        CHECK(session.Audio().Looped.at(1).Volume == 0.0F);
    }

    TEST_CASE("GameStartScreenCameraDriftsDownTheValley")
    {
        Session session{true, false};
        const bfrost::Vec3 start = session.CameraPosition();

        session.Play(60);

        CHECK(session.CameraPosition().z < start.z - 5.0F);
    }

    TEST_CASE("GameStartScreenIgnoresRestartAndPause")
    {
        Session session{true, false};

        session.Tap(Button::R);
        session.Tap(Button::P);

        CHECK(session.Shows("RIME RUN"));
        CHECK_FALSE(session.Shows("PAUSED"));
    }

    TEST_CASE("GameDownThenUpSelectsNewGameAgain")
    {
        Session session{true, false};

        session.Tap(Button::Down);
        const bool wasOnFreeFlight = session.Shows("> Free flight");
        session.Tap(Button::Up);

        CHECK(wasOnFreeFlight);
        CHECK(session.Shows("> New game"));
    }

    TEST_CASE("GameEnterWhilePausedReturnsToTheStartScreen")
    {
        Session session;
        session.Tap(Button::P);

        session.Tap(Button::Enter);

        CHECK(session.Shows("RIME RUN"));
        CHECK(session.Size(BODY) == 0.0F);
    }

    TEST_CASE("GameBrakeWhilePausedKeepsTheRun")
    {
        Session session;
        session.Tap(Button::P);

        session.Tap(Button::Space);

        CHECK(session.Shows("PAUSED"));
        CHECK_FALSE(session.Shows("RIME RUN"));
    }
}  // namespace
