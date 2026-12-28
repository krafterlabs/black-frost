---
title: "core: types, errors, ids, memory, containers, diagnostics"
description: "Low-level design of core: types, errors, ids, memory, containers, diagnostics."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# core: types, errors, ids, memory, containers, diagnostics

> **Context**: Low-level design of core. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

Every module depends on `core`: fixed-capacity containers, `Result` errors, generation-checked ids, the one singleton (the log), metrics and scopes. Designed, not built.

## Module contract

| Item | Design |
|---|---|
| Responsibility | types, errors, ids, memory, containers, events, time, random numbers, log, metrics, scopes, console variables |
| May use | the standard library and GLM |
| Main types and ownership | `Arena`, `Pool`, `TrackedResource`, `SlotMap` are values held by their user; `Log::Instance()` owns itself |
| Lifecycle | the log works before anything else is built; everything else lives and dies with its owner |
| Errors | `Result<T>` with `ErrorCode`; `ENGINE_VERIFY` for our own bugs; [what happens at a limit](../subsystems/memory-and-limits.md#at-a-limit) |
| Threading | log: each worker writes its own buffer, the main thread merges. Thread safety of the containers is not stated |
| Tests | per-item unit tests in the table below; canaries for assert, bounds and AddressSanitizer |
| Built at | [steps 0 and 1](../plan/build-plan.md#step-0-skeleton-and-checks) |

## Public headers

Under `engine/foundation/core/include/engine/core/`: `base/`, `error/`, `memory/`, `containers/`, `diagnostics/`, `events/`, `time/`, `random/` and `Limits.h`. The signatures are in the table and code below.

## Public surface and acceptance

`core/include/engine/core/Limits.h` holds `MAX_EVENTS`, `MAX_METRICS` and `MAX_CONSOLE_VARIABLES`, each with a test at the maximum. A full `EventQueue` refuses (`Push` returns false; the owner counts `limit.hit`, because a container has no `Metrics`); registering one metric or variable too many is `ENGINE_VERIFY`.

| Item | Public surface | Accepted when |
|---|---|---|
| `base/Assert` | `ENGINE_ASSERT(cond)`, `ENGINE_ASSERT(cond, "why")`, `ENGINE_VERIFY` in the same two forms | the verify canary dies in every kind |
| `base/BuildConfig` | `inline constexpr bool HAS_ASSERTS, IS_PROFILING, HAS_DEV_TOOLS` | each matches its preset |
| `base/Id` | `template <class Tag> struct Id { u32 Bits; u32 Index() const; u32 Generation() const; bool IsValid() const; }`; 20 and 12 bits; `Bits == 0` is no id | pack and unpack at the limits |
| `base/Ticket` | `struct Ticket { u64 Value; }` | zero means none |
| `error/Error` | `enum class ErrorCode : u16 { InvalidData, NotFound, IoFailed, Unsupported, OutOfBudget, Busy }`; `struct Error { ErrorCode Code; std::string Message; }` | |
| `error/Result` | see below | value, error; the macro that returns early is in `error/Macros.h` |
| `memory/Arena` | `Arena(std::span<std::byte>)`; `void* Allocate(usize bytes, usize align)` (null when full); `template <class T> std::span<T> Array(usize count)` (stops when full; `T` trivially destructible); `Reset()`, `Used()`, `Peak()` | alignment holds; `Reset` reuses the same bytes |
| `memory/Pool` | `Pool<T, N>`: `T* Acquire()` (null when full), `Release(T*)`, `InUse()` | full pool returns null |
| `memory/TrackedResource` | `TrackedResource(std::string_view name, usize budget)`, a `std::pmr::memory_resource`; `Used()`, `Peak()`; over budget stops | count returns to zero |
| `containers/FixedVector` | `FixedVector<T, N>`: `bool TryPush(T)`, `[]`, `Size()`, `Clear()`, `Items()` | push past `N` returns false |
| `containers/RingBuffer` | `RingBuffer<T, N>`: `Push(T)` drops the oldest, `[0]` is the oldest, `Size()` | wraps in order |
| `containers/SlotMap` | as in [handles and memory](#handles-and-memory) | stale id refused; a worn-out slot is retired; full returns an invalid id |
| `events/EventQueue` | `EventQueue<T>`: `bool Push(T)`, `std::span<const T> Events() const`, `Clear()` | order kept |
| `time/Ticks` | `struct Ticks { i64 Nanoseconds; }` with `+`, `-`, `<=>` | |
| `time/ClockInterface` | `class TimeSource { virtual Ticks Now() const = 0; }` | a fake drives the timer test |
| `random/Random` | `Rng(u64 seed)` (PCG32); `u32 Next()`, `u32 Below(u32 bound)`, `f32 Unit()`, `std::array<u64, 2> State() const`, `Restore(state)` | fixed seed gives fixed numbers; restore repeats them |
| `diagnostics/Log` | see below | ring keeps the last lines; a disabled message formats nothing |
| `diagnostics/Metrics` | `class Metrics`, `struct MetricId { u32 Index; }`; `MetricId Counter(name)`, `Gauge(name)`, `Timer(name)`; `Add(id, u64)`, `Set(id, f64)`, `AddTime(id, Ticks)`, `EndFrame()`, `f64 Last(id)` | counter and timer restart each frame, gauge holds |
| `diagnostics/ConsoleVariables` | `class ConsoleVariables`: `Add(name, Value)`, `Result<void> Set(name, text)`, `const Value* Find(name)`; `Value` is `std::variant<bool, i64, f64>` | bad text returns an error and changes nothing |
| `diagnostics/Profile` | `ENGINE_PROFILE_SCOPE(name)` writes name, start, end into a ring held by the log singleton (no profiler class, no second global); export comes at step 10 | two nested scopes recorded |

```cpp
template <class T>
class [[nodiscard]] Result {
public:
    Result(T value);       // not explicit, on purpose: `return value;` must work
    Result(Error error);
    [[nodiscard]] bool IsOk() const;
    [[nodiscard]] T& Value();              // ENGINE_VERIFY(IsOk())
    [[nodiscard]] const Error& Failure() const;
    [[nodiscard]] T TakeValue();
    [[nodiscard]] Error TakeFailure();
private:
    std::variant<T, Error> Stored;        // read with std::get_if: std::get throws
};
// Result<void> holds std::optional<Error>: Result() is success, Result(Error) is failure; IsOk(), Failure(), TakeFailure().

#define ENGINE_CONCAT_IMPL(a, b) a##b
#define ENGINE_CONCAT(a, b) ENGINE_CONCAT_IMPL(a, b)
#define ENGINE_TRY_ASSIGN_IMPL(tmp, var, expr) \
    auto tmp = (expr);                         \
    if (!tmp.IsOk()) {                           \
        return tmp.TakeFailure();                \
    }                                          \
    var = tmp.TakeValue()
#define ENGINE_TRY_ASSIGN(var, expr) \
    ENGINE_TRY_ASSIGN_IMPL(ENGINE_CONCAT(engineTry, __LINE__), var, expr)
```

It is two statements, so never the body of an unbraced `if`. For `Result<void>` write `if (auto r = Save(); !r.IsOk()) { return r.TakeFailure(); }`.

```cpp
enum class Channel : u8 { Core, Jobs, Platform, Gpu, Renderer, Assets, Scene, Physics, Audio, App, Game };
enum class LogLevel : u8 { Trace, Debug, Info, Warn, Error, Fatal };
using LogSink = void (*)(void* user, std::string_view line);

// The one singleton. Contract only: bodies in Log.cpp, the template in Log.h.
class Log {
public:
    static Log& Instance();                // built on first use
    Log(const Log&) = delete;
    Log& operator=(const Log&) = delete;

    template <class... Args>
    void Write(Channel, LogLevel, std::format_string<Args...>, Args&&...);
    void SetLevel(Channel, LogLevel);
    void SetSink(LogSink, void* user);     // default: stderr
    usize CopyRing(std::span<char> out) const;  // 4,096 lines of at most 256 bytes
    void Reset();                          // tests: default sink and levels, empty ring

private:
    Log() = default;
    // data members last
};
// ENGINE_LOG_WARN(Assets, "missing id={}", id) calls Log::Instance().Write(Channel::Assets, LogLevel::Warn, ...)
```

The log is the [one singleton](../rules/cpp-rules.md#decision-the-log-is-the-one-singleton), because it must work before anything is built. With no workers it needs no per-thread buffers; add them with workers.

## Handles and memory

A handle is 20 bits of index and 12 bits of generation. Destroying a slot raises its generation, so an old handle is refused.

```cpp
template <class T, class Tag>
class SlotMap {
public:
    SlotMap(std::pmr::memory_resource& memory, u32 capacity);   // reserved once; never grows
    [[nodiscard]] Id<Tag> Insert(T value);   // invalid id when full
    [[nodiscard]] T* Find(Id<Tag>);          // nullptr when stale
    [[nodiscard]] const T* Find(Id<Tag>) const;
    void Erase(Id<Tag>);
private:
    static constexpr u32 NO_SLOT = ~0U;
    struct Slot { T Value{}; u32 Generation = 1; u32 NextFree = NO_SLOT; };
    std::pmr::vector<Slot> Slots;            // limit: the constructor's capacity
    u32 FreeHead = NO_SLOT;
};
```

A slot whose generation reaches its maximum is retired, not reused. `T` must be default-constructible: a free slot holds an empty one. A pointer from `Find` is treated as valid only until the next insert or erase ([why](../subsystems/memory-and-limits.md#keeping-pointers-valid)). Container choice and maximums are in [limits](../subsystems/memory-and-limits.md#which-container).

| Allocator | Lives | For |
|---|---|---|
| Frame arena | one frame | `RenderFrame`, temporary lists |
| Scratch arena per worker | one job | work buffers |
| Level arena | one level | data freed together |
| Pool | until returned | many objects of one size |
| General heap | any | the rest, through named resources |

## Logging

```cpp
ENGINE_LOG_WARN(Assets, "missing texture id={} scene={}", id, sceneName);
```

```text
12.345 f0742 WARN assets: missing texture id=a91b scene=cave
```

| Level | Meaning | In shipping |
|---|---|---|
| trace, debug | working detail | compiled out |
| info | a state change: level loaded | kept in memory |
| warn | something odd that the game survived | kept |
| error | something failed | kept |
| fatal | the game stops | kept, shown to the player |

- Each message has a module channel, and `log.assets debug` raises one channel while running.
- A disabled message costs one comparison; its arguments are not formatted.
- A message repeated every frame is printed once a second with a count.
- Workers write to their own buffer; the main thread merges them.
- Sinks: console, browser console, a file on desktop, and a ring of the last 4,096 lines.
- Never log names, typed text, tokens or file paths from a player's machine.

On a crash, desktop writes the ring from a signal handler that only copies preformatted bytes. On the web, `window.onerror` and abort show the ring on screen with a copy button ([crash reporting](../subsystems/subsystems.md#crash-reporting)). Nothing is sent.

## Metrics

A metric is a named number with one value per frame: a counter, a gauge or a timer.

```cpp
DrawCalls = metrics.Counter("render.draw-calls");   // once, at start-up
metrics.Add(DrawCalls, batchCount);                 // in the frame
```

| Group | Metrics |
|---|---|
| Frame | total ms, main-thread ms, GPU ms, dropped steps |
| Render | draw calls, triangles, visible items, texture and buffer bytes, pipelines built |
| Memory | bytes per module, frame-arena peak, heap allocations this frame |
| Assets | queued, loading, loaded bytes, failures |
| Jobs | queue length, busy share per worker |

The last 600 frames are kept. The overlay draws them against the [budgets](../build/performance.md#budgets). `metrics.dump` writes CSV, and remote tools read the same names.

## Profiling

```cpp
void Renderer::Cull() {
    ENGINE_PROFILE_SCOPE("render.cull");
}
```

A scope records start, end and thread into a ring. `profile.capture 120` writes 120 frames as a trace file that [Perfetto](https://perfetto.dev/) opens, on every platform.

| Need | Tool |
|---|---|
| Which part of the frame is slow | the overlay |
| Timeline across threads | trace file; [Tracy](https://github.com/wolfpld/tracy) optionally on desktop |
| GPU time per pass | timestamp queries, where the device offers them |
| Inside one GPU pass | Xcode capture on Mac, PIX or RenderDoc elsewhere |
| Web hot spots | browser performance panel, built with `--profiling` |

Browsers round GPU timestamps, so very short passes read as zero. Measure them natively.

## Decision: our own log and scopes, no logging library

- **What:** a few hundred lines in `core/diagnostics`.
- **Why:** it must run on the web without files or threads, and work before anything else starts. Rejected: spdlog, which adds size and its own threading; and Tracy alone, which does not cover the web.
- **How:** `std::format_to_n` into fixed ring buffers, so a message does not allocate. Measure its size cost on the web.
- **Impact:** you maintain it.

## Decision: numbers are always on

- **What:** metrics stay in shipping; scopes and debug text do not.
- **Why:** a player's report of slowness needs numbers. Rejected: all diagnostics stripped.
- **How:** counters are plain integers, read once a frame.
- **Impact:** a few kilobytes of memory.

## Not designed

- Which types are safe to share between threads.
- Log channels for `math`, `reflect`, `formats`, `animation`, `project`, `bindings`, `control`, `services` and `debug`: the `Channel` enum has none.

## Key takeaways

- Recording a message, number or scope never allocates; a stale id is refused.
