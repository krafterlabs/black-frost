---
description: Log lines, metrics and profile scopes; use when adding output, counters or timing.
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# Logging

> **Context**: What to log, count and time. Part of the [engine rules](engine.md).

**Governs:** C++ in `engine/`, `editor/`, `player/`, `samples/` and a game.

**Does not govern:** error returns ([memory and errors](memory-and-errors.md)), the overlay that shows them ([editor and debug](editor-and-debug.md)).

## Short answer

1. `ENGINE_LOG_*`, never `printf` or `std::cout`.
2. Say what, which and why.
3. Log once, where the decision is made.
4. Never log personal data.
5. A number you want every frame is a metric.

## Rules

### LOG-01 · MUST log through `ENGINE_LOG_*`

**Why:** other output skips the level, the channel, the crash ring and the browser console.

```cpp
std::cout << "load failed\n";                                        // Bad
ENGINE_LOG_ERROR(Assets, "load failed pack={}", packId);             // Good
```

**Checked by:** `engine.py check` output rule (not built). **Source:** [core](../../../docs/design/lld/core.md#logging)

### LOG-02 · MUST say what failed, which one and why, as `key=value`

**Why:** "load failed" cannot be acted on from a player's report.

```cpp
ENGINE_LOG_WARN(Assets, "load failed");                                  // Bad
ENGINE_LOG_WARN(Assets, "load failed pack={} reason=bad-hash", packId);  // Good
```

**Checked by:** review.

### LOG-03 · MUST choose the level by what happened

| Level | Use for | In shipping |
|---|---|---|
| `trace`, `debug` | working detail | compiled out |
| `info` | a state change, once | kept in memory |
| `warn` | odd, and the game carried on | kept |
| `error` | an operation failed | kept |
| `fatal` | the game stops | kept, shown to the player |

**Why:** noise at `warn` hides the warning that matters.

```cpp
ENGINE_LOG_WARN(Scene, "loaded level={}", name);   // Bad
ENGINE_LOG_INFO(Scene, "loaded level={}", name);   // Good
```

**Checked by:** review. **Source:** [core](../../../docs/design/lld/core.md#logging)

### LOG-04 · SHOULD log an error once, where it is handled

**Why:** logging and also returning it prints one fault several times up the chain.

```cpp
ENGINE_LOG_ERROR(Assets, "read failed"); return error;     // Bad: the caller logs again
return error;                                              // Good: the handler logs
```

**Checked by:** review.

### LOG-05 · MUST NOT log names, typed text, tokens, addresses or full paths

Log ids and counts.

**Why:** the log ring ends up in crash reports that players send.

```cpp
ENGINE_LOG_INFO(App, "save by {} to {}", playerName, fullPath);   // Bad
ENGINE_LOG_INFO(App, "saved slot={}", slot);                      // Good
```

**Checked by:** review. **Source:** [data leaks](../../../docs/design/build/safety-and-testing.md#data-leaks)

### LOG-06 · MUST NOT log inside a per-object loop

Count, then log once.

**Why:** thousands of lines push everything useful out of the 4,096-line ring.

```cpp
for (const Body& body : bodies) { ENGINE_LOG_DEBUG(Physics, "step"); }   // Bad
ENGINE_LOG_DEBUG(Physics, "stepped bodies={}", bodies.size());           // Good
```

**Checked by:** review. **Source:** [core](../../../docs/design/lld/core.md#logging)

### LOG-07 · SHOULD record a per-frame number as a metric

**Why:** metrics stay in shipping, have history and allocate nothing.

```cpp
ENGINE_LOG_INFO(Renderer, "draws={}", draws);     // Bad: every frame
metrics.Add(DrawCalls, draws);                    // Good: counter created at start-up
```

**Checked by:** review. **Source:** [metrics](../../../docs/design/lld/core.md#metrics)

### LOG-08 · SHOULD add a system's counters and profile scope with its code

```cpp
void Renderer::Cull() {
    ENGINE_PROFILE_SCOPE("render.cull");
}
```

**Why:** a slowdown found later has no numbers from before it.

**Checked by:** review. **Source:** [profiling](../../../docs/design/lld/core.md#profiling)

### LOG-09 · MUST call `Log::Instance().Reset()` at the start of a test that reads the log

**Why:** sink, levels and ring outlive a test case, so results depend on order.

```cpp
TEST_CASE("log warn writes-to-ring") {
    Log::Instance().Reset();
    ENGINE_LOG_WARN(Core, "x={}", 1);
}
```

**Checked by:** review. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#decision-the-log-is-the-one-singleton)

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| LOG-01 | tests, benchmarks, `core/src/Assert.cpp`, `core/src/Log.cpp` (the default sink); `tools/` is outside this file | nothing |

The `Channel` enum has no channel yet for `math`, `reflect`, `formats`, `animation`, `project`, `bindings`, `control`, `services` or `debug`. Ask before adding one.

## Checklist

- [ ] No private data in any new message.
- [ ] No message or string built per object in a frame.

```bash
python3 tools/engine.py check && python3 tools/engine.py test
```

Not built yet; say so.

## References

- [core: logging and metrics](../../../docs/design/lld/core.md#logging)
- [debug overlay](../../../docs/design/lld/debug.md)
- Siblings: [performance](performance.md), [security](security.md)

## Footnotes

No external sources: these rules come from the design notes.
