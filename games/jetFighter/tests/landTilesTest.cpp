#include "view/landTiles.h"

#include <doctest/doctest.h>

namespace
{
    using bfrost::Vec2;
    using rimerun::Sight;
    using rimerun::SightOf;

    bfrost::renderer::Camera Looking(bfrost::Vec3 target)
    {
        return {.Position = {0.0F, 100.0F, 0.0F}, .Target = target};
    }

    TEST_CASE("TilesAheadAreSeenAndTilesBehindAreNot")
    {
        const bfrost::renderer::Camera camera = Looking({0.0F, 100.0F, -10.0F});

        const Sight near = SightOf(camera, Vec2{0.0F, -600.0F});
        const Sight far = SightOf(camera, Vec2{0.0F, -2200.0F});
        const Sight behind = SightOf(camera, Vec2{0.0F, 1400.0F});
        const Sight beyond = SightOf(camera, Vec2{0.0F, -5000.0F});

        CHECK(near == Sight::Near);
        CHECK(far == Sight::Far);
        CHECK(behind == Sight::Hidden);
        CHECK(beyond == Sight::Hidden);
    }

    TEST_CASE("TilesUnderTheCameraStayWhenItLooksStraightDown")
    {
        const bfrost::renderer::Camera camera = Looking({0.0F, 0.0F, -1.0F});

        const Sight behind = SightOf(camera, Vec2{0.0F, 900.0F});

        CHECK(behind != Sight::Hidden);
    }

    TEST_CASE("TilesKeepEveryTriangleOfTheLandOnce")
    {
        rimerun::Model land;
        for (const bfrost::f32 x : {-3000.0F, 10.0F, 3000.0F})
        {
            land.Corners.insert(land.Corners.end(), {{x, 0.0F, 0.0F}, {x + 1.0F, 0.0F, 0.0F}, {x, 0.0F, 1.0F}});
            land.Tints.insert(land.Tints.end(), 3, bfrost::Color{});
        }

        const std::vector<rimerun::LandTile> tiles = rimerun::SplitIntoTiles(land);

        REQUIRE(tiles.size() == 3);
        CHECK(tiles[1].Shape.Corners.size() == 3);
        CHECK(tiles[1].Centre == Vec2{200.0F, 200.0F});
    }

    TEST_CASE("TilesOfNoLandAreNone")
    {
        const rimerun::Model land;

        const std::vector<rimerun::LandTile> tiles = rimerun::SplitIntoTiles(land);

        CHECK(tiles.empty());
    }
}  // namespace
