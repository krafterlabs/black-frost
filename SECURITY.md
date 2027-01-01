# Security

## Report a problem

Tell the code owner, `@0xStackRover` (see [CODEOWNERS](.github/CODEOWNERS)), privately, through a channel you already share. The repository sets up no email address or advisory page for this. Never put a security problem in an issue, a pull request, a commit message or another public place.

Say what is affected, how to reproduce it and what it allows. Leave secrets and personal data out.

## A leaked secret

1. Revoke or rotate it first, at the service that issued it. Deleting the file does not help: Git keeps history.
2. Tell the code owner.
3. Then remove it from the code. Rewriting history needs the owner's yes.

`.gitignore` ignores `.env*`, `*.pem`, `*.key` and `*.p12`, and `tools/rules.py` finds obvious key patterns. Neither finds every secret, and `rules.py` does not scan `docs/design/` for them.

## Scope

The engine, its tools, and the game and sample sources in this repository. There is no supported release yet: the version is 0.1.0, and only the current `master` gets fixes.

## Supply chain

- Libraries are shallow Git submodules in `vendor/`, pinned by commit. CMake downloads nothing; `./bfrost` fetches a missing submodule at its pinned commit. A change of pin is reviewed for its release tag and licence.
- `make setup` installs tools with Homebrew, at whatever version is newest. `setup` and `check` warn when one differs from `tools/project.py`; nothing enforces it.
- Actions in the workflows are pinned by full commit SHA. The packages CI installs with `apt` are not pinned.

## Packages

`bfrostTool package` checks a Mac package before it makes it ([game tooling](docs/design/modules/game-tooling.md#pipeline) lists what is and is not checked). The app is unsigned. So is the engine archive: its `.sha256` file finds a damaged download, not a replaced one.

## Trust

`bfrostTool test` and `package`, `bfrostEdit` and `./bfrost run`, `edit` and `test` build a game and run its code with your rights. Open only a game you trust.

## Outside data read today

| Data | Handling |
|---|---|
| `config/engine.ini`, `user.ini`, `editor.ini`, `editorUser.ini`, `editorChosen.ini`, `editorLayout.ini`, `editorProject.ini` | parsed by inih; numbers and switches are checked, and a bad value gives a warning and the default |
| `assets.pack` | header, sizes and a checksum are checked; unpacked data stays inside the size its entry gives. The checksum finds damage, not a changed pack |
| pictures, fonts and sounds inside a pack | decoded by the libraries inside raylib, which are not made for hostile files: ship only packs you built |
| `game.json`, `.glb`, `.obj` and `.mtl` sources | the name and version are checked; linked sources are refused; only static meshes are read |
| files shown in the editor | text files only, up to 256 KB, read only |
| compiler output in the editor | read for file and line, to open your code editor without a shell |
| keyboard and mouse | through raylib |
| the `NO_COLOR` and `HOME` environment variables | only whether the first is set; the second is searched for in packages |

The runtime reads `assets.pack` and `config/` from `Contents/Resources` in a Mac app, and otherwise from the working folder; the engine opens no network connection. Nothing is fuzzed. Rules for code that reads outside data: [engine security](.claude/rules/bfrost/security.md).
