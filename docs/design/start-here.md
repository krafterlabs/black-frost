---
title: "Start Here to Build"
description: "The one page to read before writing the first line of the engine."
updatedAt: 2026-12-27
tags: [type/overview, topic/game-engine, topic/architecture]
status: active
---

# Start Here to Build

> **Context**: The one page to read before writing the first line of the engine. Up: [Blackfrost](overview.md).

## The short answer

Build a small 2.5D engine, web and Mac first, following the [build plan](plan/build-plan.md): pass each step's checks before the next. The new engine is not started; only the [web trial](history/web-trial.md) is built.

## Read in this order

| # | Note | What you take from it |
|---|---|---|
| 0 | [High-level design](architecture/hld.md), [module designs](lld/index.md), [setup](setup.md) | the shape, your module, the tools |
| 1 | [Build plan](plan/build-plan.md) | scope, steps, files and checks |
| 2 | [Rules](../../.claude/rules/engine/engine.md) | how to write every file |
| 3 | [Folder layout](architecture/layout.md) | where the file goes |
| 4 | [Components](architecture/components.md) | what each module is for |
| 5 | [Variables and memory](subsystems/memory-and-limits.md), [limits](subsystems/memory-and-limits.md#which-container) | ownership, pointers, containers, maximums |
| 6 | [Build system](build/build-system.md) | how it is built and checked |
| 7 | the design note your step names, such as [platform](lld/platform.md), [GPU device](lld/gpu.md) or [libraries](build/libraries.md) | the details |

[Decisions](decisions.md) lists every major choice and its status.

## Set up

[Setup](setup.md) covers tools, checks, the template and the engine repository.

## Choices with a default

Each holds until you say otherwise; technical rows are each a **Default, not yet confirmed by the owner** ([defaults](plan/coverage.md#defaults-for-open-technical-choices)). None blocks steps 0 to 7. C++20 and own component storage are accepted ([decisions](decisions.md) 9 and 15), no longer choices.

| Choice | Default | Needed by |
|---|---|---|
| The game | a sample: a sprite that moves and collides with tiles | step 8 |
| Players | single player | step 6 |
| Weakest phone | the iPhone already measured | step 10 |
| Target tiers and performance targets | the proposed values | step 10 |
| Physics library | Box2D | step 8 |
| Art style | painted 2D, pixel art per texture | step 4 |
| Game UI library | none; sprites and text | step 7 |
| Lighting | after step 10 | after step 10 |
| Shader tool | glslang 16.7.0, pinned; trial Slang | step 3 |
| Windows and Linux | build after a machine or CI exists | step 11 |

## What you cannot do yet

- No Git remote, so no continuous integration. Run all checks by hand.
- No Windows or Linux machine, so those builds stay unproven.
- `clang-format` and `clang-tidy` are installed, but no engine check has run them yet. `clang-tidy` is not on `PATH`: it is at `/opt/homebrew/opt/llvm/bin/clang-tidy`.

## Key takeaways

- One step at a time, with checks that can fail; ask when a rule and a design note disagree.
