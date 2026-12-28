---
title: "bindings: scene to systems"
description: "Low-level design of bindings: scene to systems."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# bindings: scene to systems

> **Context**: Low-level design of bindings. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

The only module that sees both `scene` and the systems. It fills the `RenderFrame`, copies what the game wrote into physics and the results back, advances sprite clips and hands loaded assets to the renderer.

## Module contract

| Item | Design |
|---|---|
| Responsibility | copy data between the scene and renderer, physics, audio and animation |
| May use | `scene`, `reflect`, `assets`, `renderer`, `physics`, `audio`, `animation`, `formats`, `math`, `core` |
| Main types and ownership | owns the map from asset handle to render handle and its source |
| Lifecycle | `Engine` member; destroyed before the world and the systems |
| Errors | not designed beyond the placeholder rule for missing assets |
| Threading | main thread only |
| Tests | covered by the step 7 sample; no unit tests listed |
| Built at | [step 7](../plan/build-plan.md#steps-2-to-11) |

## Public headers

No signatures. The calls used in [the loop](app.md#the-loop):

```cpp
SceneBindings.CopyWorldToPhysics();
SceneBindings.CopyPhysicsToWorld();
SceneBindings.AdvanceAnimation(GameClock.Step());
SceneBindings.Build(FrameData, GameClock.Blend());
SceneBindings.UploadAssets(Assets, *SceneRenderer);
```

## Not designed

- `FrameData`, and the class declaration.
- How components map to sprites, bodies and sounds.
- How a generated mesh registers its rebuild function.

## Key takeaways

- Delete `bindings` and no system knows the scene exists.
