---
title: "ADR 0028: Play restores a snapshot"
description: "Stop reloads the scene captured at Play."
updatedAt: 2026-12-28
---

# ADR 0028: Play restores a snapshot

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [subsystems/editor-design.md](../design/subsystems/editor-design.md#decision-play-restores-a-snapshot)

- **What:** Stop reloads the scene captured at Play.
- **Why:** it reuses scene save and load, with one world. Rejected: a second copy of the world, which needs every system to copy itself; keeping play edits, which saves half-simulated state.
- **How:** the serialiser used for files, into memory.
- **Impact:** every component must round-trip, which step 6 already tests.
