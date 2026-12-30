#include <base/diagnostics/logMacros.h>

#include <assets/assetPack.h>
#include <assets/packFormat.h>

#include <algorithm>
#include <bit>
#include <fstream>
#include <iterator>
#include <span>
#include <utility>

namespace bfrost::assets
{
    namespace
    {
        constexpr u64 MOST_PER_PACKED_BYTE = 1032;
        constexpr usize INFLATE_SLACK = 8;

        u32 ReadU32(std::span<const unsigned char> bytes, usize at)
        {
            u32 value = 0;
            for (usize part = 0; part < 4; ++part)
            {
                value |= static_cast<u32>(bytes[at + part]) << (part * 8);
            }

            return value;
        }

        u64 ReadU64(std::span<const unsigned char> bytes, usize at)
        {
            return ReadU32(bytes, at) | (static_cast<u64>(ReadU32(bytes, at + 4)) << 32U);
        }
    }  // namespace

    AssetPack AssetPack::LoadFromFile(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            BFROST_LOG_WARN(Engine, "asset pack not opened name={}", path.filename().string());
            return {};
        }

        return LoadFromMemory({std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()});
    }

    AssetPack AssetPack::LoadFromMemory(std::vector<unsigned char> bytes)
    {
        AssetPack pack;
        const bool isHeader = bytes.size() >= PACK_HEADER_SIZE &&
                              std::equal(PACK_MAGIC.begin(), PACK_MAGIC.end(), bytes.begin()) &&
                              ReadU32(bytes, 4) == PACK_VERSION &&
                              ReadU32(bytes, 8) <= (bytes.size() - PACK_HEADER_SIZE) / PACK_ENTRY_SIZE;
        if (!isHeader)
        {
            BFROST_LOG_ERROR(Engine, "asset pack refused reason=bad-header size={}", bytes.size());
            return pack;
        }

        pack.Bytes = std::move(bytes);
        return pack;
    }

    u32 AssetPack::Count() const
    {
        return Bytes.empty() ? 0 : ReadU32(Bytes, 8);
    }

    std::vector<unsigned char> AssetPack::Find(std::string_view name) const
    {
        const u64 wanted = HashName(name);
        for (u32 index = 0; index < Count(); ++index)
        {
            const usize entry = PACK_HEADER_SIZE + index * PACK_ENTRY_SIZE;
            if (ReadU64(Bytes, entry) != wanted)
            {
                continue;
            }

            const u64 offset = ReadU32(Bytes, entry + 8);
            const u64 packedSize = ReadU32(Bytes, entry + 12);
            const u64 rawSize = ReadU32(Bytes, entry + 16);
            if (offset + packedSize > Bytes.size() || rawSize > packedSize * MOST_PER_PACKED_BYTE)
            {
                break;
            }

            const auto from = Bytes.begin() + static_cast<std::ptrdiff_t>(offset);
            std::vector<unsigned char> packed(from, from + static_cast<std::ptrdiff_t>(packedSize));
            Scramble(packed, wanted);
            packed.resize(packed.size() + INFLATE_SLACK);
            std::vector<unsigned char> raw(static_cast<usize>(rawSize));
            if (!Inflate(std::span{packed}.first(static_cast<usize>(packedSize)), raw) ||
                Checksum(raw) != ReadU32(Bytes, entry + 20))
            {
                break;
            }

            return raw;
        }

        BFROST_LOG_ERROR(Engine, "asset not loaded name={}", name);
        return {};
    }

    MeshData AssetPack::Mesh(std::string_view name) const
    {
        const std::vector<unsigned char> raw = Find(name);
        MeshData mesh;
        const u64 count = raw.size() < 4 ? 0 : ReadU32(raw, 0);
        if (count == 0 || count % 3 != 0 || raw.size() != 4 + count * MESH_CORNER_SIZE)
        {
            return mesh;
        }

        const usize corners = static_cast<usize>(count);
        mesh.Corners.reserve(corners);
        mesh.Tints.reserve(corners);
        for (usize at = 4; at < 4 + corners * 12; at += 12)
        {
            mesh.Corners.emplace_back(std::bit_cast<f32>(ReadU32(raw, at)), std::bit_cast<f32>(ReadU32(raw, at + 4)),
                                      std::bit_cast<f32>(ReadU32(raw, at + 8)));
        }

        for (usize at = 4 + corners * 12; at < raw.size(); at += 4)
        {
            mesh.Tints.push_back({raw[at], raw[at + 1], raw[at + 2], raw[at + 3]});
        }

        return mesh;
    }

}  // namespace bfrost::assets
