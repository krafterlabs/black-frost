#pragma once

#include "combat/sortie.h"

#include <renderer/renderer.h>

#include <array>
#include <optional>

namespace rimerun
{

    constexpr bfrost::usize TAPE_MARKS = 24;
    constexpr bfrost::u32 HULL_SEGMENTS = 20;

    struct TapeMark
    {
    public:
        bfrost::f32 Offset = 0.0F;
        bfrost::u32 Degrees = 0;
        bool IsMajor = false;
        bool IsLabelled = false;
    };

    std::array<TapeMark, TAPE_MARKS> HeadingTape(bfrost::f32 heading);
    bfrost::Vec2 RadarBlip(bfrost::Vec3 own, bfrost::f32 heading, bfrost::Vec3 target, bfrost::f32 range);
    bfrost::u32 ClockPosition(bfrost::Vec3 own, bfrost::f32 heading, bfrost::Vec3 target);
    bfrost::u32 HullSegments(bfrost::f32 health);
    char RankOf(const Sortie& sortie);
    std::optional<bfrost::Vec2> RowsFromCentre(const bfrost::renderer::Camera& camera, bfrost::Vec3 point);

}  // namespace rimerun
