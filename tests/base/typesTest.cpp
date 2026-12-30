#include <base/types.h>

#include <doctest/doctest.h>

namespace
{
    TEST_CASE("TypesFixedWidthHaveTheirSize")
    {
        constexpr bfrost::usize expected = 8 + 4 + 2 + 1;

        constexpr bfrost::usize actual =
            sizeof(bfrost::u64) + sizeof(bfrost::u32) + sizeof(bfrost::u16) + sizeof(bfrost::u8);

        CHECK(actual == expected);
    }
}  // namespace
