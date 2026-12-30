#pragma once

namespace bfrost
{

    inline constexpr bool HAS_DEV_TOOLS = BFROST_DEV_TOOLS != 0;
    inline constexpr bool IS_OPTIMIZED = BFROST_OPTIMIZED != 0;

}  // namespace bfrost
