---
description: Frame budgets, hot code, jobs, locks, log lines and metrics; use for per-frame or concurrent code, output or timing.
paths:
  - "source/engine/**/*.{h,cpp}"
  - "source/editor/**/*.{h,cpp}"
  - "source/runtime/**/*.{h,cpp}"
  - "source/tooling/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "games/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# Runtime

What code may do while the game runs: time, threads and output. Part of the [engine rules](bfrost.md).

**Does not govern:** shaders ([rendering](rendering.md)); containers, error returns and what a job may capture ([C++](cpp.md), MEM-05); the overlay that shows logs and metrics ([editor and debug](editor-and-debug.md)). The performance and logging rules do not apply to `source/tooling/`, nor the performance rules to `source/editor/`.

Design: [performance and scaling](../../../docs/design/build/performance.md), [jobs](../../../docs/design/modules/core.md#jobs-work-on-other-threads-or-inline), [threading](../../../docs/architecture.md#threading), [logging and metrics](../../../docs/design/modules/core.md#logging), [debug overlay](../../../docs/design/modules/debug.md).

## Budgets

| Main thread | ms | Other | Limit |
|---|---|---|---|
| input and commands | 0.2 | frame | 16.7 ms |
| game update and physics | 2.5 | GPU | 12 ms |
| game update and animation | 1.5 | draw calls on a phone | 500 |
| building the render frame | 0.8 | heap allocations in a warm frame | 0 |
| culling and encoding | 2.5 | | |
| audio, assets, other | 0.5 | **main-thread total** | **8.0** |

All are proposals until measured on a phone. `jobs`, the frame arena, `FixedVector`, metrics, profile scopes and the crash ring named below are designed, not built. Source: [performance](../../../docs/design/build/performance.md#budgets).

## Performance

- **PERF-01 · MUST NOT** allocate from the heap in a warm frame. Use a `FixedVector`, the frame arena, or capacity reserved at load. Allocation time varies, and a browser shows it as a stutter. *Check: allocation test, 0 after 120 frames (not built).*
- **PERF-02 · MUST NOT** build a string or make a virtual call per object in a frame. 20,000 sprites turn a few nanoseconds into a missed frame. *Check: review; benchmark.*
- **PERF-03 · MUST** quote a measurement before and after an optimisation. Keep the change only if the number moved. A guessed optimisation adds code and often nothing else.
- **PERF-04 · SHOULD** keep data read together in one array and walk it in order. Move rarely read fields elsewhere. A cache miss costs more than the work. *Check: benchmark.*
- **PERF-05 · SHOULD** sort draw work by state, instance repeats and upload only what changed. Each state change and upload costs main-thread time. *Check: draw-call gate: any rise over the baseline fails (not built).*
- **PERF-06 · SHOULD** do work at build time. Cooked meshes, compressed textures, prebuilt trees. The player pays load time on every run; the builder pays once.
- **PERF-07 · MUST NOT** add SIMD before a profile, or without a plain version and an equality test. The two drift, and replays differ between platforms. *Check: the equality test.*
- **PERF-08 · MUST NOT** add a cache without a rule for when it goes stale. The screen shows old data and nothing fails.
- **PERF-09 · SHOULD** add `BFROST_PROFILE_SCOPE` to a step that can exceed 0.1 ms. An unmeasured step hides in "other".
- **PERF-10 · MUST** commit a baseline change on its own, with the reason. Mixed into a feature, a slowdown is accepted by accident.

## Threading

- **THR-01 · MUST** touch the scene, renderer, GPU device and platform only on the main thread. None of them is safe to share, and the web APIs exist only there. *Check: review.*
- **THR-02 · MUST NOT** create a thread outside `jobs`. No `std::thread`, `std::async` or `detach`; use `jobs::Scheduler`. The web has a fixed pool, and running out is an error. *Check: `tools/rules.py` (`std::thread`, `std::async`, `detach`); review.*
- **THR-03 · MUST** wait for a group before its owner is destroyed. An owner of background work cancels and waits in its destructor. `Cancel` is not declared yet. A group destroyed with work pending stops the program. *Check: `BFROST_VERIFY` in the group's destructor (not built).*

  ```cpp
  // Bad
  void Run(jobs::Scheduler& scheduler) {
      jobs::JobGroup group;
      scheduler.ParallelFor(group, 8, 1, Pending);
  }
  ```

  ```cpp
  jobs::JobGroup group;                              // Good
  scheduler.ParallelFor(group, count, 64, work);     // work outlives the wait
  scheduler.Wait(group);
  ```

- **THR-04 · MUST NOT** allocate from the frame arena inside a job. Hand the job memory it owns or a span allocated before it started. The arena is single-threaded and resets at the end of the frame. *Check: review.*
- **THR-05 · MUST** give the same result with zero workers. Step 1 and every CI run execute inline; a result that depends on order breaks replays. *Check: test with zero workers.*
- **THR-06 · SHOULD** choose no sharing, then immutable data, then a mutex, then an atomic. Each step down is harder to prove right.
- **THR-07 · MUST** lock with a scoped guard and annotate what the mutex protects. A manual unlock is skipped by an early return. *Check: `-Wthread-safety`.*
- **THR-08 · MUST NOT** hold a lock while calling unknown code, waiting on a job or logging. Copy what you need, unlock, then call. The callee may take the same lock, and the program stops moving.
- **THR-09 · MUST NOT** use `volatile` to share data. Use `std::atomic` or a mutex. It does not order memory or stop a race. *Check: review.*
- **THR-10 · MUST NOT** weaken an atomic ordering without a measurement recorded in a `## Decision:` section. The fault shows rarely and only on some processors.
- **THR-11 · SHOULD** keep waits short and try threads in a real browser. The web main thread cannot sleep, so every wait spins, and Node allows what a browser does not. *Check: browser test before a release.*

## Logging

- **LOG-01 · MUST** log through `BFROST_LOG_*`. Other output skips the level, the channel, the crash ring and the browser console. *Check: `tools/rules.py` (`printf`, `fprintf`, `puts`, `std::cout`, `std::cerr`); review.*
- **LOG-02 · MUST** say what failed, which one and why, as `key=value`. "load failed" cannot be acted on from a player's report.

  ```cpp
  BFROST_LOG_WARN(Assets, "load failed");                                  // Bad
  BFROST_LOG_WARN(Assets, "load failed pack={} reason=bad-hash", packId);  // Good
  ```

- **LOG-03 · MUST** choose the level by what happened; `error` and `critical` cannot be switched off. Noise at `warn` hides the warning that matters.

  | Level | Use for | In release and dist |
  |---|---|---|
  | `trace` | working detail | off by default in release; compiled out of dist |
  | `info` | a state change, once | kept in memory |
  | `warn` | odd, and the game carried on | kept |
  | `error` | an operation failed | kept |
  | `critical` | the game cannot go on | kept, shown to the player |

- **LOG-04 · SHOULD** log an error once, where it is handled. Logging and also returning it prints one fault several times up the chain.
- **LOG-05 · MUST NOT** log names, typed text, tokens, addresses or full paths. Log ids and counts. The log ring ends up in crash reports that players send.
- **LOG-06 · MUST NOT** log inside a per-object loop. Count, then log once. Thousands of lines push everything useful out of the 4,096-line ring.
- **LOG-07 · SHOULD** record a per-frame number as a metric. Metrics stay in release builds, have history and allocate nothing.
- **LOG-08 · SHOULD** add a system's counters and profile scope with its code. A slowdown found later has no numbers from before it.
- **LOG-09 · MUST** call `Log::Instance().Reset()` at the start of a test that reads the log, once `Reset` is built. Sink, levels and ring outlive a test case, so results depend on order.

The `Channel` enum has only `Engine`, `Base` and `Game`. Ask before adding one.

## Exceptions

| Rule | Who or where | The code must carry |
|---|---|---|
| PERF-01 | loading and start-up | nothing: not a warm frame |
| PERF-02 | one virtual call per view, as `RenderPath`. Today one draw call per object is virtual, which is a fault ([task list](../../../docs/TODO.md)) | nothing |
| THR-02 | `source/engine/core/jobs/`; `std::this_thread` | nothing |
| THR-10 | a measured hot path | nothing |
| LOG-01 | tests, benchmarks, `base/src/assert.cpp`, `base/src/log/` (the sinks); `source/tooling/` | nothing |
