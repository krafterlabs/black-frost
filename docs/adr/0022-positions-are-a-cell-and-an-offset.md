---
title: "ADR 0022: Positions are a cell and an offset"
description: "The simulation and renderer use 32-bit offsets from an origin. Scene files may add a whole-number cell, which is zero at first."
updatedAt: 2026-12-28
---

# ADR 0022: Positions are a cell and an offset

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [build/performance.md](../design/build/performance.md#decision-positions-are-a-cell-and-an-offset)

- **What:** the simulation and renderer use 32-bit offsets from an origin. Scene files may add a whole-number cell, which is zero at first.
- **Why:** 32-bit floats lose millimetre precision some kilometres from zero, and jitter shows. Rejected: 64-bit positions everywhere, which the GPU cannot use; and leaving it until a large world.
- **How:** `bindings` subtracts the camera's cell before filling the `RenderFrame`.
- **Impact:** one extra field, unused in small games.
