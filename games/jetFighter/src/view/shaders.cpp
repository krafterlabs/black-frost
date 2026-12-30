#include "view/shaders.h"

#include <math/types/transform.h>

#include <shaders/sky_pixel.h>
#include <shaders/surface_pixel.h>

#include <array>

namespace rimerun
{
    namespace
    {
        using bfrost::Color;
        using bfrost::Vec3;
        using bfrost::Vec4;

        constexpr Color ZENITH{64, 100, 168};
        constexpr Color HORIZON{232, 160, 126};
        constexpr Color SUN{255, 200, 140};
        const Vec3 SUN_DIRECTION{-0.55F, 0.26F, -0.79F};
        constexpr bfrost::f32 HAZE_END = 3600.0F;
        constexpr bfrost::f32 HAZE_DENSITY = 0.00045F;
        constexpr bfrost::f32 HAZE_THINNING = 0.008F;

        Vec4 ToUnit(Color color)
        {
            return Vec4{color.R, color.G, color.B, color.A} / 255.0F;
        }
    }  // namespace

    bfrost::renderer::GameShaders DawnShaders()
    {
        static const std::array<Vec4, 5> values{Vec4{glm::normalize(SUN_DIRECTION), 0.0F}, ToUnit(ZENITH),
                                                ToUnit(HORIZON), ToUnit(SUN),
                                                Vec4{HAZE_END, HAZE_DENSITY, HAZE_THINNING, 0.0F}};
        return {.SurfaceCode = bfrost::shaders::SURFACE_PIXEL,
                .BackgroundCode = bfrost::shaders::SKY_PIXEL,
                .Values = values};
    }

}  // namespace rimerun
