<img src="docs/design/assets/blackfrost-logo.svg" alt="Blackfrost" width="420">

[![checks](https://github.com/krafterlabs/black-frost/actions/workflows/checks.yml/badge.svg?branch=master)](https://github.com/krafterlabs/black-frost/actions/workflows/checks.yml)

Our own C++20 game engine for Mac and web, built to make small 2.5D games, starting with a low-flying jet game. Early, and not released.

![The Blackfrost splash](docs/images/splash.png)

![Rime Run: the jet over terrain and water](docs/images/jet-fighter.png)

## A game made with it

[Rime Run](docs/design/game/rime-run.md), in `games/jetFighter/`: fly a jet low over terrain and water.

## What works today

| Works | Not built |
|---|---|
| Rime Run flight, chase and cockpit views, crash and restart, boost by flying low | gates, combat, menus |
| 3D meshes, a game's own sky and surface shaders, HUD, sounds made in code, a read-only editor | editing in the editor |
| keyboard and mouse input, settings, logging, resizable window on desktop | saving, gamepad and touch |
| engine builds and tests for Mac and web | packaging a web game |
| `bfrostTool` tests and packages a game as a Mac app | samples |

## Quick start: your own game

You need a Mac with the Xcode command line tools, Python 3.9 or later, [Homebrew](https://brew.sh) and a network connection for the first setup.

```bash
git clone https://github.com/krafterlabs/black-frost
cd black-frost
make setup
make install
build/sdk/bin/bfrostTool new ../mygame
build/sdk/bin/bfrostTool test ../mygame
build/sdk/bin/bfrostTool package ../mygame
open ../mygame/dist/Mygame.app
./bfrost edit ../mygame
```

`new` makes a whole project in an empty or new folder: code, a test, `assetsSrc/`, `config/engine.ini`, `.gitignore`, a README with its commands and an `AGENTS.md` that tells an AI agent the layout, the engine API and the rules. The game's name is the folder's, in letters and digits. `./bfrost hub` makes the same project inside `games/`, opens it and moves it to the Trash. `edit` takes a game's name or folder.

Without a clone, take the engine archive from a release, run its `install.sh` and use `bfrostTool` and `bfrostEdit` from the installed `bin/`; its `INSTALL.txt` lists what you need first. No release is published yet.

`make run GAME=jetFighter` plays Rime Run. Linux is not a supported platform: the engine and a game build and run there, but `package` makes no zip and you install the tools yourself. In a codespace, the [dev container](.devcontainer/devcontainer.json) reads, formats and builds the native engine only ([decision 130](docs/design/build/tooling.md#decision-the-dev-container-reads-formats-and-builds-native-only)).

## Commands

| Command | What it does |
|---|---|
| `make build` | build and test the engine: `CONFIG=debug` (default), `release` or `dist`; `PLATFORM=web` |
| `make test` | what CI runs: compile and run the debug tests, the jet game's included |
| `make setup FOR="build web check"` | install everything the Git hooks need, before a first commit |
| `make all` | set up, format, then run every check |
| `make check`, `format` | every check; format C++, Python and shell |
| `make run GAME=jetFighter` | install the engine, package the game and open it; add `CONFIG=release` for the logs in the terminal |
| `make edit GAME=jetFighter` | open the game inside the editor (debug build) |
| `./bfrost archive`, `smoke <archive>` | build the installable engine archive into `build/archive/`; install it in a clean folder and make a game with it |
| `./bfrost bump patch` | raise the version (`major`, `minor`, `patch` or `X.Y.Z`) and add the changelog section |
| `make install`, `clean` | write the engine and `bfrostTool` to `build/sdk/`; move outputs to the Trash |

## Read next

| Page | For |
|---|---|
| [Engineer's guide](https://claude.ai/artifact/5ydv5T4hfVWAxJJCVBUxeB) | what is built and why, click-by-click flows, every folder, file and class |
| [Start here](docs/design/start-here.md) | the goal and where each note is |
| [Architecture](docs/architecture.md) | the whole engine on one page |
| [Layout](docs/design/build/layout.md#what-exists-today) | every folder |
| [Tooling](docs/design/build/tooling.md) | tools, settings, logs and troubleshooting |
| [To do](docs/TODO.md) | open work |
| [Contributing](CONTRIBUTING.md) | issues, branches and checks |
| [Security](SECURITY.md) | reporting a problem |
