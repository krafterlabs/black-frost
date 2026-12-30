#include "race.h"

#include <algorithm>
#include <cmath>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 FIRST_Z = 850.0F;
        constexpr f32 SPACING = 350.0F;
        constexpr f32 MIDDLE_HEIGHT = 55.0F;
        constexpr f32 HEIGHT_SWING = 20.0F;
        constexpr f32 TANGENT_STEP = 20.0F;

        Gate GateAt(usize index)
        {
            const f32 z = FIRST_Z - static_cast<f32>(index) * SPACING;
            const f32 y = MIDDLE_HEIGHT + HEIGHT_SWING * std::sin(static_cast<f32>(index) * 1.7F);
            const f32 across = Terrain::ChannelCentre(z - TANGENT_STEP) - Terrain::ChannelCentre(z + TANGENT_STEP);
            return {{Terrain::ChannelCentre(z), y, z}, std::atan2(across, TANGENT_STEP * 2.0F)};
        }

        bool Crosses(const Gate& gate, Vec3 from, Vec3 to)
        {
            const f32 before = glm::dot(from - gate.Centre, gate.Forward());
            const f32 after = glm::dot(to - gate.Centre, gate.Forward());
            if (before >= 0.0F || after < 0.0F)
            {
                return false;
            }

            const Vec3 through = glm::mix(from, to, before / (before - after));
            return glm::length(through - gate.Centre) <= GATE_RADIUS;
        }
    }  // namespace

    Vec3 Gate::Forward() const
    {
        return rimerun::Forward(Attitude());
    }

    bfrost::Quat Gate::Attitude() const
    {
        return glm::angleAxis(-Heading, Vec3{0.0F, 1.0F, 0.0F});
    }

    Race::Race()
    {
        for (usize index = 0; index < GATE_COUNT; ++index)
        {
            Course[index] = GateAt(index);
        }
    }

    void Race::Restart()
    {
        Elapsed = Ticks::zero();
        Count = 0;
    }

    void Race::Step(Vec3 from, Vec3 to, Ticks time)
    {
        if (IsFinished())
        {
            return;
        }

        Elapsed += time;
        if (Crosses(Course[Count], from, to))
        {
            ++Count;
        }

        if (IsFinished())
        {
            Fastest = std::min(Seconds(), Fastest.value_or(Seconds()));
        }
    }

}  // namespace rimerun
