#include "view/sortieHud.h"

#include "view/instruments.h"
#include "view/style.h"

#include <cmath>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::application::Anchor;
    using bfrost::application::Hud;

    namespace
    {
        constexpr f32 LOW_HEALTH = 35.0F;
        constexpr std::array<std::string_view, ENEMY_COUNT> COUNTS{"ONE BANDIT", "TWO BANDITS", "THREE BANDITS"};

        void DrawWeapon(Hud& hud, u32 at, std::string_view name, u32 left, bool isReady)
        {
            const f32 y = -206.0F + static_cast<f32>(at) * 38.0F;
            if (isReady)
            {
                hud.Rect(Anchor::BottomRight, Px(-268.0F, y - 8.0F), Px(220.0F, 34.0F), Faded(AMBER, 0.16F));
                hud.Rect(Anchor::BottomRight, Px(-268.0F, y - 8.0F), Px(4.0F, 34.0F), AMBER);
            }

            Print(hud, Anchor::BottomRight, Px(-252.0F, y), SMALL, isReady ? AMBER : DIM, "{}", name);
            Print(hud, Anchor::BottomRight, Px(-108.0F, y), SMALL, isReady ? AMBER : ICE, "{}", left);
        }

        void DrawStores(Hud& hud, const Sortie& sortie)
        {
            hud.Rect(Anchor::BottomRight, Px(-276.0F, -220.0F), Px(236.0F, 180.0F), PANEL);
            DrawWeapon(hud, 0, "GUN", sortie.Rounds, false);
            DrawWeapon(hud, 1, "MISSILE", sortie.MissilesLeft, IsLocked(sortie));
            DrawWeapon(hud, 2, "FLARE", sortie.FlaresLeft, false);
            const bfrost::Color hull = sortie.Health > LOW_HEALTH ? ICE : DANGER;
            Print(hud, Anchor::BottomRight, Px(-252.0F, -84.0F), SMALL, DIM, "HULL");
            Print(hud, Anchor::BottomRight, Px(-108.0F, -86.0F), SMALL, hull, "{:.0f}%", std::ceil(sortie.Health));
            const u32 lit = HullSegments(sortie.Health);
            for (u32 at = 0; at < HULL_SEGMENTS; ++at)
            {
                hud.Rect(Anchor::BottomRight, Px(-252.0F + static_cast<f32>(at) * 10.2F, -56.0F), Px(8.0F, 8.0F),
                         at < lit ? hull : FAINT);
            }
        }

        void DrawRadio(Hud& hud, const Flight& jet, const Sortie& sortie)
        {
            const bool isNewWave = sortie.Message == "ENEMIES AHEAD" || sortie.Message == "FINAL WAVE";
            const u32 alive = EnemiesLeft(sortie);
            const Anchor anchor = Anchor::Bottom;
            if (!isNewWave || alive == 0)
            {
                Print(hud, anchor, Px(-220.0F, -84.0F), SMALL, ICE, "< COMMAND: {} >", sortie.Message);
                return;
            }

            for (const Enemy& enemy : sortie.Enemies)
            {
                if (enemy.IsAlive())
                {
                    Print(hud, anchor, Px(-220.0F, -84.0F), SMALL, ICE, "< COMMAND: {}, {} O'CLOCK >",
                          COUNTS[alive - 1U], ClockPosition(jet.Now().Position, jet.Now().Heading, enemy.Position));
                    return;
                }
            }
        }

        void DrawTarget(Hud& hud, const Flight& jet, const Sortie& sortie)
        {
            if (IsLocked(sortie))
            {
                const f32 away = glm::length(sortie.Enemies[sortie.LockTarget].Position - jet.Now().Position);
                Print(hud, Anchor::Centre, Px(60.0F, -34.0F), SMALL, AMBER, "LOCK  {:.1f} KM", away / 1000.0F);
            }
        }
    }  // namespace

    void DrawSortie(Hud& hud, const Flight& jet, const Sortie& sortie, const Show& show)
    {
        DrawStores(hud, sortie);
        DrawTarget(hud, jet, sortie);
        if (IsUnderAttack(sortie) && std::fmod(show.Age, 0.5F) < 0.35F)
        {
            hud.Rect(Anchor::Top, Px(-140.0F, 128.0F), Px(280.0F, 38.0F), Faded(DANGER, 0.16F));
            Frame(hud, Anchor::Top, Px(-140.0F, 128.0F), Px(280.0F, 38.0F), DANGER);
            Print(hud, Anchor::Top, Px(-112.0F, 137.0F), SMALL, DANGER, "MISSILE   F FLARE");
        }

        if (sortie.MessageSeconds > 0.0F && show.Countdown <= 0.0F)
        {
            DrawRadio(hud, jet, sortie);
        }
    }

}  // namespace rimerun
