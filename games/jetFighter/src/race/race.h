#pragma once

#include "flight/flight.h"

#include <array>
#include <optional>

namespace rimerun
{

    constexpr bfrost::usize GATE_COUNT = 10;
    constexpr bfrost::f32 GATE_RADIUS = 24.0F;

    struct Gate
    {
    public:
        bfrost::Vec3 Centre{0.0F};
        bfrost::f32 Heading = 0.0F;

        bfrost::Vec3 Forward() const;
        bfrost::Quat Attitude() const;
    };

    class Race
    {
    public:
        Race();

        void Restart();
        void Step(bfrost::Vec3 from, bfrost::Vec3 to, Ticks time);

        const std::array<Gate, GATE_COUNT>& Gates() const [[clang::lifetimebound]]
        {
            return Course;
        }

        bfrost::usize Passed() const
        {
            return Count;
        }

        bool IsFinished() const
        {
            return Count == GATE_COUNT;
        }

        bfrost::f32 Seconds() const
        {
            return ToSeconds(Elapsed);
        }

        std::optional<bfrost::f32> Best() const
        {
            return Fastest;
        }

    private:
        std::array<Gate, GATE_COUNT> Course;
        std::optional<bfrost::f32> Fastest;
        Ticks Elapsed{0};
        bfrost::usize Count = 0;
    };

}  // namespace rimerun
