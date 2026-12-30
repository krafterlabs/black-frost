#include <assets/assetPack.h>
#include <raylib.h>

// NOLINTNEXTLINE(readability-identifier-naming): the name is raylib's
extern "C" int sinflate(void* out, int capacity, const void* in, int size);

namespace bfrost::assets
{

    bool Inflate(std::span<const unsigned char> packed, std::span<unsigned char> raw)
    {
        const int size =
            sinflate(raw.data(), static_cast<int>(raw.size()), packed.data(), static_cast<int>(packed.size()));
        return size >= 0 && static_cast<std::span<unsigned char>::size_type>(size) == raw.size();
    }

    std::vector<unsigned char> Deflate(std::span<const unsigned char> raw)
    {
        int size = 0;
        unsigned char* packed = CompressData(raw.data(), static_cast<int>(raw.size()), &size);
        std::vector<unsigned char> copy(packed, packed + size);
        MemFree(packed);
        return copy;
    }

}  // namespace bfrost::assets
