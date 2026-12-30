<img src="docs/design/assets/blackfrost-logo.svg" alt="Blackfrost" width="420">

Our own C++20 game engine: web and macOS first, a small jet fighter game first. Private.

**Status:** early. CMake builds the engine and the runtime only. The first game, [Rime Run](docs/design/game/rime-run.md), is built by the engine's own tool, not by this repository's build ([game tooling](docs/design/modules/game-tooling.md)). The engine builds for Mac and web ([how the core fits together](docs/design/modules/app.md#the-core-today)). Only macOS is tried as a build machine. There is no release yet.

## What you need

| Need | Why |
|---|---|
| a Mac with the Xcode command line tools (`xcode-select --install`) | compiler, `clang-format`, Git, Make |
| Python 3.9 or later | runs `./bfrost` |
| [Homebrew](https://brew.sh) | `make setup` installs the tools with it |
| a network connection | the first setup fetches the libraries and tools |

## First run

```bash
make setup
```

```bash
make build
```

`make setup` fetches the libraries in `vendor/`, installs the build tools that are missing, turns on the Git hooks and prepares your editor. `make build` builds the engine and runs its tests. `make` alone lists the commands.

In VS Code or Cursor, accept the recommended clangd extension ([editors](docs/design/build/build-system.md#editors)).

## Set up for committing

The Git hooks build, test, lint and, on push, make web builds too. Install all of it before the first commit:

```bash
make setup FOR="build web check"
```

The web build needs Emscripten (tried with 7.0.5; setup installs the newest) and Python 3.10 or later.

## Commands

Every command is `./bfrost`; the Makefile only calls it. The logic is in `tools/` ([tooling](docs/design/build/tooling.md)). CMake builds and tests the engine and the runtime, nothing else.

| Command | What it does |
|---|---|
| `make all` | set up for build, web and check, format, then run every check |
| `make build` | build and test one profile: `CONFIG=debug` (default), `release` or `dist`; `PLATFORM=web` |
| `make check` | every check (needs the `web` and `check` setup jobs) |
| `make format` | format C++, Python and shell (needs the `check` job) |
| `make install` | write the engine package and `bfrostTool` to `build/sdk/` |
| `make clean` | move `bin/`, `bin-int/` and `build/` to the Trash |

`bin/<Config>-<system>-<arch>/` holds the tests. `bin-int/` is what the build writes on the way. `ccache` is used when installed.

## Settings

[config/engine.ini](config/engine.ini) holds the engine's settings, such as the log file and each channel's level: `trace`, `info`, `warn`, `error` or `critical`. A debug build shows `trace` and up, release and dist show `info` and up. Errors and critical messages are always shown. To change one for yourself, put it in `config/user.ini`, which Git ignores:

```ini
[log]
game = trace
```

A packaged game reads the `config/` inside its app.

## A game

```bash
make install
build/sdk/bin/bfrostTool test games/jetFighter
build/sdk/bin/bfrostTool package games/jetFighter
```

The app is `games/jetFighter/dist/RimeRun.app`. Mac only: a web game is not built yet.

## Log file

The path is relative to the folder the program runs in. A web build logs to the browser console. Test output is in `bin-int/<Config>-<system>-<arch>/test.log`.

## Troubleshooting

| Problem | Do |
|---|---|
| `vendor/... is missing` | `make setup` (needs the network) |
| warning: a library is not at its pinned commit | `git submodule update --init --depth 1` |
| `... is not installed` | `make setup FOR="build web check"` |
| editor shows errors that the build does not | `make setup` (`FOR=web` for web files); needed after `make clean` |
| commit refused: `not formatted` | run the command it prints, then commit again |
| commit refused: `the diagrams changed` | stage `docs/diagrams/` and commit again |
| commit refused otherwise | run `./bfrost check --quick` and fix the first failure |

## Layout

| Part | What it is | Where |
|---|---|---|
| Engine | libraries a game links: window, drawing, sound, assets, the frame loop | `source/engine/` |
| Adapters | the engine's interfaces, implemented with one library (raylib) | `source/adapters/` |
| Runtime | the program around a game: reads settings, builds the engine, runs the game | `source/runtime/` |
| Game | rules and content, using the engine's public headers. Built by `bfrostTool` | `games/<name>/` |
| Editor | a program to build scenes. **Designed, not built**: it has no folder yet | later `source/editor/` |
| Build system | `Makefile` calls `./bfrost` (Python, `tools/`), which runs CMake (`cmake/`) | root, `tools/`, `cmake/` |

```text
black-frost/
  source/
    engine/
      core/            needs nothing above it
        base/          number types, asserts, log, settings
        math/          vectors, matrices, transforms
        platform/      window, input, main loop
      systems/         built on core
        renderer/      meshes, shaders, flat drawing
        scene/         entities and components
        audio/         sounds
        assets/        the packed asset file
      application/     built on both: Game, input actions, frame loop, engine.h
    adapters/raylib/   the interfaces, implemented with raylib
    runtime/           runs a game
    shaders/           the engine's shaders
  games/jetFighter/    assetsSrc/  shaders/  src/ (flight/ rules, view/ shaders and HUD)
  samples/minimal/     the smallest program on the engine (not built today)
  tests/               one folder per module; tooling/ for the Python tools
  cmake/               every build file except the root CMakeLists.txt
  tools/               setup, build and check
  config/              engine settings
  docs/                architecture.md, TODO.md, coding-conventions.md
    design/            build/  game/  modules/  plan/  research/  assets/
    diagrams/          drawn from the code
  vendor/              libraries, as git submodules
```

Each module is `include/<module>/` (public headers) and `src/`. File by file: [layout](docs/design/build/layout.md#what-exists-today). Built tests go to `bin/<Config>-<system>-<arch>/tests/`.

## Read next

| Page | For |
|---|---|
| [Start here](docs/design/start-here.md) | the goal and where each note is |
| [Architecture](docs/architecture.md) | the whole engine on one page |
| [Tooling](docs/design/build/tooling.md) | what is built, how, and with which tools |
| [Build plan](docs/design/plan/build-plan.md) | the order of work, and how each step is accepted |
| [Coding conventions](docs/coding-conventions.md) | how code is written |
| [Decisions](docs/design/decisions.md) | what is chosen and what is open |
| [To do](docs/TODO.md) | open work |
| [Contributing](CONTRIBUTING.md) | issues, branches and checks |
| [Security](SECURITY.md) | reporting a problem |
