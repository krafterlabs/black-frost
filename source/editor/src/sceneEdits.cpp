#include "sceneEdits.h"

#include "entityEdit.h"

#include <algorithm>
#include <iterator>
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
            Keep(world, CreateEntity(world, at), entities);
        }
        else if (command == Command::DuplicateEntity)
        {
            Keep(world, DuplicateEntity(world, picked), entities);
        }
        else if (command == Command::DeleteEntity && IsMade(picked))
        {
            History.Destroy(world, picked);
            entities.Select({});
        }
        else if (command == Command::Unparent)
        {
            Adopt(world, picked, {});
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
        if (const std::optional<Adoption> drop = entities.TakeDrop())
        {
            Adopt(world, drop->Child, drop->Parent);
            entities.Invalidate();
        }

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

        for (const application::Revived& revived : History.TakeRevived())
        {
            std::ranges::replace(Made, revived.Old, revived.New);
            entities.Select(revived.New);
        }

        if (asked != Command::None)
        {
            entities.Invalidate();
        }

        Family.Follow(world);
    }

    application::Commands& SceneEdits::Queue()
    {
        return History;
    }

    bool SceneEdits::IsMade(world::EntityId entity) const
    {
        return std::ranges::find(Made, entity) != Made.end();
    }

    void SceneEdits::Adopt(world::World& world, world::EntityId child, world::EntityId parent)
    {
        const bool isOurs = IsMade(child) && (parent == world::EntityId{} || IsMade(parent));
        if (!isOurs || !CanAdopt(world, child, parent))
        {
            return;
        }

        const world::Parent* held = world.Find<world::Parent>(child);
        if ((held != nullptr ? held->Of : world::EntityId{}) != parent)
        {
            History.Post({child, world::Parent{parent}});
        }
    }

    std::vector<SceneEntity> SceneEdits::Kept(world::World& world) const
    {
        std::vector<world::EntityId> alive;
        std::ranges::copy_if(Made, std::back_inserter(alive),
                             [&](world::EntityId entity) { return world.IsAlive(entity); });
        std::vector<SceneEntity> kept;
        for (const world::EntityId entity : alive)
        {
            SceneEntity read = ReadEntity(world, entity);
            const world::Parent* parent = world.Find<world::Parent>(entity);
            const auto above = parent != nullptr ? std::ranges::find(alive, parent->Of) : alive.end();
            if (above != alive.end())
            {
                read.ParentAt = static_cast<usize>(above - alive.begin());
            }

            kept.push_back(std::move(read));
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

        for (usize child = 0; child < scene.size(); ++child)
        {
            if (const std::optional<usize> parent = scene[child].ParentAt; parent && *parent < Made.size())
            {
                world.Add<world::Parent>(Made[child], {Made[*parent]});
            }
        }

        if (picked)
        {
            entities.Select(*picked < Made.size() ? Made[*picked] : world::EntityId{});
        }

        entities.Invalidate();
    }

    void SceneEdits::Keep(world::World& world, world::EntityId entity, Hierarchy& entities)
    {
        if (entity != world::EntityId{})
        {
            History.Created(world, entity);
            Made.push_back(entity);
            entities.Select(entity);
        }
    }

}  // namespace bfrost::editor
