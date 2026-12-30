#include "race/ghost.h"

#include <algorithm>

namespace rimerun
{
    using bfrost::f32;

    namespace
    {
        constexpr f32 SAMPLE_SECONDS = 0.05F;
        constexpr bfrost::usize EXPECTED_SAMPLES = 4096;
    }  // namespace

    Ghost::Ghost()
    {
        Current.reserve(EXPECTED_SAMPLES);
        Best.reserve(EXPECTED_SAMPLES);
    }

    void Ghost::Record(f32 seconds, const GhostPose& pose)
    {
        if (!Current.empty() && seconds < Current.back().Seconds)
        {
            Current.clear();
        }

        if (Current.empty() || seconds >= Current.back().Seconds + SAMPLE_SECONDS)
        {
            Current.push_back({seconds, pose});
        }
    }

    void Ghost::Finish(f32 seconds, const GhostPose& pose, bool isBest)
    {
        if (Current.empty())
        {
            return;
        }

        Current.push_back({seconds, pose});
        if (isBest)
        {
            Best.swap(Current);
        }

        Current.clear();
    }

    std::optional<GhostPose> Ghost::At(f32 seconds) const
    {
        const auto next = std::ranges::lower_bound(Best, seconds, {}, &Sample::Seconds);
        if (next == Best.end())
        {
            return std::nullopt;
        }

        if (next == Best.begin())
        {
            return next->Pose;
        }

        const Sample& before = *(next - 1);
        const f32 part = (seconds - before.Seconds) / (next->Seconds - before.Seconds);
        return GhostPose{glm::mix(before.Pose.Position, next->Pose.Position, part),
                         glm::slerp(before.Pose.Attitude, next->Pose.Attitude, part)};
    }

}  // namespace rimerun
