---
title: "Module designs"
description: "Index of the module designs pages."
updatedAt: 2026-12-27
tags: [type/index, topic/game-engine, topic/architecture]
status: active
---

# Module designs

> **Context**: One low-level design per engine module, and what is covered. Up: [Blackfrost](../index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## Coverage

Each note has a contract table (responsibility, dependencies, ownership, lifecycle, errors, threading, tests, step) and ends with what is not designed. **Designed**: signatures exist, not that they compile. **Partial**: some interfaces. **Outline only**: behaviour or names, no signatures. Nothing is built.

| Module | Layer | State |
|---|---|---|
| [core](core.md) | foundation | designed |
| [math](math.md) | foundation | designed |
| [jobs](jobs.md) | foundation | partial |
| [reflect](reflect.md) | foundation | outline only |
| [formats](formats.md) | foundation | partial |
| [platform](platform.md) | foundation | designed |
| [gpu](gpu.md) | systems | designed |
| [renderer](renderer.md) | systems | designed for 2D |
| [assets](assets.md) | systems | outline only |
| [scene](scene.md) | systems | designed |
| [physics](physics.md) | systems | outline only |
| [audio](audio.md) | systems | outline only |
| [animation](animation.md) | systems | outline only |
| [app](app.md) | framework | designed |
| [project](project.md) | framework | outline only |
| [bindings](bindings.md) | framework | outline only |
| [control](control.md) | framework | partial |
| [services](services.md) | framework | partial |
| [debug](debug.md) | framework | designed |

These 19 are the modules of the [minimal engine](../architecture/layout.md#what-exists-first). The rest have no note yet:

| Not a module note | Where it is designed |
|---|---|
| `remote` | [driving it with agents](../architecture/02-assets-and-content-tools.md#driving-it-with-agents); later |
| `editor` program | [editor design](../subsystems/editor-design.md); later |
| `player` program | [programs and tools](../architecture/layout.md#programs-and-tools); not designed further |
| `engine_cli`, `shaderCompiler`, `assetBuilder`, `packager` | [build system](../build/build-system.md), [layout](../architecture/layout.md#programs-and-tools); tool internals not designed |
| `procedural`, `navigation`, `network`, `ui`, `script` | [deferred](../subsystems/subsystems.md#deferred) until a game needs them |

Rules shared by all modules: [memory and limits](../subsystems/memory-and-limits.md), [safety, testing and checks](../build/safety-and-testing.md).
