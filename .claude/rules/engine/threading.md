---
date: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# Threading

> **Context**: Rules for jobs, locks and shared data. Part of the [engine rules](engine.md).

**Governs:** all C++ in the engine and games.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/threading.md` | `.claude/rules/threading.md` |
| Design behind it | [app design](../../../docs/design/lld/app.md) | `docs/design/lld/app.md` |

## Must

| # | Rule | Checked by |
|---|---|---|
| 1 | Touch the scene, renderer, graphics device and platform only on the main thread | thread sanitiser, review |
| 2 | Use `jobs`; a job reads and writes only what it was given | `engine.py check`, review |
| 3 | Prefer no sharing, then immutable data, then a mutex, then an atomic | review |
| 4 | Lock with a scoped guard and annotate what the mutex protects | `-Wthread-safety` |
| 5 | Give the same result with zero workers | test |
| 6 | Keep waits short, and test threads in a real browser | review |

## Never

`std::thread`, `std::async` or `detach` outside `jobs`; a lock held while calling unknown code, waiting on a job or logging; a weaker atomic ordering without a measurement and a comment; `volatile` for threads.

```cpp
jobs::Group group;
auto work = [&](u32 first, u32 last) { Fill(out.subspan(first, last - first)); };
scheduler.ParallelFor(group, count, 64, work);
scheduler.Wait(group);          // good: work and out outlive the wait
```
