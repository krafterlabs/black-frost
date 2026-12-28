#pragma once

#include <math/types/types.h>

namespace bfrost {

    struct Transform {
    public:
        Vec3 Position{0.0F};
        Quat Rotation{1.0F, 0.0F, 0.0F, 0.0F};
        Vec3 Scale{1.0F};
    };

    [[nodiscard]] Mat4 ToMatrix(const Transform& transform);

}  // namespace bfrost
