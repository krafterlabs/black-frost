#pragma once

#include "flight/obstacles.h"
#include "view/models.h"

#include <assets/assetPack.h>

#include <array>
#include <string_view>

namespace rimerun
{

    enum class Prop : bfrost::u8
    {
        SpruceA,
        SpruceB,
        Pine,
        BirchGold,
        BirchRust,
        Shrub,
        RockA,
        RockB,
        HouseRed,
        HouseYellow,
        HouseWhite,
        Boathouse,
        Dock,
        Boat,
        Lighthouse,
        Watchtower,
        Menhir,
        Count
    };

    constexpr bfrost::usize PROP_COUNT = static_cast<bfrost::usize>(Prop::Count);

    struct Kit
    {
    public:
        Model& Of(Prop prop [[clang::lifetimebound]]);
        const Model& Of(Prop prop) const;

        std::array<Model, PROP_COUNT> Props{};
    };

    struct Placement
    {
    public:
        Prop Of = Prop::SpruceA;
        bfrost::Vec3 Foot{0.0F};
        bfrost::f32 Yaw = 0.0F;
        bfrost::f32 Scale = 1.0F;
        bfrost::f32 Light = 1.0F;
    };

    std::string_view NameOf(Prop prop);
    Kit LoadKit(const bfrost::assets::AssetPack& pack);
    bool Stamp(Model& into, const Kit& kit, const Placement& placement);
    void Solidify(std::vector<Obstacle>* solids, const Kit& kit, const Placement& placement);

}  // namespace rimerun
