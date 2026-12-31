#include "view/landTiles.h"

#include "flight/terrain.h"

#include <algorithm>
#include <cmath>
#include <format>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec2;
    using bfrost::Vec3;

    namespace
    {
        constexpr int ACROSS = static_cast<int>(MAP_HALF * 2.0F / TILE);
        constexpr f32 REACH = TILE * 0.71F + 30.0F;
        constexpr f32 SIGHT = 4200.0F;
        constexpr f32 WIDEST_SCREEN = 2.4F;
        constexpr f32 STEEPEST = 0.35F;

        int Column(f32 at)
        {
            return std::clamp(static_cast<int>((at + MAP_HALF) / TILE), 0, ACROSS - 1);
        }

        bool IsInView(const bfrost::renderer::Camera& camera, Vec2 away)
        {
            const Vec3 look = glm::normalize(camera.Target - camera.Position);
            const f32 flat = glm::length(Vec2{look.x, look.z});
            if (flat < STEEPEST)
            {
                return true;
            }

            const Vec2 ahead = Vec2{look.x, look.z} / flat;
            const f32 spread = std::atan(std::tan(glm::radians(camera.FieldOfView) * 0.5F) * WIDEST_SCREEN / flat);
            const f32 along = glm::dot(away, ahead);
            const f32 beside = std::abs(away.x * ahead.y - away.y * ahead.x);
            return beside * std::cos(spread) - along * std::sin(spread) <= REACH;
        }
    }  // namespace

    std::vector<LandTile> SplitIntoTiles(const Model& land)
    {
        std::vector<LandTile> grid(static_cast<usize>(ACROSS * ACROSS));
        for (usize first = 0; first + 2 < land.Corners.size(); first += 3)
        {
            const Vec3 middle = (land.Corners[first] + land.Corners[first + 1] + land.Corners[first + 2]) / 3.0F;
            const int column = Column(middle.x);
            const int row = Column(middle.z);
            LandTile& tile = grid[static_cast<usize>(row * ACROSS + column)];
            tile.Centre = Vec2{static_cast<f32>(column), static_cast<f32>(row)} * TILE + Vec2{TILE * 0.5F - MAP_HALF};
            for (usize corner = first; corner < first + 3; ++corner)
            {
                tile.Shape.Corners.push_back(land.Corners[corner]);
                tile.Shape.Tints.push_back(land.Tints[corner]);
            }
        }

        std::erase_if(grid, [](const LandTile& tile) { return tile.Shape.Corners.empty(); });
        return grid;
    }

    Sight SightOf(const bfrost::renderer::Camera& camera, Vec2 centre)
    {
        const Vec2 away = centre - Vec2{camera.Position.x, camera.Position.z};
        const f32 distance = glm::length(away) - REACH;
        if (distance > SIGHT || (distance > REACH && !IsInView(camera, away)))
        {
            return Sight::Hidden;
        }

        return distance < NEAR_LAND ? Sight::Near : Sight::Far;
    }

    void LandTiles::Add(bfrost::application::GameContext& context, Model land, Sight shown)
    {
        std::vector<LandTile> tiles = SplitIntoTiles(land);
        land = Model{};
        for (LandTile& tile : tiles)
        {
            const bfrost::world::EntityId entity = context.World.Create();
            context.World.Add<bfrost::Transform>(entity, {});
            context.World.Add<bfrost::world::Name>(entity, {std::format("Land tile {}", Tiles.size() + 1)});
            context.World.Add<bfrost::world::Shape>(
                entity, {.Tint = {}, .Model = context.Models.Add(tile.Shape.Corners, tile.Shape.Tints)});
            Tiles.push_back({.Entity = entity, .Centre = tile.Centre, .Shown = shown});
            tile.Shape = Model{};
        }
    }

    void LandTiles::Show(bfrost::world::World& world, const bfrost::renderer::Camera& camera) const
    {
        for (const Placed& tile : Tiles)
        {
            world.Find<bfrost::world::Shape>(tile.Entity)->IsHidden = SightOf(camera, tile.Centre) != tile.Shown;
        }
    }

}  // namespace rimerun
