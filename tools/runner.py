import json
import shutil
import sys
from pathlib import Path

import builder
import project


def game_folder(game):
    games = project.ROOT / "games"
    names = sorted(found.parent.name for found in games.glob("*/game.json"))
    if game in names:
        return games / game
    if (Path(game) / "game.json").is_file():
        return Path(game).resolve()
    project.fail(f"no game called '{game}', there is: {' '.join(names)}; or give a folder with a game.json")


def packaged(game):
    folder = game_folder(game)
    builder.install()
    tool = project.ROOT / "build" / "sdk" / "bin" / "bfrostTool"
    project.run(tool, "package", folder)
    name = json.loads((folder / "game.json").read_text())["name"]
    return tool, folder, folder / "dist" / f"{name}.app", name


def run(game, config):
    tool, folder, app, name = packaged(game)
    if config != "dist":
        app = with_program(tool, folder, app, name, config)
    elif sys.platform == "darwin":
        project.run("open", "-n", app)
        return
    project.run(app / "Contents" / "MacOS" / name)


def edit(game):
    tool, folder, app, name = packaged(game)
    app = with_program(tool, folder, app, name, "debug", f"{name}Editor", "editorApp")
    add_editor_files(folder, app / "Contents" / "Resources")
    project.run(app / "Contents" / "MacOS" / f"{name}Editor")


def hub():
    builder.install()
    resources = project.ROOT / "build" / "hub"
    add_hub_files(resources)
    project.run(project.ROOT / "build" / "sdk" / "debug" / "bin" / "bfrostHub", cwd=resources)


def add_hub_files(resources):
    add_editor_files(project.ROOT, resources)
    shutil.copy2(project.ROOT / "config" / "engine.ini", resources / "config" / "engine.ini")
    (resources / "config" / "editorProject.ini").write_text(f"[project]\nroot = {project.ROOT}\n", encoding="utf-8")


def add_project_file(game, resources):
    tool = project.ROOT / "build" / "sdk" / "bin" / "bfrostTool"
    target = resources / "config" / "editorProject.ini"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(f"[project]\nfolder = {game}\ntool = {tool}\n", encoding="utf-8")


def add_editor_files(game, resources):
    fonts = project.ROOT / "vendor" / "imgui"
    icons = project.ROOT / "source" / "editor" / "assets"
    copies = {
        project.ROOT / "config" / "editor.ini": resources / "config" / "editor.ini",
        project.ROOT / "config" / "editorUser.ini": resources / "config" / "editorUser.ini",
        fonts / "misc" / "fonts" / "Roboto-Medium.ttf": resources / "fonts" / "Roboto-Medium.ttf",
        fonts / "docs" / "FONTS.md": resources / "fonts" / "FONTS.md",
        icons / "fa-solid-900.ttf": resources / "fonts" / "fa-solid-900.ttf",
        icons / "font-awesome-license.txt": resources / "fonts" / "font-awesome-license.txt",
    }
    for source, target in copies.items():
        target.unlink(missing_ok=True)
        if source.is_file():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
    add_project_file(game, resources)
    shutil.rmtree(resources / "assetsSrc", ignore_errors=True)
    if (game / "assetsSrc").is_dir():
        shutil.copytree(game / "assetsSrc", resources / "assetsSrc")


def with_program(tool, folder, source, name, config, program=None, into=None):
    program = program or name
    project.run(tool, "test", folder, "--config", config)
    app = folder / "build" / (into or f"{config}App") / f"{name}.app"
    shutil.copytree(source, app, dirs_exist_ok=True)
    shutil.copy2(folder / "build" / config / "bin" / program, app / "Contents" / "MacOS" / program)
    return app
