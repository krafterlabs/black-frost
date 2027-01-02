---
description: What a change is tested with; use when changing engine or game behaviour or writing tests.
paths:
  - "tests/**"
  - "source/engine/**"
  - "samples/**"
  - "games/**"
  - "src/**"
---

# Testing

What a change is proved with. Part of the [engine rules](bfrost.md).

**Does not govern:** benchmarks' budgets ([performance](runtime.md#performance)).

Design: [Safety, testing and checks](../../../docs/design/build/safety-and-testing.md), [Build system: how you know a build is right](../../../docs/design/build/build-system.md#how-you-know-a-build-is-right).

## Folder layout

```text
tests/
  <module>/    unit tests and canaries of one module
  tooling/     tests of `tools/`, `bfrost` and `bfrostTool`
  layers/ canary/ smoke/ image/ replay/ compat/ fuzz/ perf/    checks that cross modules (not built)
```

## Rules

- **TST-01 · MUST** work test first: write the test for a new behaviour or a fault, run it and see it fail, write the code that makes it pass, then tidy up. A test written after may pass without the code (ENG-03). *Check: review.*
- **TST-02 · SHOULD** test behaviour through the public header. A test of private parts breaks on every refactor and proves nothing to a caller.
- **TST-03 · MUST** write each test case as one `TEST_CASE` that tests one behaviour, named `<Unit><Condition><Result>`, in three blocks split by a blank line: arrange, act, assert. The failing name then says what broke, and the reader sees what is under test. *Check: review.*

  ```cpp
  TEST_CASE("WorldCreateGivesEachEntityItsOwnId")
  {
      bfrost::world::World world;

      const bfrost::world::EntityId first = world.Create();
      const bfrost::world::EntityId second = world.Create();

      CHECK(first.Index != second.Index);
  }
  ```
- **TST-04 · MUST** make a test deterministic. Fixed seed and time step; no network; no sleeping. A test that sometimes fails gets ignored.
- **TST-05 · MUST** cover empty, one, maximum, one past it, a stale id and broken input. These are where the faults are.
- **TST-06 · MUST** add the test that matches what you changed. Each kind of fault has one test that sees it.

  | Change | Also add |
  |---|---|
  | new or changed stored format | an old file in `tests/compat` |
  | new parser | a fuzz entry and saved bad inputs |
  | new renderer path or storage back end | the contract tests |
  | renderer output | an image test (tolerance) or a recorded-call test on `null` |
  | simulation | a replay test on the state hash |
  | new check | a planted fault |

- **TST-07 · MUST** prove a check with a canary. A small program with a planted fault that must die with the expected text. A sanitiser build once passed while its assertions were removed. `WILL_FAIL` is not enough: any crash satisfies it. *Check: `expectCrash.cmake`.*
- **TST-08 · MUST NOT** weaken, skip or delete a test to make a build pass (ENG-06). Fix the code, or ask. *Check: review of the diff.*
- **TST-09 · SHOULD NOT** replace your own small classes with test doubles. Double only what is slow or outside the process. A double of a `SlotMap` tests the double.
- **TST-10 · MUST NOT** depend on the order of tests. Reset shared state, such as the log, inside the test. Adding a test then breaks an unrelated one.
- **TST-11 · MUST** add or update the tests under `tests/<module>/` in the same change that alters what the module does. A test that still passes after the behaviour changed checks the old behaviour, or nothing. *Check: review of the diff.*

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| TST-01, TST-11 | a change with no behaviour, such as docs or a rename | nothing |
| TST-03 | canaries: CTest does the assert, by the text of the crash | nothing |

The build gives each doctest source its `main`, with `DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN` and `DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS` (`cmake/tests.cmake`). Canaries have their own `main`.
