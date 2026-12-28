---
description: Debug overlay and editor rules; use when changing the overlay, editor or player.
paths:
  - "engine/framework/debug/**"
  - "editor/**"
  - "player/src/**"
---

# Editor and Debug Layer

> **Context**: The overlay and the editor. Part of the [engine rules](engine.md).

**Governs:** `engine/framework/debug/`, `editor/`, `player/src/`.

**Does not govern:** editor screens and sizes ([UI spec](../../../docs/design/subsystems/editor-ui-spec.md)).

## Folder layout

```text
engine/framework/debug/   include/engine/debug/  src/panels/     never in shipping
editor/src/               main.cpp shell/ viewport/ gizmos/ import/ commands/ panels/
player/src/main.cpp
```

## Short answer

1. Read directly, write by command.
2. Nothing of the overlay in shipping.
3. `app` never depends on `debug`.
4. Every edit has an undo or says it has none.

## Rules

### DBG-01 · MUST read the world through `const`

**Why:** a panel holding a writable world changes it mid-frame.

```cpp
scene::World& world;                  // Bad
const scene::World& SceneWorld;       // Good: as in LayerContext
```

**Checked by:** compiler. **Source:** [app](../../../docs/design/lld/app.md#the-loop)

### DBG-02 · MUST send every edit as a command through `control`

**Why:** the queue drains between frames, and undo and agents see the edit.

```cpp
world.Find<Transform>(id)->Position = dragged;                          // Bad
commands.Post(std::make_unique<SetPosition>(persistentId, dragged));    // Good (command name illustrative)
```

**Checked by:** review. **Source:** [editor design](../../../docs/design/subsystems/editor-design.md#talking-to-the-engine)

### DBG-03 · MUST build the overlay only when `ENGINE_PROFILING` is 1, and write panels only when `ENGINE_DEV_TOOLS` is 1

**Why:** players must not get tools that change the game.

```cpp
panels.DrawEditors(commands);                                  // Bad

// Good
if constexpr (core::HAS_DEV_TOOLS) {
    panels.DrawEditors(commands);
}
```

**Checked by:** configure test of the shipping preset (not built). **Source:** [build kinds](../../../docs/design/lld/debug.md#build-kinds)

### DBG-04 · MUST NOT link `engine::debug` or ImGui into shipping

**Why:** size, and a way into the running game.

```cmake
target_link_libraries(player PRIVATE engine::debug)          # Bad: always
if(TARGET engine::debug)                                     # Good
  target_link_libraries(player PRIVATE engine::debug)
endif()
```

**Checked by:** symbol scan that must also find them in development (not built). **Source:** [proof](../../../docs/design/lld/debug.md#proof-that-shipping-cannot-enable-it)

### DBG-05 · MUST NOT make `app` depend on `debug`

Attach the overlay from `main`, as an `app::Layer`; CMake picks the file, not `#ifdef`.

**Why:** shipping could not then leave it out.

```cpp
#include <engine/debug/Overlay.h>      // Bad: inside engine/framework/app
void AttachOverlay(app::Engine&);      // Good: declared in player/src
```

**Checked by:** configure (`moduleRules.cmake`). **Source:** [turning it on](../../../docs/design/lld/debug.md#build-kinds)

### DBG-06 · MUST name a saved entity by `PersistentId` in commands and history

**Why:** an `EntityId` or pointer dies at reload, and undo then edits another object.

```cpp
struct SetPosition {   // Bad in history
public:
    EntityId Target;
};

struct SetPosition {   // Good
public:
    PersistentId Target;
};
```

**Checked by:** undo-after-reload test. **Source:** [talking to the engine](../../../docs/design/subsystems/editor-design.md#talking-to-the-engine)

### DBG-07 · MUST give every edit an undo, or say it has none

One user action is one entry. Play edits are not recorded.

**Why:** an edit that cannot be undone surprises and loses work.

```cpp
void Undo(CommandContext&) override {}                       // Bad: silently does nothing
void Undo(CommandContext& context) override;                 // Good
```

**Checked by:** test. **Source:** [undo](../../../docs/design/subsystems/editor-design.md#undo-and-redo)

### DBG-08 · MUST draw ImGui through `View::Overlays`

No `gpu` or WebGPU include in `framework/debug`.

**Why:** WebGPU types stay inside `gpu`.

```cpp
#include <engine/gpu/Device.h>       // Bad
views.back().Overlays = drawLists;   // Good
```

**Checked by:** `engine.py check` overlay-isolation rule (step 7, not built). **Source:** [check rules](../../../docs/design/build/safety-and-testing.md#rules-added-at-step-7)

### DBG-09 · MUST NOT use ImGui for the player's interface

**Why:** it has no screen-reader support and is absent from shipping.

**Checked by:** the shipping scan. **Source:** [game UI](../../../docs/design/subsystems/subsystems.md#game-ui)

### DBG-10 · SHOULD set editor colours and sizes only in `Theme.cpp`

```cpp
ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(255, 0, 0, 255));   // Bad: in a panel
ApplyTheme(ImGui::GetStyle());                                      // Good: once (name illustrative)
```

**Why:** dark and light stay consistent.

**Checked by:** review. **Source:** [making it ours](../../../docs/design/subsystems/editor-design.md#making-it-ours)

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| DBG-06 | an entity spawned during play | checked by generation, never stored |
| DBG-07 | import, build, save, package | the UI says "cannot be undone" |

## Checklist

- [ ] Every new write is a command with undo.
- [ ] A shipping configure has no `engine::debug`.

```bash
python3 tools/engine.py test
```

Not built yet; say what you could not run.

## References

- [debug](../../../docs/design/lld/debug.md), [editor design](../../../docs/design/subsystems/editor-design.md), [control](../../../docs/design/lld/control.md)
- Siblings: [CMake](cmake.md), [rendering](rendering.md)

## Footnotes

No external sources: these rules come from the design notes.
