---
date: 2026-12-27
tags: [type/index, topic/game-engine]
---

# Blackfrost: review order

> **Context**: The reading path for the engine notes: layout, high-level design, module designs, setup, then the detail. Up: Projects.

Blackfrost, your own game engine in C++20: web and macOS first, then Windows, Linux, Android and iOS; a small 2.5D game first ([goal](overview.md#goal)). The design is written and mostly **not built**; only a [web trial](history/web-trial.md) with its module code exists ([status](overview.md#where-it-stands-2026-12-27)).

## What each folder holds

| Folder or note | Holds | Read it when |
|---|---|---|
| [architecture](architecture/index.md) | layout, high-level design, assets, scenes, components | you need the shape, or where a file goes |
| [lld](lld/index.md) | one design per module, 19 in all | you work inside a module, for [entities](lld/scene.md), [save files](lld/formats.md#common-header), the [renderer](lld/renderer.md), [runtime](lld/app.md) or [diagnostics](lld/debug.md#turning-it-on) |
| [subsystems](subsystems/index.md) | memory and limits, editor, game UI, camera, tiles, hot reload | you pick a [container](subsystems/memory-and-limits.md#which-container) or design outside one module |
| [plan](plan/index.md) | goals, build steps, coverage, risks, open choices | you decide what to build next |
| [build](build/index.md) | CMake, commands, libraries, testing, [performance](build/performance.md) and [scaling](build/performance.md#cheap-now-expensive-later) | you build, check or ship |
| [rules](rules/index.md) | agent rule files, their Cursor copies, the reasons | you write code |
| [research](research/index.md) | [libraries and other engines](research/stack.md); [studio engines, multiplayer, what was checked](research/research.md) | you question a choice |
| [history](history/index.md) | [web trial: what it measured](history/web-trial.md), code snapshot, [architecture review](history/reviews.md#architecture-review), replaced plan | you need the record; it is out of date on purpose |
| [start here](start-here.md), [setup](setup.md), [decisions](decisions.md), [overview](overview.md) | build order, tools, choices, status | before the first line of code |

## Conventions

C++20; `.h` holds the contract and `.cpp` the bodies. Types, functions, members and C++ and shader files are `PascalCase`; locals and folders `camelCase`; constants `UPPER_CASE`; no `m_` or `k` prefix. One `CMakeLists.txt`, at the root; every other CMake file is in `cmake/`. The log is the only singleton. The [naming rule](../../.claude/rules/engine/naming.md) has every form.

## Read in this order

| # | Note | What it answers | Reviewed |
|---|---|---|---|
| 1 | [layout](architecture/layout.md) | where does a file go, and what may depend on what | no |
| 2 | [high-level design](architecture/hld.md) | the whole engine in one sitting | no |
| 3 | [module designs](lld/index.md) | how each of the 19 modules works, and what is unknown | no |
| 4 | [setup](setup.md) | a fresh Mac to a building project | no |

## Start building

| Note | What it does | Reviewed |
|---|---|---|
| [start here](start-here.md) | the order to read before writing code | no |
| [overview](overview.md) | what the engine is and where it stands | yes |
| [decisions](decisions.md) | what is chosen and what waits for you | yes |

## 5. Detail behind the design

| Note | What it does | Reviewed |
|---|---|---|
| [today and files](architecture/01-today-the-trial-is-not-this.md) | the trial, where to edit, how drawing stays apart | yes |
| [assets and tools](architecture/02-assets-and-content-tools.md) | assets, scenes, agents, code rules, decisions | yes |
| [scenes and rules](architecture/03-decision-scenes-are-versioned-json-shipped.md) | formats, units, budgets, trust, saves | yes |
| [components and classes](architecture/components.md) | why each part exists and the main classes | yes |
| [memory and limits](subsystems/memory-and-limits.md) | ownership, containers and maximum sizes | no |
| [editor](subsystems/editor-design.md) | the editor, with screen mockups | no |
| [game UI and other subsystems](subsystems/subsystems.md) | camera, tiles, UI, text, hot reload, deferred parts | no |

## 6. [Plan](plan/index.md): what to build

| Note | What it does | Reviewed |
|---|---|---|
| [goals and graphics](plan/goals-and-graphics.md) | measurable goals and the graphics plan | no |
| [build plan](plan/build-plan.md) | the steps, in order | no |
| [coverage](plan/coverage.md) | every design topic, risks and open choices | no |

## 7. [Build](build/index.md): build, check and ship

| Note | What it does | Reviewed |
|---|---|---|
| [build system](build/build-system.md) | how CMake is set up | no |
| [build and ship](build/build-and-ship.md) | commands and releases | no |
| [libraries](build/libraries.md) | pinned libraries and shader tools | no |
| [safety, testing and checks](build/safety-and-testing.md) | crashes, tests, automatic checks | no |
| [performance and scaling](build/performance.md) | budgets, measuring, growth without rewrites | no |

## 8. [Rules](rules/index.md): how code is written

| Note | What it does | Reviewed |
|---|---|---|
| [C++ rules](rules/cpp-rules.md) | the decisions behind the rules, their sources and the Cursor copy | no |
| [rules for Claude](../../.claude/rules/engine/engine.md) | the rules an agent follows; [each rule file](../../.claude/rules/engine/index.md) | no |

Cursor copies: [classes-and-functions](../../.cursor/rules/engine/classes-and-functions.mdc), [editor-and-debug](../../.cursor/rules/engine/editor-and-debug.mdc), [engine-core](../../.cursor/rules/engine/engine-core.mdc), [entities-and-formats](../../.cursor/rules/engine/entities-and-formats.mdc), [files-and-modules](../../.cursor/rules/engine/files-and-modules.mdc), [logging](../../.cursor/rules/engine/logging.mdc), [memory-and-errors](../../.cursor/rules/engine/memory-and-errors.mdc), [naming](../../.cursor/rules/engine/naming.mdc), [performance](../../.cursor/rules/engine/performance.mdc), [security](../../.cursor/rules/engine/security.mdc), [testing](../../.cursor/rules/engine/testing.mdc), [threading](../../.cursor/rules/engine/threading.mdc), [types-and-containers](../../.cursor/rules/engine/types-and-containers.mdc).
