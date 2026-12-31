#include "geometry.h"

#include <array>
#include <cmath>
#include <cstring>

namespace bfrost::raylib
{

    Vertices BuildVertices(std::span<const Vec3> corners, std::span<const Color> tints)
    {
        const usize count = corners.size() - corners.size() % 3;
        Vertices vertices;
        if (tints.size() < count)
        {
            return vertices;
        }

        if (count == 0)
        {
            return vertices;
        }

        static_assert(sizeof(Vec3) == 3 * sizeof(f32));
        static_assert(sizeof(Color) == 4 * sizeof(u8));
        vertices.Positions.resize(count * 3);
        vertices.Normals.resize(count * 3);
        vertices.Colours.resize(count * 4);
        std::memcpy(vertices.Positions.data(), corners.data(), count * sizeof(Vec3));
        std::memcpy(vertices.Colours.data(), tints.data(), count * sizeof(Color));
        for (usize first = 0; first < count; first += 3)
        {
            const Vec3 normal =
                NormalizeOr(glm::cross(corners[first + 1] - corners[first], corners[first + 2] - corners[first]),
                            {0.0F, 1.0F, 0.0F});
            const std::array<Vec3, 3> shared{normal, normal, normal};
            std::memcpy(&vertices.Normals[first * 3], shared.data(), sizeof(shared));
        }

        return vertices;
    }

    Vec3 NormalizeOr(const Vec3& vector, const Vec3& fallback)
    {
        const f32 length = glm::length(vector);
        return length > 0.0F && std::isfinite(length) ? vector / length : fallback;
    }

    ViewBasis LookBasis(const Vec3& position, const Vec3& target, const Vec3& up)
    {
        const Vec3 forward = NormalizeOr(target - position, {0.0F, 0.0F, -1.0F});
        const Vec3 spare = NormalizeOr(glm::cross(forward, {0.0F, 0.0F, -1.0F}), {1.0F, 0.0F, 0.0F});
        const Vec3 right = NormalizeOr(glm::cross(forward, up), spare);
        return {.Forward = forward, .Right = right, .Up = glm::cross(right, forward)};
    }

}  // namespace bfrost::raylib
