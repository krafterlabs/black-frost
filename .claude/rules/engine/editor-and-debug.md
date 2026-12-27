---
date: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
paths:
  - "engine/framework/debug/**"
  - "editor/**"
  - "player/src/**"
---

# Editor and Debug Layer

> **Context**: Rules for the overlay and the editor. Part of the [engine rules](engine.md).

**Governs:** `engine/framework/debug/`, `editor/` and `player/src/`.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/editor-and-debug.md` | `.claude/rules/editor-and-debug.md` |
| Design behind it | [debug layer](../../../docs/design/lld/debug.md#turning-it-on), [editor design](../../../docs/design/subsystems/editor-design.md) | `docs/design/lld/debug.md`, `docs/design/subsystems/editor-design.md` |

| Must | Never | Checked by |
|---|---|---|
| build the overlay only when `ENGINE_PROFILING` is 1, write panels only when `ENGINE_DEV_TOOLS` is 1 | link `engine::debug` or ImGui into shipping | configure test, symbol scan |
| read the world through `const` | write it from a panel | compiler, review |
| send every edit as a command through `control` | call a system to change state directly | review |
| name entities by `PersistentId` in commands | keep `EntityId` or a pointer in history | review |
| give every editor edit an undo, or say it has none | record edits made while playing | test |
| draw ImGui through `View::Overlays` | include a `gpu` or WebGPU header | `engine.py check` |
| attach the overlay from `main` | make `app` depend on `debug` | configure |

```cpp
world.Find<Transform>(id)->Position = dragged;                        // bad: no undo, mid-frame
commands.Post(std::make_unique<SetPosition>(persistentId, dragged));  // good
```
