#include "view/kit.h"

#include "view/scenery.h"

#include <cmath>
#include <string>

namespace rimerun
{
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    namespace
    {
        constexpr std::array<std::string_view, PROP_COUNT> NAMES{
            "spruce-a", "spruce-b", "pine",       "birch-gold",   "birch-rust",  "shrub",
            "rock-a",   "rock-b",   "house-red",  "house-yellow", "house-white", "boathouse",
            "dock",     "boat",     "lighthouse", "watchtower",   "menhir"};
    }  // namespace

    Model& Kit::Of(Prop prop)
    {
        return Props[static_cast<usize>(prop)];
    }

    const Model& Kit::Of(Prop prop) const
    {
        return Props[static_cast<usize>(prop)];
    }

    std::string_view NameOf(Prop prop)
    {
        return NAMES[static_cast<usize>(prop)];
    }

    Kit LoadKit(const bfrost::assets::AssetPack& pack)
    {
        Kit kit;
        for (usize at = 0; at < PROP_COUNT; ++at)
        {
            bfrost::assets::MeshData mesh = pack.Mesh(std::string(NAMES[at]) + ".mesh");
            kit.Props[at] = {.Corners = std::move(mesh.Corners), .Tints = std::move(mesh.Tints)};
        }

        return kit;
    }

    bool Stamp(Model& into, const Kit& kit, const Placement& placement)
    {
        const Model& prop = kit.Of(placement.Of);
        if (prop.Corners.empty() || prop.Corners.size() != prop.Tints.size())
        {
            return false;
        }

        const f32 cosine = std::cos(placement.Yaw);
        const f32 sine = std::sin(placement.Yaw);
        for (const Vec3& corner : prop.Corners)
        {
            const Vec3 turned{corner.x * cosine + corner.z * sine, corner.y, corner.z * cosine - corner.x * sine};
            into.Corners.push_back(placement.Foot + turned * placement.Scale);
        }

        for (const bfrost::Color tint : prop.Tints)
        {
            into.Tints.push_back(Shade(tint, placement.Light));
        }

        return true;
    }

    void Solidify(std::vector<Obstacle>* solids, const Kit& kit, const Placement& placement)
    {
        constexpr f32 SOLID_PART = 0.75F;
        const Model& prop = kit.Of(placement.Of);
        if (solids == nullptr || prop.Corners.empty())
        {
            return;
        }

        f32 radius = 0.0F;
        f32 height = 0.0F;
        for (const Vec3& corner : prop.Corners)
        {
            radius = std::max(radius, std::hypot(corner.x, corner.z));
            height = std::max(height, corner.y);
        }

        solids->push_back({placement.Foot, radius * placement.Scale * SOLID_PART, height * placement.Scale});
    }

}  // namespace rimerun
