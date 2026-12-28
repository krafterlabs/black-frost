#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "physics/world.hpp"

namespace {

void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

physics::World flat(physics::Config config, std::vector<physics::Obstacle> obstacles = {}) {
    config.autoMove = false;
    return physics::World(config, [](float, float) { return 0.0f; }, std::move(obstacles));
}

void run(physics::World& world, int steps) {
    for (int i = 0; i < steps; ++i) {
        world.step(1.0f / 60.0f);
    }
}

}  // namespace

int main() {
    {   // A dropped ball comes to rest on the ground.
        auto world = flat({});
        world.add({.position = {0, 10, 0}, .radius = 1});
        run(world, 600);
        const auto& b = world.bodies()[0];
        check(std::abs(b.position.y - 1.0f) < 0.05f, "rests at its radius");
        check(glm::length(b.velocity) < 0.5f, "stops");
    }
    {   // A head-on hit reverses both balls and keeps momentum.
        auto world = flat({.gravity = 0, .restitution = 1, .friction = 0});
        world.add({.position = {-3, 20, 0}, .velocity = {5, 0, 0}, .radius = 1});
        world.add({.position = {3, 20, 0}, .velocity = {-5, 0, 0}, .radius = 1});
        run(world, 60);
        const auto& a = world.bodies()[0];
        const auto& b = world.bodies()[1];
        check(a.velocity.x < 0 && b.velocity.x > 0, "bounced apart");
        check(std::abs(a.velocity.x + b.velocity.x) < 1.0e-3f, "momentum");
    }
    {   // A tree stops a rolling ball.
        auto world = flat({.gravity = 0, .friction = 0}, {{.base = {5, 0, 0}, .radius = 1, .height = 10}});
        world.add({.position = {0, 2, 0}, .velocity = {6, 0, 0}, .radius = 1});
        run(world, 120);
        check(world.bodies()[0].velocity.x < 0, "bounced off the tree");
    }
    {   // A crowd never sinks through the ground or leaves the walls, and replays exactly.
        const auto make = [] {
            auto world = flat({.halfExtent = 20});
            for (int i = 0; i < 300; ++i) {
                world.add({.position = {static_cast<float>(i % 10) * 2 - 9, 3 + static_cast<float>(i / 100) * 3,
                                        static_cast<float>(i / 10 % 10) * 2 - 9},
                           .radius = 0.9f});
            }
            run(world, 600);
            return world;
        };
        const auto first = make();
        const auto second = make();
        for (std::size_t i = 0; i < first.bodies().size(); ++i) {
            const auto& p = first.bodies()[i].position;
            check(p.y > 0.0f && std::abs(p.x) <= 20.0f && std::abs(p.z) <= 20.0f, "stays inside");
            check(p == second.bodies()[i].position, "deterministic");
        }
    }
    std::puts("physics: ok");
    return 0;
}
