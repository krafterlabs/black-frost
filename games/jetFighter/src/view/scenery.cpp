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
        constexpr f32 THICKEST = 6.0F;
        constexpr f32 SHORE = 4.0F;
        constexpr f32 TREE_LINE = 175.0F;
        constexpr f32 SHRUB_LINE = 230.0F;
        constexpr f32 SNOW_LINE = 250.0F;
        constexpr f32 CLEARANCE = 40.0F;
        constexpr f32 GROVE = 210.0F;
        constexpr f32 STEEP = 0.95F;
        constexpr f32 SHEER = 1.25F;
        constexpr f32 DETAIL_REACH = 320.0F;
        constexpr f32 MODEL_SIZE = 10.0F;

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

    Color GroundTint(const Vec3& middle, f32 up, f32 chance)
    {
        const f32 height = middle.y;
        const f32 patch = Patch(middle.x, middle.z, 130.0F, 7);
        const f32 snowLine = SNOW_LINE + (patch - 0.5F) * 80.0F;
        Color tint{92, 128, 62};
        if (height < 3.0F)
        {
            tint = {112, 100, 84};
        }
        else if (height < 7.0F)
        {
            tint = {170, 150, 114};
        }
        else if ((height > snowLine && up > 0.66F) || (height > snowLine + 90.0F && up > 0.5F))
        {
            tint = {232, 238, 248};
        }
        else if (up < 0.66F)
        {
            const bool isDarkBand = std::sin(height * 0.09F + patch * 5.0F) > 0.2F;
            tint = isDarkBand ? Color{98, 88, 88} : Color{130, 114, 104};
        }
        else if (height > TREE_LINE + 20.0F)
        {
            tint = {134, 120, 104};
        }
        else if (height > TREE_LINE - 20.0F || patch > 0.68F)
        {
            tint = {146, 132, 70};
        }
        else if (patch < 0.36F)
        {
            tint = {62, 104, 62};
        }

        return Shade(tint, 0.93F + chance * 0.14F);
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

    void Grow(Model& model, const Terrain& terrain, const Kit& kit, std::span<const Vec3> clearings, const Cell& cell)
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
            const bool isCleared = std::ranges::any_of(clearings, [x, z](const Vec3& at)
                                                       { return glm::length(Vec2{x - at.x, z - at.z}) < CLEARANCE; });
            if (height < SHORE || isCleared)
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
            if (!isNear || plant == Plant::None || !Stamp(model, kit, placed))
            {
                AddPlant(model, plant, foot, size, grown);
            }
        }
    }

}  // namespace rimerun
