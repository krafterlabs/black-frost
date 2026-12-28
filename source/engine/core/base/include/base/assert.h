#pragma once

namespace bfrost::detail {
    [[noreturn]] void AssertFailed(const char* expression, const char* file, int line);
}  // namespace bfrost::detail
