---
title: "ADR 0005: Values first, one owner, handles"
description: "Hold values by default. unique_ptr owns, raw pointers never own, and shared_ptr is banned in engine and game code."
updatedAt: 2026-12-28
---

# ADR 0005: Values first, one owner, handles

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [architecture/02-assets-and-content-tools.md](../design/architecture/02-assets-and-content-tools.md#decision-values-first-one-owner-handles-between-modules)

- **What:** hold values by default. `unique_ptr` owns, raw pointers never own, and `shared_ptr` is [banned in engine and game code](../design/subsystems/memory-and-limits.md#decision-no-shared-ownership-in-the-engine).
- **Why:** lifetimes stay readable, and assets can reload. Rejected: `shared_ptr` everywhere, because it hides who frees.
- **How:** follow the [ownership table](../design/architecture/hld.md#who-owns-what) and run the sanitisers.
- **Impact:** each handle use costs a lookup.
