#include "view/hud.h"
#include "view/print.h"

#include <array>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::application::Anchor;

    namespace
    {
        constexpr std::array<std::string_view, 2> CHOICES{"New game", "Free flight"};
        constexpr std::array<std::string_view, 4> HELP{
            "W S or arrows: choose    ENTER: start",
            "WASD or click for mouse: steer    Q E: roll",
            "SHIFT: boost    SPACE: brake    C: view",
            "P or ESC: pause    R: restart",
        };
    }  // namespace

    void DrawStartScreen(bfrost::application::Hud& hud, u32 choice)
    {
        hud.Rect(Anchor::Centre, {-13.0F, -12.5F}, {26.0F, 24.0F}, SHADOW);
        Print(hud, Anchor::Centre, {-8.6F, -11.0F}, 3.5F, AMBER, "RIME RUN");
        for (u32 at = 0; at < CHOICES.size(); ++at)
        {
            const bool isChosen = at == choice;
            Print(hud, Anchor::Centre, {-4.6F, -4.5F + static_cast<f32>(at) * 2.4F}, 1.8F, isChosen ? AMBER : INK,
                  "{} {}", isChosen ? ">" : " ", CHOICES[at]);
        }

        for (u32 at = 0; at < HELP.size(); ++at)
        {
            Print(hud, Anchor::Centre, {-11.0F, 3.0F + static_cast<f32>(at) * 1.6F}, 1.0F, INK, "{}", HELP[at]);
        }
    }

}  // namespace rimerun
