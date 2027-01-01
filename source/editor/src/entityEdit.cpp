#include "entityEdit.h"

#include "names.h"
#include "outline.h"

#include <math/types/transform.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace bfrost::editor
{
    namespace
    {
        constexpr Color NEW_TINT{.R = 242, .G = 166, .B = 59};
    }  // namespace

    f32 Sane(f32 value, f32 usual)
    {
        return std::isfinite(value) ? std::clamp(value, -VALUE_LIMIT, VALUE_LIMIT) : usual;
    }

    world::EntityId CreateEntity(world::World& world, const Vec3& at)
    {
        const world::EntityId entity = world.Create();
        world.Add<Transform>(entity, {.Position = at});
        world.Add<world::Shape>(entity, {.Tint = NEW_TINT, .Model = {}});
        world.Add<world::Name>(entity, {"New entity"});
        return entity;
    }

    world::EntityId DuplicateEntity(world::World& world, world::EntityId entity)
    {
        if (!world.IsAlive(entity))
        {
            return {};
        }

        const world::EntityId copy = world.Create();
        if (const Transform* transform = world.Find<Transform>(entity))
        {
            world.Add<Transform>(copy, Transform{*transform});
        }

        if (const world::Shape* shape = world.Find<world::Shape>(entity))
        {
            world.Add<world::Shape>(copy, world::Shape{*shape});
        }

        if (const world::Parent* parent = world.Find<world::Parent>(entity))
        {
            world.Add<world::Parent>(copy, world::Parent{*parent});
        }

        if (const world::Name* name = world.Find<world::Name>(entity))
        {
            world.Add<world::Name>(copy, {name->Text + " copy"});
        }

        return copy;
    }

    std::string CopiedText(Command command, world::World& world, const application::ModelLibrary* models,
                           world::EntityId entity)
    {
        if (!world.IsAlive(entity))
        {
            return {};
        }

        if (command == Command::CopyEntityName)
        {
            return NameOf(world, entity);
        }

        if (const Transform* transform = world.Find<Transform>(entity);
            transform != nullptr && command == Command::CopyTransform)
        {
            return TransformText(*transform);
        }

        if (const world::Shape* shape = world.Find<world::Shape>(entity);
            shape != nullptr && command == Command::CopyMeshName)
        {
            return MeshName(models != nullptr ? models->NameOf(shape->Model) : std::string_view{}, shape->Model);
        }

        return {};
    }

}  // namespace bfrost::editor
