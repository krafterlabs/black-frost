---
title: "ADR 0001: Three layers, one target per module"
description: "Foundation, systems and framework, with a dependency table."
updatedAt: 2026-12-28
---

# ADR 0001: Three layers, one target per module

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [architecture/02-assets-and-content-tools.md](../design/architecture/02-assets-and-content-tools.md#decision-three-layers-one-target-per-module)

- **What:** `foundation`, `systems` and `framework`, with a [dependency table](../design/architecture/layout.md#who-may-depend-on-whom).
- **Why:** folders alone do not stop a wrong dependency. Rejected: flat module lists and a top-level `renderer/`, because neither shows what may use what.
- **How:** CMake stops upward dependencies and cycles, and a test checks declared includes.
- **Impact:** the trial's files move once more.
