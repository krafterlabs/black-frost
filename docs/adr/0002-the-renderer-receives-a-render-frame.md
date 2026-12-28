---
title: "ADR 0002: The renderer receives a render frame"
description: "Each frame bindings fills a plain RenderFrame that the renderer draws."
updatedAt: 2026-12-28
---

# ADR 0002: The renderer receives a render frame

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [architecture/02-assets-and-content-tools.md](../design/architecture/02-assets-and-content-tools.md#decision-the-renderer-receives-a-render-frame)

- **What:** each frame `bindings` fills a plain `RenderFrame` that the renderer draws.
- **Why:** scene and renderer can change alone, and a render thread stays possible. Rejected: the renderer reading the scene, because each change would reach both. Also a persistent world with add, update and remove, which needs change tracking and leaves stale items.
- **How:** only `bindings` includes both.
- **Impact:** the list is rebuilt each frame; measure that cost.
