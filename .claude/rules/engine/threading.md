---
description: Jobs, shared data and locks; use for any concurrent code.
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# Threading

> **Context**: Jobs, shared data and locks. Part of the [engine rules](engine.md).

**Governs:** C++ in the engine, its programs and games.

**Does not govern:** what a job may capture ([memory and errors](memory-and-errors.md), MEM-05).

## Short answer

1. Scene, renderer, GPU device and platform: main thread only.
2. Threads come from `jobs` only.
3. A job touches only what it was given.
4. Zero workers gives the same result.
5. Never hold a lock while calling unknown code.

## Rules

### THR-01 · MUST touch the scene, renderer, GPU device and platform only on the main thread

**Why:** none of them is safe to share, and the web APIs exist only there.

```cpp
// Bad
auto work = [&world](u32, u32) {
    world.Create();
};

// Good
auto work = [&out](u32 first, u32 last) {
    Fill(out.subspan(first, last - first));
};
```

**Checked by:** thread sanitiser (once workers exist); review. **Source:** [HLD threading](../../../docs/design/architecture/hld.md#threading)

### THR-02 · MUST NOT create a thread outside `jobs`

No `std::thread`, `std::async` or `detach`; use `jobs::Scheduler`.

**Why:** the web has a fixed pool, and running out is an error.

```cpp
std::thread(Bake).detach();                                  // Bad
scheduler.ParallelFor(group, count, 64, work);               // Good
```

**Checked by:** `engine.py check` threads rule (not built). **Source:** [jobs](../../../docs/design/lld/jobs.md)

### THR-03 · MUST wait for a group before its owner is destroyed

An owner of background work cancels and waits in its destructor. `Cancel` is not declared yet.

**Why:** a group destroyed with work pending stops the program.

```cpp
// Bad
void Run(jobs::Scheduler& scheduler) {
    jobs::Group group;
    scheduler.ParallelFor(group, 8, 1, Pending);
}
```

```cpp
jobs::Group group;                                 // Good
scheduler.ParallelFor(group, count, 64, work);     // work outlives the wait
scheduler.Wait(group);
```

**Checked by:** `ENGINE_VERIFY` in the group's destructor. **Source:** [jobs](../../../docs/design/lld/jobs.md#module-contract)

### THR-04 · MUST NOT allocate from the frame arena inside a job

Hand the job memory it owns or a span allocated before it started.

**Why:** the arena is single-threaded and resets at the end of the frame.

```cpp
// Bad
auto work = [&frameArena](u32 first, u32 last) {
    frameArena.Array<u32>(last - first);
};
std::span<u32> out = frameArena.Array<u32>(count);                              // Good: before the job
auto work = [&out](u32 first, u32 last) {
    Fill(out.subspan(first, last - first));
};
```

**Checked by:** thread sanitiser; review. **Source:** [jobs](../../../docs/design/lld/jobs.md#running-jobs)

### THR-05 · MUST give the same result with zero workers

**Why:** step 1 and every CI run execute inline; a result that depends on order breaks replays.

```cpp
total += cost[i];                       // Bad: shared, order decides a float sum
partial[chunk] += cost[i];              // Good: add the chunks in index order afterwards
```

**Checked by:** test with zero workers. **Source:** [jobs](../../../docs/design/lld/jobs.md)

### THR-06 · SHOULD choose no sharing, then immutable data, then a mutex, then an atomic

**Why:** each step down is harder to prove right.

```cpp
std::atomic<u32> hits{0};                    // Bad when each chunk can count alone
u32 hits = 0;  /* per chunk, summed after Wait */   // Good
```

**Checked by:** review. **Source:** [^1]

### THR-07 · MUST lock with a scoped guard and annotate what the mutex protects

**Why:** a manual unlock is skipped by an early return.

```cpp
// Bad
mutex.lock();
queue.push_back(item);
mutex.unlock();
const std::scoped_lock guard{mutex};                    // Good
queue.push_back(item);
```

**Checked by:** `-Wthread-safety`. **Source:** [safety](../../../docs/design/build/safety-and-testing.md#compile-time), [^2]

### THR-08 · MUST NOT hold a lock while calling unknown code, waiting on a job or logging

Copy what you need, unlock, then call.

**Why:** the callee may take the same lock, and the program stops moving.

```cpp
// Bad
{
    const std::scoped_lock guard{mutex};
    callback(item);
}

// Good
{
    const std::scoped_lock guard{mutex};
    item = pending;
}
callback(item);
```

**Checked by:** review. **Source:** [^3]

### THR-09 · MUST NOT use `volatile` to share data

Use `std::atomic` or a mutex.

**Why:** it does not order memory or stop a race.

```cpp
volatile bool IsDone = false;          // Bad
std::atomic<bool> IsDone = false;      // Good
```

**Checked by:** thread sanitiser. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#never-use)

### THR-10 · MUST NOT weaken an atomic ordering without a measurement and a comment

**Why:** the fault shows rarely and only on some processors.

```cpp
count.fetch_add(1, std::memory_order_relaxed);   // Bad without a reason
count.fetch_add(1);                              // Good
```

**Checked by:** review.

### THR-11 · SHOULD keep waits short and try threads in a real browser

**Why:** the web main thread cannot sleep, so every wait spins, and Node allows what a browser does not.

**Checked by:** browser test before a release. **Source:** [build and ship](../../../docs/design/build/build-and-ship.md#testing)

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| THR-02 | `engine/foundation/jobs/`; `std::this_thread` | nothing |
| THR-10 | a measured hot path | `// relaxed: <measurement and why safe>` |

## Checklist

- [ ] Every group is waited for on every path.
- [ ] A zero-worker test covers the new work.

```bash
python3 tools/engine.py test --kind sanitize-thread
```

Not built, and useful only once real workers exist.

## References

- [jobs design](../../../docs/design/lld/jobs.md)
- [HLD: threading](../../../docs/design/architecture/hld.md#threading)
- Siblings: [memory and errors](memory-and-errors.md), [performance](performance.md)

## Footnotes

[^1]: [C++ Core Guidelines CP.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rconc-data)
[^2]: [C++ Core Guidelines CP.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rconc-raii)
[^3]: [SEI CERT CON53-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/concurrency-con/con53-cpp)
