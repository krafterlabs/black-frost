---
title: "world: scene, physics, animation and audio"
description: "Entities and scene files, movement and collision, sprite clips, sound, and the camera and tiles built on them."
updatedAt: 2027-01-01
---

# world: scene, physics, animation and audio

> **Context**: Entities and scene files, movement and collision, sprite clips, sound, and the camera and tiles built on them. Up: [start here](../start-here.md).

Built today: `world::World` with create, destroy (now or at the end of the frame), add, remove, find and loops over components, and the `Transform`, `Shape` and `Name` components. It has no parent, scene files or type descriptions. The rest of this page is designed, not built, unless a section says "Built today". What each module may use is in [layout](../build/layout.md#who-may-depend-on-whom); shared limits are in [memory and limits](memory-and-limits.md).

## scene: entities, components and scene files

The game world is made of entities and components. An entity is an id, a component is plain data, and a system is a function that changes that data. We write our own small storage, with no scheduler, archetypes or parallel queries. Systems run in an order you write down. Other code uses the `World` interface only.

| Item | Design |
|---|---|
| Responsibility | entities, components and scene files |
| Main types and ownership | `World` is the one owner of entities and components; others hold `EntityId` |
| Lifecycle | `Engine` member; components registered before the first scene loads; deferred changes apply after each step |
| Errors | `nullptr` or invalid id when full or stale; a bad scene file changes nothing |
| Threading | main thread only |
| Tests | save and load gives the same bytes; an old version upgrades |
| Built at | [step 6](../plan/build-plan.md#steps-2-to-11) |

### Public headers

`scene/`: `World`, `EntityId`, `components/`. Signatures are under The World and How it works.

### Why not a class tree

A `Door` that is also `Damageable` and `Animated` needs multiple inheritance or a fat base class; components are three pieces of data, each handled by one system, with one place for saving, inspecting and copying.

### How it works

```text
entity 7 ── Transform, Sprite, Collider
entity 9 ── Transform, Sprite
MoveSystem    reads Velocity,  writes Transform
SpriteBinding reads Transform, Sprite
```

One storage per component type, called a sparse set. It takes `world`'s [tracked resource](memory-and-limits.md#when-stdvector-is-allowed) and a capacity, `MAX_ENTITIES` unless the component is registered with a lower one:

```cpp
template <class T>
class ComponentStore {
public:
    ComponentStore(std::pmr::memory_resource& memory, u32 capacity);   // all three sized once
    T* Add(EntityId entity, T value);                 // nullptr when full
    void Remove(EntityId entity);               // moves the last item into the gap
    T* Find(EntityId entity);                   // nullptr if absent
    std::span<T> Values() { return DenseValues; }
    std::span<const EntityId> Entities() const { return DenseEntities; }

private:
    std::pmr::vector<u32> Slots;           // limit: MAX_ENTITIES; entity index to position + 1
    std::pmr::vector<EntityId> DenseEntities; // limit: capacity
    std::pmr::vector<T> DenseValues;       // limit: capacity; packed, so a system walks plain memory
};
```

`Find` must check the generation, or a destroyed entity's slot would answer for its successor:

```cpp
T* Find(EntityId entity) {
    const u32 index = entity.Index();
    if (index >= Slots.size() || Slots[index] == 0) {
        return nullptr;
    }
    const u32 at = Slots[index] - 1;
    return DenseEntities[at] == entity ? &DenseValues[at] : nullptr;   // index and generation
}
```

The values sit side by side, adding and removing cost the same at any size, and iteration order depends only on the operations done, so replays match.

```cpp
void MoveSystem(World& world, f32 dt) {
    for (auto [entity, velocity, transform] : world.Each<Velocity, Transform>()) {
        transform.Position += velocity.Value * dt;
    }
}
```

`Each` walks the first type's store and looks up the others, so put the rarest first.

### The World

> **Not yet reviewed by the owner.** Signatures added to fill a gap; not compiled.

```cpp
namespace bfrost::world {

class World {
public:
    explicit World(std::pmr::memory_resource& memory);

    void CreateStores(const reflect::TypeRegistry&);        // one per registered component; before the first scene loads

    EntityId Create();                                      // invalid id when full
    void DestroyLater(EntityId);
    bool IsAlive(EntityId) const;
    u32 Size() const;

    template <class T> T* Add(EntityId, T value);           // nullptr: full or stale
    template <class T> void Remove(EntityId);
    template <class T> T* Find(EntityId);
    template <class T> const T* Find(EntityId) const;
    template <class First, class... Rest>
    auto Each();                                            // yields (EntityId, First&, Rest&...)

    void ApplyDeferred();                                   // the engine, after each step
    void KeepPreviousTransforms();
    void UpdateTransforms();
};

}  // namespace bfrost::world
```

A component is trivially copyable, so saving can read its bytes; text such as a name is a `FixedVector` of characters. There are at most `MAX_COMPONENT_TYPES`. The `Game` registers its components in `Module::RegisterTypes`, with

```cpp
template <class T>
void RegisterComponent(reflect::TypeRegistry&, std::string_view name, u32 capacity = MAX_ENTITIES);   // bfrost::world
```

It adds a type-erased record to the registry: name, size, capacity, and functions, filled in by the template, that create the store in a `World` and add, find and remove one component by the entity's bits. `reflect` never names `World` or `EntityId`; the functions take `void*` and integers. The overlay lists an entity's components by walking the records. How a name in a scene file reaches `Add<T>` without RTTI is designed at step 6.

### Rules

Components, systems and ids follow [ENT-01 to ENT-05](../../../.claude/rules/bfrost/entities-and-formats.md#entities). Three details are only here:

- `world.DestroyLater(entity)` queues its work, which runs after the step, in the order called.
- Each entity saved in a scene also has a `PersistentId` component, 128 random bits.
- Parent and child use a `Parent` component; one pass updates world transforms, parents first.

### Scene files

```json
{
  "format": "scene",
  "version": 1,
  "entities": [
    {
      "id": "8f2c41d09a7b4e55b1c3d2e4f5a60718",
      "name": "door",
      "components": {
        "transform": { "position": [0, 0, 4] },
        "sprite": { "image": "a91b7c3e5d204f8e9a1b2c3d4e5f6071", "layer": 2 }
      }
    }
  ]
}
```

- Ids are 32 hexadecimal digits and never change.
- Entities are sorted by id and keys are written in a fixed order, so two edits merge.
- Loading builds the whole scene aside and switches only if every entity is valid.
- A registry maps each component name to the function that builds it. Assets load in the background.

### When to revisit

- A game needs `MAX_ENTITIES` to rise past 32,768 ([limits](memory-and-limits.md#the-limits-table)), and `Each` is in the profile.
- Systems need to run in parallel, which needs declared reads and writes.

### Not designed

- The engine's built-in components and their fields.
- How a name in a scene file reaches `Add<T>` without RTTI.
- The `Parent` transform pass beyond one line.

## physics: movement and collision

`physics` moves bodies and finds collisions in 2D, always in time steps of the same length. The Box2D library stays hidden behind `World2d`. Movement goes in through components, and results come back as positions and events. The module never depends on `world`.

| Item | Design |
|---|---|
| Responsibility | move and collide bodies; queries; debug drawing |
| Libraries | Box2D (private), Jolt once 3D arrives |
| Main types and ownership | `Engine` owns `World2d`; game code gets it `const` |
| Lifecycle | `Step` once per fixed step, after `OnStep` |
| Errors | `MAX_BODIES` and `MAX_CONTACTS_PER_STEP`: extra pairs skipped in body-id order so replays match |
| Threading | stepped from the main thread; the library may use the engine's jobs |
| Tests | replay hash matches; the sample sprite stops on a solid tile |
| Built at | [step 8](../plan/build-plan.md#steps-2-to-11) |

### Public headers

No signatures. The one call used, in [the loop](app.md#the-loop):

```cpp
Physics.Step(GameClock.Step());
```

### Physics

Game one uses Box2D; Jolt waits for 3D physics. **Default, not yet confirmed by the owner.** See [defaults](../decisions.md#defaults-for-open-technical-choices). Physics returns plain transforms and events, and `bindings` applies them. Design debug drawing, collision meshes and a character controller.

Both can run on the engine's jobs: Box2D takes task callbacks, and Jolt takes a `JPH::JobSystem` adapter. Jolt's `JobSystemWithBarrier` base does the barriers, and with zero workers its `JobSystemSingleThreaded` serves.

Set these before adding Jolt, because its [defaults clash](../research/research.md#libraries) with the engine:

| Jolt option | Set to | Why |
|---|---|---|
| `USE_STATIC_MSVC_RUNTIME_LIBRARY` | off | Dawn and the engine use the DLL runtime |
| `CPP_RTTI_ENABLED` | match the engine | a mismatch fails to link |
| `ENABLE_ALL_WARNINGS` | off | its warnings must not stop your build |
| `CROSS_PLATFORM_DETERMINISTIC` | on, for replays | about 8% slower |
| `USE_WASM_SIMD`, `JPH_USE_WASM_THREADS` | on, for the web | both are off by default |

### Not designed

- `World2d`'s interface: body creation, shapes, queries and collision events.
- The collider and body components, and who registers them.
- Box2D is a default you have not confirmed.

## animation: sprite clips on fixed steps

**Predates [decision 88](app.md#decision-one-update-each-drawn-frame):** the engine has no fixed step, so clips, timers and physics on this page are revisited when built.

A clip is a list of frames, how long each lasts, and whether it loops. Time is counted in fixed steps, so a clip can pause, be saved, and look the same in a replay. Little else is designed.

| Item | Design |
|---|---|
| Responsibility | advance sprite clips |
| Main types and ownership | the component holds the clip and the time; clips are assets |
| Lifecycle | [`bindings`](app.md#bindings-joins-the-scene-to-the-systems) advances clips once per fixed step, after physics and before `Game::Update` |
| Errors | not designed |
| Threading | main thread, since `bindings` writes the result to the scene |
| Tests | a clip shows the same frame at the same step |
| Built at | [step 8](../plan/build-plan.md#steps-2-to-11) |

### Public headers

No signatures. Code: `source/engine/systems/animation/`. The design table is [camera, tiles and sprite animation](#camera-tiles-and-sprite-animation).

### Not designed

- Every type, the clip file format and its importer.
- Which module declares and registers the component.
- Skeletal animation: deferred, with ozz-animation.

## audio: sound and music

A `Mixer` plays all sound through four buses, which are groups with their own volume. Short sounds are decoded when loaded; music is read as it plays and is never dropped. The behaviour is designed; the interface is not.

| Item | Design |
|---|---|
| Responsibility | play sound effects and music |
| Libraries | miniaudio, stb_vorbis (private) |
| Main types and ownership | `Engine` owns the `Mixer`; callers hold voice ids |
| Lifecycle | `Update` once a frame; silent until the first tap or key; stops when hidden |
| Errors | past `MAX_VOICES` the oldest quietest effect drops; music never |
| Threading | not designed: how the audio callback thread shares data with the main thread |
| Tests | the sample sprite makes a sound; nothing else is specified |
| Built at | [step 8](../plan/build-plan.md#steps-2-to-11) |

### Public headers

Declared so far: `Mixer`, `Update()` once a frame, and `play` returning a voice id with stop and volume by id. No signatures.

### Audio

Code: `source/engine/systems/audio/`. Built today: `audio/audio.h`, implemented by `source/adapters/raylib/` (raylib uses miniaudio). `Audio::Add` takes mono samples, `AddWave` takes the bytes of a WAV file, and each returns a sound, 0 when there is no device; `Play` sounds it once, `Loop` keeps it going at a volume and pitch, and `Update` feeds the device once a frame. Call all of them from the main thread. It has no unit test, because it needs a sound device. The rest below is designed, not built.

- Buses: master, music, effects, interface; each with volume and mute, saved in settings.
- Short sounds are decoded at load (WAV); music streams (Ogg). At most `MAX_VOICES`; the oldest quietest effect is dropped.
- `play` returns a voice id; stop and volume by id.
- Sound starts after the first tap or key, and stops when the page is hidden.
- Deferred: positional sound and effects (first game that needs distance), adaptive music.

### Not designed

- All signatures and the voice id type.
- The audio thread model.
- Unit tests, and behaviour when no audio device exists.

## Camera, tiles, movement and prefabs

### Camera, tiles and sprite animation

| Part | Design | Where |
|---|---|---|
| Camera | orthographic, follow target with dead zone and bounds, screen shake as an offset | game component; `bindings` fills `View` |
| Screen size | fixed design height, width follows the aspect ratio; safe-area insets for phones | `application`, `renderer` |
| Tiles | Tiled JSON imported to chunks of 32 by 32; collision made from solid tiles. **Default, not yet confirmed by the owner**; LDtk is not imported | builder, `formats`, `bindings`, `physics`, step 8 |
| Sprite animation | a clip is frames, durations and loop mode; component holds clip and time; advanced on fixed steps | `systems/animation/`, step 8 |
| Tweens | not an engine part; a few functions in the game | |
| Particles | cosmetic sprites with a lifetime, on the CPU for 2D | `renderer` feature |
| Skeletal animation | deferred until a 3D or cut-out game; ozz-animation | |

### Movement, timers and prefabs

| Topic | Design |
|---|---|
| Timers | counted in fixed steps and kept in components, so they pause and save; no timer service |
| 2D character movement | kinematic: move on x, resolve against solid tiles, then y; in `physics` `world2d/`, step 8 |
| Prefabs (entity templates) | deferred until one set of components is placed often enough that editing copies hurts; then a `prefab` file a scene refers to |

### World streaming

The world is a grid of cells: load ahead, unload behind, save only what changed.

## Decision: our own small component storage

- **What:** sparse sets inside `world::World`, about 300 lines.
- **Why:** the public API is templates, so a library's headers would reach every game. That breaks the rule on third-party headers, and slows builds. Rejected: EnTT, excellent but exposed or wrapped at cost; flecs, a larger framework with its own scheduler; a class tree.
- **How:** `World` offers `Create`, `DestroyLater`, `Add`, `AddLater`, `Remove`, `Find` and `Each`.
- **Impact:** you maintain it. If a profile shows `Each` costs too much, replace the storage behind `World`; games do not change.

This was chosen while you were away; you accepted it on 2026-12-27.

## Decision: adding during a loop is allowed

- **What:** `Add` works inside `Each`, and there is no queued `AddLater`. Removing and destroying still wait, through `DestroyLater`. This replaces that part of the storage decision above.
- **Why:** a system can spawn where it decides to, with no second call to learn. Rejected: queueing every add, which hides the new component until the step ends.
- **How:** each store keeps its items in a `std::deque`, so adding never moves one. An entity that gains the first component of a loop is visited from the next loop.
- **Impact:** items are not in one block of memory. If a profile shows `Each` costs too much, replace the store behind `World`.

Removing or destroying inside `Each`, and adding to an entity that no longer exists, stop the program in every build, `dist` included (`BFROST_VERIFY`). Three canaries in `tests/scene/` prove it.

## Decision: components are registered by hand, as type-erased records

- **What:** a game registers each component once. `world` fills in a record of name, size, capacity and functions, and `reflect` stores it without knowing `World`.
- **Why:** games must add components without RTTI and without `reflect` depending on `world`. Rejected: a code generator, which adds a build stage.
- **How:** `RegisterComponent<T>` in `Module::RegisterTypes`, called before the first scene loads.
- **Impact:** every component is trivially copyable and has at most one record. How a name in a scene file reaches `Add<T>` is not designed.

## Decision: scenes are versioned JSON, shipped as data packs

- **What:** JSON scenes with stable IDs; a release is a program, packs and a manifest.
- **Why:** readable by you and agents; content changes without a rebuild. Rejected: binary scenes first; everything in one `wasm` file.
- **How:** asset builder and packager share `core/formats`.
- **Impact:** slower loading than binary until you measure and convert.

## Decision: Box2D for 2D physics

- **What:** game one uses Box2D, private to `physics`. Tile movement stays our own code. Jolt waits for 3D physics.
- **Why:** game one needs only 2D, and Box2D is small. The alternative noted was Jolt with locked axes.
- **How:** `World2d` hides the library, and `bindings` copies plain transforms in and out.
- **Impact:** replays and tuning depend on the library's behaviour, so changing it after step 8 breaks recorded replays.

## Decision: a default id names nothing

- **What:** entity ids start at 1, so `EntityId{}` is no entity. A default `ActionId` names no action.
- **Why:** a default-made id used to name the first entity or action, so a forgotten assignment changed the wrong one. Rejected: `std::optional` around every id.
- **How:** `World::Create` counts from 1 and `Add` asserts on 0; `ActionId::Index` defaults to the largest value.
- **Impact:** code must not treat an entity index as a position counted from 0.

## Decision: a name is a component

- **What:** `world::Name` holds an entity's text name. An entity without one is shown as `Entity <index>`.
- **Why:** the editor needs to tell entities apart, and most engine code does not. Rejected: a name field on every entity, paid by those that have none.
- **How:** game code adds it where it creates the entity. It holds a `std::string` until saving needs fixed bytes (step 6).
- **Impact:** nothing reads it in a frame of the game.

