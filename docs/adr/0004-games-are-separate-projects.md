---
title: "ADR 0004: Games are separate projects"
description: "The engine keeps only samples/minimal."
updatedAt: 2026-12-28
---

# ADR 0004: Games are separate projects

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [architecture/02-assets-and-content-tools.md](../design/architecture/02-assets-and-content-tools.md#decision-games-are-separate-projects)

- **What:** the engine keeps only `samples/minimal`.
- **Why:** you decided that this is only an engine. Rejected: a `games/` folder, and run-time plugins, which C++ and the web do badly.
- **How:** `engine_add_game` links a game into the player and builds its editor.
- **Impact:** you keep a public API (application programming interface) and tag its versions in Git.
