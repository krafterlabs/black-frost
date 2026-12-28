---
title: "jobs: work on other threads, or inline"
description: "Low-level design of jobs: work on other threads, or inline."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# jobs: work on other threads, or inline

> **Context**: Low-level design of jobs. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

One scheduler runs ranges of work and waits for a group. With zero workers it runs inline with the same results. Designed, not built.

## Module contract

| Item | Design |
|---|---|
| Responsibility | run work on several cores without each module making threads |
| May use | `core`, `math` |
| Main types and ownership | `Scheduler` is an `Engine` member; a `Group` belongs to whoever starts the work |
| Lifecycle | whoever owns a group cancels and waits in its destructor; a `Group` destroyed with work pending stops the program |
| Errors | none returned; a pending group at destruction is `ENGINE_VERIFY` |
| Threading | a job touches only what it was given and never the frame arena; frame and background work have separate queues |
| Tests | every index visited once for counts 0, 1 and one over a chunk; a temporary lambda does not compile; thread sanitiser once workers exist |
| Built at | [step 1](../plan/build-plan.md#step-1-core-math-jobs-and-checks), inline only |

## Public headers

Under `engine/foundation/jobs/include/engine/jobs/`. The sources are `Scheduler`, `Workers`, `JobGroup` and `inline/`.

## Public surface and acceptance

```cpp
using RangeFn = void (*)(void* context, u32 first, u32 last);
class Group { /* not copyable; destructor: ENGINE_VERIFY nothing is pending */ };
class Scheduler {
public:
    explicit Scheduler(u32 workerCount);   // step 1 accepts only 0 and runs inline
    void ParallelFor(Group&, u32 count, u32 chunkSize, RangeFn, void* context);
    template <class F>
    void ParallelFor(Group&, u32 count, u32 chunkSize, F& work);  // work outlives Wait()
    void Wait(Group&);
};
```

Accepted when: every index is visited once, for counts 0, 1 and one more than a chunk. A temporary lambda does not compile, so a later worker cannot read a dead one.

## Running jobs

```cpp
jobs::Group group;
auto build = [&](u32 first, u32 last) { BuildTerrain(chunks.subspan(first, last - first)); };
scheduler.ParallelFor(group, static_cast<u32>(chunks.size()), 4, build);   // build outlives wait
scheduler.Wait(group);   // runs the group's own jobs while waiting
```

- A job reads and writes only what it was given, and does not allocate from the frame arena.
- Frame jobs and background jobs have separate queues.
- With zero workers, `ParallelFor` runs inline with the same results.
- Start with one locked queue per kind. Add work stealing when a profile shows contention; the interface stays.

## Ordering

The scheduler has no job dependencies and no barriers. To run one batch after another, `Wait` on the first group, then start the second. [Jolt asks for](../research/research.md#libraries) dependency counts and barriers: its adapter supplies them when 3D physics arrives ([physics](physics.md#physics)), and `Scheduler` does not change for it unless that adapter proves it must.

## Not designed

- Cancelling a group: the rule says owners cancel, and no `Cancel` is declared.
- The background queue's API, and the step that adds real workers.

## Key takeaways

- Never a raw `std::thread` outside this module.
