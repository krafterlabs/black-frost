#include <base/version.h>

#include <doctest/doctest.h>

#include <algorithm>
#include <string_view>

namespace
{
    TEST_CASE("VersionStampNamesTheVersionCommitBuildAndPlatform")
    {
        const std::string_view version = bfrost::VERSION;

        const auto dots = std::count(version.begin(), version.end(), '.');

        CHECK(dots == 2);
        CHECK_FALSE(bfrost::COMMIT.empty());
        CHECK_FALSE(bfrost::BUILD_KIND.empty());
        CHECK_FALSE(bfrost::PLATFORM.empty());
    }
}  // namespace
