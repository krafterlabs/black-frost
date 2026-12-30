#include <application/hud.h>

#include <algorithm>

namespace bfrost::application
{
    Hud::Hud(renderer::Renderer& screen) : Screen(screen) {}

    void Hud::Text(Anchor anchor, Vec2 offset, f32 size, std::string_view text, Color colour)
    {
        Screen.DrawText(text, Place(anchor, offset), size * Row(), colour);
    }

    void Hud::Bar(Anchor anchor, Vec2 offset, Vec2 size, f32 fraction, Color colour)
    {
        Rect(anchor, offset, {size.x * std::clamp(fraction, 0.0F, 1.0F), size.y}, colour);
    }

    void Hud::Rect(Anchor anchor, Vec2 offset, Vec2 size, Color colour)
    {
        Screen.DrawRect(Place(anchor, offset), size * Row(), colour);
    }

    f32 Hud::Row() const
    {
        return Screen.ScreenSize().y / ROWS;
    }

    Vec2 Hud::Place(Anchor anchor, Vec2 offset) const
    {
        const u32 at = static_cast<u32>(anchor);
        const u32 column = at % 3U;
        const u32 row = at / 3U;
        const Vec2 corner{static_cast<f32>(column) * 0.5F, static_cast<f32>(row) * 0.5F};
        return Screen.ScreenSize() * corner + offset * Row();
    }

}  // namespace bfrost::application
