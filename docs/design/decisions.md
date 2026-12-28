---
title: "Decision Records"
description: "Every major architecture decision, its state and where the full record is."
updatedAt: 2026-12-27
tags: [type/overview, topic/game-engine, topic/architecture]
status: active
---

# Decision Records

> **Context**: Every major architecture decision, its state and where the full record is. Up: [Blackfrost](overview.md).

## The short answer

Each record has What, Why, How and Impact. **Accepted**: you chose it. **Proposed**: recommended, not approved. **While away**: taken for you, can be undone.

## Records

| ID | Decision | State |
|---|---|---|
| 1 | [Three layers, one target per module](architecture/02-assets-and-content-tools.md#decision-three-layers-one-target-per-module) | Accepted |
| 2 | [The renderer receives a render frame](architecture/02-assets-and-content-tools.md#decision-the-renderer-receives-a-render-frame) | Accepted |
| 3 | [One GPU boundary, WebGPU behind it](architecture/02-assets-and-content-tools.md#decision-one-gpu-boundary-with-webgpu-behind-it) | Accepted |
| 4 | [Games are separate projects](architecture/02-assets-and-content-tools.md#decision-games-are-separate-projects) | Accepted |
| 5 | [Values first, one owner, handles](architecture/02-assets-and-content-tools.md#decision-values-first-one-owner-handles-between-modules) | Accepted |
| 6 | [CMake with a Python front script](build/build-and-ship.md#decision-cmake-with-a-python-front-script) | Accepted |
| 7 | [Four platforms early, two later](build/build-and-ship.md#decision-four-platforms-early-two-later) | Accepted |
| 8 | [Small 2.5D game first](overview.md#decision-a-small-25d-game-first) | Accepted |
| 9 | [C++20](research/stack.md#decision-c20-for-now) | Accepted |
| 10 | [No exceptions, no RTTI](rules/cpp-rules.md#decision-no-exceptions-and-no-rtti) | Accepted |
| 11 | [kebab-case files](rules/cpp-rules.md#decision-kebab-case-files) | Superseded by 30 |
| 12 | [Dependency table as code](build/build-system.md#decision-the-dependency-table-is-code) | Accepted |
| 13 | [Renderer knows data, not assets](lld/renderer.md#decision-the-renderer-knows-data-not-assets) | Accepted |
| 14 | [Paths swap at run time, renderers at link time](lld/renderer.md#decision-paths-switch-at-run-time-renderers-at-link-time) | Accepted |
| 15 | [Own component storage](lld/scene.md#decision-our-own-small-component-storage) | Accepted |
| 16 | [Saves hold chosen state, as JSON](lld/services.md#decision-saves-hold-chosen-state-as-json) | Accepted |
| 17 | [Libraries chosen and rejected](research/stack.md#decision-libraries-chosen-and-rejected) | Accepted |
| 18 | [Own pack container, standard codecs](lld/formats.md#decision-our-own-container-standard-codecs) | Accepted |
| 19 | [No encryption or DRM](lld/formats.md#decision-no-encryption-or-drm) | Accepted |
| 20 | [Gate on counts, watch times](build/performance.md#decision-gate-on-counts-watch-times) | Accepted |
| 21 | [Own log and scopes](lld/core.md#decision-our-own-log-and-scopes-no-logging-library) | Accepted |
| 22 | [Positions are a cell and an offset](build/performance.md#decision-positions-are-a-cell-and-an-offset) | Accepted |
| 23 | [Rules before features](plan/build-plan.md#decision-rules-before-features) | Accepted |
| 24 | [No shared ownership in the engine](subsystems/memory-and-limits.md#decision-no-shared-ownership-in-the-engine) | Accepted |
| 25 | [Everything has a maximum](subsystems/memory-and-limits.md#decision-everything-has-a-maximum) | Accepted |
| 26 | [One overlay, shared with the editor](lld/debug.md#decision-one-overlay-shared-with-the-editor) | Accepted |
| 27 | [Editor runs the game in its process](subsystems/editor-design.md#decision-the-editor-runs-the-game-in-its-own-process) | Accepted |
| 28 | [Play restores a snapshot](subsystems/editor-design.md#decision-play-restores-a-snapshot) | Accepted |
| 29 | [PascalCase names, no prefixes](rules/cpp-rules.md#decision-pascalcase-names-no-prefixes) | Accepted |
| 30 | [PascalCase C++ files and module folders](rules/cpp-rules.md#decision-pascalcase-c-files-and-module-folders) | Accepted for files; folders superseded by 33 |
| 31 | [`.h` headers hold only the contract](rules/cpp-rules.md#decision-h-headers-that-hold-only-the-contract) | Accepted |
| 32 | [The log is the one singleton](rules/cpp-rules.md#decision-the-log-is-the-one-singleton) | Accepted |
| 33 | [camelCase folders](rules/cpp-rules.md#decision-camelcase-folders) | Accepted |
| 34 | [One CMakeLists.txt, every target under cmake/](build/build-system.md#decision-one-cmakeliststxt-every-target-under-cmake) | Accepted |
| 35 | [The engine is named Blackfrost](overview.md#decision-the-engine-is-named-blackfrost) | Accepted |

## Fixes not yet confirmed

Each settles a contradiction between notes and is **not yet confirmed by the owner**.

| Contradiction | Choice |
|---|---|
| Engine C++20, dotfiles template C++23 | the engine stays on C++20 ([why and what moving takes](research/stack.md#c20-here-c23-in-the-dotfiles-template)) |
| `Engine` held `Platform` by value | `Engine` holds the `unique_ptr` that `Create` returns ([app](lld/app.md#engine-ownership)) |
| Six `platform` headers, one class | `Platform.h`, `Types.h` and `Limits.h` ([platform](lld/platform.md#public-headers)) |
| Job dependencies with no signatures | no dependencies or barriers in `Scheduler` ([jobs](lld/jobs.md#ordering)) |
| Animation on fixed steps, run after `Update` | `bindings` advances clips in each fixed step, and `animation` never uses `scene` ([loop](lld/app.md#the-loop)) |
| A game could not register components | type-erased records in `reflect`, filled by `scene` ([world](lld/scene.md#the-world)) |
| The splash used effects the renderer lacks | prepared images; no blur; the sweep is 12 frames ([splash](lld/app.md#how-it-is-drawn)) |
| Splash must always show, tests need to reach the game | skipped only when headless ([checks](lld/app.md#splash-state-and-checks)) |
| World units in metres, camera height in pixels | metres, with `PixelsPerMetre` default 100 ([renderer](lld/renderer.md#the-data-types)) |
| `bindings` sample row without `animation` | the row lists `animation` ([build system](build/build-system.md#cmakemodulerulescmake)) |

## Taken on your behalf, 2026-12-27

You asked for the open items to be completed, so these follow the recommendation. Change any of them before its step.

| Choice | Taken | Step |
|---|---|---|
| Web checks that need a graphics chip, window or storage | browser pages run by hand with `engine.py run`; Node runs only pure tests | 2 |
| Sprite colour in the minimal engine | textures are sampled without sRGB decoding and blended in gamma space, until the tone-map pass exists | 4 |
| Transparency | premultiplied alpha | 3 |
| Compressed textures | later, not in steps 4 and 5 | after 10 |

The four product choices in [coverage](plan/coverage.md#choices-you-still-have-to-make) keep their defaults: a sample game, single player, no analytics, English.

## What is not listed

The table holds the 34 architecture-shaping choices. Other `## Decision:` sections cover smaller ones; each is **Proposed** unless its text says you chose it. List them from the engine notes folder:

```bash
grep -rn "^## Decision" . --include="*.md"
```

Open technical choices (art style, lighting, phone and tiers, shader compiler, game UI, physics, targets) are not among the 34; each is a **Default, not yet confirmed by the owner** ([defaults](plan/coverage.md#defaults-for-open-technical-choices)).

## Changing a decision

Keep the old section, write the new one with a `Supersedes:` line under it, then update this table.

## Key takeaways

- Accepted on 2026-12-27; 11 and the folder part of 30 are superseded, and any other can be.
