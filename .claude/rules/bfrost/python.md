---
description: Rules for the Python tool and check scripts; use when writing Python.
paths:
  - "**/*.py"
  - "bfrost"
---

# Python scripts

`bfrost` (the command line only) and `tools/` (the logic), tested in `tests/tooling/`. Part of the [engine rules](bfrost.md). CMake and CTest build and test ([tooling](../../../docs/design/build/tooling.md)). Ask before adding a script.

**Does not govern:** CMake ([CMake](cmake.md)), names ([naming](naming.md)).

## Rules

- **PY-01 · MUST** use only the standard library, so a check runs on a clean machine and in CI. *Check: the workflow runs `tools/rules.py` with no install step.*
- **PY-02 · MUST** give every command a `make` target, with profiles `debug`, `release` and `dist`; there is no `generate` ([decision 121](../../../docs/design/build/tooling.md#decision-make-reaches-every-command)). One entry point to remember. *Check: tooling tests.*
- **PY-03 · MUST NOT** prompt. Agents and CI cannot answer.
- **PY-05 · MUST** pass a command as a list, never `shell=True`. A path with shell characters runs as a command.

  ```python
  subprocess.run(f"git ls-files {name}", shell=True)   # Bad
  subprocess.run(["git", "ls-files", name])            # Good
  ```

- **PY-07 · MUST** treat a file a script reads as untrusted. A broken file must give a message, not a crash. *Check: review.*
- **PY-09 · MUST** see each new check fail on a planted fault before trusting it. A check that never failed may check nothing. *Check: review.*

Python follows PEP 8, formatted by `black -l 120` (`make format`, checked by `make check`); files and folders are `snake_case`. A file stays under 500 lines.
