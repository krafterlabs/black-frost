#pragma once

#include <base/assert.h>

#if BFROST_ASSERTS
    #define BFROST_ASSERT(condition) \
        ((condition) ? static_cast<void>(0) : ::bfrost::detail::AssertFailed(#condition, __FILE__, __LINE__))
#else
    #define BFROST_ASSERT(condition) static_cast<void>(sizeof((condition) ? 1 : 0))
#endif
