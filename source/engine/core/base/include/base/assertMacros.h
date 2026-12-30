#pragma once

#include <base/assert.h>

#define BFROST_VERIFY(condition) \
    ((condition) ? static_cast<void>(0) : ::bfrost::detail::AssertFailed(#condition, __FILE__, __LINE__))

#if BFROST_ASSERTS
    #define BFROST_ASSERT(condition) BFROST_VERIFY(condition)
#else
    #define BFROST_ASSERT(condition) static_cast<void>(sizeof((condition) ? 1 : 0))
#endif
