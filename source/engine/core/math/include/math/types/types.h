#pragma once

#include <base/types.h>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_aligned.hpp>

namespace bfrost
{

    using Vec2 = glm::vec2;
    using Vec3 = glm::vec3;
    using Vec4 = glm::aligned_vec4;
    using IVec2 = glm::ivec2;
    using Mat3 = glm::mat3;
    using Mat4 = glm::aligned_mat4;
    using Quat = glm::quat;

    struct Extent2
    {
    public:
        u32 Width = 0;
        u32 Height = 0;
    };

    struct Color
    {
    public:
        u8 R = 0;
        u8 G = 0;
        u8 B = 0;
        u8 A = 255;
    };

}  // namespace bfrost
