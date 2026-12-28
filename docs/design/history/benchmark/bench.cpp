#include <chrono>
#include <cstdio>
#include "physics/world.hpp"
#include "procedural/terrain.hpp"
int main() {
    using clock = std::chrono::steady_clock;
    const procedural::TerrainGenerator generator(1337);
    auto t0 = clock::now();
    float check = 0;
    for (int i = 0; i < 196; ++i) check += generator.chunk(i % 14 - 7, i / 14 - 7, 48.0f, 48, 9).maximum.y;
    auto t1 = clock::now();
    physics::World world({}, [&](float x, float z) { return generator.height(x, z); }, {});
    for (int i = 0; i < 2000; ++i)
        world.add({.position = {float(i % 50) * 3 - 75, 40.0f + float(i / 500) * 4, float(i / 50 % 40) * 3 - 60}, .radius = 1});
    for (int s = 0; s < 600; ++s) world.step(1.0f / 60.0f);
    auto t2 = clock::now();
    const auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    std::printf("terrain_ms %.0f physics_ms_per_step %.3f check %.1f %.1f\n", ms(t0, t1), ms(t1, t2) / 600, check, world.bodies()[0].position.y);
}
