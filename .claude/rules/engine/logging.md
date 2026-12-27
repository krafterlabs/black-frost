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

# Logging

> **Context**: When and how to log, count and time. Part of the [engine rules](engine.md).

**Governs:** all C++ in the engine and games.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/logging.md` | `.claude/rules/logging.md` |
| Design behind it | [diagnostics](../../../docs/design/lld/debug.md) | `docs/design/lld/debug.md` |

## The log is a singleton

It is the one singleton and the one mutable global: `Log::Instance()`, built on first use, not copyable. It must work before anything else exists. Everything else is passed by reference. A test calls `Log::Instance().Reset()` first, because the sink, levels and ring outlive a test case.

## Levels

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
