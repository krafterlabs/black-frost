#pragma once

#include <math/types/types.h>

#include <filesystem>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace bfrost::assets
{

    struct MeshData
    {
    public:
        std::vector<Vec3> Corners;
        std::vector<Color> Tints;
    };

    bool Inflate(std::span<const unsigned char> packed, std::span<unsigned char> raw);
    std::vector<unsigned char> Deflate(std::span<const unsigned char> raw);
    std::optional<MeshData> ReadModel(std::span<const unsigned char> glb);

    class AssetPack
    {
    public:
        static AssetPack LoadFromFile(const std::filesystem::path& path);
        static AssetPack LoadFromMemory(std::vector<unsigned char> bytes);

        u32 Count() const;
        std::vector<unsigned char> Find(std::string_view name) const;
        MeshData Mesh(std::string_view name) const;

    private:
        std::vector<unsigned char> Bytes;
    };

}  // namespace bfrost::assets
