<img src="docs/design/assets/blackfrost-logo.svg" alt="Blackfrost" width="420">

[![checks](https://github.com/krafterlabs/black-frost/actions/workflows/checks.yml/badge.svg?branch=master)](https://github.com/krafterlabs/black-frost/actions/workflows/checks.yml)

Blackfrost is our own C++20 game engine. It is made to build small 3D and 2.5D games, starting with Rime Run, a low-flying jet game. It is early (version 0.1.0) and not released yet.

![Rime Run: the jet flying along the river](docs/images/jet-fighter.jpg)

## What you get

- An engine: window, mouse and keyboard, 3D meshes, your own sky and surface shaders, HUD, sounds made in code, settings and logging.
- `bfrostTool`: makes a new game, builds and tests it, and packages it.
- An editor that shows your running game, pauses and steps it, lets you change entities with undo, and builds the game.
- A guide for AI agents in every new project.

## What is built and what is not

| Built | Not built |
|---|---|
| Rime Run: free flight, gate race and sortie with combat | keeping a best time or progress after the game closes |
| packaging a game as a Mac app | packaging for the web, signing, installers, Windows |
| engine builds and tests on Mac, web and Linux | Linux as a supported platform (no zip from `package`) |
| editor: hierarchy, properties, game view, content browser, console, statistics, pause, step, undo and redo, move gizmo, rotate and scale gizmos, Scene view with its own camera and click to select, settings, build screen, projects screen | saving a scene, stop, wireframe and grid, undo of create, duplicate and delete, parenting |
| engine archive with installer | a published release |
| raylib draws | [our own renderer](docs/design/modules/own-renderer.md) (designed) |

Also not built: gamepad, touch, physics, saves, animation, multiplayer.

## Install the engine

### What you need

Python 3.9 or later, Git, Make and a network connection for the first setup.

- **Mac:** the Xcode command line tools and [Homebrew](https://brew.sh). `make setup` installs the other tools.
- **Linux (unsupported):** install the tools yourself, then set `CC=clang` and `CXX=clang++`. On Ubuntu 24.04:

```bash
sudo apt-get install clang llvm cmake ninja-build glslang-tools spirv-cross python3 git make \
  libgl1-mesa-dev libx11-dev libxcursor-dev libxi-dev libxinerama-dev libxrandr-dev
export CC=clang CXX=clang++
```

### From a clone

```bash
git clone https://github.com/krafterlabs/black-frost
cd black-frost
make setup
make install
```

The engine and `bfrostTool` are now in `build/sdk/`.

### Without a clone

There is no published release yet. With an engine archive (built by `./bfrost archive`), unpack it, run its `install.sh`, and add the installed `bin/` to your `PATH`. Its `INSTALL.txt` lists what you need. The installed commands are `bfrostTool` and `bfrostEdit`.

## Create a game

Run these in the clone:

```bash
build/sdk/bin/bfrostTool new ../mygame
```

The folder must be missing or empty, and its name letters and digits. You get code, a test, `assetsSrc/`, `config/engine.ini`, `.gitignore`, a README and an `AGENTS.md`. The game is a project of its own: you write no build file.

## Build and test

```bash
build/sdk/bin/bfrostTool test ../mygame
build/sdk/bin/bfrostTool package ../mygame
```

`test` builds the debug game and runs `tests/` (`--config release` or `dist` for the others). `package` builds `../mygame/dist/Mygame.app`.

## Run

```bash
open ../mygame/dist/Mygame.app                             # Mac
"../mygame/dist/Mygame.app/Contents/MacOS/Mygame"          # Linux
make run GAME=jetFighter                                   # Rime Run
```

Rime Run starts on this menu. Choose with W and S, start with Enter; controls are in [its design note](docs/design/game/rime-run.md#controls).

![Rime Run start screen](docs/images/game-menu.jpg)

## The editor

```bash
./bfrost edit jetFighter      # or a folder: ./bfrost edit ../mygame
./bfrost hub                  # pick, make or delete a project
```

![The editor with an entity selected](docs/images/editor.png)

Changes you make in the editor affect the running game only; nothing in the scene is saved. How to use every panel: [editor guide](docs/editor-guide.md).

| Settings | Build and package |
|---|---|
| ![Settings screen](docs/images/editor-settings.png) | ![Build and package screen running the tests](docs/images/editor-build.png) |

Pictures were taken on Linux with software graphics on a virtual display, so frame rates in them mean nothing.

## Commands

| Command | What it does |
|---|---|
| `make build` | build and test the engine: `CONFIG=debug` (default), `release` or `dist`; `PLATFORM=web` |
| `make test` | what CI runs: debug tests, the jet game's included |
| `make setup FOR="build web check"` | install everything the Git hooks need |
| `make all` | set up, format, then run every check |
| `make check`, `format` | every check; format C++, Python and shell |
| `make run GAME=<name or folder>` | install the engine, package and open a game; `CONFIG=release` keeps the logs in the terminal |
| `make edit GAME=<name or folder>` | open a game in the editor (debug build) |
| `make install`, `clean` | write the engine to `build/sdk/`; move outputs to the Trash (`clean` needs the `trash` command) |
| `./bfrost archive`, `smoke <archive>` | build the engine archive; install it in a clean folder and try it |
| `./bfrost bump patch` | raise the version and add the changelog section |

The [dev container](.devcontainer/devcontainer.json) builds the native engine only ([decision 130](docs/design/build/tooling.md#decision-the-dev-container-reads-formats-and-builds-native-only)).

## Read next

| Page | For |
|---|---|
| [Editor guide](docs/editor-guide.md) | using the editor |
| [Agent guide](docs/agent-guide.md) | having an AI agent work on a game or the engine |
| [Start here](docs/design/start-here.md) | the goal and where each note is |
| [Architecture](docs/architecture.md) | the whole engine on one page |
| [Engineer's guide](https://claude.ai/artifact/5ydv5T4hfVWAxJJCVBUxeB) | click-by-click flows, every folder, file and class (`./bfrost guide` builds it) |
| [Layout](docs/design/build/layout.md#what-exists-today) | every folder |
| [Tooling](docs/design/build/tooling.md) | tools, settings, logs and troubleshooting |
| [To do](docs/TODO.md) | open work |
| [Contributing](CONTRIBUTING.md) | branches and checks |
| [Security](SECURITY.md) | reporting a problem |
