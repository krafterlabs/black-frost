#include "newGame.h"

#include <doctest/doctest.h>
#include <testing/fakeAudio.h>
#include <testing/fakeRenderer.h>
#include <testing/fakeWindow.h>

namespace
{
    TEST_CASE("TheRightArrowMovesTheBoxRight")
    {
        FakeScreen screen;
        FakeRenderer renderer{screen};
        FakeMixer mixer;
        FakeAudio audio{mixer};
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::world::World world;
        bfrost::application::InputActions input;
        const bfrost::assets::AssetPack pack;
        bfrost::application::ModelLibrary models{renderer, pack};
        bfrost::application::GameContext context{.World = world,
                                                 .Input = input,
                                                 .Renderer = renderer,
                                                 .Audio = audio,
                                                 .Assets = pack,
                                                 .Camera = {},
                                                 .Models = models};
        const auto game = bfrost::application::CreateGame();
        game->OnStart(context);
        state.Down.insert(bfrost::platform::Button::Right);
        input.Read(window);

        game->OnUpdate(context, 0.1F);

        bfrost::f32 moved = 0.0F;
        world.Each<bfrost::Transform>([&moved](bfrost::world::EntityId, const bfrost::Transform& place)
                                      { moved = place.Position.x; });
        CHECK(moved > 0.0F);
    }

}  // namespace
