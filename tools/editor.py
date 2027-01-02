#!/usr/bin/env python3
import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path


def app_copy(run, tool, folder, name, config, program, into):
    run(tool, "build", folder, "--config", config)
    app = folder / "build" / into / f"{name}.app"
    shutil.copytree(folder / "dist" / f"{name}.app", app, dirs_exist_ok=True)
    shutil.copy2(folder / "build" / config / "bin" / program, app / "Contents" / "MacOS" / program)
    return app


def add_editor_files(copies, game, resources, tool):
    for source, target in copies.items():
        target = resources / target
        target.unlink(missing_ok=True)
        if source.is_file():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
    project_file = resources / "config" / "editorProject.ini"
    project_file.parent.mkdir(parents=True, exist_ok=True)
    project_file.write_text(f"[project]\nfolder = {game}\ntool = {tool}\n", encoding="utf-8")
    shutil.rmtree(resources / "assetsSrc", ignore_errors=True)
    if (game / "assetsSrc").is_dir():
        shutil.copytree(game / "assetsSrc", resources / "assetsSrc")


def run_program(*command):
    subprocess.run([str(part) for part in command], check=True)


def main():
    parser = argparse.ArgumentParser(prog="bfrostEdit", description="Open a game in the Blackfrost editor.")
    parser.add_argument("game", type=Path, help="a folder with a game.json")
    parser.add_argument("--no-open", action="store_true", help="build the editor and do not start it")
    options = parser.parse_args()
    sdk = Path(__file__).resolve().parents[1]
    tool = sdk / "bin" / "bfrostTool"
    game = options.game.resolve()
    if not (game / "game.json").is_file():
        sys.exit(f"bfrostEdit: no game.json in {game}")
    try:
        run_program(tool, "package", game)
        name = json.loads((game / "game.json").read_text(encoding="utf-8"))["name"]
        app = app_copy(run_program, tool, game, name, "release", f"{name}Editor", "editorApp")
        shared = sdk / "share" / "editor"
        copies = {path: path.relative_to(shared) for path in shared.rglob("*") if path.is_file()}
        add_editor_files(copies, game, app / "Contents" / "Resources", tool)
        if not options.no_open:
            run_program(app / "Contents" / "MacOS" / f"{name}Editor")
    except subprocess.CalledProcessError as error:
        sys.exit(error.returncode)


if __name__ == "__main__":
    main()
