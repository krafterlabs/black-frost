#include "meshPack.h"

#include <base/diagnostics/log.h>

#include <assets/assetPack.h>
#include <doctest/doctest.h>

#include <algorithm>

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

    TEST_CASE("PackingDataSpeaksOnlyThroughTheEngineLog")
    {
        const std::vector<unsigned char> raw(256, 7);
        bfrost::Log::Instance().SetLevel(bfrost::Channel::Engine, bfrost::LogLevel::Trace);
        bfrost::Log::Instance().KeepLines(16);

        bfrost::assets::Deflate(raw);
        const std::vector<std::string> lines = bfrost::Log::Instance().Lines();

        CHECK(std::ranges::any_of(lines, [](const std::string& line)
                                  { return line.find("Compress data") != std::string::npos; }));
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

    TEST_CASE("InflateNeverWritesPastTheRoomItWasGiven")
    {
        std::vector<unsigned char> noise(4096);
        for (bfrost::usize at = 0; at < noise.size(); ++at)
        {
            noise[at] = static_cast<unsigned char>((at * 2654435761U) >> 13U);
        }

        for (const std::vector<unsigned char>& raw : {std::vector<unsigned char>(4096, 7), noise})
        {
            const std::vector<unsigned char> packed = bfrost::assets::Deflate(raw);
            std::vector<unsigned char> room(8192, 1);

            const bool isRead = bfrost::assets::Inflate(packed, std::span{room}.first(16));

            CHECK_FALSE(isRead);
            CHECK(std::ranges::count(std::span{room}.subspan(16), 1) == 8176);
        }
    }
}  // namespace
