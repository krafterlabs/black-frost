---
title: "ADR 0013: Renderer knows data, not assets"
description: "Renderer no longer depends on assets. bindings/assetUpload listens for loaded assets and calls CreateMesh and CreateTexture."
updatedAt: 2026-12-28
---

# ADR 0013: Renderer knows data, not assets

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [lld/renderer.md](../design/lld/renderer.md#decision-the-renderer-knows-data-not-assets)

- **What:** `renderer` no longer depends on `assets`. `bindings/assetUpload` listens for loaded assets and calls `CreateMesh` and `CreateTexture`.
- **Why:** a renderer can then be tested and replaced without the asset system. Rejected: the renderer draining asset events, as the earlier design said.
- **How:** `bindings` keeps the map from asset handle to render handle.
- **Impact:** `bindings` gains one job, and `renderer` loses a dependency.
