#pragma once

#include "flight/obstacles.h"
#include "flight/terrain.h"

#include <math/types/types.h>

#include <chrono>

namespace rimerun
{

    constexpr bfrost::f32 CRUISE_SPEED = 95.0F;
    constexpr bfrost::f32 BOOST_SPEED = 170.0F;
    constexpr bfrost::f32 BRAKE_SPEED = 55.0F;
    constexpr bfrost::f32 SLOW_SPEED = 65.0F;
    constexpr bfrost::f32 FAST_SPEED = 130.0F;
    constexpr bfrost::f32 STALL_SPEED = 45.0F;
    constexpr bfrost::f32 LOW_HEIGHT = 60.0F;
    constexpr bfrost::f32 RESPAWN_SECONDS = 2.0F;

    using Ticks = std::chrono::nanoseconds;

    inline Ticks ToTicks(bfrost::f32 seconds)
    {
        return std::chrono::round<Ticks>(std::chrono::duration<bfrost::f32>(seconds));
    }

    constexpr bfrost::f32 ToSeconds(Ticks time)
    {
        return std::chrono::duration<bfrost::f32>(time).count();
    }

    struct Controls
    {
    public:
        bfrost::f32 Turn = 0.0F;
        bfrost::f32 Climb = 0.0F;
        bfrost::f32 Roll = 0.0F;
        bfrost::Vec2 Aim{0.0F, 0.0F};
        bool IsBoosting = false;
        bool IsBraking = false;
        bfrost::f32 Throttle = 0.0F;
        bool IsRolling = false;
        bool IsLooping = false;
        bool IsReversing = false;
    };

    enum class Manoeuvre : bfrost::u8
    {
        None,
        BarrelRoll,
        Loop,
        Reversal
    };

    struct Pose
    {
    public:
        bfrost::Vec3 Position{0.0F, 60.0F, 0.0F};
        bfrost::f32 Heading = 0.0F;
        bfrost::f32 Pitch = 0.0F;
    };

    class Flight
    {
    public:
        explicit Flight(const Pose& start) : Start(start)
        {
            Reset(start);
        }

        void Restart()
        {
            Reset(Start);
        }

        void Step(const Controls& controls, const Terrain& terrain, bfrost::f32 seconds,
                  const Obstacles* obstacles = nullptr);

        const Pose& Now() const [[clang::lifetimebound]]
        {
            return Current;
        }

        const Pose& SafePoint() const [[clang::lifetimebound]]
        {
            return Safe;
        }

        bfrost::Quat Attitude() const;

        bfrost::f32 Speed() const
        {
            return Velocity;
        }

        bfrost::f32 Boost() const
        {
            return Meter;
        }

        bool IsBoosting() const
        {
            return IsAfterburning;
        }

        bfrost::f32 Throttle() const
        {
            return Power;
        }

        Manoeuvre Doing() const
        {
            return Acting;
        }

        bool IsBraking() const
        {
            return IsAirbraking;
        }

        bool IsCrashed() const
        {
            return CrashTime > Ticks::zero();
        }

    private:
        void Reset(const Pose& pose);
        void Steer(const Controls& controls, bfrost::f32 seconds);
        void Burn(const Controls& controls, bfrost::f32 height, bfrost::f32 seconds);
        void Begin(const Controls& controls);
        void Perform(bfrost::f32 seconds);

    private:
        Pose Start;
        Pose Current;
        Pose Safe;
        bfrost::f32 AimHeading = 0.0F;
        bfrost::f32 AimPitch = 0.0F;
        bfrost::f32 Bank = 0.0F;
        bfrost::f32 Velocity = CRUISE_SPEED;
        bfrost::f32 Meter = 1.0F;
        Ticks CrashTime{0};
        Ticks SinceSafe{0};
        bool IsAfterburning = false;
        bool IsAirbraking = false;
        Manoeuvre Acting = Manoeuvre::None;
        bfrost::f32 Done = 0.0F;
        bfrost::f32 Spin = 0.0F;
        bfrost::f32 Side = 1.0F;
        bfrost::f32 EntryPitch = 0.0F;
        bfrost::f32 Power = 0.5F;
    };

    bool IsHeadingForImpact(const Flight& jet, const Terrain& terrain);
    bfrost::Vec3 Forward(const bfrost::Quat& attitude);
    bfrost::f32 HeadingTo(const bfrost::Vec3& direction);
    bfrost::f32 PitchTo(const bfrost::Vec3& direction);
    bfrost::f32 WrapAngle(bfrost::f32 angle);

}  // namespace rimerun
