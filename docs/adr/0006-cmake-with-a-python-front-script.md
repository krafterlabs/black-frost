---
title: "ADR 0006: CMake with a Python front script"
description: "Engine.py runs build, run, test and package over CMake presets."
updatedAt: 2026-12-28
---

# ADR 0006: CMake with a Python front script

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [build/build-and-ship.md](../design/build/build-and-ship.md#decision-cmake-with-a-python-front-script)

- **What:** `engine.py` runs `build`, `run`, `test` and `package` over CMake presets.
- **Why:** your libraries document CMake for every target, and one script is easier to drive. Rejected: xmake and Premake, because you would write the web and Android support. A second manifest file per module, because two files drift.
- **How:** an explicit module list and `engine_add_*` calls.
- **Impact:** you need Python. The script and function are not built.
