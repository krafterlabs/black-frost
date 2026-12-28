---
title: "project: the game manifest"
description: "Low-level design of project: the game manifest."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# project: the game manifest

> **Context**: Low-level design of project. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

Reads and checks `game.json` into a `Manifest`. Only its job and the settings others expect are known.

## Module contract

| Item | Design |
|---|---|
| Responsibility | read and validate `game.json` |
| May use | `reflect`, `formats`, `core` |
| Main types and ownership | `Manifest` holds the settings |
| Lifecycle | read at start-up, before the start pack |
| Errors | a bad file returns a `Result` with file and line |
| Threading | not stated; start-up runs on the main thread |
| Tests | a project outside the repository builds and runs |
| Built at | [step 7](../plan/build-plan.md#steps-2-to-11) |

## Public headers

No signatures. Code: `engine/framework/project/`.

## Not designed

- The `game.json` schema. Other notes expect: input actions and bindings, quality tier, budgets, lowered limits, `remote`, engine version.
- The `Manifest` declaration, and which `Engine` member holds it: the member list has none.

## Key takeaways

- A game may lower a limit, never raise it.
