---
title: "assets: load, share and release data"
description: "Low-level design of assets: load, share and release data."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# assets: load, share and release data

> **Context**: Low-level design of assets. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

A request returns a handle at once; bytes are read in the background, decoded on a job, made visible by `Pump` on the main thread. Outline only.

## Module contract

| Item | Design |
|---|---|
| Responsibility | load, share and release asset data within a memory budget |
| May use | `formats`, `jobs`, `platform`, `math`, `core`; Basis transcoder, meshoptimizer (private) |
| Main types and ownership | `AssetManager` owns data in main memory; others hold `Handle<T>`; an `AssetScope` per level or cell holds references |
| Lifecycle | states below; its destructor cancels and waits for its job group |
| Errors | a failed asset keeps its handle and shows a placeholder; past `MAX_ASSETS` is a content error |
| Threading | reads in the background, decodes on a job, `Pump` on the main thread |
| Tests | broken pack files return errors; a load loop returns counters to their start |
| Built at | [step 5](../plan/build-plan.md#steps-2-to-11) |

## Public headers

The only declared members:

```cpp
template <class T> Handle<T> Request(AssetId);   // AssetManager: returns at once
void Pump();                                     // finished loads become visible
```

## Assets at run time

![Assets at run time](../../diagrams/asset-states.svg)

Edit: [`asset-states.drawio`](../../diagrams/asset-states.drawio)

- `Request` returns a handle at once, and asking twice returns the same one.
- A dependency, such as a material's textures, is requested first.
- `AssetScope` counts references; releasing the scope releases them together.
- Over budget, the least recently used unreferenced asset goes first.
- A failed asset keeps its handle and shows a placeholder.

## Not designed

- The class declarations of `AssetManager`, `AssetScope`, `Handle<T>` and the loaders.
- The list of loaded, reloaded and unloaded assets that `bindings` drains.
- Streaming and hot reload beyond their folder names.
- Who tells `assets` the compressed formats: `app` does, through an undeclared call.

## Key takeaways

- Asking twice returns the same handle.
- The renderer never sees an asset handle.
