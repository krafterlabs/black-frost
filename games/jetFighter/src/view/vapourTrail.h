#pragma once

#include "flight/flight.h"

#include <engine.h>

#include <array>

namespace rimerun
{

    class VapourTrail
    {
    public:
        void Start(bfrost::scene::World& world);
        void Update(bfrost::scene::World& world, const Flight& jet, bfrost::f32 seconds);

    private:
        static constexpr bfrost::usize PIECES = 6;

        struct Wing
        {
        public:
            bfrost::f32 Side = 0.0F;
            bfrost::Vec3 Last{0.0F};
            std::array<bfrost::scene::EntityId, PIECES> Pieces{};
        };

    private:
        std::array<Wing, 2> Wings{{{.Side = -5.6F}, {.Side = 5.6F}}};
        bfrost::usize Next = 0;
    };

}  // namespace rimerun
