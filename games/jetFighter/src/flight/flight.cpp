#include "flight.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::Quat;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 TURN_RATE = 1.0F;
        constexpr f32 PITCH_RATE = 0.9F;
        constexpr f32 MOUSE_RATE = 0.0025F;
        constexpr f32 AIM_LEAD = 0.7F;
        constexpr f32 PITCH_LIMIT = 1.3F;
        constexpr f32 CLEARANCE = 2.0F;
        constexpr Ticks SAFE_TIME = std::chrono::seconds(3);
        constexpr f32 BOOST_START = 0.2F;
        constexpr f32 BOOST_KEEP = 0.02F;

        f32 Approach(f32 from, f32 to, f32 rate, f32 seconds)
        {
            return to + (from - to) * std::exp(-rate * seconds);
        }
    }  // namespace

    Vec3 Forward(const Quat& attitude)
    {
        return attitude * Vec3{0.0F, 0.0F, -1.0F};
    }

    f32 HeadingTo(const Vec3& direction)
    {
        return std::atan2(direction.x, -direction.z);
    }

    f32 PitchTo(const Vec3& direction)
    {
        return std::atan2(direction.y, std::hypot(direction.x, direction.z));
    }

    f32 WrapAngle(f32 angle)
    {
        return std::remainder(angle, 2.0F * std::numbers::pi_v<f32>);
    }

    void Flight::Reset(const Pose& pose)
    {
        Current = pose;
        Safe = pose;
        AimHeading = pose.Heading;
        AimPitch = pose.Pitch;
        Bank = 0.0F;
        Velocity = CRUISE_SPEED;
        Meter = 1.0F;
        CrashTime = Ticks::zero();
        SinceSafe = Ticks::zero();
        IsAfterburning = false;
    }

    Quat Flight::Attitude() const
    {
        return glm::angleAxis(-Current.Heading, Vec3{0.0F, 1.0F, 0.0F}) *
               glm::angleAxis(Current.Pitch, Vec3{1.0F, 0.0F, 0.0F}) * glm::angleAxis(-Bank, Vec3{0.0F, 0.0F, 1.0F});
    }

    void Flight::Steer(const Controls& controls, f32 seconds)
    {
        AimHeading += controls.Turn * TURN_RATE * 1.3F * seconds + controls.Aim.x * MOUSE_RATE;
        AimPitch += controls.Climb * PITCH_RATE * 1.3F * seconds - controls.Aim.y * MOUSE_RATE;
        const bfrost::Vec2 place{Current.Position.x, Current.Position.z};
        if (std::max(std::abs(place.x), std::abs(place.y)) > MAP_HALF)
        {
            AimHeading = HeadingTo({-place.x, 0.0F, -place.y});
        }

        const f32 lead = std::clamp(WrapAngle(AimHeading - Current.Heading), -AIM_LEAD, AIM_LEAD);
        AimHeading = Current.Heading + lead;
        AimPitch = std::clamp(AimPitch, -PITCH_LIMIT, PITCH_LIMIT);

        const f32 turn = std::clamp(lead * 3.0F, -TURN_RATE, TURN_RATE);
        Current.Heading = WrapAngle(Current.Heading + turn * seconds);
        AimHeading = Current.Heading + WrapAngle(AimHeading - Current.Heading);
        const f32 pitch = std::clamp((AimPitch - Current.Pitch) * 3.0F, -PITCH_RATE, PITCH_RATE);
        Current.Pitch += pitch * seconds;
        Bank = Approach(Bank, std::clamp(turn * 1.1F + controls.Roll * 1.5F, -1.5F, 1.5F), 5.0F, seconds);
    }

    void Flight::Throttle(const Controls& controls, f32 height, f32 seconds)
    {
        const f32 needed = IsAfterburning ? BOOST_KEEP : BOOST_START;
        IsAfterburning = controls.IsBoosting && Meter > needed;
        const f32 wanted = IsAfterburning ? BOOST_SPEED : (controls.IsBraking ? BRAKE_SPEED : CRUISE_SPEED);
        Velocity = Approach(Velocity, wanted, 1.6F, seconds);
        const f32 refill = height < LOW_HEIGHT ? 0.3F : 0.04F;
        Meter = std::clamp(Meter + (IsAfterburning ? -0.25F : refill) * seconds, 0.0F, 1.0F);
    }

    void Flight::Step(const Controls& controls, const Terrain& terrain, f32 seconds)
    {
        if (IsCrashed())
        {
            CrashTime += ToTicks(seconds);
            if (CrashTime >= ToTicks(RESPAWN_SECONDS))
            {
                Pose back = Safe;
                back.Position.y += LOW_HEIGHT;
                Reset(back);
            }

            return;
        }

        const Vec3& at = Current.Position;
        const f32 height = at.y - terrain.Surface(at.x, at.z);
        Steer(controls, seconds);
        Throttle(controls, height, seconds);
        Current.Position += Forward(Attitude()) * Velocity * seconds;

        const f32 ground = terrain.Surface(at.x, at.z);
        if (at.y < ground + CLEARANCE)
        {
            CrashTime = std::max(ToTicks(seconds), Ticks{1});
            return;
        }

        SinceSafe += ToTicks(seconds);
        if (SinceSafe >= SAFE_TIME && at.y > ground + LOW_HEIGHT && Current.Pitch > -0.1F)
        {
            Safe = {at, Current.Heading, 0.0F};
            SinceSafe = Ticks::zero();
        }
    }

}  // namespace rimerun
