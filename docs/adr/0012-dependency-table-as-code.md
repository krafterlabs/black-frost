---
title: "ADR 0012: Dependency table as code"
description: "Cmake/moduleRules.cmake lists what each module may use."
updatedAt: 2026-12-28
---

# ADR 0012: Dependency table as code

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [build/build-system.md](../design/build/build-system.md#decision-the-dependency-table-is-code)

- **What:** `cmake/moduleRules.cmake` lists what each module may use.
- **Why:** a layer number alone lets `physics` use `renderer`. Rejected: review only, because an agent's change can be large.
- **How:** `engine_add_module` checks each `DEPENDS`.
- **Impact:** adding a dependency is two lines in two files.
