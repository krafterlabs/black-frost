#include <math/types/transform.h>

#include <doctest/doctest.h>

namespace {
    bool IsNear(const bfrost::Vec4& actual, const bfrost::Vec4& expected) {
        for (int index = 0; index < 4; ++index) {
            if (actual[index] - expected[index] > 0.0001F || expected[index] - actual[index] > 0.0001F) {
                return false;
            }
        }
        return true;
    }

    TEST_CASE("Vec4AndMat4AreAlignedForSimd") {
        // Arrange
        constexpr bfrost::usize simdWidth = 16;

        // Act
        constexpr bfrost::usize vector = alignof(bfrost::Vec4);
        constexpr bfrost::usize matrix = alignof(bfrost::Mat4);

        // Assert
        CHECK(vector == simdWidth);
        CHECK(matrix == simdWidth);
        CHECK(sizeof(bfrost::Vec3) == 12);
    }

    TEST_CASE("TransformToMatrixScalesRotatesThenMoves") {
        // Arrange
        bfrost::Transform transform;
        transform.Position = {10.0F, 0.0F, 0.0F};
        transform.Rotation = {0.70710678F, 0.0F, 0.0F, 0.70710678F};
        transform.Scale = {2.0F, 2.0F, 2.0F};

        // Act
        const bfrost::Vec4 moved = bfrost::ToMatrix(transform) * bfrost::Vec4{1.0F, 0.0F, 0.0F, 1.0F};

        // Assert
        CHECK(IsNear(moved, {10.0F, 2.0F, 0.0F, 1.0F}));
    }
}  // namespace
