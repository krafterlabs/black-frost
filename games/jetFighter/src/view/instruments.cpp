#include "view/instruments.h"

#include "flight/flight.h"

#include <application/hud.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::Vec2;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 MARK_DEGREES = 5.0F;
        constexpr f32 TURN = 2.0F * std::numbers::pi_v<f32>;

        f32 Bearing(Vec3 own, f32 heading, Vec3 target)
        {
            return WrapAngle(HeadingTo(target - own) - heading);
        }
    }  // namespace

    std::array<TapeMark, TAPE_MARKS> HeadingTape(f32 heading)
    {
        const f32 degrees = heading * 180.0F / std::numbers::pi_v<f32>;
        const f32 first = std::ceil((degrees / MARK_DEGREES) - static_cast<f32>(TAPE_MARKS / 2));
        std::array<TapeMark, TAPE_MARKS> marks{};
        for (bfrost::usize at = 0; at < marks.size(); ++at)
        {
            const f32 step = first + static_cast<f32>(at);
            const f32 wrapped = std::fmod(std::fmod(step * MARK_DEGREES, 360.0F) + 360.0F, 360.0F);
            const u32 mark = static_cast<u32>(std::lround(wrapped));
            marks[at] = {step - degrees / MARK_DEGREES, mark, mark % 15U == 0, mark % 30U == 0};
        }

        return marks;
    }

    Vec2 RadarBlip(Vec3 own, f32 heading, Vec3 target, f32 range)
    {
        const f32 distance = std::hypot(target.x - own.x, target.z - own.z) / range;
        const f32 bearing = Bearing(own, heading, target);
        const Vec2 at{std::sin(bearing) * distance, -std::cos(bearing) * distance};
        return glm::clamp(at, Vec2{-1.0F}, Vec2{1.0F});
    }

    u32 ClockPosition(Vec3 own, f32 heading, Vec3 target)
    {
        const long hour = std::lround(Bearing(own, heading, target) / TURN * 12.0F);
        return static_cast<u32>((hour + 11) % 12) + 1U;
    }

    u32 HullSegments(f32 health)
    {
        const f32 part = std::clamp(health / FULL_HEALTH, 0.0F, 1.0F);
        return static_cast<u32>(std::ceil(part * static_cast<f32>(HULL_SEGMENTS)));
    }

    std::optional<Vec2> RowsFromCentre(const bfrost::renderer::Camera& camera, Vec3 point)
    {
        const Vec3 ahead = glm::normalize(camera.Target - camera.Position);
        const Vec3 right = glm::normalize(glm::cross(ahead, camera.Up));
        const Vec3 up = glm::cross(right, ahead);
        const Vec3 away = point - camera.Position;
        const f32 depth = glm::dot(away, ahead);
        if (depth <= 1.0F)
        {
            return std::nullopt;
        }

        const f32 rows = bfrost::application::Hud::ROWS * 0.5F / std::tan(glm::radians(camera.FieldOfView) * 0.5F);
        return Vec2{glm::dot(away, right), -glm::dot(away, up)} * (rows / depth);
    }

    char RankOf(const Sortie& sortie)
    {
        if (sortie.Result != Outcome::Won)
        {
            return 'D';
        }

        if (sortie.Health >= 90.0F)
        {
            return 'S';
        }

        if (sortie.Health >= 70.0F)
        {
            return 'A';
        }

        return sortie.Health >= 40.0F ? 'B' : 'C';
    }

}  // namespace rimerun
