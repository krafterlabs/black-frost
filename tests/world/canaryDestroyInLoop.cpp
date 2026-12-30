#include <world/world.h>

#include <cstdio>

int main()
{
    bfrost::world::World world;
    const bfrost::world::EntityId entity = world.Create();
    world.Add<bfrost::world::Shape>(entity, {});

    world.Each<bfrost::world::Shape>([&world](bfrost::world::EntityId at, const bfrost::world::Shape&)
                                     { world.Destroy(at); });

    std::puts("canary-destroy-in-loop: survived");
    return 0;
}
