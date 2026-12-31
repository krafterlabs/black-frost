#include "tooling/assets/cooker.h"

#include <assets/assetPack.h>
#include <doctest/doctest.h>

#include <array>
#include <bit>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

namespace
{
    using bfrost::assets::AssetPack;
    using bfrost::assets::MeshData;
    using bfrost::assets::ReadModel;

    constexpr std::string_view TRIANGLE = R"({"asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0]}],
"nodes":[{"mesh":0}],
"meshes":[{"primitives":[{"attributes":{"POSITION":0},"indices":1,"material":0}]}],
"materials":[{"pbrMetallicRoughness":{"baseColorFactor":[1,0.2,0,1]}}],
"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},
{"bufferView":1,"componentType":5123,"count":3,"type":"SCALAR"}],
"bufferViews":[{"buffer":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":6}],
"buffers":[{"byteLength":44}]})";

    void Put(std::vector<unsigned char>& bytes, bfrost::u32 value, bfrost::usize size = 4)
    {
        for (bfrost::usize part = 0; part < size; ++part)
        {
            bytes.push_back(static_cast<unsigned char>(value >> (part * 8)));
        }
    }

    std::vector<unsigned char> Triangle(bfrost::u32 last = 2)
    {
        std::vector<unsigned char> data;
        for (const bfrost::f32 value : {0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F})
        {
            Put(data, std::bit_cast<bfrost::u32>(value));
        }

        Put(data, 0, 2);
        Put(data, 1, 2);
        Put(data, last, 2);
        Put(data, 0, 2);
        return data;
    }

    std::vector<unsigned char> Glb(std::string json, const std::vector<unsigned char>& data = Triangle())
    {
        json.resize((json.size() + 3) / 4 * 4, ' ');
        std::vector<unsigned char> bytes{'g', 'l', 'T', 'F'};
        Put(bytes, 2);
        Put(bytes, static_cast<bfrost::u32>(28 + json.size() + data.size()));
        Put(bytes, static_cast<bfrost::u32>(json.size()));
        Put(bytes, 0x4E4F534AU);
        bytes.insert(bytes.end(), json.begin(), json.end());
        Put(bytes, static_cast<bfrost::u32>(data.size()));
        Put(bytes, 0x004E4942U);
        bytes.insert(bytes.end(), data.begin(), data.end());
        return bytes;
    }

    std::string Changed(std::string_view from, std::string_view to)
    {
        std::string json{TRIANGLE};
        json.replace(json.find(from), from.size(), to);
        return json;
    }

    TEST_CASE("ModelTriangleIsReadWithItsColourAsSrgb")
    {
        const std::vector<unsigned char> glb = Glb(std::string{TRIANGLE});

        const MeshData mesh = ReadModel(glb).value_or(MeshData{});

        REQUIRE(mesh.Corners.size() == 3);
        CHECK(mesh.Corners[1] == bfrost::Vec3{1.0F, 0.0F, 0.0F});
        CHECK(mesh.Tints[2].R == 255);
        CHECK(mesh.Tints[2].G == 123);
        CHECK(mesh.Tints[2].B == 0);
        CHECK(mesh.Tints[2].A == 255);
    }

    TEST_CASE("ModelChildIsPlacedByItsParents")
    {
        const std::vector<unsigned char> glb =
            Glb(Changed(R"("nodes":[{"mesh":0}])",
                        R"("nodes":[{"children":[1],"translation":[0,5,0]},{"mesh":0,"scale":[2,2,2]}])"));

        const MeshData mesh = ReadModel(glb).value_or(MeshData{});

        REQUIRE(mesh.Corners.size() == 3);
        CHECK(mesh.Corners[1] == bfrost::Vec3{2.0F, 5.0F, 0.0F});
    }

    TEST_CASE("ModelMirroredNodeKeepsItsFrontFace")
    {
        const std::vector<unsigned char> glb = Glb(Changed(R"({"mesh":0})", R"({"mesh":0,"scale":[-1,1,1]})"));

        const MeshData mesh = ReadModel(glb).value_or(MeshData{});

        REQUIRE(mesh.Corners.size() == 3);
        CHECK(mesh.Corners[1] == bfrost::Vec3{0.0F, 1.0F, 0.0F});
        CHECK(mesh.Corners[2] == bfrost::Vec3{-1.0F, 0.0F, 0.0F});
    }

    TEST_CASE("ModelBrokenOrUnreadFilesAreRefused")
    {
        const std::pair<std::string_view, std::string_view> broken[]{
            {R"("count":3,"type":"VEC3")", R"("count":4,"type":"VEC3")"},
            {R"("count":3,"type":"VEC3")", R"("count":3,"byteOffset":4294967295,"type":"VEC3")"},
            {R"("componentType":5126)", R"("componentType":5123)"},
            {R"("count":3,"type":"SCALAR")", R"("count":2,"type":"SCALAR")"},
            {R"("byteOffset":36,"byteLength":6)", R"("byteOffset":40,"byteLength":6)"},
            {R"({"byteLength":44})", R"({"byteLength":44,"uri":"../secret.bin"})"},
            {R"({"byteLength":44})", R"({"byteLength":4400})"},
            {R"("indices":1)", R"("indices":1,"mode":1)"},
            {R"("indices":1)", R"("indices":1,"targets":[{"POSITION":0}])"},
            {R"("POSITION":0)", R"("POSITION":0,"COLOR_0":0)"},
            {R"("POSITION":0)", R"("NORMAL":0)"},
            {R"("scene":0,)", R"("scene":0,"extensionsRequired":["KHR_draco_mesh_compression"],)"},
            {R"("scene":0,)", R"("scene":0,"images":[{"uri":"picture.png"}],)"},
            {R"({"mesh":0})", R"({"children":[0]})"},
            {R"({"mesh":0})", R"({})"},
            {R"([1,0.2,0,1])", R"([2,0.2,0,1])"}};
        std::string accepted;
        for (const auto& [from, to] : broken)
        {
            const std::vector<unsigned char> glb = Glb(Changed(from, to));
            accepted += ReadModel(glb) ? std::string(to) + '\n' : std::string{};
        }

        CHECK(accepted.empty());
    }

    TEST_CASE("ModelBrokenBytesAreRefused")
    {
        std::vector<unsigned char> cut = Glb(std::string{TRIANGLE});
        cut.resize(cut.size() - 8);
        const std::string_view text = TRIANGLE;
        const std::vector<unsigned char> loose(text.begin(), text.end());
        const std::array<std::vector<unsigned char>, 4> broken{std::vector<unsigned char>{}, cut, loose,
                                                               Glb(std::string{TRIANGLE}, Triangle(3))};
        std::string accepted;
        for (const std::vector<unsigned char>& bytes : broken)
        {
            accepted += ReadModel(bytes) ? std::to_string(bytes.size()) + '\n' : std::string{};
        }

        CHECK(accepted.empty());
    }

    TEST_CASE("ModelIsCookedIntoAMesh")
    {
        const std::filesystem::path root = std::filesystem::temp_directory_path() / "bfrostModelTest";
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root / "assetsSrc");
        const std::vector<unsigned char> glb = Glb(std::string{TRIANGLE});
        std::ofstream(root / "assetsSrc/wing.glb", std::ios::binary) << std::string(glb.begin(), glb.end());

        const bool isCooked = bfrost::tooling::CookPack(root / "assetsSrc", root / "assets.pack");
        const MeshData mesh = AssetPack::LoadFromFile(root / "assets.pack").Mesh("wing.mesh");

        REQUIRE(isCooked);
        CHECK(mesh.Corners.size() == 3);
    }
}  // namespace
