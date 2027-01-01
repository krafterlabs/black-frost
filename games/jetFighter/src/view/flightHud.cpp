#include "view/flightHud.h"

#include "view/instruments.h"
#include "view/style.h"

namespace rimerun
{
    using bfrost::f32;
    using bfrost::i32;
    using bfrost::Vec2;
    using bfrost::Vec3;
    using bfrost::application::Anchor;
    using bfrost::application::Hud;

    namespace
    {
        constexpr f32 RADAR_RANGE = 2000.0F;
        constexpr f32 RADAR_REACH = 74.0F;

        std::string_view Cardinal(bfrost::u32 degrees)
        {
            switch (degrees)
            {
            case 0:
                return "N";
            case 90:
                return "E";
            case 180:
                return "S";
            case 270:
                return "W";
            default:
                return {};
            }
        }

        std::string_view StateOf(const Flight& jet)
        {
            switch (jet.Doing())
            {
            case Manoeuvre::BarrelRoll:
                return "BARREL ROLL";
            case Manoeuvre::Loop:
                return "LOOP";
            case Manoeuvre::Reversal:
                return "REVERSAL";
            case Manoeuvre::None:
                break;
            }

            if (jet.IsBoosting())
            {
                return "AFTERBURNER";
            }

            return jet.IsBraking() ? "AIRBRAKE" : "";
        }

        void DrawScale(Hud& hud, f32 line, f32 outwards)
        {
            hud.Rect(Anchor::Centre, Px(line, -110.0F), Px(2.0F, 218.0F), DIM);
            for (i32 mark = -6; mark <= 6; ++mark)
            {
                const f32 width = mark % 3 == 0 ? 18.0F : 9.0F;
                const f32 from = outwards < 0.0F ? line - width : line;
                hud.Rect(Anchor::Centre, Px(from, static_cast<f32>(mark) * 18.0F), Px(width, 2.0F), DIM);
            }
        }

        void Blip(Hud& hud, const Flight& jet, Vec3 target, f32 size, bfrost::Color tint)
        {
            const Vec2 at = RadarBlip(jet.Now().Position, jet.Now().Heading, target, RADAR_RANGE) * RADAR_REACH;
            hud.Rect(Anchor::BottomLeft, Px(128.0F + at.x - size * 0.5F, -128.0F + at.y - size * 0.5F), Px(size, size),
                     tint);
        }
    }  // namespace

    void DrawHeading(Hud& hud, const Flight& jet)
    {
        hud.Rect(Anchor::Top, Px(-1.0F, 30.0F), Px(3.0F, 10.0F), AMBER);
        for (const TapeMark& mark : HeadingTape(jet.Now().Heading))
        {
            const f32 x = mark.Offset * 18.0F;
            hud.Rect(Anchor::Top, Px(x, 44.0F), Px(2.0F, mark.IsMajor ? 14.0F : 7.0F), mark.IsMajor ? ICE : DIM);
            if (!mark.IsLabelled)
            {
                continue;
            }

            if (const std::string_view letter = Cardinal(mark.Degrees); !letter.empty())
            {
                Print(hud, Anchor::Top, Px(x - 6.0F, 66.0F), SMALL, ICE, "{}", letter);
            }
            else
            {
                Print(hud, Anchor::Top, Px(x - 18.0F, 66.0F), SMALL, DIM, "{:03}", mark.Degrees);
            }
        }
    }

    void DrawScales(Hud& hud, const Flight& jet)
    {
        const f32 height = jet.Now().Position.y;
        const bfrost::Color low = height < LOW_HEIGHT ? AMBER : ICE;
        DrawScale(hud, -248.0F, -1.0F);
        Frame(hud, Anchor::Centre, Px(-354.0F, -17.0F), Px(100.0F, 36.0F), ICE);
        Print(hud, Anchor::Centre, Px(-316.0F, -44.0F), SMALL, DIM, "KM/H");
        Print(hud, Anchor::Centre, Px(-312.0F, -9.0F), SMALL, ICE, "{:.0f}", jet.Speed() * 3.6F);
        hud.Bar(Anchor::Centre, Px(-354.0F, 23.0F), Px(100.0F, 4.0F), jet.Boost(), jet.IsBoosting() ? AMBER : DIM);
        hud.Bar(Anchor::Centre, Px(-354.0F, 31.0F), Px(100.0F, 4.0F), jet.Throttle(), ICE);
        Print(hud, Anchor::Centre, Px(-354.0F, 42.0F), SMALL, DIM, "THR {:.0f}%", jet.Throttle() * 100.0F);
        if (const std::string_view doing = StateOf(jet); !doing.empty())
        {
            Print(hud, Anchor::Centre, Px(-354.0F, 68.0F), SMALL, AMBER, "{}", doing);
        }

        DrawScale(hud, 246.0F, 1.0F);
        Frame(hud, Anchor::Centre, Px(254.0F, -17.0F), Px(100.0F, 36.0F), low);
        Print(hud, Anchor::Centre, Px(256.0F, -44.0F), SMALL, DIM, "ALT M");
        Print(hud, Anchor::Centre, Px(266.0F, -9.0F), SMALL, low, "{:.0f}", height);
    }

    void DrawSight(Hud& hud)
    {
        hud.Rect(Anchor::Centre, Px(-46.0F, -1.0F), Px(30.0F, 2.0F), ICE);
        hud.Rect(Anchor::Centre, Px(16.0F, -1.0F), Px(30.0F, 2.0F), ICE);
        hud.Rect(Anchor::Centre, Px(-1.0F, -30.0F), Px(2.0F, 14.0F), ICE);
        hud.Rect(Anchor::Centre, Px(-2.0F, -2.0F), Px(4.0F, 4.0F), ICE);
    }

    void DrawRadar(Hud& hud, const Flight& jet, const Race* run, const Sortie* fight)
    {
        Print(hud, Anchor::BottomLeft, Px(48.0F, -236.0F), SMALL, DIM, "RADAR  2 KM");
        hud.Rect(Anchor::BottomLeft, Px(48.0F, -208.0F), Px(160.0F, 160.0F), PANEL);
        Frame(hud, Anchor::BottomLeft, Px(48.0F, -208.0F), Px(160.0F, 160.0F), DIM);
        hud.Rect(Anchor::BottomLeft, Px(128.0F, -206.0F), Px(1.0F, 156.0F), FAINT);
        hud.Rect(Anchor::BottomLeft, Px(50.0F, -128.0F), Px(156.0F, 1.0F), FAINT);
        hud.Rect(Anchor::BottomLeft, Px(125.0F, -133.0F), Px(6.0F, 10.0F), ICE);
        if (run != nullptr && !run->IsFinished())
        {
            Blip(hud, jet, run->Gates()[run->Passed()].Centre, 7.0F, AMBER);
        }

        if (fight == nullptr)
        {
            return;
        }

        for (const Enemy& enemy : fight->Enemies)
        {
            if (enemy.IsAlive())
            {
                Blip(hud, jet, enemy.Position, 7.0F, DANGER);
            }
        }

        for (const Missile& missile : fight->Missiles)
        {
            if (missile.IsHostile && missile.Life > 0.0F)
            {
                Blip(hud, jet, missile.Position, 4.0F, AMBER);
            }
        }
    }

}  // namespace rimerun
