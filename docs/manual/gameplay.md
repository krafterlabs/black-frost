---
title: "Write gameplay"
description: "The Game interface and a small working example with its test."
updatedAt: 2027-01-02
---

# Write gameplay

A game is one class that derives from `bfrost::application::Game` (`#include <engine.h>`). The engine owns the window, loop, drawing and sound.

| Override | Called | Needed |
|---|---|---|
| `OnStart(context)` | once: bind input, create entities, place the camera | yes |
| `OnUpdate(context, seconds)` | each frame | yes |
| `OnDrawHud(hud)` | each frame, 2D text and bars on a screen 36 rows tall | no |
| `OnDrawOverlay(context)` | each frame | no |
| `Shaders()`, `Font()` | at start: your pixel shaders; a font file from `assetsSrc/` | no |

| In `GameContext` | Use |
|---|---|
| `World` | `Create`, `Add<T>`, `Find<T>`, `Each<T...>`, `DestroyLater`; `Transform`, `world::Shape`, `world::Name` |
| `Input` | `AddAxis`, `AddButton` in `OnStart`; `Axis`, `IsDown`, `WasPressed` in `OnUpdate`. Keyboard and mouse only |
| `Camera` | `Position`, `Target`, `Clear` colour, `FieldOfView` |
| `Models` | `Find("ship")` for `assetsSrc/ship.glb` or `.obj` |
| `Audio` | `Add` (samples) or `AddWave` (a WAV file's bytes), then `Play` or `Loop` |
| `Assets` | `Find("levels.txt")`: the bytes of a packed file |

A `Shape` with no model draws a box. Keep an entity's id, not a pointer to its parts, between frames. The headers in `build/sdk/debug/include/` are the reference; planned changes to what a game may call are in [to do](../TODO.md).

## Example: collect the coins

Make a project (`bfrostTool new mygame`), then replace `mygame/src/newGame.cpp` with:

```cpp
#include "newGame.h"

#include <array>
#include <cmath>
#include <string>

namespace newgame
{
    namespace
    {
        constexpr bfrost::f32 SPEED = 4.0F;
        constexpr bfrost::f32 REACH = 0.8F;
        constexpr std::array<bfrost::f32, 3> COINS = {-3.0F, 2.0F, 4.0F};

        class NewGame final : public bfrost::application::Game
        {
        public:
            void OnStart(bfrost::application::GameContext& context) override
            {
                using bfrost::platform::Button;
                Move = context.Input.AddAxis({{Button::Left, Button::Right}, {Button::A, Button::D}});
                Again = context.Input.AddButton({Button::R});
                Player = Spawn(context.World, "Player", 0.0F, {64, 200, 180, 255});
                for (bfrost::usize at = 0; at < COINS.size(); ++at)
                {
                    Coins[at] = Spawn(context.World, "Coin", COINS[at], {250, 200, 60, 255});
                }

                context.Camera.Position = {0.0F, 5.0F, 12.0F};
                context.Camera.Target = {0.0F, 0.0F, 0.0F};
                context.Camera.Clear = {24, 28, 36, 255};
            }

            void OnUpdate(bfrost::application::GameContext& context, bfrost::f32 seconds) override
            {
                bfrost::Transform* player = context.World.Find<bfrost::Transform>(Player);
                if (player == nullptr)
                {
                    return;
                }

                player->Position.x += context.Input.Axis(Move) * SPEED * seconds;
                const bool isRestarting = context.Input.WasPressed(Again);
                if (isRestarting)
                {
                    player->Position.x = 0.0F;
                    Score = 0;
                    Label = "Coins: 0";
                }

                for (const bfrost::world::EntityId coin : Coins)
                {
                    auto* shape = context.World.Find<bfrost::world::Shape>(coin);
                    const auto* place = context.World.Find<bfrost::Transform>(coin);
                    if (shape == nullptr || place == nullptr)
                    {
                        continue;
                    }

                    if (isRestarting)
                    {
                        shape->IsHidden = false;
                    }
                    else if (!shape->IsHidden && std::abs(place->Position.x - player->Position.x) < REACH)
                    {
                        shape->IsHidden = true;
                        Label = "Coins: " + std::to_string(++Score);
                    }
                }
            }

            void OnDrawHud(bfrost::application::Hud& hud) override
            {
                hud.Text(bfrost::application::Anchor::TopLeft, {1.0F, 1.0F}, 1.5F, Label, {255, 255, 255, 255});
            }

        private:
            static bfrost::world::EntityId Spawn(bfrost::world::World& world, const char* name, bfrost::f32 x,
                                                 bfrost::Color tint)
            {
                const bfrost::world::EntityId entity = world.Create();
                world.Add<bfrost::world::Name>(entity, {name});
                bfrost::Transform place;
                place.Position.x = x;
                world.Add<bfrost::Transform>(entity, place);
                bfrost::world::Shape shape;
                shape.Tint = tint;
                world.Add<bfrost::world::Shape>(entity, shape);
                return entity;
            }

        private:
            bfrost::application::ActionId Move;
            bfrost::application::ActionId Again;
            bfrost::world::EntityId Player;
            std::array<bfrost::world::EntityId, COINS.size()> Coins;
            std::string Label = "Coins: 0";
            bfrost::u32 Score = 0;
        };
    }  // namespace

    std::unique_ptr<bfrost::application::Game> CreateGame()
    {
        return std::make_unique<NewGame>();
    }

}  // namespace newgame
```

Add `mygame/tests/coinTest.cpp`. The fakes need no window or sound card:

```cpp
#include "newGame.h"

#include <doctest/doctest.h>
#include <testing/fakeAudio.h>
#include <testing/fakeRenderer.h>
#include <testing/fakeWindow.h>

namespace
{
    TEST_CASE("ThePlayerTakesACoinItReaches")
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
        const auto game = newgame::CreateGame();
        game->OnStart(context);
        state.Down.insert(bfrost::platform::Button::Right);
        input.Read(window);

        game->OnUpdate(context, 0.5F);

        bfrost::u32 hidden = 0;
        world.Each<bfrost::world::Shape>([&hidden](bfrost::world::EntityId, const bfrost::world::Shape& shape)
                                         { hidden += shape.IsHidden ? 1U : 0U; });
        CHECK(hidden == 1);
    }

}  // namespace
```

```bash
bfrostTool test mygame
bfrostTool package mygame
```

Both tests pass (the generated one still holds). Move with the arrows or A and D to take the coins; R puts them back.

To log, use `BFROST_LOG_INFO(Game, "score={}", score)`; do not print.
