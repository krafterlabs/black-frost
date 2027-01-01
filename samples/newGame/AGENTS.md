# New game

Guide for agents and people. `CLAUDE.md` imports it. The engine is Blackfrost (C++20); this folder holds only the game.

## Commands

```bash
bfrostTool test .
bfrostTool package .
```

`bfrostTool` is in `build/sdk/bin/` of the engine's clone. Run `bfrostTool test .` before you say a change is done.

## Layout

| Path | Holds |
|---|---|
| `game.json` | `name` (letters and digits) and `engine` (must equal the installed version) |
| `src/mainModule.cpp` | `main`: calls `bfrost::runtime::Run(title, game)` |
| `src/` | game code; every `.cpp` is built |
| `tests/` | every `*Test.cpp` is a doctest program |
| `assetsSrc/` | source assets; `.glb` or `.obj` becomes `.mesh` |
| `config/engine.ini` | settings that override the engine's |
| `build/`, `dist/` | generated; never edit or commit |

Do not add a `CMakeLists.txt`: the engine has one for every game.

## Engine API

Include `<engine.h>`. Headers are in the installed package under `build/sdk/debug/include/` of the engine's clone; read them before using a name.

| What | Where |
|---|---|
| `bfrost::application::Game` | override `OnStart`, `OnUpdate(context, seconds)`; optionally `OnDrawHud`, `OnDrawOverlay`, `Shaders`, `Font` |
| `bfrost::application::GameContext` | `World`, `Input`, `Renderer`, `Audio`, `Assets`, `Camera`, `Models` |
| `bfrost::world::World` | `Create`, `Add<T>`, `Find<T>`, `Each<T...>`, `DestroyLater`; `Transform`, `world::Shape`, `world::Name` |
| `bfrost::application::InputActions` | `AddAxis`, `AddButton` in `OnStart`; `Axis`, `IsDown`, `WasPressed` in `OnUpdate` |
| `bfrost::application::ModelLibrary` | `Find("name")` for `assetsSrc/name.glb` |
| `bfrost::application::Hud` | `Text`, `Bar`, `Rect`, placed by `Anchor` on a screen 36 rows tall |
| `bfrost::audio::Audio` | `AddWave` or `Add`, then `Play` or `Loop` |
| `BFROST_LOG_INFO(Game, "x={}", x)` | logging; do not print |

Tests use the fakes in `<testing/fakeRenderer.h>`, `fakeAudio.h` and `fakeWindow.h`.

## Rules

- No exceptions, RTTI, raw `new` or `delete`, or `shared_ptr`.
- Keep an id, not a pointer, past the current call. Initialise every variable.
- `PascalCase` types, functions and members; `camelCase` files and locals; `UPPER_CASE` constants.
- No allocation, string building or virtual call per object in a frame.
- Treat every file, message and save as untrusted.
- Write the test first; a change in behaviour changes its test.
- Input is mouse and keyboard only.
