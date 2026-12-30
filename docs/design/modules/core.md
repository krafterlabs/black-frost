---
title: "core: base, math, jobs and reflect"
description: "The modules everything else uses: types, errors, ids, memory, log, maths, jobs and type descriptions."
updatedAt: 2026-12-30
---

# core: base, math, jobs and reflect

> **Context**: The modules everything else uses: types, errors, ids, memory, log, maths, jobs and type descriptions. Up: [start here](../start-here.md).

Designed, not built, unless a line says otherwise. Each module opens with its contract and ends with what is not designed. What each module may use is in [layout](../build/layout.md#who-may-depend-on-whom); shared limits are in [memory and limits](memory-and-limits.md).

## base: types, errors, ids, memory and diagnostics

Every module depends on `base`. It holds containers with a fixed size, `Result` errors, ids that detect a deleted object, the log (the one singleton), metrics and timing scopes. Writing a log message, a number or a scope never allocates memory. An id of something already deleted is refused.

| Item | Design |
|---|---|
| Responsibility | types, errors, ids, memory, containers, events, time, random numbers, log, metrics, scopes, console variables |
| Libraries | the standard library, GLM |
| Main types and ownership | `Arena`, `Pool`, `TrackedResource`, `SlotMap` are values held by their user; `Log::Instance()` owns itself |
| Lifecycle | the log works before anything else is built; everything else lives and dies with its owner |
| Errors | `Result<T>` with `ErrorCode`; `BFROST_VERIFY` for our own bugs; [what happens at a limit](memory-and-limits.md#at-a-limit) |
| Threading | log: each worker writes its own buffer, the main thread merges. Thread safety of the containers is not stated |
| Tests | per-item unit tests in the table below; canaries for assert and bounds |
| Built at | [steps 0 and 1](../plan/build-plan.md#step-0-skeleton-and-checks) |

**Built today:** the number types, the assert, the log and the settings. The log may be called from any thread; `Config` is not safe to share between threads.

### Public headers

Under `source/engine/core/base/include/base/`: `types.h`, `assert.h`, `error/`, `memory/`, `containers/`, `diagnostics/`, `events/`, `time/`, `random/` and `limits.h`. The signatures are in the table and code below.

### Public surface and acceptance

`base/include/base/limits.h` holds `MAX_EVENTS`, `MAX_METRICS` and `MAX_CONSOLE_VARIABLES`, each with a test at the maximum. A full `EventQueue` refuses (`Push` returns false; the owner counts `limit.hit`, because a container has no `Metrics`); registering one metric or variable too many is `BFROST_VERIFY`.

| Item | Public surface | Accepted when |
|---|---|---|
| `base/Assert` | `BFROST_ASSERT(cond)`, `BFROST_ASSERT(cond, "why")`, `BFROST_VERIFY` in the same two forms | the verify canary dies in every kind |
| `base/BuildConfig` | `inline constexpr bool HAS_ASSERTS, HAS_DEV_TOOLS` | each matches its preset |
| `base/Id` | `template <class Tag> struct Id { u32 Bits; u32 Index() const; u32 Generation() const; bool IsValid() const; }`; 20 and 12 bits; `Bits == 0` is no id | pack and unpack at the limits |
| `base/Ticket` | `struct Ticket { u64 Value; }` | zero means none |
| `error/Error` | `enum class ErrorCode : u16 { InvalidData, NotFound, IoFailed, Unsupported, OutOfBudget, Busy }`; `struct Error { ErrorCode Code; std::string Message; }` | |
| `error/Result` | see below | value, error; the macro that returns early is in `error/macros.h` |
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
| `diagnostics/Profile` | `BFROST_PROFILE_SCOPE(name)` writes name, start, end into a ring held by the log singleton (no profiler class, no second global); export comes at step 10 | two nested scopes recorded |

```cpp
template <class T>
class Result {
public:
    Result(T value);   
    Result(Error error);
    bool IsOk() const;
    T& Value();                            // BFROST_VERIFY(IsOk())
    const Error& Failure() const;
    T TakeValue();
    Error TakeFailure();
private:
    std::variant<T, Error> Stored;        // read with std::get_if: std::get throws
};
// Result<void> holds std::optional<Error>: Result() is success, Result(Error) is failure; IsOk(), Failure(), TakeFailure().

#define BFROST_CONCAT_IMPL(a, b) a##b
#define BFROST_CONCAT(a, b) BFROST_CONCAT_IMPL(a, b)
#define BFROST_TRY_ASSIGN_IMPL(tmp, var, expr) \
    auto tmp = (expr);                         \
    if (!tmp.IsOk()) {                           \
        return tmp.TakeFailure();                \
    }                                          \
    var = tmp.TakeValue()
#define BFROST_TRY_ASSIGN(var, expr) \
    BFROST_TRY_ASSIGN_IMPL(BFROST_CONCAT(engineTry, __LINE__), var, expr)
```

It is two statements, so never the body of an unbraced `if`. For `Result<void>` write `if (auto r = Save(); !r.IsOk()) { return r.TakeFailure(); }`.

```cpp
enum class Channel : u8 { Base, Jobs, Platform, Gpu, Renderer, Assets, Scene, Physics, Audio, App, Game };
enum class LogLevel : u8 { Trace, Info, Warn, Error, Critical };
using LogSink = void (*)(void* user, std::string_view line);

// The one singleton. Contract only: bodies in log.cpp, the template in log.h.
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
// BFROST_LOG_WARN(Assets, "missing id={}", id) calls Log::Instance().Write(Channel::Assets, LogLevel::Warn, ...)
```

The log is the [one singleton](../../coding-conventions.md#decision-the-log-is-the-one-singleton), because it must work before anything is built. With no workers it needs no per-thread buffers; add them with workers.

### Handles and memory

A handle is 20 bits of index and 12 bits of generation. Destroying a slot raises its generation, so an old handle is refused.

```cpp
template <class T, class Tag>
class SlotMap {
public:
    SlotMap(std::pmr::memory_resource& memory, u32 capacity);   // reserved once; never grows
    Id<Tag> Insert(T value);                 // invalid id when full
    T* Find(Id<Tag>);                        // nullptr when stale
    const T* Find(Id<Tag>) const;
    void Erase(Id<Tag>);
private:
    static constexpr u32 NO_SLOT = ~0U;
    struct Slot { T Value{}; u32 Generation = 1; u32 NextFree = NO_SLOT; };
    std::pmr::vector<Slot> Slots;            // limit: the constructor's capacity
    u32 FreeHead = NO_SLOT;
};
```

A slot whose generation reaches its maximum is retired, not reused. `T` must be default-constructible: a free slot holds an empty one. A pointer from `Find` is treated as valid only until the next insert or erase ([why](memory-and-limits.md#keeping-pointers-valid)). Container choice and maximums are in [limits](memory-and-limits.md#which-container).

| Allocator | Lives | For |
|---|---|---|
| Frame arena | one frame | `RenderFrame`, temporary lists |
| Scratch arena per worker | one job | work buffers |
| Level arena | one level | data freed together |
| Pool | until returned | many objects of one size |
| General heap | any | the rest, through named resources |

### Logging

```cpp
BFROST_LOG_WARN(Assets, "missing texture id={} scene={}", id, sceneName);
```

```text
[bfrost::assets] 14:03:07.123: WARN: missing texture id=a91b scene=cave
```

| Level | Meaning | In release |
|---|---|---|
| trace | working detail | compiled out |
| info | a state change: level loaded | kept in memory |
| warn | something odd that the game survived | kept |
| error | something failed | kept |
| critical | the game cannot go on; the call only logs | kept, shown to the player |

- Settings: `LoadEngineSettings` reads `engine.ini`, then `user.ini`, and returns false with a warning when `engine.ini` is missing or has a bad line. It logs each `user.ini` key that `engine.ini` does not have. `ApplyLogSettings` sets channel levels from `[logLevels]` and opens the log file. It refuses a file path that is absolute or has a `..` part. `FileRotation` holds the size of one log file in megabytes (5) and the number of old files kept (3).
- Built today: the five levels, the `engine`, `base` and `game` channels, a console sink with colour at a terminal (`NO_COLOR` turns it off), a rotating file after `OpenFile`, and a 1,024-byte line. The rest of this list is designed.
- Each message has a module channel, and `log.assets trace` raises one channel while running.
- A channel nobody has set shows `trace` in a debug build and `info` in release and dist (`DEFAULT_LOG_LEVEL`).
- `error` and `critical` are always written; a channel's level only hides what is below them.
- A disabled message costs one comparison; its arguments are not formatted.
- A message repeated every frame is printed once a second with a count.
- Workers write to their own buffer; the main thread merges them.
- Sinks: console, browser console, a file on desktop, and a ring of the last 4,096 lines.
- Never log names, typed text, tokens or file paths from a player's machine.

On a crash, desktop writes the ring from a signal handler that only copies preformatted bytes. On the web, `window.onerror` and abort show the ring on screen with a copy button ([crash reporting](#crash-reporting)). Nothing is sent.

### Metrics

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

### Profiling

```cpp
void Renderer::Cull() {
    BFROST_PROFILE_SCOPE("render.cull");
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

### Not designed

- Which types are safe to share between threads.
- Log channels for `math`, `reflect`, `formats`, `animation`, `project`, `bindings`, `control`, `services` and `debug`: the `Channel` enum has none.

### Crash reporting

| Platform | Game one |
|---|---|
| Desktop | signal handler writes the log ring and build id to a file; next start offers to show it |
| Web | `window.onerror` and abort show the ring on screen with a copy button |

Symbols are kept per release, so a report can be read. Nothing is sent. Deferred: uploading reports, which needs consent and a server (first public release).

## math: vectors, shapes and projection

`math` gives short names and plain structs on top of the GLM library, with one convention for axes and depth. GLM is the only third-party library whose types appear in public headers.

| Item | Design |
|---|---|
| Responsibility | vectors, matrices, transforms, rectangles, boxes and projection |
| Libraries | GLM (public) |
| Main types and ownership | plain values; nothing owns anything |
| Lifecycle | none |
| Errors | none designed; the functions are pure |
| Threading | pure values, safe on any thread |
| Tests | known inputs give known matrices; edge overlaps decided by a test |
| Built at | [step 1](../plan/build-plan.md#step-1-base-math-jobs-and-checks) |

### Public headers

Under `source/engine/core/math/include/math/`: `types/`, `geometry/`, `projection/`, later `simd/`. Names and members are below.

### Public surface and acceptance

A module with `PUBLIC_DEPENDS glm::glm`. Headers declare; bodies that are not `constexpr` or templates go in `src/`. It is an [interface library](../build/build-system.md#cmake-files) only while it has no `.cpp`. GLM is [1.0.1](https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz), MIT, added to `libraries.json`; `fetch` records its hash as for doctest.

- `types/`: `Vec2`, `Vec3`, `Vec4`, `IVec2`, `Mat3`, `Mat4`, `Quat` as aliases; `Extent2 { u32 Width, Height; }`; `Color { u8 R, G, B, A; }`; `Transform { Vec3 Position{0.0F}; Quat Rotation{1, 0, 0, 0}; Vec3 Scale{1.0F}; }` (rotation is w, x, y, z: identity) with `Mat4 ToMatrix(const Transform&)`.
- `geometry/`: `Rect`, `Aabb2`, `Aabb3` with `Contains` and `Overlaps`.
- `projection/`: `Mat4 Orthographic(Extent2, f32 nearZ, f32 farZ)`.
- **SIMD:** on, through GLM (`GLM_FORCE_INTRINSICS`). `Vec4` and `Mat4` are 16-byte aligned and use it; `Vec3` stays 12 bytes. Web builds add `-msimd128 -msse2`. On 2026-12-28, on an Apple-silicon Mac, matrix times vector ran 2.3 times faster and matrix times matrix 1.7 times. Results may differ in the last bits between processors, which replays must allow for.

**Built today:** `types/types.h` and `types/transform.h`. The shapes and the projection are built when something draws or collides.

Axes and depth follow [units](../../architecture.md): right-handed, +Y up, depth 0 to 1. Accepted when: known inputs give known matrices and overlaps at edges are decided by a test.

### Not designed

- Batch functions over many vectors (`simd/`): they wait for a profile.
- Exact header file names inside each folder, and the signatures of `Contains` and `Overlaps`.

## jobs: work on other threads, or inline

One scheduler splits work into ranges, runs them on worker threads and waits for the group. With zero workers the same work runs inline, at once and on the same thread, with the same results. No other module uses a raw `std::thread`.

| Item | Design |
|---|---|
| Responsibility | run work on several cores without each module making threads |
| Main types and ownership | `Scheduler` is an `Engine` member; a `JobGroup` belongs to whoever starts the work |
| Lifecycle | whoever owns a group cancels and waits in its destructor; a `JobGroup` destroyed with work pending stops the program |
| Errors | none returned; a pending group at destruction is `BFROST_VERIFY` |
| Threading | a job touches only what it was given and never the frame arena; frame and background work have separate queues |
| Tests | every index visited once for counts 0, 1 and one over a chunk; a temporary lambda does not compile |
| Built at | [step 1](../plan/build-plan.md#step-1-base-math-jobs-and-checks), inline only |

### Public headers

Under `source/engine/core/jobs/include/jobs/`. The sources are `Scheduler`, `Workers`, `JobGroup` and `inline/`.

### Public surface and acceptance

```cpp
using RangeFn = void (*)(void* context, u32 first, u32 last);
class JobGroup { public: /* not copyable; destructor: BFROST_VERIFY nothing is pending */ };
class Scheduler {
public:
    explicit Scheduler(u32 workerCount);   // step 1 accepts only 0 and runs inline
    void ParallelFor(JobGroup&, u32 count, u32 chunkSize, RangeFn, void* context);
    template <class F>
    void ParallelFor(JobGroup&, u32 count, u32 chunkSize, F& work);  // work outlives Wait()
    void Wait(JobGroup&);
};
```

Accepted when: every index is visited once, for counts 0, 1 and one more than a chunk. A temporary lambda does not compile, so a later worker cannot read a dead one.

### Running jobs

```cpp
jobs::JobGroup group;
auto build = [&](u32 first, u32 last) { BuildTerrain(chunks.subspan(first, last - first)); };
scheduler.ParallelFor(group, static_cast<u32>(chunks.size()), 4, build);   // build outlives wait
scheduler.Wait(group);   // runs the group's own jobs while waiting
```

- A job reads and writes only what it was given, and does not allocate from the frame arena.
- Frame jobs and background jobs have separate queues.
- With zero workers, `ParallelFor` runs inline with the same results.
- Start with one locked queue per kind. Add work stealing when a profile shows contention; the interface stays.

### Ordering

The scheduler has no job dependencies and no barriers. To run one batch after another, `Wait` on the first group, then start the second. [Jolt asks for](../research/research.md#libraries) dependency counts and barriers: its adapter supplies them when 3D physics arrives ([physics](world.md#physics)), and `Scheduler` does not change for it unless that adapter proves it must.

### Not designed

- Cancelling a group: the rule says owners cancel, and no `Cancel` is declared.
- The background queue's API, and the step that adds real workers.

## reflect: type descriptions and serialisers

Each component is described once, by hand; there is no code generator. Loading, saving, the inspector and agents all use that description. The module sits below the editor, so agents can use it without one. Only its job and names are designed.

| Item | Design |
|---|---|
| Responsibility | describe component types for files and tools; JSON and binary serialisers |
| Libraries | yyjson (private) |
| Main types and ownership | `Engine` owns one `TypeRegistry`, filled once from engine modules and the game |
| Lifecycle | filled at start-up, read-only afterwards; no static initialisers register anything |
| Errors | loaders return `Result`; recursion on file data stops at depth 32 |
| Threading | not stated; used on the main thread in every described flow |
| Tests | a test asserts the expected component names; scene save and load give the same bytes |
| Built at | [step 6](../plan/build-plan.md#steps-2-to-11) |

### Public headers

No signatures are designed. The names used elsewhere are `reflect::TypeRegistry`, `reflect::Writer` and `reflect::Reader`, plus the type-erased [component record](world.md#the-world) that `world` fills in, with `typeRegistry/`, `json/` and `binary/` folders.

### Not designed

- Every signature of `TypeRegistry`, `Writer` and `Reader`.
- How a component name in a scene file reaches `World::Add<T>` without RTTI: designed at step 6.
- The form of the description macro, and the command schema built from it.

## Decision: SIMD in math through GLM

- **What:** `Vec4` and `Mat4` use SIMD (one instruction on four numbers); `Vec3` stays 12 bytes.
- **Why:** you asked for fast math that stays readable. Rejected: hand-written intrinsics.
- **How:** `GLM_FORCE_INTRINSICS`, aligned GLM types, and `-msimd128 -msse2` on the web.
- **Impact:** those two types are 16-byte aligned, and results can differ in the last bits between processors.

## Decision: logging through spdlog

- **What:** `base`'s `Log` and `BFROST_LOG_*` sit in front of [spdlog](https://github.com/gabime/spdlog) `v1.17.0`, linked privately. Scopes stay our own.
- **Why:** you chose an industry standard on 2026-12-28. Rejected: our own logger, which you would have to maintain.
- **How:** a shallow git submodule in `vendor/spdlog`, built without exceptions, with `std::format`. No public header includes it.
- **Impact:** a console sink comes ready; the file is rotated by [our own sink](#decision-the-log-file-is-rotated-by-our-own-sink). Writing a message allocates today, because spdlog builds each line in a `std::string`; the [no-allocation aim](#base-types-errors-ids-memory-and-diagnostics) is not met yet. `std::format` adds about 214 KB to the web download (96 KB gzipped): measured on 2026-12-28 with Emscripten 7.0.5 at `-O3`, a program formatting an integer and a float was 223,858 bytes of wasm, against 9,824 with `snprintf`. It stays, for checked format strings.

## Decision: the log file is rotated by our own sink

- **What:** `base`'s `RotatingFile`, a spdlog sink, replaces spdlog's rotating file sink. A rename that fails is ignored and the file starts again.
- **Why:** built without exceptions, spdlog aborts the program when a rename fails. Rejected: patching the submodule, and no size limit on the log.
- **How:** about 60 lines in `source/engine/core/base/src/log/`; a test blocks the rename.
- **Impact:** an old log can be lost when a rename fails. The game keeps running.

## Decision: engine settings in INI files

- **What:** `config/engine.ini` ships with the engine and `config/user.ini` overrides it. [inih](https://github.com/benhoyt/inih) `r63`, a submodule, reads them; `base`'s `Config` holds and saves them.
- **Why:** you asked on 2026-12-28 for settings outside the code that a user, and later a settings window, can change. Rejected: our own parser.
- **How:** at most 256 entries and 199 characters a line. A missing or bad file leaves the built-in defaults and logs a warning. `game.json` stays the settings file of a game.
- **Impact:** inih only reads, so `Save` is ours and writes no comments. The web build packs `engine.ini` into the page.

## Decision: numbers are always on

- **What:** metrics stay in release builds; scopes and debug text do not.
- **Why:** a player's report of slowness needs numbers. Rejected: all diagnostics stripped.
- **How:** counters are plain integers, read once a frame.
- **Impact:** a few kilobytes of memory.

## Decision: one set of units and axes

- **What:** metres, seconds, kilograms and radians. Right-handed, +Y up, and a camera looks along -Z. Depth runs from 0 to 1.
- **Why:** [glTF](https://github.com/KhronosGroup/glTF/blob/main/specification/2.0/Specification.adoc) is right-handed, +Y up, in metres and radians, so models need no conversion. Rejected: pixels as world units, because physics expects metres.
- **How:** `core/math` owns the projection helpers, as the trial's `perspectiveRH_ZO` does. A 2.5D game sets pixels per metre. Screen and UI coordinates start top left, in pixels.
- **Impact:** a glTF model's front faces +Z, so an importer or scene turns it when it must face away from the camera.

## Decision: one log, and nothing leaves without consent

- **What:** one log with level and module name, plus frame timers and counters; release builds send nothing by default.
- **Why:** failures need evidence, and players' data is not yours to take. Rejected: a built-in tracing service.
- **How:** the log keeps its last lines in memory for a crash report; the packager stores symbols. Sending reports or analytics is a `services` feature, off until you choose it and the player agrees.
- **Impact:** until then you learn of crashes only when told.

## Decision: settings are read with inih's INIReader

- **What:** `Config` keeps one `INIReader` for each file it reads; a later file wins for the keys it has. `LoadText` reads settings from memory. A value that cannot be read gives the fallback without a log line.
- **Why:** you approved it on 2026-12-30: typed reading was our own code. Rejected: keeping our parsing for the warning on a bad value.
- **How:** `vendor/inih/cpp/INIReader.cpp` is built into the inih library; `Config` still refuses a negative or too large whole number and a number that is not finite.
- **Impact:** keys are matched without regard to case; a key written twice in one file joins both values; a number with trailing text reads as its leading number; `yes`, `no`, `on`, `off`, `1` and `0` are booleans too; a broken value is no longer logged. A broken line is still logged.
