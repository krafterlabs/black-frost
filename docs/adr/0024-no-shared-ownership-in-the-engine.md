---
title: "ADR 0024: No shared ownership in the engine"
description: "Shared_ptr and weak_ptr are allowed only in editor/ and tools/."
updatedAt: 2026-12-28
---

# ADR 0024: No shared ownership in the engine

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [subsystems/memory-and-limits.md](../design/subsystems/memory-and-limits.md#decision-no-shared-ownership-in-the-engine)

Supersedes: the "written reason" allowance for `shared_ptr` in the [C++ rules](../design/rules/cpp-rules.md#never-use).

- **What:** `shared_ptr` and `weak_ptr` are allowed only in `editor/` and `tools/`.
- **Why:** a written reason cannot be checked, and a folder can. Handles already do what `weak_ptr` does. Rejected: keeping the comment rule everywhere.
- **How:** `engine.py check` fails on either name in the banned folders.
- **Impact:** a library that demands `shared_ptr` needs a wrapper.
