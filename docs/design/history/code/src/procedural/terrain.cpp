#include "procedural/terrain.hpp"

#include <algorithm>
#include <cmath>

namespace procedural {
namespace {

float hash(int x, int z, std::uint32_t seed) {
    std::uint32_t h = seed ^ (static_cast<std::uint32_t>(x) * 374761393u)
                      ^ (static_cast<std::uint32_t>(z) * 668265263u);
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>(h ^ (h >> 16)) / 4294967295.0f;
}

}  // namespace

float TerrainGenerator::noise(float x, float z) const {
    const int ix = static_cast<int>(std::floor(x));
    const int iz = static_cast<int>(std::floor(z));
    const float fx = x - static_cast<float>(ix);
    const float fz = z - static_cast<float>(iz);
    const float ux = fx * fx * (3.0f - 2.0f * fx);
    const float uz = fz * fz * (3.0f - 2.0f * fz);
    const float near = std::lerp(hash(ix, iz, m_seed), hash(ix + 1, iz, m_seed), ux);
    const float far = std::lerp(hash(ix, iz + 1, m_seed), hash(ix + 1, iz + 1, m_seed), ux);
    return std::lerp(near, far, uz);
}

float TerrainGenerator::ridged(float x, float z) const {
    float sum = 0.0f;
    float amplitude = 0.5f;
    float weight = 1.0f;
    for (int octave = 0; octave < 5; ++octave) {
        float ridge = 1.0f - std::abs(noise(x, z) * 2.0f - 1.0f);
        ridge *= ridge * weight;
        weight = std::clamp(ridge * 2.0f, 0.0f, 1.0f);
        sum += ridge * amplitude;
        x = x * 2.03f + 17.1f;
        z = z * 2.03f + 31.7f;
        amplitude *= 0.5f;
    }
    return sum;
}

float TerrainGenerator::height(float x, float z) const {
    // A flat valley around the origin that rises into ridged mountains.
    const float distance = std::sqrt(x * x + z * z);
    const float rise = std::clamp((distance - 45.0f) / 190.0f, 0.0f, 1.0f);
    const float hills = noise(x * 0.03f, z * 0.03f) * 6.0f;
    return hills + ridged(x * 0.008f, z * 0.008f) * 85.0f * rise;
}

Chunk TerrainGenerator::chunk(int cx, int cz, float size, int resolution, int propsPerSide) const {
    Chunk result;
    const float originX = static_cast<float>(cx) * size;
    const float originZ = static_cast<float>(cz) * size;
    const float step = size / static_cast<float>(resolution);
    result.minimum = {originX, 1.0e9f, originZ};
    result.maximum = {originX + size, -1.0e9f, originZ + size};
    result.mesh.vertices.reserve(static_cast<std::size_t>((resolution + 1) * (resolution + 1)));
    for (int z = 0; z <= resolution; ++z) {
        for (int x = 0; x <= resolution; ++x) {
            const float wx = originX + static_cast<float>(x) * step;
            const float wz = originZ + static_cast<float>(z) * step;
            const float y = height(wx, wz);
            const glm::vec3 normal = glm::normalize(glm::vec3(height(wx - step, wz) - height(wx + step, wz),
                                                              2.0f * step,
                                                              height(wx, wz - step) - height(wx, wz + step)));
            result.mesh.vertices.push_back({{wx, y, wz}, normal});
            result.minimum.y = std::min(result.minimum.y, y);
            result.maximum.y = std::max(result.maximum.y, y);
        }
    }
    const auto row = static_cast<std::uint32_t>(resolution + 1);
    for (std::uint32_t z = 0; z < static_cast<std::uint32_t>(resolution); ++z) {
        for (std::uint32_t x = 0; x < static_cast<std::uint32_t>(resolution); ++x) {
            const std::uint32_t i = z * row + x;
            result.mesh.indices.insert(result.mesh.indices.end(), {i, i + row, i + 1, i + 1, i + row, i + row + 1});
        }
    }
    const float spacing = size / static_cast<float>(propsPerSide);
    for (int z = 0; z < propsPerSide; ++z) {
        for (int x = 0; x < propsPerSide; ++x) {
            const int gx = cx * propsPerSide + x;
            const int gz = cz * propsPerSide + z;
            const float wx = originX + (static_cast<float>(x) + hash(gx, gz, m_seed + 1)) * spacing;
            const float wz = originZ + (static_cast<float>(z) + hash(gx, gz, m_seed + 2)) * spacing;
            const float y = height(wx, wz);
            if (y > 32.0f || hash(gx, gz, m_seed + 3) > 0.7f) {
                continue;
            }
            result.props.emplace_back(wx, y - 0.2f, wz, 1.2f + hash(gx, gz, m_seed + 4) * 2.2f);
        }
    }
    result.maximum.y += 8.0f;
    return result;
}

MeshData treeMesh(int sides) {
    MeshData mesh;
    // Three stacked cones.
    for (int tier = 0; tier < 3; ++tier) {
        const float base = 0.25f + static_cast<float>(tier) * 0.45f;
        const float radius = 0.6f - static_cast<float>(tier) * 0.14f;
        const glm::vec3 apex(0.0f, base + 0.9f, 0.0f);
        for (int side = 0; side < sides; ++side) {
            const float a0 = 6.2831853f * static_cast<float>(side) / static_cast<float>(sides);
            const float a1 = 6.2831853f * static_cast<float>(side + 1) / static_cast<float>(sides);
            const glm::vec3 p0(std::cos(a0) * radius, base, std::sin(a0) * radius);
            const glm::vec3 p1(std::cos(a1) * radius, base, std::sin(a1) * radius);
            const glm::vec3 normal = glm::normalize(glm::cross(apex - p0, p1 - p0));
            const auto first = static_cast<std::uint32_t>(mesh.vertices.size());
            mesh.vertices.push_back({p0, normal});
            mesh.vertices.push_back({apex, normal});
            mesh.vertices.push_back({p1, normal});
            mesh.indices.insert(mesh.indices.end(), {first, first + 1, first + 2});
        }
    }
    return mesh;
}

}  // namespace procedural
