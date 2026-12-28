#pragma once

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

namespace procedural {

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
};

// One square of the world: its mesh, the props standing on it and its bounds.
struct Chunk {
    MeshData mesh;
    std::vector<glm::vec4> props;  // xyz position, w scale
    glm::vec3 minimum{};
    glm::vec3 maximum{};
};

class TerrainGenerator {
public:
    explicit TerrainGenerator(std::uint32_t seed) : m_seed(seed) {}

    [[nodiscard]] float height(float x, float z) const;
    [[nodiscard]] Chunk chunk(int cx, int cz, float size, int resolution, int propsPerSide) const;

private:
    [[nodiscard]] float noise(float x, float z) const;
    [[nodiscard]] float ridged(float x, float z) const;

    std::uint32_t m_seed;
};

[[nodiscard]] MeshData treeMesh(int sides);

}  // namespace procedural
