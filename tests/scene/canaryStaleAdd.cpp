#include <scene/world.h>

#include <cstdio>

int main()
{
    bfrost::scene::World world;
    const bfrost::scene::EntityId gone = world.Create();
    world.Destroy(gone);
    world.Create();

    world.Add<bfrost::scene::Shape>(gone, {});

    std::puts("canary-stale-add: survived");
    return 0;
}
