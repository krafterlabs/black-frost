#include "hud.h"

#include "view/print.h"

#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::Vec3;
    using bfrost::application::Anchor;
    using bfrost::application::Hud;

    namespace
    {
        constexpr f32 HELP_SECONDS = 10.0F;
        constexpr f32 AHEAD = 0.35F;
        constexpr f32 BEHIND = 2.4F;

        std::string_view Way(const Flight& jet, Vec3 to)
        {
            const f32 bearing =
                std::remainder(std::atan2(to.x, -to.z) - jet.Now().Heading, 2.0F * std::numbers::pi_v<f32>);
            if (std::abs(bearing) < AHEAD)
            {
                return "AHEAD";
            }

            if (std::abs(bearing) > BEHIND)
            {
                return "TURN BACK";
            }

            return bearing < 0.0F ? "<< LEFT" : "RIGHT >>";
        }

        void DrawSpeed(Hud& hud, const Flight& jet)
        {
            Print(hud, Anchor::BottomLeft, {1.0F, -4.0F}, 1.6F, INK, "{:.0f} km/h", jet.Speed() * 3.6F);
            hud.Rect(Anchor::BottomLeft, {1.0F, -2.0F}, {10.0F, 0.45F}, SHADOW);
            hud.Bar(Anchor::BottomLeft, {1.0F, -2.0F}, {10.0F, 0.45F}, jet.Boost(), AMBER);
        }

        void DrawHelp(Hud& hud)
        {
            Print(hud, Anchor::TopLeft, {1.0F, 1.0F}, 1.0F, INK, "WASD or click for mouse: steer    Q E: roll");
            Print(hud, Anchor::TopLeft, {1.0F, 2.3F}, 1.0F, INK, "SHIFT: boost    SPACE: brake    C: view");
            Print(hud, Anchor::TopLeft, {1.0F, 3.6F}, 1.0F, INK, "P: pause    R: restart    fly low to refill boost");
        }

        void DrawGates(Hud& hud, const Flight& jet, const Race& race)
        {
            Print(hud, Anchor::TopRight, {-9.0F, 1.0F}, 1.3F, INK, "GATES {}/{}", race.Passed(), GATE_COUNT);
            const Vec3 to = race.Gates()[race.Passed()].Centre - jet.Now().Position;
            hud.Rect(Anchor::Top, {-6.0F, 2.7F}, {12.0F, 1.8F}, SHADOW);
            Print(hud, Anchor::Top, {-5.0F, 2.9F}, 1.3F, AMBER, "{}  {:.0f} m", Way(jet, to), glm::length(to));
        }

        void DrawFinish(Hud& hud, const Race& race)
        {
            const f32 time = race.Seconds();
            const f32 best = race.Best().value_or(time);
            hud.Rect(Anchor::Centre, {-11.0F, -9.0F}, {22.0F, 14.0F}, SHADOW);
            Print(hud, Anchor::Centre, {-4.6F, -8.0F}, 2.6F, AMBER, "FINISH");
            Print(hud, Anchor::Centre, {-6.0F, -4.0F}, 1.8F, INK, "TIME {:02}:{:05.2f}", static_cast<u32>(time) / 60U,
                  std::fmod(time, 60.0F));
            Print(hud, Anchor::Centre, {-6.0F, -1.6F}, 1.8F, INK, "BEST {:02}:{:05.2f}", static_cast<u32>(best) / 60U,
                  std::fmod(best, 60.0F));
            Print(hud, Anchor::Centre, {-9.5F, 2.4F}, 1.0F, INK, "R: fly again    ENTER: start screen");
        }
    }  // namespace

    void DrawHud(Hud& hud, const Flight& jet, const HudState& state)
    {
        if (state.Run != nullptr && state.Run->IsFinished())
        {
            DrawFinish(hud, *state.Run);
            return;
        }

        const u32 whole = static_cast<u32>(state.Seconds);

        DrawSpeed(hud, jet);
        Print(hud, Anchor::BottomRight, {-9.0F, -4.0F}, 1.6F, INK, "{:.0f} m", jet.Now().Position.y);
        Print(hud, Anchor::Top, {-1.6F, 1.0F}, 1.3F, INK, "{:02}:{:02}", whole / 60U, whole % 60U);
        hud.Rect(Anchor::Centre, {-0.1F, -0.1F}, {0.2F, 0.2F}, INK);
        if (state.Run != nullptr)
        {
            DrawGates(hud, jet, *state.Run);
        }

        if (jet.IsCrashed())
        {
            Print(hud, Anchor::Centre, {-3.4F, -6.48F}, 2.0F, AMBER, "CRASHED");
        }
        else if (state.IsPaused)
        {
            Print(hud, Anchor::Centre, {-3.0F, -6.48F}, 2.0F, INK, "PAUSED");
            Print(hud, Anchor::Centre, {-10.0F, -3.6F}, 1.0F, INK, "P: resume    ENTER: start screen");
        }

        if (state.IsPaused || state.Seconds < HELP_SECONDS)
        {
            DrawHelp(hud);
        }
    }

}  // namespace rimerun
