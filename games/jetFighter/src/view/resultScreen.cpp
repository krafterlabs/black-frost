#include "view/hud.h"
#include "view/instruments.h"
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
        constexpr f32 COUNT_SECONDS = 1.4F;
        constexpr f32 LABEL = -440.0F;
        constexpr f32 VALUE = -110.0F;

        void Banner(Hud& hud, f32 shown, bfrost::Color line, bfrost::Color tint, std::string_view title)
        {
            Veil(hud, Faded(NIGHT, 0.68F * shown));
            hud.Rect(Anchor::Top, {-WIDE * 0.5F, 4.8F}, {WIDE, 4.8F}, Faded(NIGHT, 0.85F * shown));
            hud.Rect(Anchor::Top, {-WIDE * 0.5F, 4.8F}, {WIDE, 0.1F}, line);
            hud.Rect(Anchor::Top, {-WIDE * 0.5F, 9.5F}, {WIDE, 0.1F}, line);
            Print(hud, Anchor::Top, Px(LABEL, 124.0F), MID, tint, "{}", title);
        }

        void Footer(Hud& hud, std::string_view actions)
        {
            hud.Rect(Anchor::BottomLeft, Px(0.0F, -56.0F), {WIDE, 2.8F}, NIGHT);
            Print(hud, Anchor::Bottom, Px(LABEL, -38.0F), SMALL, ICE, "{}", actions);
        }

        template <typename... Values>
        void Row(Hud& hud, u32 at, std::string_view label, std::format_string<Values...> format, Values&&... values)
        {
            const f32 y = 252.0F + static_cast<f32>(at) * 56.0F;
            Print(hud, Anchor::Top, Px(LABEL, y), SMALL, DIM, "{}", label);
            Print(hud, Anchor::Top, Px(VALUE, y), SMALL, ICE, format, std::forward<Values>(values)...);
            hud.Rect(Anchor::Top, Px(LABEL, y + 36.0F), Px(440.0F, 1.0F), FAINT);
        }

        void TimeRow(Hud& hud, u32 at, std::string_view label, f32 seconds)
        {
            const ClockTime time = SplitTime(seconds);
            Row(hud, at, label, "{:02}:{:05.2f}", time.Minutes, time.Seconds);
        }
    }  // namespace

    void DrawFinish(Hud& hud, const Race& race, const Show& show)
    {
        const f32 time = race.Seconds();
        Banner(hud, EaseOut(show.ResultAge * 3.0F), AMBER, ICE, "FINISH");
        TimeRow(hud, 0, "TIME", time * EaseOut(show.ResultAge / COUNT_SECONDS));
        TimeRow(hud, 1, "BEST", race.Best().value_or(time));
        Row(hud, 2, "GATES", "{} / {}", race.Passed(), GATE_COUNT);
        if (show.IsNewBest && show.ResultAge > COUNT_SECONDS)
        {
            Frame(hud, Anchor::Top, Px(160.0F, 252.0F), Px(280.0F, 92.0F), AMBER);
            Print(hud, Anchor::Top, Px(220.0F, 288.0F), SMALL, AMBER, "NEW BEST");
        }

        Footer(hud, "R  FLY AGAIN          ENTER  MENU");
    }

    void DrawSortieResult(Hud& hud, const Sortie& sortie, f32 seconds, const Show& show)
    {
        const bool isWon = sortie.Result == Outcome::Won;
        const f32 counted = static_cast<f32>(sortie.Score) * EaseOut(show.ResultAge / COUNT_SECONDS);
        Banner(hud, EaseOut(show.ResultAge * 3.0F), isWon ? AMBER : DANGER, isWon ? ICE : DANGER,
               isWon ? "MISSION ACCOMPLISHED" : "SHOT DOWN");
        Row(hud, 0, "Bandits down", "{}", sortie.Downed);
        Row(hud, 1, "Waves cleared", "{} / {}", isWon ? sortie.Wave : sortie.Wave - 1U, WAVE_COUNT);
        Row(hud, 2, "Hull left", "{:.0f}%", std::ceil(sortie.Health));
        TimeRow(hud, 3, "Time", seconds);
        Row(hud, 4, "Score", "{}", static_cast<u32>(counted));
        Frame(hud, Anchor::Top, Px(160.0F, 252.0F), Px(280.0F, 260.0F), DIM);
        Print(hud, Anchor::Top, Px(276.0F, 276.0F), SMALL, DIM, "RANK");
        Print(hud, Anchor::Top, Px(252.0F, 320.0F), HUGE_TYPE, AMBER, "{}", RankOf(sortie));
        Footer(hud, "R  FLY AGAIN          ENTER  MENU");
    }

    void DrawPause(Hud& hud, const HudState& state)
    {
        Banner(hud, 1.0F, AMBER, ICE, "PAUSED");
        TimeRow(hud, 0, "TIME", state.Seconds);
        if (state.Run != nullptr)
        {
            Row(hud, 1, "GATES", "{} / {}", state.Run->Passed(), GATE_COUNT);
        }
        else if (state.Fight != nullptr)
        {
            Row(hud, 1, "WAVE", "{} / {}", state.Fight->Wave, WAVE_COUNT);
            Row(hud, 2, "SCORE", "{}", state.Fight->Score);
        }

        Footer(hud, "P  RESUME          R  RESTART          M  MUTE          ENTER  MENU");
    }

}  // namespace rimerun
