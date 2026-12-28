// A small sphere physics world: gravity, ground, sphere-sphere and sphere-tree collisions.
#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include <glm/glm.hpp>

namespace physics {

struct Config {
    float gravity = 18.0f;
    float restitution = 0.7f;  // share of the closing speed returned by a hit
    float friction = 0.6f;     // share of sliding speed lost per second on the ground
    float halfExtent = 150.0f;  // walls at this distance from the origin
    bool autoMove = true;       // kicks balls that have stopped
};

struct Body {
    glm::vec3 position{};
    glm::vec3 velocity{};
    float radius = 1.0f;
    float resting = 0.0f;  // seconds spent almost still
};

// A vertical cylinder that never moves (a tree).
struct Obstacle {
    glm::vec3 base{};
    float radius = 1.0f;
    float height = 1.0f;
};

class World {
public:
    using Ground = std::function<float(float, float)>;

    World(Config config, Ground ground, std::vector<Obstacle> obstacles);

    void add(const Body& body) { m_bodies.push_back(body); }
    void step(float dt);
    [[nodiscard]] const std::vector<Body>& bodies() const { return m_bodies; }

private:
    static constexpr float kCell = 4.0f;  // must be at least the largest diameter

    [[nodiscard]] int cell(float coordinate) const;
    void bounce(Body& body, const glm::vec3& normal, float depth) const;
    void collidePairs();

    Config m_config;
    Ground m_ground;
    std::vector<Obstacle> m_obstacles;
    std::vector<Body> m_bodies;
    int m_side = 0;
    std::vector<std::vector<int>> m_obstacleCells;
    std::vector<int> m_head;  // first body in each cell
    std::vector<int> m_next;  // next body in the same cell
    std::uint32_t m_random = 1;
};

}  // namespace physics
