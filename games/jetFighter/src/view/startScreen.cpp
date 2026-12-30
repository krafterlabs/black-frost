#include "view/hud.h"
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
        struct Entry
        {
        public:
            std::string_view Name;
            std::string_view About;
        };

        struct Key
        {
        public:
            std::string_view Name;
            std::string_view Does;
        };

        constexpr std::array<Entry, 4> ENTRIES{{{"GATE RACE", "10 GATES AGAINST THE CLOCK"},
                                                {"SORTIE", "THREE WAVES OF ENEMY JETS"},
                                                {"FREE FLIGHT", "NO CLOCK AND NO ENEMIES"},
                                                {"CONTROLS", "KEYBOARD AND MOUSE"}}};
        constexpr std::array<Key, 10> KEYS{{{"W A S D, ARROWS, MOUSE", "STEER"},
                                            {"SHIFT", "BOOST"},
                                            {"SPACE", "BRAKE"},
                                            {"Q  E", "ROLL"},
                                            {"C", "COCKPIT VIEW"},
                                            {"LEFT CLICK, J", "GUNS"},
                                            {"RIGHT CLICK, K", "MISSILE"},
                                            {"F", "FLARES"},
                                            {"P, ESC", "PAUSE"},
                                            {"R  /  M", "RESTART  /  MUTE"}}};
        constexpr f32 ENTRY_STEP = 64.0F;

        void DrawBars(Hud& hud, std::string_view actions)
        {
            hud.Rect(Anchor::TopLeft, Px(0.0F, 0.0F), {WIDE, 2.0F}, NIGHT);
            hud.Rect(Anchor::BottomLeft, Px(0.0F, -56.0F), {WIDE, 2.8F}, NIGHT);
            Print(hud, Anchor::BottomLeft, Px(72.0F, -38.0F), SMALL, DIM, "{}", actions);
        }

        void DrawEntries(Hud& hud, u32 choice, const Show& show)
        {
            hud.Rect(Anchor::TopLeft, Px(56.0F, 268.0F + show.Cursor * ENTRY_STEP), Px(440.0F, 62.0F),
                     Faded(AMBER, 0.92F));
            for (u32 at = 0; at < ENTRIES.size(); ++at)
            {
                const f32 in = EaseOut((show.Age - 0.2F - static_cast<f32>(at) * 0.06F) * 3.0F);
                const f32 y = 280.0F + static_cast<f32>(at) * ENTRY_STEP;
                const Vec2 place = Px(76.0F - (1.0F - in) * 40.0F, y);
                if (at == choice)
                {
                    hud.Text(Anchor::TopLeft, place, MID * TYPE_SCALE, ENTRIES[at].Name, DARK);
                }
                else
                {
                    Print(hud, Anchor::TopLeft, place, MID, Faded(ICE, in), "{}", ENTRIES[at].Name);
                    hud.Rect(Anchor::TopLeft, Px(72.0F, y + 50.0F), Px(424.0F, 1.0F), FAINT);
                }
            }
        }

        void DrawAbout(Hud& hud, u32 choice, std::optional<f32> best)
        {
            hud.Rect(Anchor::TopRight, Px(-452.0F, 526.0F), Px(404.0F, 96.0F), PANEL);
            Print(hud, Anchor::TopRight, Px(-432.0F, 540.0F), SMALL, ICE, "{}", ENTRIES[choice].About);
            if (choice == 0 && best.has_value())
            {
                const ClockTime time = SplitTime(*best);
                Print(hud, Anchor::TopRight, Px(-432.0F, 572.0F), MID, AMBER, "BEST  {:02}:{:05.2f}", time.Minutes,
                      time.Seconds);
            }
        }

        void DrawControls(Hud& hud)
        {
            Veil(hud, Faded(NIGHT, 0.82F));
            DrawBars(hud, "ENTER  BACK");
            Print(hud, Anchor::TopLeft, Px(72.0F, 84.0F), MID, ICE, "CONTROLS");
            hud.Rect(Anchor::TopLeft, Px(72.0F, 136.0F), Px(96.0F, 6.0F), AMBER);
            for (u32 at = 0; at < KEYS.size(); ++at)
            {
                const f32 y = 176.0F + static_cast<f32>(at) * 44.0F;
                Print(hud, Anchor::TopLeft, Px(72.0F, y), SMALL, ICE, "{}", KEYS[at].Name);
                Print(hud, Anchor::TopLeft, Px(400.0F, y), SMALL, DIM, "{}", KEYS[at].Does);
                hud.Rect(Anchor::TopLeft, Px(72.0F, y + 30.0F), Px(560.0F, 1.0F), FAINT);
            }
        }
    }  // namespace

    void DrawStartScreen(Hud& hud, u32 choice, std::optional<f32> best, const Show& show)
    {
        if (show.IsReadingControls)
        {
            DrawControls(hud);
            return;
        }

        const f32 in = EaseOut(show.Age * 2.0F);
        hud.Rect(Anchor::TopLeft, Px(0.0F, 0.0F), {27.0F, Hud::ROWS}, Faded(NIGHT, 0.72F));
        DrawBars(hud, "ENTER  START          W / S  CHOOSE          M  MUTE");
        Print(hud, Anchor::TopLeft, Px(72.0F, 84.0F - (1.0F - in) * 20.0F), BIG, Faded(ICE, in), "RIME RUN");
        hud.Rect(Anchor::TopLeft, Px(72.0F, 186.0F), Px(420.0F, 2.0F), DIM);
        hud.Rect(Anchor::TopLeft, Px(72.0F, 184.0F), Px(96.0F * in, 6.0F), AMBER);
        Print(hud, Anchor::TopLeft, Px(72.0F, 200.0F), SMALL, DIM, "FROZEN VALLEY");
        DrawEntries(hud, choice, show);
        DrawAbout(hud, choice, best);
        if (show.IsMuted)
        {
            Print(hud, Anchor::BottomRight, Px(-144.0F, -38.0F), SMALL, AMBER, "MUTED");
        }

        Veil(hud, Faded({0, 0, 0}, 1.0F - show.Age * 2.5F));
    }

}  // namespace rimerun
