#include <cstddef>
#include <cstdio>
#include <vector>

int main() {
    std::vector<int> values(4);
    const volatile std::size_t index = values.size();

    values.data()[index] = 1;  // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)

    std::puts("canary-asan: survived");
    return values[0];
}
