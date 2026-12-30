#include "geometry.h"

#include <cmath>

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

        vertices.Positions.reserve(count * 3);
        vertices.Normals.reserve(count * 3);
        vertices.Colours.reserve(count * 4);
        for (usize at = 0; at < count; ++at)
        {
            const usize first = at - at % 3;
            const Vec3 normal =
                NormalizeOr(glm::cross(corners[first + 1] - corners[first], corners[first + 2] - corners[first]),
                            {0.0F, 1.0F, 0.0F});
            vertices.Positions.insert(vertices.Positions.end(), {corners[at].x, corners[at].y, corners[at].z});
            vertices.Normals.insert(vertices.Normals.end(), {normal.x, normal.y, normal.z});
            vertices.Colours.insert(vertices.Colours.end(), {tints[at].R, tints[at].G, tints[at].B, tints[at].A});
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
