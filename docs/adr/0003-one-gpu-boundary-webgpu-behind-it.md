---
title: "ADR 0003: One GPU boundary, WebGPU behind it"
description: "Only the gpu module includes WebGPU. An ordered pass list and registered paths sit above it."
updatedAt: 2026-12-28
---

# ADR 0003: One GPU boundary, WebGPU behind it

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [architecture/02-assets-and-content-tools.md](../design/architecture/02-assets-and-content-tools.md#decision-one-gpu-boundary-with-webgpu-behind-it)

- **What:** only the `gpu` module includes WebGPU. An ordered pass list and registered paths sit above it.
- **Why:** a new ray or path mode becomes one folder. Rejected: a virtual hardware layer with one back end, and a mode list inside the renderer.
- **How:** link Dawn privately.
- **Impact:** passes are ordered by hand until a second path needs more.
