<img src="docs/design/assets/blackfrost-logo.svg" alt="Blackfrost" width="420">

Our own C++20 game engine: web and macOS first, a small 2.5D game first. Private.

**Status:** designed, mostly not built. This repository holds documentation only; no engine code yet. The old web trial's source is kept in [history](docs/design/history).

| Read | For |
|---|---|
| [Start here](docs/design/start-here.md) | The order to read before writing code |
| [Overview](docs/design/overview.md) | Goal and where it stands |
| [High-level design](docs/design/architecture/hld.md) | The whole engine in one sitting |
| [Build plan](docs/design/plan/build-plan.md) | Steps 0 to 11 and how each is accepted |
| [Libraries and stack](docs/design/build/libraries.md) | Tech stack and pinned libraries |
| [Decisions](docs/adr/README.md) | What is chosen and what is open |
| [Brand assets](docs/design/assets) | Logo, icons, splash, editor screens |

## Stack

C++20, CMake with a Python front script, WebGPU behind one GPU boundary (Dawn on native), SDL3, Emscripten for the web. Details and pins are in [libraries](docs/design/build/libraries.md).

## Layout

```text
.claude/        rules and skills for agents
.cursor/        the same rules for Cursor
docs/
  adr/          decision records
  design/       architecture, module designs, build plan, research, history (with the old trial's source), assets
  architecture.md
  TODO.md
```

No code folders yet. Where they will go is in [layout](docs/design/architecture/layout.md).
