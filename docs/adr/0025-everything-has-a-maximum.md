---
title: "ADR 0025: Everything has a maximum"
description: "Named constants, a stated behaviour at each, a test for each."
updatedAt: 2026-12-28
---

# ADR 0025: Everything has a maximum

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [subsystems/memory-and-limits.md](../design/subsystems/memory-and-limits.md#decision-everything-has-a-maximum)

- **What:** named constants, a stated behaviour at each, a test for each.
- **Why:** a phone and a browser tab have fixed memory. Rejected: growing until the system refuses, which fails far from the cause.
- **How:** `Limits.h` per module; `SlotMap` takes its capacity at construction and returns an invalid id when full.
- **Impact:** a game that needs more changes a constant and sees the memory cost.
