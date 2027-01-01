#pragma once

#include <world/world.h>

#include <deque>
#include <optional>
#include <variant>
#include <vector>

namespace bfrost::application
{

    using Component = std::variant<Transform, world::Shape, world::Name, world::Parent>;

    struct Edit
    {
    public:
        world::EntityId Entity;
        Component Value;
        bool IsContinuing = false;
        bool IsAdding = false;
    };

    struct Revived
    {
    public:
        world::EntityId Old;
        world::EntityId New;
    };

    class Commands
    {
    public:
        static constexpr usize DEFAULT_DEPTH = 256;

        explicit Commands(usize depth = DEFAULT_DEPTH);

        void Post(Edit edit);
        void Apply(world::World& world);
        void Created(world::World& world, world::EntityId entity);
        void Destroy(world::World& world, world::EntityId entity);
        std::vector<Revived> TakeRevived();
        void Undo(world::World& world);
        void Redo(world::World& world);
        bool CanUndo() const;
        bool CanRedo() const;
        void Forget(world::EntityId entity);
        void Limit(usize depth);

    private:
        enum class Kind : u8
        {
            Edited,
            Born,
            Died
        };

        struct Change
        {
        public:
            world::EntityId Entity;
            std::optional<Component> Before{};
            Component After{};
            std::vector<Component> Parts{};
            Kind What = Kind::Edited;
        };

        void Record(Change change);
        bool Flip(world::World& world, Change& change, bool isRemoving);
        void Rename(world::World& world, world::EntityId old, world::EntityId fresh);

    private:
        std::vector<Edit> Waiting;
        std::deque<Change> Done;
        std::vector<Change> Undone;
        std::vector<Revived> Fresh;
        usize Depth;
    };

}  // namespace bfrost::application
