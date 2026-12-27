---
date: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
paths:
  - "tests/**"
  - "engine/**"
  - "samples/**"
  - "src/**"
---

# Testing

> **Context**: What a change must be tested with. Part of the [engine rules](engine.md).

**Governs:** `tests/`, each module's `tests/` and `bench/`, and any change in `engine/`, `samples/` or a game.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/testing.md` | `.claude/rules/testing.md` |
| Design behind it | [safety and testing](../../../docs/design/build/safety-and-testing.md) | `docs/design/build/safety-and-testing.md` |

## Must

1. Write the failing test first for a fault, then fix it.
2. Test behaviour through the public header.
3. One behaviour per test, named `<unit> <condition> <result>`: arrange, act, assert.
4. Fix the seed and time step; use no network and no sleeping.
5. Cover the empty, the one, the maximum, one past the maximum, the stale id and the broken input.
6. Add an old-file test for a new format, a fuzz entry for a new parser, an image or command check for a renderer change.
7. See a new check fail once.

## Never

1. Weaken or delete a test to make a build pass.
2. Replace your own small classes with test doubles; double only what is slow or outside the process.
3. Depend on test order.

A test name: `slot-map erase-then-find returns-null`. Bad: `test2`.
