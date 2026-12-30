#include <base/assert.h>

#include <cstdio>
#include <cstdlib>

namespace bfrost::detail
{
    void AssertFailed(const char* expression, const char* file, int line)
    {
        static_cast<void>(std::fprintf(stderr, "assert failed: %s %s:%d\n", expression, file, line));
        std::abort();
    }
}  // namespace bfrost::detail
