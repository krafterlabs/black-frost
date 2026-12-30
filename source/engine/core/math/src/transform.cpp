#include <math/types/transform.h>

#include <glm/gtc/matrix_transform.hpp>

namespace bfrost
{
    Mat4 ToMatrix(const Transform& transform)
    {
        const glm::mat4 moved = glm::translate(glm::mat4{1.0F}, transform.Position);
        return Mat4(glm::scale(moved * glm::mat4_cast(transform.Rotation), transform.Scale));
    }
}  // namespace bfrost
