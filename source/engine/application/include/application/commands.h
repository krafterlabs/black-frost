#pragma once

#include <world/world.h>

#include <deque>
#include <optional>
#include <variant>
#include <vector>

namespace bfrost::application
{

    using Component = std::variant<Transform, world::Shape, world::Name>;

    struct Edit
    {
    public:
        world::EntityId Entity;
        Component Value;
        bool IsContinuing = false;
        bool IsAdding = false;
    };

    class Commands
    {
    public:
        static constexpr usize DEFAULT_DEPTH = 256;

        explicit Commands(usize depth = DEFAULT_DEPTH);

        void Post(Edit edit);
        void Apply(world::World& world);
        void Undo(world::World& world);
        void Redo(world::World& world);
        bool CanUndo() const;
        bool CanRedo() const;
        void Forget(world::EntityId entity);
        void Limit(usize depth);

    private:
        struct Change
        {
        public:
            world::EntityId Entity;
            std::optional<Component> Before;
            Component After;
        };

    private:
        std::vector<Edit> Waiting;
        std::deque<Change> Done;
        std::vector<Change> Undone;
        usize Depth;
    };

}  // namespace bfrost::application
