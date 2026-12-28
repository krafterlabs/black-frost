---
description: Logging, threading and frame performance.
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
  - "**/*.hlsl"
---

# Runtime

## Logging

**Governs:** all C++ in the engine and games.

Design: [diagnostics](../../../docs/design/lld/debug.md).

### The log is a singleton

It is the one singleton and the one mutable global: `Log::Instance()`, built on first use, not copyable. It must work before anything else exists. Everything else is passed by reference. A test calls `Log::Instance().Reset()` first, because the sink, levels and ring outlive a test case.

### Levels

| Level | Use for |
|---|---|
| `trace`, `debug` | detail for working on the code |
| `info` | a state change, once |
| `warn` | unexpected, and the game carried on |
| `error` | an operation failed |

| Must | Never |
|---|---|
| use `ENGINE_LOG_*` | `printf` or `std::cout`, except in `tools/`, tests, benchmarks, `core/src/Assert.cpp` and `core/src/Log.cpp` |
| log once, where the decision is made | log and also return the same error up the chain |
| say what, which and why with `key=value` | log in a per-object loop |
| make a number you want every frame a metric | log names, typed text, tokens, addresses or full paths |
| give a new system its counters and one scope with the code | add them later |

```cpp
ENGINE_LOG_WARN(Assets, "load failed");                                  // bad: which, why?
ENGINE_LOG_WARN(Assets, "load failed pack={} reason=bad-hash", packId);  // good
```

## Threading

**Governs:** all C++ in the engine and games.

Design: [app design](../../../docs/design/lld/app.md).

### Must

| # | Rule | Checked by |
|---|---|---|
| 1 | Touch the scene, renderer, graphics device and platform only on the main thread | thread sanitiser, review |
| 2 | Use `jobs`; a job reads and writes only what it was given | `engine.py check`, review |
| 3 | Prefer no sharing, then immutable data, then a mutex, then an atomic | review |
| 4 | Lock with a scoped guard and annotate what the mutex protects | `-Wthread-safety` |
| 5 | Give the same result with zero workers | test |
| 6 | Keep waits short, and test threads in a real browser | review |

### Never

`std::thread`, `std::async` or `detach` outside `jobs`; a lock held while calling unknown code, waiting on a job or logging; a weaker atomic ordering without a measurement and a comment; `volatile` for threads.

```cpp
jobs::Group group;
auto work = [&](u32 first, u32 last) { Fill(out.subspan(first, last - first)); };
scheduler.ParallelFor(group, count, 64, work);
scheduler.Wait(group);          // good: work and out outlive the wait
```

## Performance

**Governs:** `engine/`, `player/`, `samples/`, a game and shaders; not `tools/` or `editor/`.

Design: [performance](../../../docs/design/build/performance.md).

### Must

| # | Rule | Checked by |
|---|---|---|
| 1 | Measure before and after an optimisation, and quote both numbers | review |
| 2 | Keep per-frame code free of heap allocation | allocation test |
| 3 | Keep data read together in one array; move rarely read fields elsewhere | review |
| 4 | Order struct members from largest to smallest | review |
| 5 | Sort draw work by state, instance repeats, upload only what changed | draw-call gate |
| 6 | Cook at build time what you can: meshes, textures, trees | review |
| 7 | Add `ENGINE_PROFILE_SCOPE` to any step that can exceed 0.1 ms | review |
| 8 | Check the web build as well as the Mac one | benchmark |

### Never

| # | Rule |
|---|---|
| 1 | String building, a lock another frame holds, or a virtual call per object in a frame |
| 2 | A cache without a rule for going stale |
| 3 | SIMD before a profile, or without a plain version and an equality test |

```cpp
for (const Enemy& e : enemies) { names.push_back(std::format("{}", e.Id)); }   // bad: allocates per object
metrics.Add(EnemyCount, static_cast<u64>(enemies.size()));                   // good
```
