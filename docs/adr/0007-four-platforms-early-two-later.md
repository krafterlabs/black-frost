---
title: "ADR 0007: Four platforms early, two later"
description: "Web, macOS, Windows and Linux must build and run. Android and iOS come later."
updatedAt: 2026-12-28
---

# ADR 0007: Four platforms early, two later

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [build/build-and-ship.md](../design/build/build-and-ship.md#decision-four-platforms-early-two-later)

- **What:** web, macOS, Windows and Linux must build and run. Android and iOS come later.
- **Why:** you want desktop games early. Rejected: a folder per operating system, because SDL3 would leave most empty.
- **How:** keep `sdl`, `web` and `headless` back ends, with operating system files only where needed.
- **Impact:** Windows and Linux need test machines, and neither is tried.
