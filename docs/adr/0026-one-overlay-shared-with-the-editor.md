---
title: "ADR 0026: One overlay, shared with the editor"
description: "Panels live in framework/debug; the editor uses the same ones and adds its own."
updatedAt: 2026-12-28
---

# ADR 0026: One overlay, shared with the editor

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [lld/debug.md](../design/lld/debug.md#decision-one-overlay-shared-with-the-editor)

- **What:** panels live in `framework/debug`; the editor uses the same ones and adds its own.
- **Why:** one inspector, one log view. Rejected: separate overlay and editor panels, which drift; a web page connected to the game, which needs a server and fails offline; drawing our own widgets.
- **How:** the public headers expose no ImGui type. The editor owns its own `PanelList`, calls `AddStandardPanels`, adds its panels and drives `ImGuiHost`; it links Dear ImGui itself for those.
- **Impact:** Dear ImGui becomes a dependency of every non-shipping build, so it is pinned from step 7.
