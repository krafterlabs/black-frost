#include "parenting.h"

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 FLAT = 1.0e-6F;

        world::EntityId ParentOf(world::World& world, world::EntityId entity)
        {
            const world::Parent* parent = world.Find<world::Parent>(entity);
            return parent != nullptr && world.IsAlive(parent->Of) ? parent->Of : world::EntityId{};
        }

        bool Same(const Transform& left, const Transform& right)
        {
            return left.Position == right.Position && left.Rotation == right.Rotation && left.Scale == right.Scale;
        }

        Vec3 Divided(const Vec3& value, const Vec3& by)
        {
            Vec3 result{0.0F};
            for (int axis = 0; axis < 3; ++axis)
            {
                result[axis] = std::abs(by[axis]) < FLAT ? 0.0F : value[axis] / by[axis];
            }

            return result;
        }

        Transform Within(const Transform& parent, const Transform& child)
        {
            const Quat back = glm::inverse(parent.Rotation);
            return {.Position = Divided(back * (child.Position - parent.Position), parent.Scale),
                    .Rotation = back * child.Rotation,
                    .Scale = Divided(child.Scale, parent.Scale)};
        }

        Transform Under(const Transform& parent, const Transform& local)
        {
            return {.Position = parent.Position + parent.Rotation * (parent.Scale * local.Position),
                    .Rotation = glm::normalize(parent.Rotation * local.Rotation),
                    .Scale = parent.Scale * local.Scale};
        }
    }  // namespace

    bool CanAdopt(world::World& world, world::EntityId child, world::EntityId parent)
    {
        if (!world.IsAlive(child) || (parent != world::EntityId{} && !world.IsAlive(parent)))
        {
            return false;
        }

        for (world::EntityId above = parent; above != world::EntityId{}; above = ParentOf(world, above))
        {
            if (above == child)
            {
                return false;
            }
        }

        return true;
    }

    void Parenting::Follow(world::World& world)
    {
        Order.clear();
        world.Each<world::Parent>(
            [&](world::EntityId child, const world::Parent&)
            {
                u32 depth = 0;
                for (world::EntityId above = ParentOf(world, child); above != world::EntityId{} && depth < world.Size();
                     above = ParentOf(world, above))
                {
                    ++depth;
                }

                Order.emplace_back(depth, child);
            });

        std::ranges::sort(Order, {}, [](const auto& entry) { return entry.first; });
        for (const auto& [depth, child] : Order)
        {
            Move(world, child, ParentOf(world, child));
        }
    }

    void Parenting::Move(world::World& world, world::EntityId child, world::EntityId parent)
    {
        Transform* own = world.Find<Transform>(child);
        const Transform* above = world.Find<Transform>(parent);
        if (own == nullptr || above == nullptr)
        {
            Links.erase(child.Index);
            return;
        }

        const auto [at, isNew] = Links.try_emplace(child.Index);
        Link& link = at->second;
        if (isNew || link.Child != child || link.Parent != parent || !Same(link.ChildSeen, *own))
        {
            link.Local = Within(*above, *own);
        }
        else if (!Same(link.ParentSeen, *above))
        {
            *own = Under(*above, link.Local);
        }

        link.Child = child;
        link.Parent = parent;
        link.ParentSeen = *above;
        link.ChildSeen = *own;
    }

}  // namespace bfrost::editor
