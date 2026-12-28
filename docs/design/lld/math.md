---
title: "math: vectors, shapes and projection"
description: "Low-level design of math: vectors, shapes and projection."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# math: vectors, shapes and projection

> **Context**: Low-level design of math. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

A thin layer of aliases and plain structs over GLM, with one convention for axes and depth. Designed, not built.

## Module contract

| Item | Design |
|---|---|
| Responsibility | vectors, matrices, transforms, rectangles, boxes and projection |
| May use | `core`, GLM (public) |
| Main types and ownership | plain values; nothing owns anything |
| Lifecycle | none |
| Errors | none designed; the functions are pure |
| Threading | pure values, safe on any thread |
| Tests | known inputs give known matrices; edge overlaps decided by a test |
| Built at | [step 1](../plan/build-plan.md#step-1-core-math-jobs-and-checks) |

## Public headers

Under `engine/foundation/math/include/engine/math/`: `types/`, `geometry/`, `projection/`, later `simd/`. Names and members are below.

## Public surface and acceptance

A module with `PUBLIC_DEPENDS glm::glm`. Headers declare; bodies that are not `constexpr` or templates go in `src/`. It is an [interface library](../build/build-system.md#cmakeenginemodulecmake) only while it has no `.cpp`. GLM is [1.0.1](https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz), MIT, added to `libraries.json`; `fetch` records its hash as for doctest.

`types/`: `Vec2`, `Vec3`, `Vec4`, `IVec2`, `Mat3`, `Mat4`, `Quat` as aliases; `Extent2 { u32 Width, Height; }`; `Color { u8 R, G, B, A; }`; `Transform { Vec3 Position{0.0F}; Quat Rotation{1, 0, 0, 0}; Vec3 Scale{1.0F}; }` (rotation is w, x, y, z: identity) with `Mat4 ToMatrix(const Transform&)`. `geometry/`: `Rect`, `Aabb2`, `Aabb3` with `Contains` and `Overlaps`. `projection/`: `Mat4 Orthographic(Extent2, f32 nearZ, f32 farZ)`. Axes and depth follow [units](../architecture/hld.md): right-handed, +Y up, depth 0 to 1. Accepted when: known inputs give known matrices and overlaps at edges are decided by a test. `simd/` waits for a profile.

## Not designed

- The batch functions for `simd/`: they wait for a profile.
- Exact header file names inside each folder, and the signatures of `Contains` and `Overlaps`.

## Key takeaways

- GLM is the one third-party type in public headers.
