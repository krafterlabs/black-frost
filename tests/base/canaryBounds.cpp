#include <array>
#include <cstddef>
#include <cstdio>

int main()
{
    std::array<int, 4> values{};
    const volatile std::size_t index = values.size();

    std::puts("canary-bounds: reached");
    static_cast<void>(std::fflush(stdout));

    values[index] = 1;

    std::puts("canary-bounds: survived");
    return values[0];
}
