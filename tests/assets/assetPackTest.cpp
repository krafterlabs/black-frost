#include "meshPack.h"

#include <assets/assetPack.h>
#include <doctest/doctest.h>

namespace
{
    using bfrost::assets::AssetPack;
    using bfrost::testing::MeshPack;

    TEST_CASE("PackMadeByThePackerGivesItsMesh")
    {
        const AssetPack pack = AssetPack::LoadFromMemory(MeshPack());

        const bfrost::assets::MeshData mesh = pack.Mesh("jet.mesh");

        REQUIRE(mesh.Corners.size() == 3);
        CHECK(mesh.Corners[1].x == 1.0F);
        CHECK(mesh.Corners[2].y == 1.0F);
        CHECK(mesh.Tints[2].R == 10);
        CHECK(mesh.Tints[2].B == 30);
    }

    TEST_CASE("PackUnknownNameGivesNothing")
    {
        const AssetPack pack = AssetPack::LoadFromMemory(MeshPack());

        const bfrost::assets::MeshData mesh = pack.Mesh("missing.mesh");

        CHECK(mesh.Corners.empty());
    }

    TEST_CASE("PackWithAChangedByteRefusesTheAsset")
    {
        std::vector<unsigned char> bytes = MeshPack();
        bytes[40] ^= 0xFFU;
        const AssetPack pack = AssetPack::LoadFromMemory(bytes);

        const std::vector<unsigned char> found = pack.Find("jet.mesh");

        CHECK(found.empty());
    }

    TEST_CASE("PackCutShortRefusesTheAsset")
    {
        std::vector<unsigned char> bytes = MeshPack();
        bytes.resize(bytes.size() - 1);
        const AssetPack pack = AssetPack::LoadFromMemory(bytes);

        const std::vector<unsigned char> found = pack.Find("jet.mesh");

        CHECK(found.empty());
    }

    TEST_CASE("PackBrokenHeaderHoldsNothing")
    {
        std::vector<unsigned char> claimsTooMany = MeshPack();
        claimsTooMany[8] = 0xFF;

        const AssetPack pack = AssetPack::LoadFromMemory(claimsTooMany);

        CHECK(pack.Count() == 0);
        CHECK(AssetPack::LoadFromMemory({}).Count() == 0);
        CHECK(AssetPack::LoadFromMemory({'B', 'F', 'P'}).Count() == 0);
    }
}  // namespace
