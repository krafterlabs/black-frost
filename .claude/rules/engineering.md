---
description: How to change code; secrets, CI and reporting a vulnerability.
---

# Engineering

How to change code, and how to keep the repository safe.

- **ENG-01 · MUST** give each module one reason to change. A module with two jobs is edited by both, so a change for one breaks the other. Extend by adding a file, or a module when it has its own dependencies or owner, not another branch in an old one.
- **ENG-02 · SHOULD** depend on something small that the caller owns: plain data, or an interface when there are two implementations or a test double. The caller then names only what it needs. Keep file, network and clock access at the edges.

  ```cpp
  // Bad: the rule reads the disk
  bool CanSpawn(const std::string& levelPath);
  // Good: the edge reads, the rule decides
  bool CanSpawn(const Level& level);
  ```

- **ENG-03 · MUST** change behaviour together with a test that fails without the change. A test that passes before and after proves nothing about the change.
- **ENG-04 · MUST NOT** add a dependency without need. Each one is code you did not write that you now build, licence and update.
- **ENG-05 · MUST NOT** write a comment in code or configuration, except the header and function lines of a CMake file (CMK-20), the section comments of `.clang-format` and `.clang-tidy`, the group comments of `engine.h`, the comments of `config/engine.ini` and `config/editor.ini`. A comment goes stale when the code changes and then misleads. Intent lives in names, types, tests and these rules; open work and shortcuts go in `docs/TODO.md`.
- **ENG-06 · MUST NOT** skip, disable or loosen a check to get CI green. The check stops finding the fault for every later change, not only this one.
- **ENG-07 · MUST NOT** commit a secret. See REPO-01 below.

## Security

Secrets, CI and reporting. Engine code that reads outside data: [engine security](bfrost/security.md).

- **REPO-01 · MUST NOT** commit a secret or personal token, or ask anyone to create one for CI. History keeps it, and a personal token acts as that person. *Check: `tools/rules.py` (obvious key patterns only) and review.*
- **REPO-02 · MUST** declare workflow `permissions` explicitly, least first. Without it a workflow may get more access than it needs, and so does anything it runs.

  ```yaml
  permissions:
    contents: read
  ```

- **REPO-03 · MUST** pin actions by full commit SHA with the version in a comment. A tag can be moved to other code; a commit SHA cannot.

  ```yaml
  - uses: actions/checkout@v4                                              # Bad
  - uses: actions/checkout@11bd71901bbe5b1630ceea73d27597364c9af683 # v4.2.2
  ```

- **REPO-04 · MUST NOT** put an untrusted value inside `run:`; pass it through `env`. A title, body or branch name is pasted into the script before the shell reads it, so it can run commands.

  ```yaml
  - run: echo "${{ github.event.pull_request.title }}"   # Bad
  - env:                                                  # Good
      TITLE: ${{ github.event.pull_request.title }}
    run: echo "$TITLE"
  ```

- **REPO-05 · MUST** report a vulnerability as `SECURITY.md` says, never in a public issue. A public report tells attackers before there is a fix.
