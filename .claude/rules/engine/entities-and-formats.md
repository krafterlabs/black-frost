---
description: Components, systems, scenes, saves and file formats.
paths:
  - "engine/systems/scene/**"
  - "engine/foundation/{reflect,formats}/**"
  - "engine/framework/{bindings,project,services}/**"
  - "tests/compat/**"
  - "src/{components,systems}/**"
  - "scenes/**/*.json"
  - "samples/*/src/{components,systems}/**"
  - "samples/*/scenes/**/*.json"
---

# Entities and File Formats

**Governs:** `engine/systems/scene/`, `engine/foundation/{reflect,formats}/`, `engine/framework/{bindings,project,services}/`, `tests/compat/`, and the `src/components/`, `src/systems/` and `scenes/` of a game or sample.

Design: [scene](../../../docs/design/lld/scene.md), [save files](../../../docs/design/lld/formats.md#common-header).

## Entities

| Must | Never |
|---|---|
| make a component plain data | give it virtual functions, an owning pointer or behaviour |
| write a system as a free function, called from `Game` in a written order | self-register |
| use `DestroyLater`, or collect first | add or remove components while iterating |
| refer by `EntityId` in memory and `PersistentId` in files | store a `Component*` |
| register a new component with `reflect` in the module that owns it | |

## Files

| Must | Never |
|---|---|
| start every stored file with `format` and `version` | reorder or reuse an id |
| raise the version on a shape change, add an upgrade and an old file in `tests/compat` | change a shape in place |
| read into a new object and switch only when all of it is valid | half-load |
| write saves in the safe-write order | overwrite a good save with a partial one |
