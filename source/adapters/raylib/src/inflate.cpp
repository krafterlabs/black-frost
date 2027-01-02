#include "raylibLog.h"

#include <assets/assetPack.h>
#include <raylib.h>
#include <stb_image.h>

namespace bfrost::assets
{

    bool Inflate(std::span<const unsigned char> packed, std::span<unsigned char> raw)
    {
        const int size = stbi_zlib_decode_noheader_buffer(
            reinterpret_cast<char*>(raw.data()), static_cast<int>(raw.size()),
            reinterpret_cast<const char*>(packed.data()), static_cast<int>(packed.size()));
        return size >= 0 && static_cast<std::span<unsigned char>::size_type>(size) == raw.size();
    }

    std::vector<unsigned char> Deflate(std::span<const unsigned char> raw)
    {
        raylib::UseEngineLog();
        int size = 0;
        unsigned char* packed = CompressData(raw.data(), static_cast<int>(raw.size()), &size);
        std::vector<unsigned char> copy(packed, packed + size);
        MemFree(packed);
        return copy;
    }

}  // namespace bfrost::assets
