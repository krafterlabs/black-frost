#include "hud.h"

#include <array>
#include <format>
#include <utility>

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::Vec2;
    using bfrost::application::Anchor;
    using bfrost::application::Hud;

    namespace
    {
        constexpr Color INK{240, 244, 248};
        constexpr Color SHADOW{10, 16, 24, 150};
        constexpr Color AMBER{255, 176, 64};
        constexpr f32 SHADOW_ROWS = 0.1F;
        constexpr f32 HELP_SECONDS = 10.0F;

        template <typename... Values>
        void Print(Hud& hud, Anchor anchor, Vec2 offset, f32 size, Color tint, std::format_string<Values...> format,
                   Values&&... values)
        {
            std::array<char, 96> line{};
            const auto end = std::format_to_n(line.data(), line.size(), format, std::forward<Values>(values)...).out;
            const std::string_view text(line.data(), end);
            hud.Text(anchor, offset + Vec2{SHADOW_ROWS, SHADOW_ROWS}, size, text, SHADOW);
            hud.Text(anchor, offset, size, text, tint);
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
    }  // namespace

    void DrawHud(Hud& hud, const Flight& jet, const HudState& state)
    {
        const u32 whole = static_cast<u32>(state.Seconds);

        DrawSpeed(hud, jet);
        Print(hud, Anchor::BottomRight, {-9.0F, -4.0F}, 1.6F, INK, "{:.0f} m", jet.Now().Position.y);
        Print(hud, Anchor::Top, {-1.6F, 1.0F}, 1.3F, INK, "{:02}:{:02}", whole / 60U, whole % 60U);
        hud.Rect(Anchor::Centre, {-0.1F, -0.1F}, {0.2F, 0.2F}, INK);

        if (jet.IsCrashed())
        {
            Print(hud, Anchor::Centre, {-3.4F, -6.48F}, 2.0F, AMBER, "CRASHED");
        }
        else if (state.IsPaused)
        {
            Print(hud, Anchor::Centre, {-3.0F, -6.48F}, 2.0F, INK, "PAUSED");
        }

        if (state.IsPaused || state.Seconds < HELP_SECONDS)
        {
            DrawHelp(hud);
        }
    }

}  // namespace rimerun
