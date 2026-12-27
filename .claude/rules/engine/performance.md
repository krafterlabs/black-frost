---
date: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
paths:
  - "engine/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
  - "**/*.hlsl"
---

# Performance

> **Context**: How to write code that stays inside the budgets. Part of the [engine rules](engine.md).

**Governs:** `engine/`, `player/`, `samples/`, a game and shaders; not `tools/` or `editor/`.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/performance.md` | `.claude/rules/performance.md` |
| Design behind it | [performance](../../../docs/design/build/performance.md) | `docs/design/build/performance.md` |

## Must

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

## Never

| # | Rule |
|---|---|
| 1 | String building, a lock another frame holds, or a virtual call per object in a frame |
| 2 | A cache without a rule for going stale |
| 3 | SIMD before a profile, or without a plain version and an equality test |

```cpp
for (const Enemy& e : enemies) { names.push_back(std::format("{}", e.Id)); }   // bad: allocates per object
metrics.Add(EnemyCount, static_cast<u64>(enemies.size()));                   // good
```
