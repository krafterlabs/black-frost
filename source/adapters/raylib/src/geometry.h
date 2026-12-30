#pragma once

#include <math/types/types.h>

#include <span>
#include <vector>

namespace bfrost::raylib
{

    struct Vertices
    {
    public:
        std::vector<f32> Positions;
        std::vector<f32> Normals;
        std::vector<u8> Colours;
    };

    struct ViewBasis
    {
    public:
        Vec3 Forward{0.0F, 0.0F, -1.0F};
        Vec3 Right{1.0F, 0.0F, 0.0F};
        Vec3 Up{0.0F, 1.0F, 0.0F};
    };

    Vertices BuildVertices(std::span<const Vec3> corners, std::span<const Color> tints);
    Vec3 NormalizeOr(const Vec3& vector, const Vec3& fallback);
    ViewBasis LookBasis(const Vec3& position, const Vec3& target, const Vec3& up);

}  // namespace bfrost::raylib
