#include <scene/world.h>

#include <cstdio>

int main()
{
    bfrost::scene::World world;
    const bfrost::scene::EntityId entity = world.Create();
    world.Add<bfrost::scene::Shape>(entity, {});

    world.Each<bfrost::scene::Shape>([&world](bfrost::scene::EntityId at, const bfrost::scene::Shape&)
                                     { world.Remove<bfrost::scene::Shape>(at); });

    std::puts("canary-remove-in-loop: survived");
    return 0;
}
