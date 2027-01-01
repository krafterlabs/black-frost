#pragma once

#include "flight/flight.h"
#include "flight/terrain.h"

#include <engine.h>

namespace rimerun
{

    void DriftAlongValley(bfrost::renderer::Camera& camera, bfrost::f32 seconds);
    bfrost::Vec3 CockpitEye(const Flight& jet);
    void ShakeView(bfrost::renderer::Camera& camera, bfrost::f32 amount, bfrost::f32 time);

    class ChaseCamera
    {
    public:
        void Update(bfrost::renderer::Camera& camera, const Flight& jet, const Terrain& land, bfrost::f32 seconds);

        void ToggleCockpit()
        {
            IsInCockpit = !IsInCockpit;
        }

        bool IsCockpit() const
        {
            return IsInCockpit;
        }

    private:
        bfrost::Vec3 Behind{0.0F, 0.0F, -1.0F};
        bool IsInCockpit = false;
    };

}  // namespace rimerun
