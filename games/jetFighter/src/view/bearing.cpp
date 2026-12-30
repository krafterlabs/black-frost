#include "view/bearing.h"

#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 AHEAD = 0.35F;
        constexpr f32 BEHIND = 2.4F;
    }  // namespace

    std::string_view Way(const Flight& jet, Vec3 to)
    {
        const f32 bearing = std::remainder(std::atan2(to.x, -to.z) - jet.Now().Heading, 2.0F * std::numbers::pi_v<f32>);
        if (std::abs(bearing) < AHEAD)
        {
            return "AHEAD";
        }

        if (std::abs(bearing) > BEHIND)
        {
            return "TURN BACK";
        }

        return bearing < 0.0F ? "<< LEFT" : "RIGHT >>";
    }

}  // namespace rimerun
