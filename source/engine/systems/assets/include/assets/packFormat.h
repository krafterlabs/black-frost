#pragma once

#include <base/types.h>

#include <span>
#include <string_view>

namespace bfrost::assets
{

    inline constexpr std::string_view PACK_MAGIC = "BFPK";
    inline constexpr u32 PACK_VERSION = 1;
    inline constexpr usize PACK_HEADER_SIZE = 12;
    inline constexpr usize PACK_ENTRY_SIZE = 24;
    inline constexpr usize MESH_CORNER_SIZE = 16;

    constexpr u64 HashName(std::string_view name)
    {
        u64 hash = 0xCBF29CE484222325ULL;
        for (const char letter : name)
        {
            hash = (hash ^ static_cast<unsigned char>(letter)) * 0x100000001B3ULL;
        }

        return hash;
    }

    constexpr u32 Checksum(std::span<const unsigned char> bytes)
    {
        u32 hash = 0x811C9DC5U;
        for (const unsigned char byte : bytes)
        {
            hash = (hash ^ byte) * 0x01000193U;
        }

        return hash;
    }

    constexpr void Scramble(std::span<unsigned char> bytes, u64 nameHash)
    {
        u32 state = (0x9E3779B9U ^ static_cast<u32>(nameHash)) | 1U;
        for (unsigned char& byte : bytes)
        {
            state ^= state << 13U;
            state ^= state >> 17U;
            state ^= state << 5U;
            byte = static_cast<unsigned char>(byte ^ (state >> 24U));
        }
    }

}  // namespace bfrost::assets
