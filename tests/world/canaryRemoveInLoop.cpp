#include <world/world.h>

#include <cstdio>

int main()
{
    bfrost::world::World world;
    const bfrost::world::EntityId entity = world.Create();
    world.Add<bfrost::world::Shape>(entity, {});

    world.Each<bfrost::world::Shape>([&world](bfrost::world::EntityId at, const bfrost::world::Shape&)
                                     { world.Remove<bfrost::world::Shape>(at); });

    std::puts("canary-remove-in-loop: survived");
    return 0;
}
