#include <platform/process.h>

#include <sys/resource.h>

namespace bfrost::platform
{
    namespace
    {
#ifdef __APPLE__
        constexpr u64 BYTES_PER_UNIT = 1;
#else
        constexpr u64 BYTES_PER_UNIT = 1024;
#endif
    }  // namespace

    u64 PeakMemoryBytes()
    {
        rusage usage{};
        if (getrusage(RUSAGE_SELF, &usage) != 0 || usage.ru_maxrss < 0)
        {
            return 0;
        }

        return static_cast<u64>(usage.ru_maxrss) * BYTES_PER_UNIT;
    }

}  // namespace bfrost::platform
