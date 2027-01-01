#include "sceneEdits.h"

#include "entityEdit.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace bfrost::editor
{

    SceneEdits::SceneEdits(usize depth) : History(depth) {}

    void SceneEdits::Change(Command command, world::World& world, Hierarchy& entities, const Vec3& at)
    {
        const world::EntityId picked = entities.Selected();
        if (command == Command::Undo || command == Command::Redo)
        {
            Asked = command;
        }
        else if (command == Command::SelectNext || command == Command::SelectPrevious)
        {
            entities.SelectStep(world, command == Command::SelectNext ? 1 : -1);
        }
        else if (command == Command::CreateEntity)
        {
            Keep(CreateEntity(world, at), entities);
        }
        else if (command == Command::DuplicateEntity)
        {
            Keep(DuplicateEntity(world, picked), entities);
        }
        else if (command == Command::DeleteEntity && IsMade(picked))
        {
            world.Destroy(picked);
            History.Forget(picked);
            entities.Select({});
        }
        else if (const world::Shape* shape = world.Find<world::Shape>(picked);
                 shape != nullptr && command == Command::ToggleVisibility)
        {
            world::Shape edited = *shape;
            edited.IsHidden = !edited.IsHidden;
            History.Post({picked, edited});
        }
    }

    void SceneEdits::Apply(world::World& world, Hierarchy& entities)
    {
        History.Apply(world);
        const Command asked = std::exchange(Asked, Command::None);
        if (asked == Command::Undo)
        {
            History.Undo(world);
        }
        else if (asked == Command::Redo)
        {
            History.Redo(world);
        }
        else
        {
            return;
        }

        entities.Invalidate();
    }

    application::Commands& SceneEdits::Queue()
    {
        return History;
    }

    bool SceneEdits::IsMade(world::EntityId entity) const
    {
        return std::ranges::find(Made, entity) != Made.end();
    }

    std::vector<SceneEntity> SceneEdits::Kept(world::World& world) const
    {
        std::vector<SceneEntity> kept;
        for (const world::EntityId entity : Made)
        {
            if (world.IsAlive(entity))
            {
                kept.push_back(ReadEntity(world, entity));
            }
        }

        return kept;
    }

    void SceneEdits::Replace(world::World& world, Hierarchy& entities, std::span<const SceneEntity> scene)
    {
        std::optional<usize> picked;
        usize at = 0;
        for (const world::EntityId entity : Made)
        {
            if (world.IsAlive(entity))
            {
                if (entity == entities.Selected())
                {
                    picked = at;
                }

                ++at;
                world.Destroy(entity);
            }
        }

        world.EachAlive([this](world::EntityId entity) { History.Forget(entity); });
        for (const world::EntityId entity : Made)
        {
            History.Forget(entity);
        }

        Made.clear();
        for (const SceneEntity& entity : scene)
        {
            Made.push_back(SpawnEntity(world, entity));
        }

        if (picked)
        {
            entities.Select(*picked < Made.size() ? Made[*picked] : world::EntityId{});
        }

        entities.Invalidate();
    }

    void SceneEdits::Keep(world::EntityId entity, Hierarchy& entities)
    {
        if (entity != world::EntityId{})
        {
            Made.push_back(entity);
            entities.Select(entity);
        }
    }

}  // namespace bfrost::editor
