---
description: Rules for the Python check scripts; use when writing Python.
paths:
  - "**/*.py"
---

# Python scripts

`.github/scripts/`. Part of the [engine rules](bfrost.md). There is no `bfrost.py`: CMake, CTest and open-source tools do that work. Ask before adding a script.

**Does not govern:** CMake ([CMake](cmake.md)), names ([naming](naming.md)).

## Rules

- **PY-01 · MUST** use only the standard library, so a check runs on a clean machine and in CI. *Check: the workflow runs it with no install step.*
- **PY-03 · MUST NOT** prompt. Agents and CI cannot answer.
- **PY-05 · MUST** pass a command as a list, never `shell=True`. A path with shell characters runs as a command.

  ```python
  subprocess.run(f"git ls-files {name}", shell=True)   # Bad
  subprocess.run(["git", "ls-files", name])            # Good
  ```

- **PY-07 · MUST** treat a file a script reads as untrusted. A broken file must give a message, not a crash. *Check: review.*
- **PY-09 · MUST** see each new check fail on a planted fault before trusting it. A check that never failed may check nothing. *Check: review.*

Python follows PEP 8; files and folders are `snake_case`. A file stays under 500 lines.
