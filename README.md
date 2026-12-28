<img src="docs/design/assets/blackfrost-logo.svg" alt="Blackfrost" width="420">

Our own C++20 game engine: web and macOS first, a small 2.5D game first. Private.

**Status:** designed, mostly not built. This repository holds documentation and an empty folder layout; no code yet.

| Read | For |
|---|---|
| [Start here](docs/design/start-here.md) | The order to read before writing code |
| [Overview](docs/design/overview.md) | Goal and where it stands |
| [High-level design](docs/design/architecture/hld.md) | The whole engine in one sitting |
| [Coding conventions](docs/coding-conventions.md) | One page of how code is written, to sign off |
| [Build plan](docs/design/plan/build-plan.md) | Steps 0 to 11 and how each is accepted |
| [Libraries and stack](docs/design/build/libraries.md) | Tech stack and pinned libraries |
| [Decisions](docs/adr/README.md) | What is chosen and what is open |
| [Brand rules](.claude/rules/brand.md) | Name, colours, type, which logo file to use |
| [Brand assets](docs/design/assets) | Logo, icons, splash, editor screens |

## Stack

C++20, CMake with a Python front script, WebGPU behind one GPU boundary (Dawn on native), SDL3, Emscripten for the web. Details and pins are in [libraries](docs/design/build/libraries.md).

## Layout

```text
.claude/        rules and skills for agents
.cursor/        pointers to the same rules for Cursor
.github/        code owners, the issue template and the checks
.githooks/      the pre-push hook
cmake/          every target, flag and pin (empty)
engine/
  foundation/   core math jobs reflect formats platform
  systems/      gpu renderer assets scene physics audio animation
  framework/    app project bindings control services
player/         game program
samples/        minimal: the smallest game
tests/          tests that cross modules
tools/          engine.py and host programs
docs/
  adr/          decision records
  design/       architecture, module designs, build plan, research, history, assets
  diagrams/     draw.io sources and SVG exports
  architecture.md
  coding-conventions.md
  TODO.md
```

The code folders hold READMEs only. The full design is in [layout](docs/design/architecture/layout.md).
