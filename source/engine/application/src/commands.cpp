#include <application/commands.h>

#include <algorithm>
#include <optional>
#include <type_traits>
#include <utility>

namespace bfrost::application
{
    namespace
    {
        template <typename Part>
        std::optional<Component> ReadPart(world::World& world, world::EntityId entity)
        {
            if (const Part* present = world.Find<Part>(entity))
            {
                return *present;
            }

            if ((std::is_same_v<Part, world::Name> || std::is_same_v<Part, world::Parent>) && world.IsAlive(entity))
            {
                return Part{};
            }

            return std::nullopt;
        }

        std::optional<Component> Read(world::World& world, world::EntityId entity, const Component& like)
        {
            const auto read = [&](const auto& wanted)
            {
                return ReadPart<std::remove_cvref_t<decltype(wanted)>>(world, entity);
            };

            return std::visit(read, like);
        }

        void Write(world::World& world, world::EntityId entity, const Component& value)
        {
            std::visit([&](const auto& wanted) { world.Add(entity, wanted); }, value);
        }

        void Remove(world::World& world, world::EntityId entity, const Component& like)
        {
            const auto remove = [&](const auto& wanted)
            {
                world.Remove<std::remove_cvref_t<decltype(wanted)>>(entity);
            };

            std::visit(remove, like);
        }

        std::vector<Component> PartsOf(world::World& world, world::EntityId entity)
        {
            std::vector<Component> parts;
            const auto keep = [&](const auto* part)
            {
                if (part != nullptr)
                {
                    parts.emplace_back(*part);
                }
            };

            keep(world.Find<Transform>(entity));
            keep(world.Find<world::Shape>(entity));
            keep(world.Find<world::Name>(entity));
            keep(world.Find<world::Parent>(entity));
            return parts;
        }

        void Follow(Component& value, world::EntityId old, world::EntityId fresh)
        {
            if (world::Parent* parent = std::get_if<world::Parent>(&value); parent != nullptr && parent->Of == old)
            {
                parent->Of = fresh;
            }
        }
    }  // namespace

    Commands::Commands(usize depth) : Depth(depth) {}

    void Commands::Post(Edit edit)
    {
        Waiting.push_back(std::move(edit));
    }

    void Commands::Apply(world::World& world)
    {
        for (const Edit& edit : Waiting)
        {
            std::optional<Component> before = Read(world, edit.Entity, edit.Value);
            const bool isPossible = edit.IsAdding ? !before && world.IsAlive(edit.Entity) : before.has_value();
            if (!isPossible)
            {
                continue;
            }

            Write(world, edit.Entity, edit.Value);
            const bool isSameAction = edit.IsContinuing && Undone.empty() && !Done.empty() &&
                                      Done.back().What == Kind::Edited && Done.back().Entity == edit.Entity &&
                                      Done.back().After.index() == edit.Value.index();
            if (isSameAction)
            {
                Done.back().After = edit.Value;
                continue;
            }

            Record({edit.Entity, std::move(before), edit.Value});
        }

        Waiting.clear();
    }

    void Commands::Created(world::World& world, world::EntityId entity)
    {
        Apply(world);
        if (world.IsAlive(entity))
        {
            Record({.Entity = entity, .What = Kind::Born});
        }
    }

    void Commands::Destroy(world::World& world, world::EntityId entity)
    {
        Apply(world);
        if (world.IsAlive(entity))
        {
            Record({.Entity = entity, .Parts = PartsOf(world, entity), .What = Kind::Died});
            world.Destroy(entity);
        }
    }

    std::vector<Revived> Commands::TakeRevived()
    {
        return std::exchange(Fresh, {});
    }

    void Commands::Record(Change change)
    {
        Undone.clear();
        Done.push_back(std::move(change));
        if (Done.size() > Depth)
        {
            Done.pop_front();
        }
    }

    bool Commands::Flip(world::World& world, Change& change, bool isRemoving)
    {
        if (isRemoving)
        {
            if (!world.IsAlive(change.Entity))
            {
                return false;
            }

            change.Parts = PartsOf(world, change.Entity);
            world.Destroy(change.Entity);
            return true;
        }

        const world::EntityId fresh = world.Create();
        for (const Component& part : change.Parts)
        {
            Write(world, fresh, part);
        }

        Rename(world, change.Entity, fresh);
        Fresh.push_back({change.Entity, fresh});
        change.Entity = fresh;
        return true;
    }

    void Commands::Rename(world::World& world, world::EntityId old, world::EntityId fresh)
    {
        world.Each<world::Parent>(
            [&](world::EntityId, world::Parent& parent)
            {
                if (parent.Of == old)
                {
                    parent.Of = fresh;
                }
            });

        const auto rename = [&](Change& change)
        {
            change.Entity = change.Entity == old ? fresh : change.Entity;
            if (change.Before)
            {
                Follow(*change.Before, old, fresh);
            }

            Follow(change.After, old, fresh);
            for (Component& part : change.Parts)
            {
                Follow(part, old, fresh);
            }
        };

        std::ranges::for_each(Done, rename);
        std::ranges::for_each(Undone, rename);
        for (Edit& edit : Waiting)
        {
            edit.Entity = edit.Entity == old ? fresh : edit.Entity;
            Follow(edit.Value, old, fresh);
        }
    }

    void Commands::Undo(world::World& world)
    {
        while (!Done.empty())
        {
            Change change = std::move(Done.back());
            Done.pop_back();
            if (change.What != Kind::Edited)
            {
                if (Flip(world, change, change.What == Kind::Born))
                {
                    Undone.push_back(std::move(change));
                    return;
                }

                continue;
            }

            if (Read(world, change.Entity, change.After))
            {
                if (change.Before)
                {
                    Write(world, change.Entity, *change.Before);
                }
                else
                {
                    Remove(world, change.Entity, change.After);
                }

                Undone.push_back(std::move(change));
                return;
            }
        }
    }

    void Commands::Redo(world::World& world)
    {
        while (!Undone.empty())
        {
            Change change = std::move(Undone.back());
            Undone.pop_back();
            if (change.What != Kind::Edited)
            {
                if (Flip(world, change, change.What == Kind::Died))
                {
                    Done.push_back(std::move(change));
                    return;
                }

                continue;
            }

            const bool isPossible =
                change.Before ? Read(world, change.Entity, change.After).has_value() : world.IsAlive(change.Entity);
            if (isPossible)
            {
                Write(world, change.Entity, change.After);
                Done.push_back(std::move(change));
                return;
            }
        }
    }

    bool Commands::CanUndo() const
    {
        return !Done.empty();
    }

    bool Commands::CanRedo() const
    {
        return !Undone.empty();
    }

    void Commands::Forget(world::EntityId entity)
    {
        const auto isGone = [entity](const auto& edit)
        {
            return edit.Entity == entity;
        };

        std::erase_if(Waiting, isGone);
        std::erase_if(Done, isGone);
        std::erase_if(Undone, isGone);
    }

    void Commands::Limit(usize depth)
    {
        Depth = depth;
        while (Done.size() > Depth)
        {
            Done.pop_front();
        }
    }

}  // namespace bfrost::application
