#include "session.h"

#include <testing/fakeRenderer.h>
#include <view/hud.h>

namespace
{
    using namespace rimerun::testing;

    TEST_CASE("GameStartsOnTheStartScreen")
    {
        Session session{true, false};

        session.Play(1);

        CHECK(session.Shows("RIME RUN"));
        CHECK(session.Shows("GATE RACE"));
        CHECK(session.Shows("10 GATES AGAINST THE CLOCK"));
        CHECK(session.Shows("FREE FLIGHT"));
        CHECK(session.Shows("ENTER  START"));
        CHECK_FALSE(session.Shows("STEER"));
        CHECK_FALSE(session.Shows("KM/H"));
        CHECK(session.Size(BODY) == 0.0F);
        CHECK(session.Audio().Looped.at(1).Volume == 0.0F);
    }

    TEST_CASE("GameStartScreenBarsReachTheRightEdgeOfAWideView")
    {
        FakeScreen screen;
        screen.Size = {2900.0F, 1000.0F};
        FakeRenderer renderer{screen};
        bfrost::application::Hud hud{renderer};
        const rimerun::Show show;

        rimerun::DrawStartScreen(hud, 0, std::nullopt, show);

        CHECK(std::ranges::count_if(screen.Rects, [](const Placed& rect)
                                    { return rect.At.x <= 0.0F && rect.Size.x >= 2900.0F; }) >= 3);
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

    TEST_CASE("GameDownThenUpSelectsTheGateRaceAgain")
    {
        Session session{true, false};

        session.Tap(Button::Down);
        const bool wasOnSortie = session.Shows("THREE WAVES OF ENEMY JETS");
        session.Tap(Button::Up);

        CHECK(wasOnSortie);
        CHECK(session.Shows("10 GATES AGAINST THE CLOCK"));
    }

    void OpenControls(Session& session)
    {
        session.Tap(Button::Down);
        session.Tap(Button::Down);
        session.Tap(Button::Down);
        session.Tap(Button::Enter);
    }

    TEST_CASE("GameControlsEntryListsTheKeys")
    {
        Session session{true, false};

        OpenControls(session);

        CHECK(session.Shows("CONTROLS"));
        CHECK(session.Shows("STEER"));
        CHECK(session.Shows("MISSILE"));
    }

    TEST_CASE("GameEnterOrEscapeLeavesTheControls")
    {
        Session session{true, false};
        OpenControls(session);
        session.Tap(Button::Enter);
        const bool isBackAfterEnter = !session.Shows("STEER");
        session.Tap(Button::Enter);

        session.Tap(Button::Escape);

        CHECK(isBackAfterEnter);
        CHECK_FALSE(session.Shows("STEER"));
        CHECK(session.Shows("RIME RUN"));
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
