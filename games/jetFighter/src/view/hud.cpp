#include "hud.h"

#include "view/flightHud.h"
#include "view/sortieHud.h"
#include "view/style.h"

#include <cmath>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::Vec2;
    using bfrost::application::Anchor;
    using bfrost::application::Hud;

    namespace
    {
        void Time(Hud& hud, Vec2 at, f32 size, bfrost::Color tint, f32 seconds, std::string_view label)
        {
            const ClockTime time = SplitTime(seconds);
            Print(hud, Anchor::TopRight, at, size, tint, "{}{:02}:{:04.1f}", label, time.Minutes, time.Seconds);
        }

        void DrawMission(Hud& hud, const HudState& state)
        {
            hud.Rect(Anchor::TopLeft, Px(36.0F, 30.0F), Px(352.0F, 96.0F), PANEL);
            Print(hud, Anchor::TopLeft, Px(48.0F, 40.0F), SMALL, DIM, "MISSION");
            if (state.Fight != nullptr)
            {
                Print(hud, Anchor::TopLeft, Px(48.0F, 66.0F), SMALL, ICE, "CLEAR THE VALLEY");
                Print(hud, Anchor::TopLeft, Px(48.0F, 98.0F), SMALL, AMBER, "WAVE {}/{}   BANDITS {}",
                      state.Fight->Wave, WAVE_COUNT, EnemiesLeft(*state.Fight));
            }
            else if (state.Run != nullptr)
            {
                Print(hud, Anchor::TopLeft, Px(48.0F, 66.0F), SMALL, ICE, "GATE RACE");
                Print(hud, Anchor::TopLeft, Px(48.0F, 98.0F), SMALL, AMBER, "GATES {}/{}", state.Run->Passed(),
                      GATE_COUNT);
            }
            else
            {
                Print(hud, Anchor::TopLeft, Px(48.0F, 66.0F), SMALL, ICE, "FREE FLIGHT");
                Print(hud, Anchor::TopLeft, Px(48.0F, 98.0F), SMALL, AMBER, "THE VALLEY IS YOURS");
            }
        }

        void DrawScore(Hud& hud, const HudState& state)
        {
            hud.Rect(Anchor::TopRight, Px(-236.0F, 30.0F), Px(200.0F, 96.0F), PANEL);
            if (state.Fight == nullptr)
            {
                Print(hud, Anchor::TopRight, Px(-108.0F, 40.0F), SMALL, DIM, "TIME");
                Time(hud, Px(-220.0F, 62.0F), MID, ICE, state.Seconds, "");
                if (state.Run != nullptr && state.Run->Best().has_value())
                {
                    Time(hud, Px(-220.0F, 104.0F), SMALL, DIM, *state.Run->Best(), "BEST ");
                }

                return;
            }

            const u32 score = static_cast<u32>(state.Fx.Score);
            const bool isCounting = score < state.Fight->Score;
            Print(hud, Anchor::TopRight, Px(-118.0F, 40.0F), SMALL, DIM, "SCORE");
            Print(hud, Anchor::TopRight, Px(-220.0F, 62.0F), MID, isCounting ? AMBER : ICE, "{:03} {:03}",
                  score / 1000U, score % 1000U);
            Time(hud, Px(-140.0F, 104.0F), SMALL, DIM, state.Seconds, "");
        }

        void DrawCountdown(Hud& hud, const Show& show)
        {
            if (show.Countdown > 0.0F)
            {
                const f32 part = show.Countdown - std::floor(show.Countdown);
                Print(hud, Anchor::Centre, Px(-54.0F, -250.0F), SMALL, ICE, "GET READY");
                Print(hud, Anchor::Centre, Px(-24.0F, -220.0F), BIG, Faded(AMBER, 0.4F + part), "{:.0f}",
                      std::ceil(show.Countdown));
            }
            else if (show.Go > 0.0F)
            {
                Print(hud, Anchor::Centre, Px(-56.0F, -220.0F), BIG, Faded(AMBER, show.Go * 2.0F), "GO");
            }
        }

        void DrawVeils(Hud& hud, const Show& show)
        {
            if (show.Flash > 0.0F)
            {
                Veil(hud, Faded({255, 40, 30, 90}, show.Flash / Show::FLASH_SECONDS));
            }

            Veil(hud, Faded({0, 0, 0}, 1.0F - show.Age * 3.0F));
        }

        void DrawNotices(Hud& hud, const Flight& jet, const Show& show)
        {
            if (show.Pop > 0.0F)
            {
                Print(hud, Anchor::Bottom, Px(-72.0F, -84.0F), SMALL, Faded(AMBER, show.Pop * 2.0F), "GATE CLEARED");
            }

            if (jet.IsCrashed())
            {
                Print(hud, Anchor::Centre, Px(-90.0F, -160.0F), MID, DANGER, "CRASHED");
            }

            if (show.IsMuted)
            {
                Print(hud, Anchor::Bottom, Px(-36.0F, -44.0F), SMALL, DIM, "MUTED");
            }
        }
    }  // namespace

    void DrawHud(Hud& hud, const Flight& jet, const HudState& state)
    {
        const Show& show = state.Fx;
        if (state.Fight != nullptr && state.Fight->Result != Outcome::Flying)
        {
            DrawSortieResult(hud, *state.Fight, state.Seconds, show);
            return;
        }

        if (state.Run != nullptr && state.Run->IsFinished())
        {
            DrawFinish(hud, *state.Run, show);
            return;
        }

        DrawVeils(hud, show);
        if (state.IsPaused)
        {
            DrawPause(hud, state);
            return;
        }

        DrawHeading(hud, jet);
        DrawScales(hud, jet);
        DrawSight(hud);
        DrawMission(hud, state);
        DrawScore(hud, state);
        DrawRadar(hud, jet, state.Run, state.Fight);
        if (state.Fight != nullptr)
        {
            DrawSortie(hud, jet, *state.Fight, show, state.View);
        }

        if (state.IsGroundClose && !jet.IsCrashed() && std::fmod(show.Age, 0.4F) < 0.28F)
        {
            Print(hud, Anchor::Centre, Px(-62.0F, 110.0F), MID, DANGER, "PULL UP");
        }

        DrawCountdown(hud, show);
        DrawNotices(hud, jet, show);
    }

}  // namespace rimerun
