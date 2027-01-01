#include <application/commands.h>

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

            if (std::is_same_v<Part, world::Name> && world.IsAlive(entity))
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
                                      Done.back().Entity == edit.Entity &&
                                      Done.back().After.index() == edit.Value.index();
            if (isSameAction)
            {
                Done.back().After = edit.Value;
                continue;
            }

            Undone.clear();
            Done.push_back({edit.Entity, std::move(before), edit.Value});
            if (Done.size() > Depth)
            {
                Done.pop_front();
            }
        }

        Waiting.clear();
    }

    void Commands::Undo(world::World& world)
    {
        while (!Done.empty())
        {
            Change change = std::move(Done.back());
            Done.pop_back();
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
