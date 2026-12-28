---
title: "ADR 0027: Editor runs the game in its process"
description: "One process links engine, game and editor."
updatedAt: 2026-12-28
---

# ADR 0027: Editor runs the game in its process

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [subsystems/editor-design.md](../design/subsystems/editor-design.md#decision-the-editor-runs-the-game-in-its-own-process)

- **What:** one process links engine, game and editor.
- **Why:** live inspection with no protocol, and it works on the web. Rejected: a separate game process, which survives game crashes but needs a protocol, shared textures and two builds to match.
- **How:** commands and `const` reads; recovery file for crashes.
- **Impact:** a game crash closes the editor. Reopen this if that happens often.
