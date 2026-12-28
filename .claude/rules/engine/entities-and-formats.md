---
description: Components, systems, scenes, assets and saves; use when changing entities or stored formats.
paths:
  - "engine/systems/{scene,assets}/**"
  - "engine/foundation/{reflect,formats}/**"
  - "engine/framework/{bindings,project,services}/**"
  - "tests/compat/**"
  - "src/{components,systems}/**"
  - "scenes/**/*.json"
  - "samples/*/src/{components,systems}/**"
  - "samples/*/scenes/**/*.json"
---

# Entities and File Formats

> **Context**: Components, systems, scenes, assets and saves. Part of the [engine rules](engine.md).

**Governs:** `scene`, `assets`, `reflect`, `formats`, `bindings`, `project`, `services`, `tests/compat/` and a game's components, systems and scenes.

**Does not govern:** input checking ([security](security.md)), drawing ([rendering](rendering.md)).

## Folder layout

```text
engine/systems/scene/src/   world/ hierarchy/ serialise/ migrate/
engine/systems/assets/src/  registry/ loading/ streaming/ budget/ loaders/ hotReload/
myGame/
  game.json  scenes/  assetsSrc/
  src/  components/ systems/ screens/  MainModule.cpp
```

## Short answer

1. A component is plain data; a system is a free function.
2. No adding or removing components during `Each`.
3. Ids in memory, `PersistentId` and `AssetId` in files.
4. Every stored file has `format` and `version`.
5. Load all or nothing.

## Entities

### ENT-01 · MUST make a component plain, trivially copyable data

No virtual functions, owning pointers or logic.

**Why:** `AddLater` queues the bytes, and saving and the inspector read the fields.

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

**Checked by:** `static_assert(std::is_trivially_copyable_v<Door>)`; review. **Source:** [scene](../../../docs/design/lld/scene.md#rules)

### ENT-02 · MUST write a system as a free function that `Game` calls in a written order

**Why:** discovered order changes between builds and breaks replays.

```cpp
static SystemRegistrar gMove{&MoveSystem};                  // Bad
void MyGame::FixedUpdate(GameContext& context, f32 deltaSeconds) {    // Good
    MoveSystem(context.SceneWorld, deltaSeconds);
}
```

**Checked by:** replay test; review. **Source:** [scene](../../../docs/design/lld/scene.md#rules)

### ENT-03 · MUST NOT add or remove a component during `Each`

Use `AddLater` and `DestroyLater`. `Create` is allowed: it only reserves an id.

**Why:** the store moves items under the loop.

```cpp
// Bad
for (auto [id, health] : world.Each<Health>()) {
    world.Remove<Health>(id);
}

// Good
for (auto [id, health] : world.Each<Health>()) {
    world.DestroyLater(id);
}
```

**Checked by:** sanitiser run; review. **Source:** [scene](../../../docs/design/lld/scene.md#rules)

### ENT-04 · MUST name another object by `EntityId` in memory and `PersistentId` or `AssetId` in files

**Why:** a run-time id means nothing after a reload.

```cpp
writer.Write("target", turret.Target);                 // Bad: an EntityId
writer.Write("target", persistentIdOf(turret.Target)); // Good (name illustrative)
```

**Checked by:** save-then-load test. **Source:** [handles](../../../docs/design/subsystems/memory-and-limits.md#handle-or-pointer)

### ENT-05 · MUST register a component by hand, in the module that owns it

**Why:** there are no static initialisers, so an unregistered one loads nothing.

```cpp
void MyGame::RegisterTypes(reflect::TypeRegistry& types) {
    scene::RegisterComponent<Door>(types, "door");
}
```

**Checked by:** a test asserting the expected component names. **Source:** [scene](../../../docs/design/lld/scene.md#the-world)

## Files and assets

### ENT-06 · MUST start every stored file with `format` and `version`

**Why:** a loader otherwise cannot tell an old file from a broken one.

```json
{ "format": "scene", "version": 1, "entities": [] }
```

**Checked by:** loader test. **Source:** [common header](../../../docs/design/lld/formats.md#common-header)

### ENT-07 · MUST raise the version on a shape change, add an upgrade step and keep an old file

**Why:** players' saves outlive your code.

```cpp
constexpr std::array<Upgrade, 2> SAVE_UPGRADES{Upgrade1To2, Upgrade2To3};
```

**Checked by:** `tests/compat`. **Source:** [upgrading](../../../docs/design/lld/services.md#upgrading)

### ENT-08 · MUST NOT reuse or renumber an id in a stored format

Add a new one.

**Why:** an old file then loads the wrong thing without an error.

```cpp
enum class BlobType : u16 { Mesh = 1, Font = 1 };   // Bad
enum class BlobType : u16 { Mesh = 1, Font = 3 };   // Good: 2 stays retired
```

**Checked by:** review; compat tests.

### ENT-09 · MUST build a loaded scene or save aside and switch only when all of it is valid

**Why:** a half-loaded world cannot be undone.

```cpp
// Bad (names illustrative)
world.Clear();
LoadInto(world, bytes);

// Good
auto next = ReadScene(bytes);
if (!next.IsOk()) {
    return next.TakeFailure();
}
```

**Checked by:** broken-scene test. **Source:** [scene files](../../../docs/design/lld/scene.md#scene-files)

### ENT-10 · MUST reject unknown fields in scenes and ignore them in settings

**Why:** a typo in a scene silently loses data; old settings must still open.

**Checked by:** loader tests. **Source:** [common header](../../../docs/design/lld/formats.md#common-header)

### ENT-11 · MUST write entities sorted by id with keys in a fixed order

**Why:** two people's edits then merge.

**Checked by:** save-load-save gives the same bytes. **Source:** [scene files](../../../docs/design/lld/scene.md#scene-files)

### ENT-12 · MUST write saves in the safe-write order

Desktop: write `.tmp` and flush; copy the valid old file to `.bak`; rename `.tmp` over the save. Web: one storage transaction for both keys, then `Commit`.

**Why:** a crash mid-write must leave a whole old or whole new file.

```cpp
platform.Write("save-1.json", bytes, platform::Backup::CopyOld);
const Ticket saved = platform.Commit();   // show "saved" only when it resolves
```

**Checked by:** stop the write after each step and load. **Source:** [safe write](../../../docs/design/lld/services.md#safe-write)

### ENT-13 · MUST show a placeholder for a missing or failed asset and log its id once

**Why:** a missing texture must not stop the game, or flood the log.

```cpp
ENGINE_VERIFY(asset.IsReady());                       // Bad (names illustrative)
const TextureHandle shown = handle.IsValid() ? handle : Placeholder;   // Good
```

**Checked by:** missing-asset test. **Source:** [assets](../../../docs/design/lld/assets.md#assets-at-run-time)

### ENT-14 · MUST tie an asset's lifetime to an `AssetScope`

**Why:** a level then releases everything together, and counters return to the start.

**Checked by:** load loop test, 50 loads (not built). **Source:** [leaks](../../../docs/design/build/safety-and-testing.md#memory-leaks)

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| ENT-04 | a command naming an entity spawned during play, which has no `PersistentId` | checked by generation, never stored |

## Checklist

- [ ] New component: registered, round-trips, plain data.
- [ ] Format change: version, upgrade and old file.

```bash
python3 tools/engine.py test
```

Not built yet; say what you could not run.

## References

- [scene](../../../docs/design/lld/scene.md), [services](../../../docs/design/lld/services.md), [formats](../../../docs/design/lld/formats.md), [assets](../../../docs/design/lld/assets.md)
- Siblings: [security](security.md), [testing](testing.md)

## Footnotes

No external sources: these rules come from the design notes.
