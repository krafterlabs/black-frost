#include "physics/world.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace physics {

World::World(Config config, Ground ground, std::vector<Obstacle> obstacles)
    : m_config(config), m_ground(std::move(ground)), m_obstacles(std::move(obstacles)),
      m_side(static_cast<int>(std::ceil(2.0f * config.halfExtent / kCell)) + 1) {
    m_obstacleCells.resize(static_cast<std::size_t>(m_side) * m_side);
    m_head.resize(m_obstacleCells.size());
    for (int i = 0; i < static_cast<int>(m_obstacles.size()); ++i) {
        const Obstacle& o = m_obstacles[i];
        if (std::abs(o.base.x) <= config.halfExtent && std::abs(o.base.z) <= config.halfExtent) {
            m_obstacleCells[cell(o.base.z) * m_side + cell(o.base.x)].push_back(i);
        }
    }
}

int World::cell(float coordinate) const {
    return std::clamp(static_cast<int>((coordinate + m_config.halfExtent) / kCell), 0, m_side - 1);
}

// Pushes a body out of a surface and reflects the speed going into it.
void World::bounce(Body& body, const glm::vec3& normal, float depth) const {
    body.position += normal * depth;
    const float closing = glm::dot(body.velocity, normal);
    if (closing < 0.0f) {
        // Very slow hits do not bounce, so resting balls stop jittering.
        const float restitution = closing > -1.0f ? 0.0f : m_config.restitution;
        body.velocity -= normal * closing * (1.0f + restitution);
    }
}

void World::step(float dt) {
    for (Body& b : m_bodies) {
        b.velocity.y -= m_config.gravity * dt;
        b.position += b.velocity * dt;

        const float x = b.position.x, z = b.position.z, e = 0.5f;
        const float ground = m_ground(x, z);
        const glm::vec3 normal = glm::normalize(glm::vec3(m_ground(x - e, z) - m_ground(x + e, z), 2.0f * e,
                                                          m_ground(x, z - e) - m_ground(x, z + e)));
        const float distance = (b.position.y - ground) * normal.y;  // to the tangent plane
        if (distance < b.radius) {
            bounce(b, normal, b.radius - distance);
            b.velocity *= std::max(0.0f, 1.0f - m_config.friction * dt);
        }

        for (int axis : {0, 2}) {
            const float limit = m_config.halfExtent - b.radius;
            if (std::abs(b.position[axis]) > limit) {
                glm::vec3 inward(0.0f);
                inward[axis] = b.position[axis] > 0.0f ? -1.0f : 1.0f;
                bounce(b, inward, std::abs(b.position[axis]) - limit);
            }
        }

        const int cx = cell(b.position.x), cz = cell(b.position.z);
        for (int gz = std::max(cz - 1, 0); gz <= std::min(cz + 1, m_side - 1); ++gz) {
            for (int gx = std::max(cx - 1, 0); gx <= std::min(cx + 1, m_side - 1); ++gx) {
                for (int i : m_obstacleCells[gz * m_side + gx]) {
                    const Obstacle& o = m_obstacles[i];
                    const glm::vec2 away(b.position.x - o.base.x, b.position.z - o.base.z);
                    const float length = glm::length(away);
                    const float reach = o.radius + b.radius;
                    if (length < reach && length > 1.0e-4f && b.position.y < o.base.y + o.height) {
                        bounce(b, glm::vec3(away.x, 0.0f, away.y) / length, reach - length);
                    }
                }
            }
        }

        b.resting = glm::dot(b.velocity, b.velocity) < 1.0f ? b.resting + dt : 0.0f;
        if (m_config.autoMove && b.resting > 1.5f) {
            const auto next = [&] {
                m_random = m_random * 1664525u + 1013904223u;
                return static_cast<float>(m_random >> 8) / 16777216.0f;
            };
            // Kick towards the middle, so the action stays in view.
            const glm::vec2 home = glm::vec2(-b.position.x, -b.position.z) * 0.15f;
            b.velocity = glm::vec3(home.x + next() * 12.0f - 6.0f, 10.0f + next() * 10.0f,
                                   home.y + next() * 12.0f - 6.0f);
            b.resting = 0.0f;
        }
    }
    collidePairs();
}

// Equal-density spheres: impulses are shared by mass, which grows with radius cubed.
void World::collidePairs() {
    std::fill(m_head.begin(), m_head.end(), -1);
    m_next.assign(m_bodies.size(), -1);
    for (int i = 0; i < static_cast<int>(m_bodies.size()); ++i) {
        Body& a = m_bodies[i];
        assert(a.radius * 2.0f <= kCell);
        const int cx = cell(a.position.x), cz = cell(a.position.z);
        for (int gz = std::max(cz - 1, 0); gz <= std::min(cz + 1, m_side - 1); ++gz) {
            for (int gx = std::max(cx - 1, 0); gx <= std::min(cx + 1, m_side - 1); ++gx) {
                for (int j = m_head[gz * m_side + gx]; j >= 0; j = m_next[j]) {
                    Body& b = m_bodies[j];
                    const glm::vec3 d = a.position - b.position;
                    const float reach = a.radius + b.radius;
                    const float squared = glm::dot(d, d);
                    if (squared >= reach * reach || squared < 1.0e-8f) {
                        continue;
                    }
                    const float length = std::sqrt(squared);
                    const glm::vec3 normal = d / length;
                    const float massA = a.radius * a.radius * a.radius;
                    const float massB = b.radius * b.radius * b.radius;
                    const float shareA = massB / (massA + massB);
                    a.position += normal * (reach - length) * shareA;
                    b.position -= normal * (reach - length) * (1.0f - shareA);
                    const float closing = glm::dot(a.velocity - b.velocity, normal);
                    if (closing < 0.0f) {
                        const glm::vec3 impulse = normal * closing * (1.0f + m_config.restitution);
                        a.velocity -= impulse * shareA;
                        b.velocity += impulse * (1.0f - shareA);
                    }
                }
            }
        }
        const int own = cz * m_side + cx;
        m_next[i] = m_head[own];
        m_head[own] = i;
    }
}

}  // namespace physics
