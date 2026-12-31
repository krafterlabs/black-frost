---
description: Debug overlay and editor rules; use when changing the overlay, editor or Blackfrost runtime.
paths:
  - "source/engine/application/debug/**"
  - "source/editor/**"
  - "source/runtime/src/**"
---

# Editor and Debug Layer

The overlay and the editor. Part of the [engine rules](bfrost.md).

**Does not govern:** editor screens and sizes ([UI spec](../../../docs/design/modules/editor.md#how-the-editor-looks)).

Design: [debug](../../../docs/design/modules/debug.md), [editor](../../../docs/design/modules/editor.md#the-editor), [control](../../../docs/design/modules/editor.md#control-every-outside-edit).

## Folder layout

```text
source/engine/application/debug/   include/debug/  src/panels/     never in release builds
source/editor/src/               run outline settings; imgui/ panels/ viewport/ gizmos/ (not built)
source/runtime/src/
```

## Rules

- **DBG-01 · MUST** read the world through `const`. A panel holding a writable world changes it mid-frame. *Check: compiler.*
- **DBG-02 · MUST** send every edit as a command through `control`. The queue drains between frames, and undo and agents see the edit.

  ```cpp
  world.Find<Transform>(id)->Position = dragged;                          // Bad
  commands.Post(std::make_unique<SetPosition>(persistentId, dragged));    // Good (command name illustrative)
  ```

- **DBG-03 · MUST** build the overlay and its write panels only when `BFROST_DEV_TOOLS` is 1. Players must not get tools that change the game. *Check: configure test of the release preset (not built).*
- **DBG-04 · MUST NOT** link `bfrost::debug` or ImGui into `dist` builds. Size, and a way into the running game. *Check: symbol scan that must also find them in development (not built).*
- **DBG-05 · MUST NOT** make `application` depend on `debug`. Attach the overlay from `main`, as an `application::Layer`; CMake picks the file, not `#ifdef`. `dist` could not then leave it out. *Check: configure (the order in `engine.cmake`).*
- **DBG-06 · MUST** name a saved entity by `PersistentId` in commands and history. An `EntityId` or pointer dies at reload, and undo then edits another object. *Check: undo-after-reload test.*
- **DBG-07 · MUST** give every edit an undo, or say it has none. One user action is one entry. Play edits are not recorded. An edit that cannot be undone surprises and loses work. *Check: test.*
- **DBG-08 · MUST** draw ImGui through `View::Overlays`. No OpenGL or GLFW include there or in the editor. Those types stay in the adapter. *Check: review (step 7, no automated check yet).*
- **DBG-09 · MUST NOT** use ImGui for the player's interface. It has no screen-reader support and is absent from release builds. *Check: the release scan.*
- **DBG-10 · SHOULD** set editor colours and sizes only in the editor's `theme.cpp` (today `source/adapters/imgui/src/`, [decision 150](../../../docs/design/modules/editor.md#decision-the-editor-owns-dear-imgui)). Dark and light stay consistent.

- **DBG-11 · MUST** put a new editor panel, theme or layout in `source/editor/`, not in the engine or an adapter ([decision 150](../../../docs/design/modules/editor.md#decision-the-editor-owns-dear-imgui)). The editor owns its look. *Check: review.*

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| DBG-06 | an entity spawned during play | checked by generation, never stored |
| DBG-07 | import, build, save, package | the UI says "cannot be undone" |
