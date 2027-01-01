---
description: Components, systems, scenes, assets and saves; use when changing entities or stored formats.
paths:
  - "source/engine/systems/{world,assets}/**"
  - "source/engine/core/{reflect,formats}/**"
  - "source/engine/application/{bindings,project,services}/**"
  - "tests/compat/**"
  - "src/{components,systems}/**"
  - "scenes/**/*.json"
  - "games/*/src/{components,systems}/**"
  - "games/*/scenes/**/*.json"
---

# Entities and File Formats

Components, systems, scenes, assets and saves. Part of the [engine rules](bfrost.md).

**Does not govern:** input checking ([security](security.md)), drawing ([rendering](rendering.md)).

Design: [scene](../../../docs/design/modules/world.md#scene-entities-components-and-scene-files), [services](../../../docs/design/modules/services.md), [formats](../../../docs/design/modules/formats.md), [assets](../../../docs/design/modules/assets.md).

## Folder layout

Designed: today `world/src/` holds only `world.cpp`, and saves, scene files and `tests/compat` are not built. A check below that needs them is not built either.

```text
source/engine/systems/world/src/   world/ hierarchy/ serialise/ migrate/
source/engine/systems/assets/src/  registry/ loading/ streaming/ budget/ loaders/ hotReload/
myGame/
  game.json  scenes/  assetsSrc/
  src/  components/ systems/ screens/  mainModule.cpp
```

## Entities

- **ENT-01 · MUST** make a component plain, trivially copyable data. No virtual functions, owning pointers or logic. Saving and the inspector read the fields. *Check: `static_assert(std::is_trivially_copyable_v<Door>)`; review.*

  ```cpp
  struct Door {   // Bad
  public:
      virtual void Open();
      std::string Name;
  };

  struct Door {   // Good
  public:
      bool IsOpen = false;
      FixedVector<char, 32> Name;
  };
  ```

- **ENT-02 · MUST** write a system as a free function that `Game` calls in a written order. Discovered order changes between builds and breaks replays. *Check: replay test; review.*
- **ENT-03 · MUST NOT** remove a component or destroy an entity during `Each`; use `DestroyLater`. Removing moves items under the loop. `Create` and `Add` are allowed: adding never moves a component ([decision 100](../../../docs/design/modules/world.md#decision-adding-during-a-loop-is-allowed)). *Check: `BFROST_VERIFY` or assert in `World`; review.*
- **ENT-04 · MUST** name another object by `EntityId` in memory and `PersistentId` or `AssetId` in files. A run-time id means nothing after a reload. *Check: save-then-load test.*
- **ENT-05 · MUST** register a component by hand, in the module that owns it. There are no static initialisers, so an unregistered one loads nothing. *Check: a test asserting the expected component names.*

## Files and assets

- **ENT-06 · MUST** start every stored file with `format` and `version`. A loader otherwise cannot tell an old file from a broken one. *Check: loader test.*

  ```json
  { "format": "scene", "version": 1, "entities": [] }
  ```

- **ENT-07 · MUST** raise the version on a shape change, add an upgrade step and keep an old file. Players' saves outlive your code. *Check: `tests/compat`.*
- **ENT-08 · MUST NOT** reuse or renumber an id in a stored format. Add a new one. An old file then loads the wrong thing without an error. *Check: review; compat tests.*
- **ENT-09 · MUST** build a loaded scene or save aside and switch only when all of it is valid. A half-loaded world cannot be undone. *Check: broken-scene test.*
- **ENT-10 · MUST** reject unknown fields in scenes and ignore them in settings. A typo in a scene silently loses data; old settings must still open. *Check: loader tests.*
- **ENT-11 · MUST** write entities sorted by id with keys in a fixed order. Two people's edits then merge. *Check: save-load-save gives the same bytes.*
- **ENT-12 · MUST** write saves in the safe-write order. Desktop: write `.tmp` and flush; copy the valid old file to `.bak`; rename `.tmp` over the save. Web: one storage transaction for both keys, then `Commit`. A crash mid-write must leave a whole old or whole new file. *Check: stop the write after each step and load.*

  ```cpp
  platform.Write("save-1.json", bytes, platform::Backup::CopyOld);
  const Ticket saved = platform.Commit();   // show "saved" only when it resolves
  ```

- **ENT-13 · MUST** show a placeholder for a missing or failed asset and log its id once. A missing texture must not stop the game, or flood the log. *Check: missing-asset test.*
- **ENT-14 · MUST** tie an asset's lifetime to an `AssetScope`. A level then releases everything together, and counters return to the start. *Check: load loop test, 50 loads (not built).*

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| ENT-04 | a command naming an entity spawned during play, which has no `PersistentId` | checked by generation, never stored |
