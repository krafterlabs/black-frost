#include "view/cockpitModels.h"

#include "view/shapes.h"

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::Vec3;

    namespace
    {
        constexpr Color FRAME{44, 48, 56};
        constexpr Color COAMING{26, 29, 35};
        constexpr Color PANEL{58, 63, 72};
        constexpr Color NOSE{138, 147, 160};
        constexpr Color SCREEN{46, 190, 120, 100};
        constexpr Color LAMP{255, 170, 50, 100};
        constexpr Color PHANTOM{90, 225, 255, 100};

        void Strut(Model& model, const Vec3& from, const Vec3& to, f32 thickness, Color tint)
        {
            const Vec3 along = glm::normalize(to - from);
            const Vec3 helper = std::abs(along.y) < 0.9F ? Vec3{0.0F, 1.0F, 0.0F} : Vec3{1.0F, 0.0F, 0.0F};
            const Vec3 side = glm::normalize(glm::cross(along, helper)) * thickness;
            const Vec3 up = glm::cross(side, along);
            Hull(model, {from + side, from + up, from - side, from - up, to + side, to + up, to - side, to - up},
                 {{0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}, {0, 1, 2, 3}, {4, 5, 6, 7}}, tint);
        }

        void Plate(Model& model, const Vec3& centre, f32 halfWidth, f32 halfHeight, Color tint)
        {
            const Vec3 a = centre + Vec3{-halfWidth, -halfHeight, 0.0F};
            const Vec3 b = centre + Vec3{halfWidth, -halfHeight, 0.0F};
            const Vec3 c = centre + Vec3{halfWidth, halfHeight, 0.0F};
            const Vec3 d = centre + Vec3{-halfWidth, halfHeight, 0.0F};
            Triangle(model, a, b, c, tint);
            Triangle(model, a, c, d, tint);
        }

        void Instruments(Model& model)
        {
            Plate(model, {0.0F, -0.72F, -1.0F}, 1.7F, 0.34F, COAMING);
            Plate(model, {0.0F, -0.52F, -0.99F}, 0.2F, 0.12F, PANEL);
            Plate(model, {0.0F, -0.51F, -0.98F}, 0.16F, 0.09F, SCREEN);
            for (const f32 side : {-1.0F, 1.0F})
            {
                Plate(model, {side * 0.55F, -0.52F, -0.99F}, 0.17F, 0.11F, PANEL);
                Plate(model, {side * 0.55F, -0.51F, -0.98F}, 0.13F, 0.08F, SCREEN);
                Plate(model, {side * 0.3F, -0.43F, -0.98F}, 0.025F, 0.018F, LAMP);
            }
        }
    }  // namespace

    Model CockpitModel()
    {
        Model model;
        Instruments(model);
        Strut(model, {-0.42F, -0.37F, -1.0F}, {0.42F, -0.37F, -1.0F}, 0.028F, FRAME);
        Triangle(model, {-0.4F, -0.55F, -1.3F}, {0.4F, -0.55F, -1.3F}, {0.0F, -0.9F, -5.0F}, NOSE);
        for (const f32 side : {-1.0F, 1.0F})
        {
            Strut(model, {side * 0.42F, -0.37F, -1.0F}, {side * 1.5F, -0.46F, -1.0F}, 0.04F, FRAME);
            Strut(model, {side * 1.12F, -0.46F, -1.0F}, {side * 0.8F, 0.34F, -1.0F}, 0.028F, FRAME);
            Strut(model, {side * 0.8F, 0.34F, -1.0F}, {side * 0.3F, 0.55F, -1.0F}, 0.028F, FRAME);
        }

        Strut(model, {-0.3F, 0.55F, -1.0F}, {0.3F, 0.55F, -1.0F}, 0.028F, FRAME);
        return model;
    }

    Model GhostModel()
    {
        Model model;
        const Vec3 nose{0.0F, 0.0F, -8.0F};
        const Vec3 tail{0.0F, 0.0F, 5.0F};
        Strut(model, nose, tail, 0.14F, PHANTOM);
        for (const f32 side : {-1.0F, 1.0F})
        {
            const Vec3 root{side * 0.9F, 0.0F, -2.0F};
            const Vec3 tip{side * 4.9F, -0.1F, 2.6F};
            const Vec3 back{side * 1.0F, 0.0F, 3.4F};
            Strut(model, nose, root, 0.1F, PHANTOM);
            Strut(model, root, tip, 0.1F, PHANTOM);
            Strut(model, tip, back, 0.1F, PHANTOM);
            Strut(model, back, tail, 0.1F, PHANTOM);
            Strut(model, back, {side * 1.2F, 2.0F, 4.8F}, 0.1F, PHANTOM);
        }

        return model;
    }

}  // namespace rimerun
