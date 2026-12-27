---
date: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
  - "**/CMakeLists.txt"
  - "cmake/**"
  - "**/README.md"
---

# Files and Modules

> **Context**: What each file is for, where it goes and how big it may be. Part of the [engine rules](engine.md).

**Governs:** `engine/`, `editor/`, `player/`, `tools/`, `tests/`, `samples/`, `cmake/` and a game's `src/`.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/files-and-modules.md` | `.claude/rules/files-and-modules.md` |
| Design behind it | [layout](../../../docs/design/architecture/layout.md) | `docs/design/architecture/layout.md` |

## Must

| # | Rule | Checked by |
|---|---|---|
| 1 | Put a module in `engine/foundation/`, `engine/systems/` or `engine/framework/`, one folder each | configure |
| 2 | Put a header other modules use in `include/engine/<module>/`; everything else in `src/` | compiler |
| 3 | Put a unit test in the module's `tests/`, a benchmark in its `bench/`, a cross-module test in the top `tests/` | review |
| 4 | Name a header `.h`, start it with `#pragma once` and keep one main class in it | review |
| 5 | Include what you use, in the order: own header, engine, third-party, standard library | header build |
| 6 | Keep a header to the contract: declarations, types and constants. Put every body in a `.cpp`, except templates and functions that must be `constexpr` | review |
| 7 | Give each module a `cmake/modules/<module>.cmake` that names its sources, and a `README.md` with job, public types and threading rule | review |

## Never

| # | Rule | Checked by |
|---|---|---|
| 1 | No `utils`, `common`, `misc` or `helpers` file or folder, except `shaders/common/`: name the job | `engine.py check` |
| 2 | No `using namespace` in a header, and no third-party include except GLM in a public header | `engine.py check` |
| 3 | No include of another module's `src/` | compiler |
| 4 | No game code under `engine/` | review |
| 5 | No new module unless it has its own dependencies or its own owner; otherwise add a folder | review |
| 6 | No `CMakeLists.txt` except the root one, and no `.cmake` file outside `cmake/`; `samples/*/` and the game template are game projects with their own | `engine.py check` |

Good: `engine/systems/scene/src/serialise/SceneReader.cpp`. Bad: `engine/utils/scene_helpers.cpp`.

## Includes and dependencies

| What | Form |
|---|---|
| A public header, from anywhere | `#include <engine/renderer/Renderer.h>` |
| A private header, inside its module | the path from `src/`: `#include "graph/PassList.h"` |
| Another module | name it in `DEPENDS`, with a row in `cmake/moduleRules.cmake`; never a relative path into it |
| A third-party library | `PRIVATE_DEPENDS`, included only in `.cpp` and private headers; GLM may also be public |

How folders and targets link: [layout](../../../docs/design/architecture/layout.md#how-folders-and-targets-link).

## Inside a module

| What | Where |
|---|---|
| Enums and plain structs that other files use | `include/engine/<module>/Types.h` |
| Constants, when more than a couple | `Constants.h`; the maximums stay in [`Limits.h`](../../../docs/design/subsystems/memory-and-limits.md#which-container) |
| A main class | its own header and source, named after it: one main class per header |
| Macros, all `ENGINE_` prefixed | their own header, `Macros.h` or `<Subject>Macros.h`, with nothing else in it |
| Compiler platform macros such as `_WIN32`, `__APPLE__`, `__EMSCRIPTEN__` | read only in `platform`, which exposes `enum class OperatingSystem` and the constant `OPERATING_SYSTEM` |

Never add an empty or one-line file just to fill this pattern. A type or a constant that one class uses, or one or two constants, stays in that class's header.

## Size limits

| Thing | Aim | Hard limit | Checked by |
|---|---|---|---|
| File | 300 lines | 500 | limits test |
| Header | 150 lines | 300 | review |
| Function | 40 lines | 80 | limits test |
| Parameters | 3 | 5, then use a struct | review |
| Nesting | 2 levels | 4 | review |
| Public methods of a class | 10 | 20 | review |

At a limit, split by job, never into `part-2`. A generated file is exempt and says so on its first line.
