#include <doctest/doctest.h>
#include <geometry.h>

#include <array>

namespace
{
    using bfrost::Color;
    using bfrost::Vec3;
    using bfrost::raylib::BuildVertices;
    using bfrost::raylib::LookBasis;
    using bfrost::raylib::NormalizeOr;
    using bfrost::raylib::Vertices;
    using bfrost::raylib::ViewBasis;

    bool IsNear(const Vec3& actual, const Vec3& expected)
    {
        return glm::all(glm::lessThan(glm::abs(actual - expected), Vec3{0.0001F}));
    }

    TEST_CASE("BuildVerticesTriangleGivesItsFaceNormal")
    {
        const std::array<Vec3, 3> corners{Vec3{0.0F, 0.0F, 0.0F}, Vec3{1.0F, 0.0F, 0.0F}, Vec3{0.0F, 1.0F, 0.0F}};
        const std::array<Color, 3> tints{};

        const Vertices vertices = BuildVertices(corners, tints);

        CHECK(vertices.Positions.size() == 9);
        CHECK(vertices.Colours.size() == 12);
        CHECK(IsNear({vertices.Normals[0], vertices.Normals[1], vertices.Normals[2]}, {0.0F, 0.0F, 1.0F}));
    }

    TEST_CASE("BuildVerticesDegenerateTriangleGivesAnUpNormal")
    {
        const std::array<Vec3, 3> corners{Vec3{1.0F}, Vec3{1.0F}, Vec3{1.0F}};
        const std::array<Color, 3> tints{};

        const Vertices vertices = BuildVertices(corners, tints);

        CHECK(IsNear({vertices.Normals[0], vertices.Normals[1], vertices.Normals[2]}, {0.0F, 1.0F, 0.0F}));
    }

    TEST_CASE("BuildVerticesFewerThanThreeCornersGivesNothing")
    {
        const std::array<Vec3, 2> corners{};
        const std::array<Color, 2> tints{};

        const Vertices none = BuildVertices({}, {});
        const Vertices two = BuildVertices(corners, tints);

        CHECK(none.Positions.empty());
        CHECK(two.Positions.empty());
    }

    TEST_CASE("BuildVerticesLeftOverCornerIsDropped")
    {
        const std::array<Vec3, 4> corners{};
        const std::array<Color, 4> tints{};

        const Vertices vertices = BuildVertices(corners, tints);

        CHECK(vertices.Positions.size() == 9);
    }

    TEST_CASE("BuildVerticesFewerTintsThanCornersGivesNothing")
    {
        const std::array<Vec3, 3> corners{};
        const std::array<Color, 2> tints{};

        const Vertices vertices = BuildVertices(corners, tints);

        CHECK(vertices.Positions.empty());
    }

    TEST_CASE("BuildVerticesTwoTrianglesKeepEveryCornerInOrder")
    {
        const std::array<Vec3, 6> corners{Vec3{0.0F, 0.0F, 0.0F}, Vec3{1.0F, 0.0F, 0.0F}, Vec3{0.0F, 1.0F, 0.0F},
                                          Vec3{2.0F, 0.0F, 0.0F}, Vec3{2.0F, 0.0F, 3.0F}, Vec3{5.0F, 0.0F, 0.0F}};
        const std::array<Color, 6> tints{Color{1, 2, 3, 4},     Color{5, 6, 7, 8},     Color{9, 10, 11, 12},
                                         Color{13, 14, 15, 16}, Color{17, 18, 19, 20}, Color{21, 22, 23, 24}};

        const Vertices vertices = BuildVertices(corners, tints);

        const std::vector<bfrost::f32> positions{0.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F,
                                                 2.0F, 0.0F, 0.0F, 2.0F, 0.0F, 3.0F, 5.0F, 0.0F, 0.0F};
        const std::vector<bfrost::f32> normals{0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 1.0F,
                                               0.0F, 1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F, 1.0F, 0.0F};
        const std::vector<bfrost::u8> colours{1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12,
                                              13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24};
        CHECK(vertices.Positions == positions);
        CHECK(vertices.Normals == normals);
        CHECK(vertices.Colours == colours);
    }

    TEST_CASE("NormalizeOrZeroVectorGivesTheFallback")
    {
        const Vec3 zero{0.0F};

        const Vec3 direction = NormalizeOr(zero, {0.0F, 1.0F, 0.0F});

        CHECK(IsNear(direction, {0.0F, 1.0F, 0.0F}));
    }

    TEST_CASE("LookBasisStraightDownWithUpAlongItKeepsUnitAxes")
    {
        const Vec3 position{0.0F, 20.0F, 0.0F};

        const ViewBasis basis = LookBasis(position, Vec3{0.0F}, {0.0F, 1.0F, 0.0F});

        CHECK(IsNear(basis.Forward, {0.0F, -1.0F, 0.0F}));
        CHECK(IsNear(basis.Right, {1.0F, 0.0F, 0.0F}));
        CHECK(IsNear(basis.Up, {0.0F, 0.0F, -1.0F}));
    }

    TEST_CASE("LookBasisTargetAtThePositionLooksAlongMinusZ")
    {
        const Vec3 position{1.0F, 2.0F, 3.0F};

        const ViewBasis basis = LookBasis(position, position, {0.0F, 1.0F, 0.0F});

        CHECK(IsNear(basis.Forward, {0.0F, 0.0F, -1.0F}));
        CHECK(IsNear(basis.Right, {1.0F, 0.0F, 0.0F}));
        CHECK(IsNear(basis.Up, {0.0F, 1.0F, 0.0F}));
    }

    TEST_CASE("LookBasisUpAlongMinusZAndViewAlongItKeepsUnitAxes")
    {
        const Vec3 up{0.0F, 0.0F, -1.0F};

        const ViewBasis basis = LookBasis(Vec3{0.0F}, up, up);

        CHECK(IsNear(basis.Right, {1.0F, 0.0F, 0.0F}));
    }
}  // namespace
