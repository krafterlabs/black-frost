#pragma once

#include <renderer/renderer.h>

#include <string_view>

namespace bfrost::application
{

    enum class Anchor : u8
    {
        TopLeft,
        Top,
        TopRight,
        Left,
        Centre,
        Right,
        BottomLeft,
        Bottom,
        BottomRight
    };

    class Hud
    {
    public:
        static constexpr f32 ROWS = 36.0F;

        explicit Hud(renderer::Renderer& screen [[clang::lifetimebound]]);

        void Text(Anchor anchor, Vec2 offset, f32 size, std::string_view text, Color colour);
        void Bar(Anchor anchor, Vec2 offset, Vec2 size, f32 fraction, Color colour);
        void Rect(Anchor anchor, Vec2 offset, Vec2 size, Color colour);

    private:
        f32 Row() const;
        Vec2 Place(Anchor anchor, Vec2 offset) const;

    private:
        renderer::Renderer& Screen;
    };

}  // namespace bfrost::application
