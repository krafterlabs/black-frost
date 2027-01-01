#pragma once

#include <engine.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <string_view>
#include <utility>

namespace rimerun
{

    constexpr bfrost::Color ICE{216, 243, 255};
    constexpr bfrost::Color DIM{216, 243, 255, 158};
    constexpr bfrost::Color FAINT{216, 243, 255, 51};
    constexpr bfrost::Color AMBER{255, 176, 46};
    constexpr bfrost::Color DANGER{255, 68, 56};
    constexpr bfrost::Color PANEL{4, 14, 24, 120};
    constexpr bfrost::Color NIGHT{3, 8, 15};
    constexpr bfrost::Color DARK{11, 15, 22};
    constexpr bfrost::Color SHADOW{0, 0, 0, 140};

    constexpr bfrost::f32 SMALL = 1.0F;
    constexpr bfrost::f32 MID = 2.0F;
    constexpr bfrost::f32 BIG = 4.0F;
    constexpr bfrost::f32 HUGE_TYPE = 8.0F;
    constexpr bfrost::f32 PIXELS_PER_ROW = 20.0F;
    constexpr bfrost::f32 WIDE = 360.0F;
    constexpr bfrost::f32 TYPE_SCALE = 1.25F;

    struct ClockTime
    {
    public:
        bfrost::u32 Minutes = 0;
        bfrost::f32 Seconds = 0.0F;
    };

    inline ClockTime SplitTime(bfrost::f32 seconds)
    {
        return {static_cast<bfrost::u32>(seconds) / 60U, std::fmod(seconds, 60.0F)};
    }

    inline bfrost::Color Faded(bfrost::Color tint, bfrost::f32 shown)
    {
        tint.A = static_cast<bfrost::u8>(static_cast<bfrost::f32>(tint.A) * std::clamp(shown, 0.0F, 1.0F));
        return tint;
    }

    inline bfrost::f32 EaseOut(bfrost::f32 part)
    {
        const bfrost::f32 left = 1.0F - std::clamp(part, 0.0F, 1.0F);
        return 1.0F - left * left * left;
    }

    inline bfrost::Vec2 Px(bfrost::f32 x, bfrost::f32 y)
    {
        return bfrost::Vec2{x, y} / PIXELS_PER_ROW;
    }

    inline void Veil(bfrost::application::Hud& hud, bfrost::Color tint)
    {
        hud.Rect(bfrost::application::Anchor::TopLeft, {0.0F, 0.0F}, {WIDE, bfrost::application::Hud::ROWS}, tint);
    }

    inline void Frame(bfrost::application::Hud& hud, bfrost::application::Anchor anchor, bfrost::Vec2 at,
                      bfrost::Vec2 size, bfrost::Color tint)
    {
        const bfrost::f32 line = 0.1F;
        hud.Rect(anchor, at, {size.x, line}, tint);
        hud.Rect(anchor, at + bfrost::Vec2{0.0F, size.y - line}, {size.x, line}, tint);
        hud.Rect(anchor, at, {line, size.y}, tint);
        hud.Rect(anchor, at + bfrost::Vec2{size.x - line, 0.0F}, {line, size.y}, tint);
    }

    template <typename... Values>
    void Print(bfrost::application::Hud& hud, bfrost::application::Anchor anchor, bfrost::Vec2 offset, bfrost::f32 size,
               bfrost::Color tint, std::format_string<Values...> format, Values&&... values)
    {
        std::array<char, 96> line{};
        const auto end = std::format_to_n(line.data(), line.size(), format, std::forward<Values>(values)...).out;
        const std::string_view text(line.data(), end);
        hud.Text(anchor, offset + bfrost::Vec2{0.075F, 0.075F}, size * TYPE_SCALE, text,
                 Faded(SHADOW, static_cast<bfrost::f32>(tint.A) / 255.0F));
        hud.Text(anchor, offset, size * TYPE_SCALE, text, tint);
    }

}  // namespace rimerun
