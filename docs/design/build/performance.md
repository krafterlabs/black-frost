---
title: "Performance: budgets, measuring and growth"
description: "The limits, how they are measured, how a regression is caught, and what grows later behind the same boundary."
updatedAt: 2027-01-01
---

# Performance: budgets, measuring and growth

> **Context**: The limits, how they are measured, how a regression is caught, and what grows later behind the same boundary. Up: [start here](../start-here.md).

## The short answer

The goal is 60 frames a second on the weakest supported phone, which leaves 16.7 ms for each frame. Counts and sizes are checked exactly on every change. Times are compared on one fixed machine, because shared machines give noisy results. All limits are proposals until measured on a phone. **Default, not yet confirmed by the owner:** the weakest phone is the iPhone already measured ([defaults](../decisions.md#defaults-for-open-technical-choices)).

How to work with it:

- Settle early only what is costly to change: boundaries, ids, formats and units.
- Keep first versions simple, and add a large system only when a measurement asks for it.
- Let counts find most slowdowns, since they are cheap. The phone decides, not the Mac.
- Decide on multiplayer early. It is the one thing that cannot be added cheaply.

What would still need a rewrite is listed at the end.

## Budgets

| Main-thread work | ms |
|---|---|
| Input and commands | 0.2 |
| Fixed steps and physics | 2.5 |
| Game update and animation | 1.5 |
| Building the render frame | 0.8 |
| Renderer culling and encoding | 2.5 |
| Audio, assets, other | 0.5 |
| **Total** | **8.0** |

The GPU has 12 ms. The rest of the frame belongs to the browser and the system.

| Other limit | Value |
|---|---|
| Engine and game code, Brotli | 3 MB |
| First package | 10 MB |
| Time to first screen on 20 Mbit/s | 8 s |
| Draw calls on a phone | 500 |
| Heap allocations in a warm frame | 0 |

A game may change these in `game.json`. The packager and the overlay read the same numbers.

## Memory

| Part on a phone | MB |
|---|---|
| WebAssembly memory, fixed at start; holds the heap, decoded audio and asset data kept on the CPU | 256 |
| Textures, on the GPU | 160 |
| Meshes and other GPU buffers | 48 |
| Spare | 48 |
| **Total** | **512** |

Inside the 256 MB, audio gets at most 32. These are guesses, not a measured split: step 10 measures them and changes the numbers.

The web build reserves its memory once instead of growing while running. Emscripten warns that growth is slow with threads, and a phone may refuse growth late in a level. Each part has a budget that its [tracked resource](safety-and-testing.md#memory-leaks) enforces.

## How it is measured

Benchmark scenes live in `tests/perf`: a fixed seed, a scripted camera and no input.

| Scene | Stresses |
|---|---|
| sprites | 20,000 sprites, sorting and overdraw |
| meshes | 5,000 instances, culling |
| physics | 2,000 bodies |
| load | cold load of one level |
| churn | create and destroy every frame |

Designed, not built: there is no `bench` target.

```bash
cmake --build --preset bfrost-release --target bench
```

The first 100 frames are dropped as warm-up. The report gives median, 95th and 99th percentile, worst frame, counts and bytes.

## How regressions are caught

| Measure | Gate | Where |
|---|---|---|
| Draw calls, allocations, bytes, sizes | any rise over the baseline fails | every change |
| Median and 95th percentile time | 10% worse, median of 5 runs | before a merge, your Mac |
| Phone frame time and heat | 10 minutes without dropping below 60 | before a release |

Baselines are files in `tests/perf/baselines/<machine>.json`. Changing one is its own commit with the reason, so a slowdown cannot be accepted by accident. The 10% figure is a guess: measure the run-to-run noise first and set it above that.

## Rules for hot code

Measure first, and keep a change only if the number moved. The rules are [PERF-01 to PERF-10](../../../.claude/rules/bfrost/runtime.md#performance).

## Cheap now, expensive later

| Fix from day one | First implementation | Later, behind the same boundary |
|---|---|---|
| Module dependency table | a few modules | many modules, separate packages |
| Handles, not pointers | a slot array | streaming and reload |
| `RenderFrame` | spans in an arena | render thread, GPU-driven drawing |
| Ordered pass list | hand order | a graph that orders passes |
| Jobs interface | one queue, or inline | work stealing |
| Asset ids and versions | loose files in a pack | streaming cells, patching |
| Fixed time step and seed | single player | replay, lockstep |
| Command path for edits | a few commands | editor, agents, undo, scripting |
| Named memory and metrics | counters | per-level budgets, telemetry |
| Positions with an origin rule | one cell | large worlds |

## Growth by trigger

| Add | When | Not before, because |
|---|---|---|
| Editor | placing content by text slows you | the game's needs are unknown |
| Binary scenes | scene load exceeds its budget | JSON is easier to debug |
| Render graph | a second path needs passes reordered | hand order is clearer |
| Render thread | renderer CPU time exceeds budget natively | the web main thread is the limit first |
| Scripting | changing behaviour needs a rebuild too often | bindings are a large surface |
| World streaming | a level exceeds the memory budget | it touches loading, physics and saves |
| Installed SDK, binary plugins | someone outside builds on the engine | they freeze your interfaces |
| Code generation for reflection | hand registration causes real faults | it adds a build stage |
| Distributed build and cache | a clean build passes five minutes | CMake and Ninja are enough |

## What would still be a rewrite

| Change | Why it is deep | What to do now |
|---|---|---|
| Multiplayer after release | authority, prediction and replication shape game code | answer the single or multiplayer question before `world` |
| Parallel update of components | every system must declare what it reads | keep systems as functions over data |
| Hardware ray tracing or consoles | a second `gpu` back end and shader target | keep WebGPU types inside `gpu` |
| A different language or a general engine | everything | do not |

## Decision: gate on counts, watch times

- **What:** exact gates for counts and sizes; tolerant gates for times.
- **Why:** counts do not vary between runs, so they never cry wolf. Rejected: timing gates on shared CI machines.
- **How:** a `bench` target writes JSON; `source/tools/perf` compares.
- **Impact:** timing checks need your machine or a dedicated one.

## Decision: web memory is fixed per platform

- **What:** one initial size equal to the maximum.
- **Why:** predictable speed and an early failure. Rejected: growth up to 2 GB, as the trial does.
- **How:** set it in the program's web link options, in `cmake/programs.cmake`, from the game's budget.
- **Impact:** a small game reserves more than it needs unless it lowers the value.

## Decision: positions are a cell and an offset

- **What:** the simulation and renderer use 32-bit offsets from an origin. Scene files may add a whole-number cell, which is zero at first.
- **Why:** 32-bit floats lose millimetre precision some kilometres from zero, and jitter shows. Rejected: 64-bit positions everywhere, which the GPU cannot use; and leaving it until a large world.
- **How:** `bindings` subtracts the camera's cell before filling the `RenderFrame`.
- **Impact:** one extra field, unused in small games.

## Decision: simple inside, strict at the edges

- **What:** write the smallest implementation behind each listed boundary.
- **Why:** you can replace an implementation in a day, and a boundary in months. Rejected: building the large version first.
- **How:** contract tests describe the boundary, so a new implementation must pass the old tests.
- **Impact:** some code is deliberately replaced later.

## Decision: budgets are set before features

- **What:** 60 frames a second on the weakest supported phone, so 16.7 ms a frame. Proposed limits: 8 ms of main-thread work, 3 MB of engine download (Brotli), a 10 MB first package and 512 MB of memory on a phone.
- **Why:** a limit found after building forces rework. Rejected: optimising at the end.
- **How:** the frame overlay shows time against each limit, and the packager fails over the size limits. Measure on the phone before trusting the numbers.
- **Impact:** only the frame rate has been measured against a real device; the other four limits are proposals. **Default, not yet confirmed by the owner.** See [defaults](../decisions.md#defaults-for-open-technical-choices).
