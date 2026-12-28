---
title: "physics: movement and collision"
description: "Low-level design of physics: movement and collision."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# physics: movement and collision

> **Context**: Low-level design of physics. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

Fixed-step 2D movement and collision behind `World2d`, with Box2D private. Movement goes in through components; results come back as transforms and events.

## Module contract

| Item | Design |
|---|---|
| Responsibility | move and collide bodies; queries; debug drawing |
| May use | `jobs`, `math`, `core`; Box2D (private), Jolt once 3D arrives |
| Main types and ownership | `Engine` owns `World2d`; game code gets it `const` |
| Lifecycle | `Step` once per fixed step, after `FixedUpdate` |
| Errors | `MAX_BODIES` and `MAX_CONTACTS_PER_STEP`: extra pairs skipped in body-id order so replays match |
| Threading | stepped from the main thread; the library may use the engine's jobs |
| Tests | replay hash matches; the sample sprite stops on a solid tile |
| Built at | [step 8](../plan/build-plan.md#steps-2-to-11) |

## Public headers

No signatures. The one call used, in [the loop](app.md#the-loop):

```cpp
Physics.Step(GameClock.Step());
```

## Physics

Game one uses Box2D; Jolt waits for 3D physics. **Default, not yet confirmed by the owner.** See [defaults](../plan/coverage.md#defaults-for-open-technical-choices). Physics returns plain transforms and events, and `bindings` applies them. Design debug drawing, collision meshes and a character controller.

Both can run on the engine's jobs: Box2D takes task callbacks, and Jolt takes a `JPH::JobSystem` adapter. Jolt's `JobSystemWithBarrier` base does the barriers, and with zero workers its `JobSystemSingleThreaded` serves.

Set these before adding Jolt, because its [defaults clash](../research/research.md#libraries) with the engine:

| Jolt option | Set to | Why |
|---|---|---|
| `USE_STATIC_MSVC_RUNTIME_LIBRARY` | off | Dawn and the engine use the DLL runtime |
| `CPP_RTTI_ENABLED` | match the engine | a mismatch fails to link |
| `ENABLE_ALL_WARNINGS` | off | its warnings must not stop your build |
| `CROSS_PLATFORM_DETERMINISTIC` | on, for replays | about 8% slower |
| `USE_WASM_SIMD`, `JPH_USE_WASM_THREADS` | on, for the web | both are off by default |

## Not designed

- `World2d`'s interface: body creation, shapes, queries and collision events.
- The collider and body components, and who registers them.
- Box2D is a default you have not confirmed.

## Key takeaways

- The system never depends on `scene`.
