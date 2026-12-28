---
title: "ADR 0014: Paths swap at run time, renderers at link time"
description: "Register paths by hand in api/; choose the renderer in CMake."
updatedAt: 2026-12-28
---

# ADR 0014: Paths swap at run time, renderers at link time

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [lld/renderer.md](../design/lld/renderer.md#decision-paths-switch-at-run-time-renderers-at-link-time)

- **What:** register paths by hand in `api/`; choose the renderer in CMake.
- **Why:** you compare looks often and replace a renderer rarely. Rejected: a virtual renderer interface now, and run-time plugins, which the web does badly.
- **How:** each path and renderer passes the same contract tests.
- **Impact:** comparing two whole renderers needs two builds.
