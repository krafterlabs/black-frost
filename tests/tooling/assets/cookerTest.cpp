#include "tooling/assets/cooker.h"

#include <assets/assetPack.h>
#include <doctest/doctest.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace
{
    using bfrost::assets::AssetPack;
    using bfrost::assets::MeshData;
    using bfrost::tooling::CookPack;

    constexpr std::string_view SQUARE =
        "mtllib square.mtl\nv 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nusemtl red\nf 1 2 3 4\n";
    constexpr std::string_view RED = "newmtl red\nKd 1.0 0.5 0.0\n";

    class Folder
    {
    public:
        explicit Folder(std::string_view name)
            : Root(std::filesystem::temp_directory_path() / "bfrostCookerTest" / name)
        {
            std::filesystem::remove_all(Root);
            std::filesystem::create_directories(Root / "assetsSrc");
        }

        void Write(std::string_view name, std::string_view text) const
        {
            std::ofstream(Root / "assetsSrc" / name, std::ios::binary) << text;
        }

        bool Cook() const
        {
            return CookPack(Root / "assetsSrc", Root / "assets.pack");
        }

        std::string Bytes() const
        {
            std::ifstream file(Root / "assets.pack", std::ios::binary);
            return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        }

    public:
        std::filesystem::path Root;
    };

    TEST_CASE("CookerSquareIsReadBackAsTwoColouredTriangles")
    {
        const Folder folder{"square"};
        folder.Write("square.obj", SQUARE);
        folder.Write("square.mtl", RED);

        const bool isCooked = folder.Cook();
        const MeshData mesh = AssetPack::LoadFromFile(folder.Root / "assets.pack").Mesh("square.mesh");

        REQUIRE(isCooked);
        REQUIRE(mesh.Corners.size() == 6);
        CHECK(mesh.Corners[5] == bfrost::Vec3{0.0F, 1.0F, 0.0F});
        CHECK(mesh.Tints[5].R == 255);
        CHECK(mesh.Tints[5].G == 127);
        CHECK(mesh.Tints[5].B == 0);
    }

    TEST_CASE("CookerPackCannotBeReadAsItIs")
    {
        const Folder folder{"scrambled"};
        folder.Write("square.obj", SQUARE);
        folder.Write("square.mtl", RED);

        const bool isCooked = folder.Cook();
        const std::string bytes = folder.Bytes();

        REQUIRE(isCooked);
        CHECK(bytes.starts_with("BFPK"));
        CHECK(bytes.find("square") == std::string::npos);
        CHECK(bytes.find("usemtl") == std::string::npos);
    }

    TEST_CASE("CookerOtherFilesAreStoredAsTheyAre")
    {
        const Folder folder{"verbatim"};
        folder.Write("note.txt", "hello hello hello");
        folder.Write("empty.bin", "");
        folder.Write(".DS_Store", "noise");

        const bool isCooked = folder.Cook();
        const AssetPack pack = AssetPack::LoadFromFile(folder.Root / "assets.pack");
        const std::vector<unsigned char> note = pack.Find("note.txt");

        REQUIRE(isCooked);
        CHECK(pack.Count() == 2);
        CHECK(std::string(note.begin(), note.end()) == "hello hello hello");
    }

    TEST_CASE("CookerTheTestGamesJetIsReadBack")
    {
        const Folder folder{"jet"};
        const std::filesystem::path sources = std::filesystem::path(BFROST_SOURCE) / "games/jetFighter/assetsSrc";

        const bool isCooked = CookPack(sources, folder.Root / "assets.pack");
        const MeshData mesh = AssetPack::LoadFromFile(folder.Root / "assets.pack").Mesh("jet.mesh");

        REQUIRE(isCooked);
        CHECK(!mesh.Corners.empty());
        CHECK(mesh.Corners.size() % 3 == 0);
        CHECK(mesh.Tints.size() == mesh.Corners.size());
    }

    TEST_CASE("CookerPrivateFilesAreRefused")
    {
        const Folder folder{"private"};
        folder.Write("server.PEM", "dummy");

        const bool isCooked = folder.Cook();

        CHECK_FALSE(isCooked);
    }

    TEST_CASE("CookerHiddenFoldersAreLeftOut")
    {
        const Folder folder{"hidden"};
        std::filesystem::create_directories(folder.Root / "assetsSrc" / ".cache");
        folder.Write(".cache/token.txt", "dummy");

        const bool isCooked = folder.Cook();
        const AssetPack pack = AssetPack::LoadFromFile(folder.Root / "assets.pack");

        CHECK(isCooked);
        CHECK(pack.Count() == 0);
    }

    TEST_CASE("CookerNoSourcesMakesAnEmptyPack")
    {
        const Folder folder{"none"};

        const bool isCooked = folder.Cook();

        CHECK(isCooked);
        CHECK(AssetPack::LoadFromFile(folder.Root / "assets.pack").Count() == 0);
    }

    TEST_CASE("CookerBrokenSourcesAreRefused")
    {
        const std::string_view broken[]{"v 0 0 0\nf 1 2 3\n",
                                        "v 0 0 0\nf 1 1 0\n",
                                        "v 0 0 0\nf 1 1\n",
                                        "v 0 0 nan\nf 1 1 1\n",
                                        "v 0 0\nf 1 1 1\n",
                                        "v 0 0 0\nf one 1 1\n",
                                        "v 0 0 0\nusemtl gold\nf 1 1 1\n",
                                        "mtllib ../square.mtl\nv 0 0 0\nf 1 1 1\n",
                                        "mtllib missing.mtl\nv 0 0 0\nf 1 1 1\n",
                                        "v 0 0 0\n"};

        for (const std::string_view text : broken)
        {
            const Folder folder{"broken"};
            folder.Write("bad.obj", text);

            const bool isCooked = folder.Cook();

            CHECK_MESSAGE(!isCooked, text);
        }
    }

    TEST_CASE("CookerColourOutOfRangeIsRefused")
    {
        const Folder folder{"colour"};
        folder.Write("square.obj", SQUARE);
        folder.Write("square.mtl", "newmtl red\nKd 2.0 0.5 0.0\n");

        const bool isCooked = folder.Cook();

        CHECK_FALSE(isCooked);
    }

    TEST_CASE("CookerTwoSourcesWithOneNameAreRefused")
    {
        const Folder folder{"twice"};
        folder.Write("square.obj", SQUARE);
        folder.Write("square.mtl", RED);
        folder.Write("square.mesh", "other");

        const bool isCooked = folder.Cook();

        CHECK_FALSE(isCooked);
    }

    TEST_CASE("CookerLinkedSourceIsRefused")
    {
        const Folder folder{"linked"};
        std::ofstream(folder.Root / "outside") << "private";
        std::filesystem::create_symlink(folder.Root / "outside", folder.Root / "assetsSrc" / "inside");

        const bool isCooked = folder.Cook();

        CHECK_FALSE(isCooked);
    }

    TEST_CASE("CookerMissingFolderIsRefused")
    {
        const Folder folder{"missing"};

        const bool isCooked = CookPack(folder.Root / "nowhere", folder.Root / "assets.pack");

        CHECK_FALSE(isCooked);
    }

    TEST_CASE("CookerRefusesAMaterialFileThatIsAFolder")
    {
        const Folder folder{"materialFolder"};
        folder.Write("square.obj", "mtllib ..\nv 0 0 0\nv 1 0 0\nv 1 1 0\nf 1 2 3\n");

        const bool isCooked = folder.Cook();

        CHECK_FALSE(isCooked);
    }
}  // namespace
