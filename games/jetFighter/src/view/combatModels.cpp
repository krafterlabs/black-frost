#include "view/combatModels.h"

#include "view/shapes.h"

#include <array>

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::Vec3;

    namespace
    {
        constexpr Color TRACER{255, 236, 140, 100};
        constexpr Color HOSTILE{255, 72, 48, 100};
        constexpr Color CASING{228, 232, 238, 100};
        constexpr Color FLARE{255, 250, 220, 100};
        constexpr Color FIRE{255, 148, 40, 100};
        constexpr Color CORE{255, 224, 120, 100};
        constexpr Color LOCKING{255, 190, 60, 100};

        constexpr Color SOOT{96, 84, 88, 100};
        constexpr Color SCRAP{38, 36, 40, 255};
        constexpr Color SPRAY{214, 232, 244, 100};

        Model Spiked(const Vec3& half, Color tint)
        {
            Model model;
            Spike(model, half, tint);
            return model;
        }
    }  // namespace

    Model TracerModel()
    {
        return Spiked({0.3F, 0.3F, 7.0F}, TRACER);
    }

    Model HostileTracerModel()
    {
        return Spiked({0.4F, 0.4F, 7.0F}, HOSTILE);
    }

    Model MissileModel(Model body)
    {
        if (body.Corners.empty())
        {
            body = Spiked({0.3F, 0.3F, 1.6F}, CASING);
        }

        Hull(body, {{-0.25F, 0.0F, 1.6F}, {0.0F, 0.25F, 1.6F}, {0.25F, 0.0F, 1.6F}, {0.0F, 0.0F, 9.0F}},
             {{0, 1, 3}, {1, 2, 3}, {2, 0, 3}, {0, 1, 2}}, FIRE);
        return body;
    }

    Model FlareModel()
    {
        return Spiked({2.0F, 2.0F, 2.0F}, FLARE);
    }

    Model SparkModel(Spark kind)
    {
        switch (kind)
        {
        case Spark::Fire:
        {
            Model model = Spiked({1.0F, 0.55F, 0.55F}, FIRE);
            Spike(model, {0.55F, 1.0F, 0.55F}, FIRE);
            Spike(model, {0.55F, 0.55F, 1.0F}, CORE);
            return model;
        }

        case Spark::Glow:
            return Spiked({1.0F, 1.0F, 1.0F}, CORE);
        case Spark::Smoke:
        {
            Model model = Spiked({1.0F, 0.7F, 0.7F}, SOOT);
            Spike(model, {0.7F, 1.0F, 0.7F}, SOOT);
            Spike(model, {0.7F, 0.7F, 1.0F}, SOOT);
            return model;
        }

        case Spark::Spray:
            return Spiked({0.5F, 1.0F, 0.5F}, SPRAY);
        default:
            return Spiked({1.0F, 0.3F, 1.8F}, SCRAP);
        }
    }

    Model MarkerModel()
    {
        Model model;
        Hull(model, {{-2.5F, 14.0F, 0.0F}, {2.5F, 14.0F, 0.0F}, {0.0F, 9.0F, 0.0F}, {0.0F, 12.0F, 2.0F}},
             {{0, 1, 2}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}}, HOSTILE);
        return model;
    }

    Model LockModel(bool isLocked)
    {
        constexpr f32 SIZE = 14.0F;
        constexpr f32 WIDTH = 1.2F;
        const Color tint = isLocked ? HOSTILE : LOCKING;
        const std::array<Vec3, 4> tips{
            {{SIZE, 0.0F, 0.0F}, {0.0F, SIZE, 0.0F}, {-SIZE, 0.0F, 0.0F}, {0.0F, -SIZE, 0.0F}}};
        Model model;
        for (bfrost::usize at = 0; at < tips.size(); ++at)
        {
            const Vec3 from = tips[at];
            const Vec3 to = tips[(at + 1) % tips.size()];
            const Vec3 inner = (from + to) * (WIDTH / (2.0F * SIZE));
            Triangle(model, from, to, to - inner, tint);
            Triangle(model, from, to - inner, from - inner, tint);
            Triangle(model, from, to - inner, to, tint);
            Triangle(model, from, from - inner, to - inner, tint);
        }

        return model;
    }

}  // namespace rimerun
