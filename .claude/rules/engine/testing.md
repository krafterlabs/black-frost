---
description: What a change is tested with; use when changing engine or game behaviour or writing tests.
paths:
  - "tests/**"
  - "engine/**"
  - "samples/**"
  - "src/**"
---

# Testing

> **Context**: What a change is proved with. Part of the [engine rules](engine.md).

**Governs:** `tests/`, each module's `tests/` and `bench/`, and any change in `engine/`, `samples/` or a game.

**Does not govern:** benchmarks' budgets ([performance](performance.md)).

## Folder layout

```text
engine/<layer>/<module>/tests/    unit tests of one module
tests/
  layers/ canary/ smoke/ image/ replay/ compat/ fuzz/ perf/
```

## Short answer

1. Failing test first.
2. Test through the public header.
3. Cover the limit, one past it, the stale id and the broken input.
4. Never weaken a test to pass.
5. See a new check fail once.

## Rules

### TST-01 · MUST write the failing test before you fix a fault

**Why:** a test written after may pass without the fix.

```cpp
TEST_CASE("slot-map erase-then-find returns-null") {
    SlotMap<int, struct Tag> map{memory, 4};
    const Id<Tag> id = map.Insert(1);
    map.Erase(id);
    CHECK(map.Find(id) == nullptr);
}
```

**Checked by:** review. **Source:** [safety and testing](../../../docs/design/build/safety-and-testing.md#tests)

### TST-02 · SHOULD test behaviour through the public header

**Why:** a test of private parts breaks on every refactor and proves nothing to a caller.

```cpp
#include "../src/SlotInternals.h"                     // Bad
#include <engine/core/containers/SlotMap.h>           // Good
```

**Checked by:** review.

### TST-03 · SHOULD test one behaviour, named `<unit> <condition> <result>`

Arrange, act, assert.

```cpp
TEST_CASE("test2") {}                                        // Bad
TEST_CASE("fixed-vector push-when-full returns-false") {}    // Good
```

**Why:** the failing name then says what broke.

**Checked by:** review.

### TST-04 · MUST make a test deterministic

Fixed seed and time step; no network; no sleeping.

**Why:** a test that sometimes fails gets ignored.

```cpp
Rng random{static_cast<u64>(std::time(nullptr))};   // Bad
Rng random{42};                                     // Good
```

**Checked by:** review. **Source:** [safety and testing](../../../docs/design/build/safety-and-testing.md#tests)

### TST-05 · MUST cover empty, one, maximum, one past it, a stale id and broken input

**Why:** these are where the faults are.

```cpp
FixedVector<u32, 2> items;
CHECK(items.TryPush(1));
CHECK(items.TryPush(2));
CHECK_FALSE(items.TryPush(3));
```

**Checked by:** review. **Source:** [limits](../../../docs/design/subsystems/memory-and-limits.md#enforcement)

### TST-06 · MUST add the test that matches what you changed

| Change | Also add |
|---|---|
| new or changed stored format | an old file in `tests/compat` |
| new parser | a fuzz entry and saved bad inputs |
| new renderer path or storage back end | the contract tests |
| renderer output | an image test (tolerance) or a recorded-call test on `null` |
| simulation | a replay test on the state hash |
| new check | a planted fault |

**Why:** each kind of fault has one test that sees it.

```cpp
// names illustrative
bool FuzzScene(std::span<const std::byte> bytes) {
    return ReadScene(bytes).IsOk();
}
```

**Checked by:** review. **Source:** [tests](../../../docs/design/build/safety-and-testing.md#tests)

### TST-07 · MUST prove a check with a canary

A small program with a planted fault that must die with the expected text.

**Why:** a sanitiser build once passed while its assertions were removed.

```cmake
engine_add_test(canaryBounds SOURCES ${dir}/tests/CanaryBounds.cpp
  DEPENDS engine::core EXPECT_CRASH "out of range")   # text depends on the check
```

`WILL_FAIL` is not enough: any crash satisfies it.

**Checked by:** `expectCrash.cmake` (not built). **Source:** [decision](../../../docs/design/build/safety-and-testing.md#decision-prove-each-check-with-a-planted-fault)

### TST-08 · MUST NOT weaken, skip or delete a test to make a build pass

Fix the code, or ask.

**Why:** the green build then means nothing.

```cpp
TEST_CASE("save survives-stopped-write" * doctest::skip()) {}   // Bad
```

**Checked by:** review of the diff.

### TST-09 · SHOULD NOT replace your own small classes with test doubles

Double only what is slow or outside the process.

**Why:** a double of a `SlotMap` tests the double.

```cpp
struct FakeSlotMap {};                      // Bad
struct FakeClock : public TimeSource {   // Good
public:
    Ticks Now() const override {
        return Value;
    }
    Ticks Value{};
};
```

**Checked by:** review. **Source:** [core](../../../docs/design/lld/core.md#public-surface-and-acceptance)

### TST-10 · MUST NOT depend on the order of tests

Reset shared state, such as the log, inside the test.

```cpp
Log::Instance().Reset();
```

**Why:** adding a test then breaks an unrelated one.

**Checked by:** review.

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| TST-01 | a change with no behaviour, such as docs or a rename | nothing |

A doctest source defines `main` with `DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN` and `DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS`. Canaries have their own `main`.

## Checklist

- [ ] The new test failed before the change and passes after.

```bash
python3 tools/engine.py test
```

```bash
python3 tools/engine.py test --kind sanitize
```

Not built yet; use the test presets that exist. An empty run must fail (`noTestsAction: error`).

## References

- [Safety, testing and checks](../../../docs/design/build/safety-and-testing.md)
- [Build system: how you know a build is right](../../../docs/design/build/build-system.md#how-you-know-a-build-is-right)
- Siblings: [CMake](cmake.md), [security](security.md)

## Footnotes

No external sources: these rules come from the design notes.
