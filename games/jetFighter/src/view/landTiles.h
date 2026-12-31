#pragma once

#include "view/shapes.h"

#include <engine.h>

#include <vector>

namespace rimerun
{

    constexpr bfrost::f32 TILE = 400.0F;
    constexpr bfrost::f32 NEAR_LAND = 800.0F;

    struct LandTile
    {
    public:
        bfrost::Vec2 Centre{0.0F};
        Model Shape;
    };

    enum class Sight
    {
        Hidden,
        Near,
        Far
    };

    std::vector<LandTile> SplitIntoTiles(const Model& land);
    Sight SightOf(const bfrost::renderer::Camera& camera, bfrost::Vec2 centre);

    class LandTiles
    {
    public:
        void Start(bfrost::application::GameContext& context, const Model& detailed, const Model& simple);
        void Show(bfrost::world::World& world, const bfrost::renderer::Camera& camera) const;

    private:
        struct Placed
        {
        public:
            bfrost::world::EntityId Entity{};
            bfrost::Vec2 Centre{0.0F};
            Sight Shown = Sight::Near;
        };

    private:
        std::vector<Placed> Tiles;
    };

}  // namespace rimerun
