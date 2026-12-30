#include "view/shapes.h"

namespace rimerun
{
    using bfrost::Color;
    using bfrost::f32;
    using bfrost::usize;
    using bfrost::Vec3;

    void Triangle(Model& model, const Vec3& a, const Vec3& b, const Vec3& c, Color tint)
    {
        model.Corners.insert(model.Corners.end(), {a, b, c});
        model.Tints.insert(model.Tints.end(), {tint, tint, tint});
    }

    void Hull(Model& model, std::initializer_list<Vec3> points,
              std::initializer_list<std::initializer_list<usize>> faces, Color tint)
    {
        Vec3 middle{0.0F};
        for (const Vec3& point : points)
        {
            middle += point / static_cast<f32>(points.size());
        }

        for (const std::initializer_list<usize>& face : faces)
        {
            const usize* corner = face.begin();
            const Vec3& a = points.begin()[corner[0]];
            for (usize at = 1; at + 1 < face.size(); ++at)
            {
                const Vec3& b = points.begin()[corner[at]];
                const Vec3& c = points.begin()[corner[at + 1]];
                const bool isOutward = glm::dot(glm::cross(b - a, c - a), a - middle) > 0.0F;
                Triangle(model, a, isOutward ? b : c, isOutward ? c : b, tint);
            }
        }
    }

    void Spike(Model& model, const Vec3& half, Color tint)
    {
        Hull(model,
             {{half.x, 0.0F, 0.0F},
              {-half.x, 0.0F, 0.0F},
              {0.0F, half.y, 0.0F},
              {0.0F, -half.y, 0.0F},
              {0.0F, 0.0F, half.z},
              {0.0F, 0.0F, -half.z}},
             {{0, 2, 4}, {2, 1, 4}, {1, 3, 4}, {3, 0, 4}, {2, 0, 5}, {1, 2, 5}, {3, 1, 5}, {0, 3, 5}}, tint);
    }

}  // namespace rimerun
