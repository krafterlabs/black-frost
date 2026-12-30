#include <scene/world.h>

namespace bfrost::scene
{

    EntityId World::Create()
    {
        if (Free.empty())
        {
            Generations.push_back(1);
            return {static_cast<u32>(Generations.size() - 1), 1};
        }

        const u32 index = Free.back();
        Free.pop_back();
        return {index, ++Generations[index]};
    }

    void World::Destroy(EntityId entity)
    {
        BFROST_VERIFY(Looping == 0);
        if (!IsAlive(entity))
        {
            return;
        }

        for (const std::unique_ptr<Pool>& pool : Pools)
        {
            if (pool)
            {
                pool->Remove(entity.Index);
            }
        }

        ++Generations[entity.Index];
        Free.push_back(entity.Index);
    }

    void World::DestroyLater(EntityId entity)
    {
        Doomed.push_back(entity);
    }

    void World::ApplyDeferred()
    {
        for (const EntityId entity : Doomed)
        {
            Destroy(entity);
        }

        Doomed.clear();
    }

    bool World::IsAlive(EntityId entity) const
    {
        return entity.Index < Generations.size() && Generations[entity.Index] == entity.Generation &&
               entity.Generation % 2 == 1;
    }

    u32 World::Size() const
    {
        return static_cast<u32>(Generations.size() - 1 - Free.size());
    }

    u32 World::NextTypeIndex()
    {
        static u32 next = 0;
        return next++;
    }

}  // namespace bfrost::scene
