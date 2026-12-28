# Contributing

Private project. Until it has a remote, commit on `master`. After that: open an issue, branch from the default branch, open a pull request. Issues use [the task template](.github/ISSUE_TEMPLATE/task.md). Draft pull requests are not checked. See [git rules](.claude/rules/git.md).

## Set up once

```bash
git config core.hooksPath .githooks
git submodule update --init --depth 1
```

Before a commit, the hooks refuse unformatted C++. Before a push, they stop pushes to `master` and run the checks. In VS Code with the clangd extension, saving a C++ file formats it.

To format every C++ file at once:

```bash
.github/scripts/format.sh
```

## Checks

```bash
python3 .github/scripts/check.py
```

| Checked | By |
|---|---|
| doc front matter, links, anchors | script |
| rule descriptions | script |
| rule IDs: each defined once, each reference exists | script |
| no Mermaid; every `.drawio` has its `.svg` | script |
| no obvious secrets | script |
| C++ layout | pre-commit hook |
| pull request title, branch and headings | [workflow](.github/workflows/checks.yml) |

GitHub cannot block a merge on this plan: **do not merge while a check is red.**
