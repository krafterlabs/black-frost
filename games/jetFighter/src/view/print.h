#pragma once

#include <engine.h>

#include <array>
#include <format>
#include <string_view>
#include <utility>

namespace rimerun
{

    constexpr bfrost::Color INK{240, 244, 248};
    constexpr bfrost::Color SHADOW{10, 16, 24, 150};
    constexpr bfrost::Color AMBER{255, 176, 64};

    template <typename... Values>
    void Print(bfrost::application::Hud& hud, bfrost::application::Anchor anchor, bfrost::Vec2 offset, bfrost::f32 size,
               bfrost::Color tint, std::format_string<Values...> format, Values&&... values)
    {
        std::array<char, 96> line{};
        const auto end = std::format_to_n(line.data(), line.size(), format, std::forward<Values>(values)...).out;
        const std::string_view text(line.data(), end);
        hud.Text(anchor, offset + bfrost::Vec2{0.1F, 0.1F}, size, text, SHADOW);
        hud.Text(anchor, offset, size, text, tint);
    }

}  // namespace rimerun
