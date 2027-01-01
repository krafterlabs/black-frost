#pragma once

#include <application/modelLibrary.h>

#include <optional>

namespace bfrost::editor
{

    struct Ray
    {
    public:
        Vec3 Origin{0.0F};
        Vec3 Direction{0.0F, 0.0F, -1.0F};
    };

    struct Bounds
    {
    public:
        Vec3 Centre{0.0F};
        f32 Radius = 1.0F;
    };

    Ray RayThrough(const renderer::Camera& camera, Vec2 share, f32 aspect);
    world::EntityId Pick(world::World& world, const application::ModelLibrary* models, const Ray& ray);
    std::optional<Bounds> BoundsOf(world::World& world, const application::ModelLibrary* models,
                                   world::EntityId entity);

}  // namespace bfrost::editor
