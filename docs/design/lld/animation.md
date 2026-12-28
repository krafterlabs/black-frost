---
title: "animation: sprite clips"
description: "Low-level design of animation: sprite clips."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# animation: sprite clips

> **Context**: Low-level design of animation. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

A clip is frames, durations and a loop mode, advanced on fixed steps, so replays show the same frame. Little else is designed.

## Module contract

| Item | Design |
|---|---|
| Responsibility | advance sprite clips |
| May use | `jobs`, `math`, `assets`, `core`; never `scene` |
| Main types and ownership | the component holds the clip and the time; clips are assets |
| Lifecycle | [`bindings`](bindings.md) advances clips once per fixed step, after physics and before `Game::Update` |
| Errors | not designed |
| Threading | main thread, since `bindings` writes the result to the scene |
| Tests | a clip shows the same frame at the same step |
| Built at | [step 8](../plan/build-plan.md#steps-2-to-11) |

## Public headers

No signatures. Code: `engine/systems/animation/`. The design table is [camera, tiles and sprite animation](../subsystems/subsystems.md#camera-tiles-and-sprite-animation).

## Not designed

- Every type, the clip file format and its importer.
- Which module declares and registers the component.
- Skeletal animation: deferred, with ozz-animation.

## Key takeaways

- Time is counted in fixed steps, so it pauses and saves.
