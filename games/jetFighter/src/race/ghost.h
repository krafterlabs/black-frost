#pragma once

#include <math/types/types.h>

#include <optional>
#include <vector>

namespace rimerun
{

    struct GhostPose
    {
    public:
        bfrost::Vec3 Position{0.0F};
        bfrost::Quat Attitude{1.0F, 0.0F, 0.0F, 0.0F};
    };

    class Ghost
    {
    public:
        Ghost();

        void Record(bfrost::f32 seconds, const GhostPose& pose);
        void Finish(bfrost::f32 seconds, const GhostPose& pose, bool isBest);
        std::optional<GhostPose> At(bfrost::f32 seconds) const;

    private:
        struct Sample
        {
        public:
            bfrost::f32 Seconds = 0.0F;
            GhostPose Pose;
        };

    private:
        std::vector<Sample> Current;
        std::vector<Sample> Best;
    };

}  // namespace rimerun
