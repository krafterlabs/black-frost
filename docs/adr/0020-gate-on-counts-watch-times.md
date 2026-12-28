---
title: "ADR 0020: Gate on counts, watch times"
description: "Exact gates for counts and sizes; tolerant gates for times."
updatedAt: 2026-12-28
---

# ADR 0020: Gate on counts, watch times

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [build/performance.md](../design/build/performance.md#decision-gate-on-counts-watch-times)

- **What:** exact gates for counts and sizes; tolerant gates for times.
- **Why:** counts do not vary between runs, so they never cry wolf. Rejected: timing gates on shared CI machines.
- **How:** `engine.py bench` writes JSON; `tools/perf` compares.
- **Impact:** timing checks need your machine or a dedicated one.
