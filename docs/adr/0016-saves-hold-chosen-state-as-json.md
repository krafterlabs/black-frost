---
title: "ADR 0016: Saves hold chosen state, as JSON"
description: "The game writes what it needs; the engine adds header, step, seed and random state."
updatedAt: 2026-12-28
---

# ADR 0016: Saves hold chosen state, as JSON

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [lld/services.md](../design/lld/services.md#decision-saves-hold-chosen-state-as-json)

- **What:** the game writes what it needs; the engine adds header, step, seed and random state.
- **Why:** files stay small, readable and stable while components change. Rejected: dumping every entity, which ties saves to internal layout; a binary format, unreadable while developing; a database.
- **How:** yyjson behind `reflect::Reader` and `Writer`.
- **Impact:** each game writes two functions and upgrades them.
