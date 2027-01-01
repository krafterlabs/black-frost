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

        constexpr f32 BRAKE_TURN = 1.5F;
        constexpr f32 THROTTLE_RATE = 0.6F;
        constexpr f32 GRAVITY_PULL = 45.0F;
        constexpr f32 MANOEUVRE_PULL = 15.0F;
        constexpr f32 LOOP_RATE = 1.4F;
        constexpr f32 ROLL_SECONDS = 1.1F;
        constexpr f32 ROLL_SLIDE = 45.0F;
        constexpr f32 HALF_TURN = std::numbers::pi_v<f32>;
        constexpr f32 WING = 3.0F;

        f32 Approach(f32 from, f32 to, f32 rate, f32 seconds)
        {
            return to + (from - to) * std::exp(-rate * seconds);
        }
    }  // namespace

    bool IsHeadingForImpact(const Flight& jet, const Terrain& terrain)
    {
        const Vec3 way = Forward(jet.Attitude()) * jet.Speed();
        for (const f32 seconds : {0.5F, 1.0F, 1.5F, 2.0F})
        {
            const Vec3 at = jet.Now().Position + way * seconds;
            if (at.y < terrain.Surface(at.x, at.z))
            {
                return true;
            }
        }

        return false;
    }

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
        IsAirbraking = false;
        Acting = Manoeuvre::None;
        Done = 0.0F;
        Spin = 0.0F;
        Power = 0.5F;
    }

    Quat Flight::Attitude() const
    {
        return glm::angleAxis(-Current.Heading, Vec3{0.0F, 1.0F, 0.0F}) *
               glm::angleAxis(Current.Pitch, Vec3{1.0F, 0.0F, 0.0F}) *
               glm::angleAxis(-(Bank + Spin), Vec3{0.0F, 0.0F, 1.0F});
    }

    void Flight::Steer(const Controls& controls, f32 seconds)
    {
        const f32 limit = controls.IsBraking ? TURN_RATE * BRAKE_TURN : TURN_RATE;
        AimHeading += controls.Turn * limit * 1.3F * seconds + controls.Aim.x * MOUSE_RATE;
        AimPitch += controls.Climb * PITCH_RATE * 1.3F * seconds - controls.Aim.y * MOUSE_RATE;
        const bfrost::Vec2 place{Current.Position.x, Current.Position.z};
        if (std::max(std::abs(place.x), std::abs(place.y)) > MAP_HALF)
        {
            AimHeading = HeadingTo({-place.x, 0.0F, -place.y});
        }

        const f32 lead = std::clamp(WrapAngle(AimHeading - Current.Heading), -AIM_LEAD, AIM_LEAD);
        AimHeading = Current.Heading + lead;
        AimPitch = std::clamp(AimPitch, -PITCH_LIMIT, PITCH_LIMIT);

        const f32 turn = std::clamp(lead * 3.0F, -limit, limit);
        Current.Heading = WrapAngle(Current.Heading + turn * seconds);
        AimHeading = Current.Heading + WrapAngle(AimHeading - Current.Heading);
        const f32 pitch = std::clamp((AimPitch - Current.Pitch) * 3.0F, -PITCH_RATE, PITCH_RATE);
        Current.Pitch += pitch * seconds;
        Bank = Approach(Bank, std::clamp(turn * 1.1F + controls.Roll * 1.5F, -1.5F, 1.5F), 5.0F, seconds);
    }

    void Flight::Burn(const Controls& controls, f32 height, f32 seconds)
    {
        const f32 needed = IsAfterburning ? BOOST_KEEP : BOOST_START;
        IsAfterburning = controls.IsBoosting && Meter > needed;
        IsAirbraking = controls.IsBraking && !IsAfterburning;
        Power = std::clamp(Power + controls.Throttle * THROTTLE_RATE * seconds, 0.0F, 1.0F);
        const f32 set = Power < 0.5F ? glm::mix(SLOW_SPEED, CRUISE_SPEED, Power * 2.0F)
                                     : glm::mix(CRUISE_SPEED, FAST_SPEED, Power * 2.0F - 1.0F);
        const f32 chosen = IsAfterburning ? BOOST_SPEED : (IsAirbraking ? BRAKE_SPEED : set);
        const f32 pull = Acting == Manoeuvre::None ? GRAVITY_PULL : MANOEUVRE_PULL;
        const f32 wanted = std::max(chosen - std::sin(Current.Pitch) * pull, STALL_SPEED);
        Velocity = Approach(Velocity, wanted, IsAirbraking ? 2.4F : 1.6F, seconds);
        const f32 refill = height < LOW_HEIGHT ? 0.3F : 0.04F;
        Meter = std::clamp(Meter + (IsAfterburning ? -0.25F : refill) * seconds, 0.0F, 1.0F);
    }

    void Flight::Begin(const Controls& controls)
    {
        if (controls.IsRolling)
        {
            Acting = Manoeuvre::BarrelRoll;
            Side = controls.Roll + controls.Turn < 0.0F ? -1.0F : 1.0F;
        }
        else if (controls.IsLooping || controls.IsReversing)
        {
            Acting = controls.IsLooping ? Manoeuvre::Loop : Manoeuvre::Reversal;
            Bank = 0.0F;
        }
        else
        {
            return;
        }

        Done = 0.0F;
        EntryPitch = Current.Pitch;
    }

    void Flight::Perform(f32 seconds)
    {
        if (Acting == Manoeuvre::BarrelRoll)
        {
            Done += seconds;
            const f32 part = std::min(Done / ROLL_SECONDS, 1.0F);
            Spin = Side * glm::smoothstep(0.0F, 1.0F, part) * 2.0F * HALF_TURN;
            const bfrost::Vec3 right{std::cos(Current.Heading), 0.0F, std::sin(Current.Heading)};
            Current.Position += right * (Side * ROLL_SLIDE * std::sin(part * HALF_TURN) * seconds);
            if (part >= 1.0F)
            {
                Acting = Manoeuvre::None;
                Spin = 0.0F;
            }

            return;
        }

        const f32 whole = Acting == Manoeuvre::Loop ? 2.0F * HALF_TURN : HALF_TURN - EntryPitch;
        Done = std::min(Done + LOOP_RATE * seconds, whole);
        Current.Pitch = EntryPitch + Done;
        if (Done < whole)
        {
            return;
        }

        if (Acting == Manoeuvre::Loop)
        {
            Current.Pitch = EntryPitch;
        }
        else
        {
            Current.Heading = WrapAngle(Current.Heading + HALF_TURN);
            Current.Pitch = 0.0F;
            Bank = HALF_TURN;
        }

        Acting = Manoeuvre::None;
        AimHeading = Current.Heading;
        AimPitch = Current.Pitch;
    }

    void Flight::Step(const Controls& controls, const Terrain& terrain, f32 seconds, const Obstacles* obstacles)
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
        if (Acting == Manoeuvre::None)
        {
            Begin(controls);
        }

        if (Acting == Manoeuvre::Loop || Acting == Manoeuvre::Reversal)
        {
            Perform(seconds);
        }
        else
        {
            Steer(controls, seconds);
            if (Acting == Manoeuvre::BarrelRoll)
            {
                Perform(seconds);
            }
        }

        Burn(controls, height, seconds);
        Current.Position += Forward(Attitude()) * Velocity * seconds;

        const f32 ground = terrain.Surface(at.x, at.z);
        if (at.y < ground + CLEARANCE || (obstacles != nullptr && obstacles->Hits(at, WING)))
        {
            CrashTime = std::max(ToTicks(seconds), Ticks{1});
            return;
        }

        SinceSafe += ToTicks(seconds);
        if (SinceSafe >= SAFE_TIME && at.y > ground + LOW_HEIGHT && Current.Pitch > -0.1F && Current.Pitch < 0.5F &&
            Acting == Manoeuvre::None)
        {
            Safe = {at, Current.Heading, 0.0F};
            SinceSafe = Ticks::zero();
        }
    }

}  // namespace rimerun
