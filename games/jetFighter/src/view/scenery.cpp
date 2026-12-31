#include "view/scenery.h"

#include <algorithm>
#include <cmath>

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::Vec2;
    using bfrost::Vec3;

    namespace
    {
        constexpr f32 THICKEST = 8.0F;
        constexpr f32 SHORE = 4.0F;
        constexpr f32 TREE_LINE = 260.0F;
        constexpr f32 SHRUB_LINE = 330.0F;
        constexpr f32 CLEARANCE = 40.0F;
        constexpr f32 GROVE = 210.0F;
        constexpr f32 STEEP = 1.1F;
        constexpr f32 SHEER = 1.35F;
        constexpr f32 DETAIL_REACH = 320.0F;
        constexpr f32 MODEL_SIZE = 10.0F;
        constexpr f32 TREE_GIRTH = 0.14F;
        constexpr int BUSHES = 4;
        constexpr f32 BUSH_REACH = 220.0F;
        constexpr f32 TRAIL_WIDTH = 6.0F;

        f32 Patch(f32 x, f32 z, f32 scale, int salt)
        {
            const Vec2 at{x / scale, z / scale};
            const Vec2 base = glm::floor(at);
            const Vec2 part = glm::smoothstep(Vec2{0.0F}, Vec2{1.0F}, at - base);
            const int column = static_cast<int>(base.x);
            const int row = static_cast<int>(base.y);
            const f32 near = glm::mix(Chance(column, row, salt), Chance(column + 1, row, salt), part.x);
            const f32 far = glm::mix(Chance(column, row + 1, salt), Chance(column + 1, row + 1, salt), part.x);
            return glm::mix(near, far, part.y);
        }

        f32 SizeOf(Plant plant, f32 pick)
        {
            switch (plant)
            {
            case Plant::Spruce:
            case Plant::Pine:
                return 13.0F + pick * 11.0F;
            case Plant::Birch:
                return 11.0F + pick * 7.0F;
            case Plant::Shrub:
                return 6.0F + pick * 5.0F;
            case Plant::Rock:
                return 5.0F + pick * pick * 14.0F;
            case Plant::None:
                break;
            }

            return 0.0F;
        }

        Prop PropOf(Plant plant, f32 pick)
        {
            const bool isFirst = pick < 0.5F;
            switch (plant)
            {
            case Plant::Spruce:
                return isFirst ? Prop::SpruceA : Prop::SpruceB;
            case Plant::Pine:
                return Prop::Pine;
            case Plant::Birch:
                return pick > 0.6F ? Prop::BirchRust : Prop::BirchGold;
            case Plant::Shrub:
                return Prop::Shrub;
            case Plant::Rock:
                return isFirst ? Prop::RockA : Prop::RockB;
            case Plant::None:
                break;
            }

            return Prop::Count;
        }

        bool IsTaken(std::span<const Vec3> clearings, f32 x, f32 z)
        {
            const f32 fromTrail = std::abs(std::abs(x - Terrain::ChannelCentre(z)) - Terrain::TrailOffset(z));
            return fromTrail < TRAIL_WIDTH ||
                   std::ranges::any_of(
                       clearings, [x, z](const Vec3& at) { return glm::length(Vec2{x - at.x, z - at.z}) < CLEARANCE; });
        }

        void Soften(Model& model, bfrost::usize first)
        {
            for (Color& tint : std::span(model.Tints).subspan(first))
            {
                tint.A = FOLIAGE_MARK;
            }
        }

        void AddBushes(Model& model, const Terrain& terrain, const Kit& kit, std::span<const Vec3> clearings,
                       const Cell& cell)
        {
            for (int bush = 0; bush < BUSHES && cell.Slope < STEEP; ++bush)
            {
                const f32 x = cell.Corner.x + Chance(cell.Column, cell.Row, bush * 5 + 201) * cell.Size;
                const f32 z = cell.Corner.z + Chance(cell.Column, cell.Row, bush * 5 + 202) * cell.Size;
                const f32 height = terrain.Height(x, z);
                if (height < SHORE || std::abs(x - Terrain::ChannelCentre(z)) > BUSH_REACH || IsTaken(clearings, x, z))
                {
                    continue;
                }

                const f32 grown = Chance(cell.Column, cell.Row, bush + 241);
                const bfrost::usize first = model.Tints.size();
                const Vec3 foot{x, height - 0.5F, z};
                const f32 size = 4.0F + grown * 4.0F;
                if (!Stamp(model, kit,
                           {.Of = Prop::Shrub,
                            .Foot = foot,
                            .Yaw = grown * 6.3F,
                            .Scale = size / MODEL_SIZE,
                            .Light = 0.75F + grown * 0.4F}))
                {
                    AddPlant(model, Plant::Shrub, foot, size, grown);
                }

                Soften(model, first);
            }
        }
    }  // namespace

    f32 Chance(int x, int z, int salt)
    {
        u32 hash = static_cast<u32>(x) * 0x9E3779B1U ^ static_cast<u32>(z) * 0x85EBCA77U ^ static_cast<u32>(salt);
        hash = (hash ^ (hash >> 16U)) * 0x2C1B3C6DU;
        return static_cast<f32>((hash >> 8U) % 1000U) / 1000.0F;
    }

    Color Shade(Color tint, f32 by)
    {
        const auto scale = [by](bfrost::u8 value)
        {
            return static_cast<bfrost::u8>(std::clamp(static_cast<f32>(value) * by, 0.0F, 255.0F));
        };

        return {scale(tint.R), scale(tint.G), scale(tint.B), tint.A};
    }

    Color TerrainTint(const Vec3& place, const Vec3& normal)
    {
        const auto pack = [](f32 value)
        {
            return static_cast<bfrost::u8>(std::lround(std::clamp(value, 0.0F, 1.0F) * 255.0F));
        };

        return {pack(normal.x * 0.5F + 0.5F), pack(normal.z * 0.5F + 0.5F), pack(Patch(place.x, place.z, 130.0F, 7)),
                TERRAIN_MARK};
    }

    Plant ChoosePlant(const Site& site)
    {
        if (site.Height < SHORE || site.Slope > SHEER)
        {
            return Plant::None;
        }

        if (site.Height > SHRUB_LINE || site.Slope > STEEP)
        {
            return site.Pick > 0.9F ? Plant::Rock : Plant::None;
        }

        if (site.Cover < 0.35F)
        {
            if (site.Pick > 0.93F)
            {
                return Plant::Shrub;
            }

            return site.Pick < 0.04F ? Plant::Rock : Plant::None;
        }

        if (site.Height > TREE_LINE)
        {
            return site.Pick < 0.5F ? Plant::Shrub : Plant::None;
        }

        const bool isShore = site.Height < 30.0F;
        if (site.Pick < (isShore ? 0.1F : 0.5F))
        {
            return Plant::Spruce;
        }

        if (site.Pick < (isShore ? 0.3F : 0.76F))
        {
            return Plant::Pine;
        }

        if (site.Pick < (isShore ? 0.7F : 0.86F))
        {
            return Plant::Birch;
        }

        return site.Pick < 0.97F ? Plant::Shrub : Plant::Rock;
    }

    void Grow(Model& model, const Terrain& terrain, const Kit& kit, std::span<const Vec3> clearings, const Cell& cell,
              std::vector<Obstacle>* solids)
    {
        const f32 middle = cell.Size * 0.5F;
        const Vec2 centre{cell.Corner.x + middle, cell.Corner.z + middle};
        const f32 grove =
            Patch(centre.x, centre.y, GROVE, 5) * 0.7F + Patch(centre.x, centre.y, GROVE * 0.3F, 9) * 0.3F;
        const f32 cover = glm::smoothstep(0.32F, 0.62F, grove);
        const int attempts = 1 + static_cast<int>(cover * THICKEST);
        for (int attempt = 0; attempt < attempts; ++attempt)
        {
            const f32 x = cell.Corner.x + Chance(cell.Column, cell.Row, attempt * 3 + 1) * cell.Size;
            const f32 z = cell.Corner.z + Chance(cell.Column, cell.Row, attempt * 3 + 2) * cell.Size;
            const f32 height = terrain.Height(x, z);
            if (height < SHORE || IsTaken(clearings, x, z))
            {
                continue;
            }

            const f32 ragged = (Patch(x, z, 90.0F, 3) - 0.5F) * std::min(height, 50.0F);
            const f32 pick = Chance(cell.Column, cell.Row, attempt * 3 + 3);
            const Plant plant =
                ChoosePlant({.Height = height + ragged, .Slope = cell.Slope, .Cover = cover, .Pick = pick});
            const f32 grown = Chance(cell.Column, cell.Row, attempt + 141);
            const f32 stunted = glm::clamp(1.0F - (height - 90.0F) / 220.0F, 0.5F, 1.0F);
            const Vec3 foot{x, height - 1.0F, z};
            const f32 size = SizeOf(plant, grown) * stunted;
            const bool isNear = std::abs(x - Terrain::ChannelCentre(z)) < DETAIL_REACH;
            const Placement placed{.Of = PropOf(plant, grown),
                                   .Foot = foot,
                                   .Yaw = grown * 6.3F,
                                   .Scale = size / MODEL_SIZE,
                                   .Light = 0.85F + grown * 0.3F};
            const bfrost::usize first = model.Tints.size();
            if (!isNear || plant == Plant::None || !Stamp(model, kit, placed))
            {
                AddPlant(model, plant, foot, size, grown);
            }

            if (plant != Plant::Rock)
            {
                Soften(model, first);
            }

            const bool isTree = plant == Plant::Spruce || plant == Plant::Pine || plant == Plant::Birch;
            if (isTree && solids != nullptr)
            {
                solids->push_back({foot, size * TREE_GIRTH, size});
            }
        }

        AddBushes(model, terrain, kit, clearings, cell);
    }

}  // namespace rimerun
