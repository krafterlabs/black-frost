<img src="docs/design/assets/blackfrost-logo.svg" alt="Blackfrost" width="420">

Our own C++20 game engine: web and macOS first, a small jet fighter game first. Private.

**Status:** early. Built so far: a logger, engine settings, an assert and number types in `base`, vector, matrix and transform types in `math`, a minimal sample and the build checks. A window, a game loop, input, entities and box drawing run a first jet sample on Mac and web ([how the core fits together](docs/design/modules/app.md#the-core-today)).

## Start

You need CMake 3.28 or later, Ninja and Apple Clang. Once per clone:

```bash
git config core.hooksPath .githooks
```

```bash
git submodule update --init --depth 1
```

Build and test every environment:

```bash
make all
```

Run `make` alone to list the commands:

| Command | What it does | Output |
|---|---|---|
| `make dev` | build with checks on, and redraw the [graphs](docs/design/modules/app.md#who-calls-whom) if code changed (needs `brew install clang-uml graphviz`) | `build/dev/` |
| `make release` | build optimised | `build/release/` |
| `make web` | build for the browser | `build/web/` |
| `make test` | build dev and run its tests | |
| `make run` | build dev and start the jet game (arrows or W A S D) | |
| `make run-web` | build for the browser and serve `http://localhost:8000/jetFighter.html` | |
| `make memcheck` | run the tests while watching for memory mistakes, such as reading past the end of an array | |
| `make clean` | remove compiled files | |

Each folder under `build/` holds only the programs, their settings and the tests. `build/.cache/` is CMake's own and never needs opening. The web build needs Emscripten 7.0.5 and Python 3.10 or later. `ccache` is used when installed.

## Settings

[config/engine.ini](config/engine.ini) holds the engine's settings, such as the log file and each channel's level: `trace`, `info`, `warn`, `error` or `critical`. Errors and critical messages are always shown. To change one for yourself, put it in `config/user.ini`, which Git ignores:

```ini
[log]
game = trace
```

Run from the repository root, or from `build/dev/`, so the program finds `config/`.

## Checks

```bash
make check
```

It builds dev, then runs the code and document rules, `clang-format` and `clang-tidy`. Lint needs `brew install llvm`; a missing tool is reported as skipped.

## Layout

| Path | Holds |
|---|---|
| `source/engine/<layer>/<module>/` | engine code, in layers `core`, `systems`, `application` |
| `source/runtime/` | the program around a game |
| `source/editor/`, `source/tools/` | the editor and host tools, not built yet |
| `samples/` | small games built on the engine |
| `tests/` | every test, one folder per module |
| `config/` | the engine's settings file |
| `cmake/` | every build file except the root `CMakeLists.txt` ([how](docs/design/build/build-system.md#adding-things)) |
| `vendor/` | other people's libraries, as git submodules |
| `docs/` | design notes and decisions |

## Read next

| Page | For |
|---|---|
| [Start here](docs/design/start-here.md) | the goal and where each note is |
| [Architecture](docs/architecture.md) | the whole engine on one page |
| [Build plan](docs/design/plan/build-plan.md) | the order of work, and how each step is accepted |
| [Coding conventions](docs/coding-conventions.md) | how code is written |
| [Decisions](docs/design/decisions.md) | what is chosen and what is open |
| [To do](docs/TODO.md) | open work |
| [Contributing](CONTRIBUTING.md) | issues, branches and checks |
