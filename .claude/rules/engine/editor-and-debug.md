---
description: Debug overlay and editor.
paths:
  - "engine/framework/debug/**"
  - "editor/**"
  - "player/src/**"
---

# Editor and Debug Layer

**Governs:** `engine/framework/debug/`, `editor/` and `player/src/`.

Design: [debug layer](../../../docs/design/lld/debug.md#turning-it-on), [editor design](../../../docs/design/subsystems/editor-design.md).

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
