---
title: "reflect: type descriptions and serialisers"
description: "Low-level design of reflect: type descriptions and serialisers."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# reflect: type descriptions and serialisers

> **Context**: Low-level design of reflect. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

Each component is described once, by hand, and loading, saving, the inspector and agents use that description. Only its job and names are designed.

## Module contract

| Item | Design |
|---|---|
| Responsibility | describe component types for files and tools; JSON and binary serialisers |
| May use | `core`, `math`; yyjson (private) |
| Main types and ownership | `Engine` owns one `TypeRegistry`, filled once from engine modules and the game |
| Lifecycle | filled at start-up, read-only afterwards; no static initialisers register anything |
| Errors | loaders return `Result`; recursion on file data stops at depth 32 |
| Threading | not stated; used on the main thread in every described flow |
| Tests | a test asserts the expected component names; scene save and load give the same bytes |
| Built at | [step 6](../plan/build-plan.md#steps-2-to-11) |

## Public headers

No signatures are designed. The names used elsewhere are `reflect::TypeRegistry`, `reflect::Writer` and `reflect::Reader`, plus the type-erased [component record](scene.md#the-world) that `scene` fills in, with `typeRegistry/`, `json/` and `binary/` folders.

## Not designed

- Every signature of `TypeRegistry`, `Writer` and `Reader`.
- How a component name in a scene file reaches `World::Add<T>` without RTTI: designed at step 6.
- The form of the description macro, and the command schema built from it.

## Key takeaways

- Registration is by hand; there is no code generator.
- It sits below the editor so agents need no editor.
