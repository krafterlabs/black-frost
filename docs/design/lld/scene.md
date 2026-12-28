---
title: "Entities and Components"
description: "Low-level design of Entities and Components."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Entities and Components

> **Context**: Low-level design of Entities and Components. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

Supersedes: [Entities: EnTT, proposed](../research/stack.md#decisions)

## The short answer

Entity-component model, no large framework: an entity is an id, a component plain data, a system a function. Own small storage; no scheduler, archetypes or parallel queries.

## Module contract

| Item | Design |
|---|---|
| Responsibility | entities, components and scene files |
| May use | `reflect`, `assets`, `math`, `core` |
| Main types and ownership | `World` is the one owner of entities and components; others hold `EntityId` |
| Lifecycle | `Engine` member; components registered before the first scene loads; deferred changes apply after each step |
| Errors | `nullptr` or invalid id when full or stale; a bad scene file changes nothing |
| Threading | main thread only |
| Tests | save and load gives the same bytes; an old version upgrades |
| Built at | [step 6](../plan/build-plan.md#steps-2-to-11) |

## Public headers

`engine/scene/`: `World`, `EntityId`, `components/`. Signatures are under The World and How it works.

## Why not a class tree

A `Door` that is also `Damageable` and `Animated` needs multiple inheritance or a fat base class; components are three pieces of data, each handled by one system, with one place for saving, inspecting and copying.

## How it works

```text
entity 7 ── Transform, Sprite, Collider
entity 9 ── Transform, Sprite
MoveSystem    reads Velocity,  writes Transform
SpriteBinding reads Transform, Sprite
```

One storage per component type, called a sparse set. It takes `scene`'s [tracked resource](../subsystems/memory-and-limits.md#when-stdvector-is-allowed) and a capacity, `MAX_ENTITIES` unless the component is registered with a lower one:

```cpp
template <class T>
class ComponentStore {
public:
    ComponentStore(std::pmr::memory_resource& memory, u32 capacity);   // all three sized once
    [[nodiscard]] T* Add(EntityId entity, T value);   // nullptr when full
    void Remove(EntityId entity);               // moves the last item into the gap
    [[nodiscard]] T* Find(EntityId entity);     // nullptr if absent
    [[nodiscard]] std::span<T> Values() { return DenseValues; }
    [[nodiscard]] std::span<const EntityId> Entities() const { return DenseEntities; }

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

## The World

> **Not yet reviewed by the owner.** Signatures added to fill a gap; not compiled.

```cpp
namespace engine::scene {

class World {
public:
    explicit World(std::pmr::memory_resource& memory);

    void CreateStores(const reflect::TypeRegistry&);        // one per registered component; before the first scene loads

    [[nodiscard]] EntityId Create();                        // invalid id when full
    void DestroyLater(EntityId);
    [[nodiscard]] bool IsAlive(EntityId) const;
    [[nodiscard]] u32 Size() const;

    template <class T> T* Add(EntityId, T value);           // nullptr: full or stale
    template <class T> void AddLater(EntityId, T value);
    template <class T> void Remove(EntityId);
    template <class T> [[nodiscard]] T* Find(EntityId);
    template <class T> [[nodiscard]] const T* Find(EntityId) const;
    template <class First, class... Rest>
    [[nodiscard]] auto Each();                              // yields (EntityId, First&, Rest&...)

    void ApplyDeferred();                                   // the engine, after each step
    void KeepPreviousTransforms();
    void UpdateTransforms();
};

}  // namespace engine::scene
```

A component is trivially copyable, so `AddLater` can queue its bytes; text such as a name is a `FixedVector` of characters. There are at most `MAX_COMPONENT_TYPES`. The `Game` registers its components in `Module::RegisterTypes`, with

```cpp
template <class T>
void RegisterComponent(reflect::TypeRegistry&, std::string_view name, u32 capacity = MAX_ENTITIES);   // engine::scene
```

It adds a type-erased record to the registry: name, size, capacity, and functions, filled in by the template, that create the store in a `World` and add, find and remove one component by the entity's bits. `reflect` never names `World` or `EntityId`; the functions take `void*` and integers. The overlay lists an entity's components by walking the records. How a name in a scene file reaches `Add<T>` without RTTI is designed at step 6.

## Rules

- A component is a struct of data: no virtual functions, no owning pointers, no logic.
- A system is a free function; `Game` calls systems in a written order.
- Do not add or remove components during `Each`. `world.Create()` is allowed, since it only reserves an id; give it components with `world.AddLater(entity, value)`. Remove with `world.DestroyLater(entity)`. Both queues run after the step, in the order called.
- Other objects are named by `EntityId` or asset handle, never by pointer.
- Each entity saved in a scene also has a `PersistentId` component, 128 random bits.
- A component is registered once with `reflect`, which gives loading and saving.
- Parent and child use a `Parent` component; one pass updates world transforms, parents first.

## Decision: our own small component storage

- **What:** sparse sets inside `scene::World`, about 300 lines.
- **Why:** the public API is templates, so a library's headers would reach every game. That breaks the rule on third-party headers, and slows builds. Rejected: EnTT, excellent but exposed or wrapped at cost; flecs, a larger framework with its own scheduler; a class tree.
- **How:** `World` offers `Create`, `DestroyLater`, `Add`, `AddLater`, `Remove`, `Find` and `Each`.
- **Impact:** you maintain it. If a profile shows `Each` costs too much, replace the storage behind `World`; games do not change.

This was chosen while you were away; you accepted it on 2026-12-27.

## When to revisit

- A game needs `MAX_ENTITIES` to rise past 32,768 ([limits](../subsystems/memory-and-limits.md#the-limits-table)), and `Each` is in the profile.
- Systems need to run in parallel, which needs declared reads and writes.

## Scene files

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

## Not designed

- The engine's built-in components and their fields.
- How a name in a scene file reaches `Add<T>` without RTTI.
- The `Parent` transform pass beyond one line.

## Key takeaways

- Order is written down, not discovered; the `World` interface is the contract.
