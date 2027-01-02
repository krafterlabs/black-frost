# Contributing

The repository is public. Nobody pushes to `master`: open an issue, branch from `master`, open a pull request. Issues use [the task template](.github/ISSUE_TEMPLATE/task.md). Draft pull requests are not checked. See [git rules](.claude/rules/git.md).

## Set up once

```bash
make setup FOR="build web check"
```

It fetches the libraries, installs the tools and turns on the [Git hooks](docs/design/build/tooling.md#git-hooks). Commands are in the [README](README.md#commands); see [troubleshooting](docs/manual/troubleshooting.md).

On Linux, install the tools yourself ([install](docs/manual/install.md#1-tools)). The Git hooks also need `clang-format` and `clang-tidy` 20, ShellCheck, shfmt, actionlint and Black 24.10.0; the [dev container](.devcontainer/devcontainer.json) has them. `make check` also needs the web tools.

## Checks

```bash
make check
```

| Checked | By |
|---|---|
| doc front matter, links, anchors | `tools/rules.py` |
| rule descriptions, IDs and references | `tools/rules.py` |
| no Mermaid; every `.drawio` has its `.svg` | `tools/rules.py` |
| no obvious secrets; code rules; submodules | `tools/rules.py` |
| the Python tool | `tests/tooling/` |
| C++, Python and shell layout; shell and workflow lint; static analysis | `tools/lint.sh`, in `make check` and the pre-commit hook |
| pull request title, branch and headings | [workflow](.github/workflows/checks.yml) |

How the tooling is put together: [tooling](docs/design/build/tooling.md).

GitHub requires the three checks to pass before a merge into `master`: **do not merge while a check is red.**
