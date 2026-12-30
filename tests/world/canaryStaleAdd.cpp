#include <world/world.h>

#include <cstdio>

int main()
{
    bfrost::world::World world;
    const bfrost::world::EntityId gone = world.Create();
    world.Destroy(gone);
    world.Create();

    world.Add<bfrost::world::Shape>(gone, {});

    std::puts("canary-stale-add: survived");
    return 0;
}
