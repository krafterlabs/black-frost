import json
import shutil
import sys
from pathlib import Path

import builder
import editor
import project


def game_folder(game):
    games = project.ROOT / "games"
    names = sorted(found.parent.name for found in games.glob("*/game.json"))
    if game is None and len(names) == 1:
        return games / names[0]
    if game is None:
        project.fail(f"say which game with GAME=<name>, there is: {' '.join(names)}")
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
        app = editor.app_copy(project.run, tool, folder, name, config, name, f"{config}App")
    elif sys.platform == "darwin":
        project.run("open", "-n", app)
        return
    project.run(app / "Contents" / "MacOS" / name)


def edit(game, config):
    if config == "dist":
        project.fail("a dist build has no editor, use CONFIG=release or CONFIG=debug")
    if game is None:
        hub()
        return
    tool, folder, _, name = packaged(game)
    app = editor.app_copy(project.run, tool, folder, name, config, f"{name}Editor", "editorApp")
    add_editor_files(folder, app / "Contents" / "Resources")
    project.run(app / "Contents" / "MacOS" / f"{name}Editor")


def hub():
    builder.install()
    resources = project.ROOT / "build" / "hub"
    add_hub_files(resources)
    project.run(project.ROOT / "build" / "sdk" / "release" / "bin" / "bfrostHub", cwd=resources)


def add_hub_files(resources):
    add_editor_files(project.ROOT, resources)
    shutil.copy2(project.ROOT / "config" / "engine.ini", resources / "config" / "engine.ini")
    (resources / "config" / "editorProject.ini").write_text(f"[project]\nroot = {project.ROOT}\n", encoding="utf-8")


def editor_sources():
    fonts = project.ROOT / "vendor" / "imgui"
    icons = project.ROOT / "source" / "editor" / "assets"
    return {
        project.ROOT / "config" / "editor.ini": Path("config/editor.ini"),
        project.ROOT / "config" / "editorUser.ini": Path("config/editorUser.ini"),
        fonts / "misc" / "fonts" / "Roboto-Medium.ttf": Path("fonts/Roboto-Medium.ttf"),
        fonts / "docs" / "FONTS.md": Path("fonts/FONTS.md"),
        icons / "roboto-license.txt": Path("fonts/roboto-license.txt"),
        icons / "fa-solid-900.ttf": Path("fonts/fa-solid-900.ttf"),
        icons / "font-awesome-license.txt": Path("fonts/font-awesome-license.txt"),
    }


def add_editor_files(game, resources):
    tool = project.ROOT / "build" / "sdk" / "bin" / "bfrostTool"
    editor.add_editor_files(editor_sources(), game, resources, tool)
