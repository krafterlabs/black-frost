#include <doctest/doctest.h>
#include <pacing.h>
#include <raylib.h>

namespace
{
    using bfrost::raylib::SizingFlags;

    TEST_CASE("SizingFlagsFollowWhoOwnsTheWindowSize")
    {
#if defined(__EMSCRIPTEN__)
        const unsigned int expected = 0;
#else
        const unsigned int expected = FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI;
#endif

        const unsigned int flags = SizingFlags(true);

        CHECK(flags == expected);
    }

    TEST_CASE("SizingFlagsWithoutHighDpiKeepOnlyTheWindowResizable")
    {
#if defined(__EMSCRIPTEN__)
        const unsigned int expected = 0;
#else
        const unsigned int expected = FLAG_WINDOW_RESIZABLE;
#endif

        const unsigned int flags = SizingFlags(false);

        CHECK(flags == expected);
    }

}  // namespace
