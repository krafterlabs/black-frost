---
title: "ADR 0015: Own component storage"
description: "Sparse sets inside scene::World, about 300 lines."
updatedAt: 2026-12-28
---

# ADR 0015: Own component storage

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [lld/scene.md](../design/lld/scene.md#decision-our-own-small-component-storage)

- **What:** sparse sets inside `scene::World`, about 300 lines.
- **Why:** the public API is templates, so a library's headers would reach every game. That breaks the rule on third-party headers, and slows builds. Rejected: EnTT, excellent but exposed or wrapped at cost; flecs, a larger framework with its own scheduler; a class tree.
- **How:** `World` offers `Create`, `DestroyLater`, `Add`, `AddLater`, `Remove`, `Find` and `Each`.
- **Impact:** you maintain it. If a profile shows `Each` costs too much, replace the storage behind `World`; games do not change.

This was chosen while you were away; you accepted it on 2026-12-27.
