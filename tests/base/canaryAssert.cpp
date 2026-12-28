#include <base/assertMacros.h>

int main() {
    const bool isHealthy = false;
    BFROST_ASSERT(isHealthy);
    return 0;
}
