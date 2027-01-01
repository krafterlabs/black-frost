#include "picking.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <span>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 FLAT = 1.0e-12F;
        const std::array<Vec3, 2> BOX{Vec3{-0.5F}, Vec3{0.5F}};

        std::span<const Vec3> CornersOf(const application::ModelLibrary* models, world::ModelId model)
        {
            return models == nullptr || model.Index == 0 ? std::span<const Vec3>{} : models->CornersOf(model);
        }

        std::optional<f32> HitBox(const Ray& ray)
        {
            const Vec3 first = (BOX[0] - ray.Origin) / ray.Direction;
            const Vec3 second = (BOX[1] - ray.Origin) / ray.Direction;
            const Vec3 enter = glm::min(first, second);
            const Vec3 leave = glm::max(first, second);
            const f32 from = std::max({enter.x, enter.y, enter.z});
            const f32 to = std::min({leave.x, leave.y, leave.z});
            if (!(from <= to) || to < 0.0F)
            {
                return std::nullopt;
            }

            return from >= 0.0F ? from : to;
        }

        std::optional<f32> HitTriangle(const Ray& ray, const Vec3& first, const Vec3& second, const Vec3& third)
        {
            const Vec3 along = second - first;
            const Vec3 across = third - first;
            const Vec3 side = glm::cross(ray.Direction, across);
            const f32 facing = glm::dot(along, side);
            if (std::abs(facing) < FLAT)
            {
                return std::nullopt;
            }

            const Vec3 from = ray.Origin - first;
            const f32 u = glm::dot(from, side) / facing;
            const Vec3 turned = glm::cross(from, along);
            const f32 v = glm::dot(ray.Direction, turned) / facing;
            const f32 distance = glm::dot(across, turned) / facing;
            if (u < 0.0F || v < 0.0F || u + v > 1.0F || distance < 0.0F)
            {
                return std::nullopt;
            }

            return distance;
        }

        std::optional<f32> Hit(const Ray& ray, std::span<const Vec3> corners, bool isBox)
        {
            if (isBox)
            {
                return HitBox(ray);
            }

            std::optional<f32> nearest;
            for (usize at = 0; at + 2 < corners.size(); at += 3)
            {
                const std::optional<f32> hit = HitTriangle(ray, corners[at], corners[at + 1], corners[at + 2]);
                if (hit && (!nearest || *hit < *nearest))
                {
                    nearest = hit;
                }
            }

            return nearest;
        }
    }  // namespace

    Ray RayThrough(const renderer::Camera& camera, Vec2 share, f32 aspect)
    {
        const Vec3 forward = glm::normalize(camera.Target - camera.Position);
        const Vec3 right = glm::normalize(glm::cross(forward, camera.Up));
        const Vec3 up = glm::cross(right, forward);
        const f32 half = std::tan(glm::radians(camera.FieldOfView) * 0.5F);
        const Vec3 direction =
            forward + right * ((share.x * 2.0F - 1.0F) * half * aspect) + up * ((1.0F - share.y * 2.0F) * half);
        return {camera.Position, glm::normalize(direction)};
    }

    world::EntityId Pick(world::World& world, const application::ModelLibrary* models, const Ray& ray)
    {
        world::EntityId picked;
        f32 nearest = std::numeric_limits<f32>::max();
        world.Each<Transform, world::Shape>(
            [&](world::EntityId entity, const Transform& transform, const world::Shape& shape)
            {
                const Mat4 matrix = ToMatrix(transform);
                if (shape.IsHidden || std::abs(glm::determinant(matrix)) < FLAT)
                {
                    return;
                }

                const Mat4 back = glm::inverse(matrix);
                const Ray local{Vec3{back * Vec4{ray.Origin, 1.0F}}, Vec3{back * Vec4{ray.Direction, 0.0F}}};
                const std::optional<f32> hit = Hit(local, CornersOf(models, shape.Model), shape.Model.Index == 0);
                if (hit && *hit < nearest)
                {
                    nearest = *hit;
                    picked = entity;
                }
            });

        return picked;
    }

    std::optional<Bounds> BoundsOf(world::World& world, const application::ModelLibrary* models, world::EntityId entity)
    {
        const Transform* transform = world.Find<Transform>(entity);
        if (transform == nullptr)
        {
            return std::nullopt;
        }

        const world::Shape* shape = world.Find<world::Shape>(entity);
        const std::span<const Vec3> corners =
            shape == nullptr ? std::span<const Vec3>{} : CornersOf(models, shape->Model);
        Vec3 lowest = BOX[0];
        Vec3 highest = BOX[1];
        if (!corners.empty())
        {
            lowest = highest = corners.front();
            for (const Vec3& corner : corners)
            {
                lowest = glm::min(lowest, corner);
                highest = glm::max(highest, corner);
            }
        }

        const Mat4 matrix = ToMatrix(*transform);
        const Vec3 centre{matrix * Vec4{(lowest + highest) * 0.5F, 1.0F}};
        const Vec3 reach{matrix * Vec4{(highest - lowest) * 0.5F, 0.0F}};
        return Bounds{centre, std::max(glm::length(reach), 0.5F)};
    }

}  // namespace bfrost::editor
