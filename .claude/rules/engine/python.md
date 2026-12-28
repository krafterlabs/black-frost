---
description: Rules for engine.py and the tools; use when writing Python.
paths:
  - "**/*.py"
---

# Python Tooling

> **Context**: `engine.py` and the scripts under `tools/`. Part of the [engine rules](engine.md).

**Governs:** every `.py` file.

**Does not govern:** CMake ([CMake](cmake.md)), names ([naming](naming.md)).

## Folder layout

```text
tools/
  engine.py
  build/engine_cli/  __main__.py presets.py process.py report.py commands/
  checks/  perf/  mcp_server/
```

## Short answer

1. Standard library only for `engine.py`.
2. No build knowledge in Python.
3. No prompts; stable exit codes.
4. Never `shell=True`.

## Rules

### PY-01 · MUST use only the standard library in `engine.py`

**Why:** a fresh machine must be able to run `doctor`.

```python
import click        # Bad
import argparse     # Good
```

**Checked by:** running it on a clean Python. **Source:** [engine.py](../../../docs/design/build/build-system.md#enginepy)

### PY-02 · MUST NOT compute compile flags or source lists in Python

Read the presets and call CMake and CTest.

**Why:** an IDE would then build something else.

```python
subprocess.run(["cmake", "--preset", name, "-DCMAKE_CXX_FLAGS=-O2"])   # Bad
subprocess.run(["cmake", "--preset", name], check=True)                # Good
```

**Checked by:** review. **Source:** [decision](../../../docs/design/build/build-system.md#decision-the-script-holds-no-build-knowledge)

### PY-03 · MUST NOT prompt

Take everything as arguments.

**Why:** agents and CI cannot answer.

```python
if input("continue? ") == "y": clean()     # Bad
if args.clean: clean()                     # Good
```

**Checked by:** review. **Source:** [engine.py](../../../docs/design/build/build-system.md#enginepy)

### PY-04 · MUST exit with the documented codes

0 success, 1 build or test failed, 2 wrong arguments, 3 missing tool, 4 check or budget failed.

```python
sys.exit(-1)     # Bad
sys.exit(4)      # Good: a check failed
```

**Why:** callers branch on the number.

**Checked by:** test per command. **Source:** [exit codes](../../../docs/design/build/build-system.md#enginepy)

### PY-05 · MUST pass a command as a list, never `shell=True`

**Why:** a path or name with shell characters runs as a command.

```python
subprocess.run(f"cmake --preset {name}", shell=True)   # Bad
subprocess.run(["cmake", "--preset", name])            # Good
```

**Checked by:** review.

### PY-06 · MUST report an error with file, line and what to do, and print the command you ran

With `--json`, the last line is one object.

**Why:** an agent then acts without parsing compiler text.

```python
print(json.dumps({"ok": False, "command": "build", "errors": errors}))
```

**Checked by:** output test. **Source:** [engine.py](../../../docs/design/build/build-system.md#enginepy)

### PY-07 · MUST treat a file a tool reads as untrusted

Check types and ranges; refuse paths outside the project.

```python
target = root / entry["path"]                                          # Bad
target = (root / entry["path"]).resolve()
if not target.is_relative_to(root.resolve()): raise SystemExit(4)      # Good
```

**Why:** a manifest can point anywhere.

**Checked by:** broken-input test. **Source:** [untrusted](../../../docs/design/architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-every-file-and-message-is-untrusted)

### PY-08 · MUST download only in `fetch`, and check the hash

**Why:** a build that downloads is not repeatable.

```python
urllib.request.urlretrieve(url, path)                                   # Bad: in build
if hashlib.sha256(path.read_bytes()).hexdigest() != pin: raise SystemExit(1)   # Good: in fetch
```

**Checked by:** an empty or wrong hash fails `fetch`. **Source:** [libraries](../../../docs/design/build/build-system.md#libraries)

### PY-09 · MUST give each check in `tools/checks/` a planted fault it fails on

**Why:** a check that never failed may check nothing.

**Checked by:** the check's own test reads `tools/checks/fixtures/`. **Source:** [what is read](../../../docs/design/build/safety-and-testing.md#what-is-read)

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| PY-01 | tools other than `engine.py`, after asking | a comment naming the package and why |

Python follows PEP 8; files and folders are `snake_case`. A file stays under 500 lines.

## Checklist

- [ ] Every new command has exit codes and a test.

```bash
python3 tools/engine.py check && python3 tools/engine.py test
```

Not built yet; run the tool's own test and say so.

## References

- [Build system: engine.py](../../../docs/design/build/build-system.md#enginepy), [check rules](../../../docs/design/build/safety-and-testing.md#rules-from-step-1)
- Siblings: [security](security.md), [CMake](cmake.md)

## Footnotes

No external sources: these rules come from the design notes; PY-05 and PY-07 are ordinary injection and path rules.
