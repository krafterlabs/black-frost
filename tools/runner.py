import json
import shutil
import sys

import builder
import project


def packaged(game):
    games = project.ROOT / "games"
    names = sorted(found.parent.name for found in games.glob("*/game.json"))
    if game not in names:
        project.fail(f"no game called '{game}', there is: {' '.join(names)}")
    if sys.platform != "darwin":
        project.fail("this opens a Mac app, so it needs a Mac")
    folder = games / game
    builder.install()
    tool = project.ROOT / "build" / "sdk" / "bin" / "bfrostTool"
    project.run(tool, "package", folder)
    name = json.loads((folder / "game.json").read_text())["name"]
    return tool, folder, folder / "dist" / f"{name}.app", name


def run(game, config):
    tool, folder, app, name = packaged(game)
    if config == "dist":
        project.run("open", "-n", app)
        return
    app = with_program(tool, folder, app, name, config)
    project.run(app / "Contents" / "MacOS" / name)


def edit(game):
    tool, folder, app, name = packaged(game)
    app = with_program(tool, folder, app, name, "debug", f"{name}Editor", "editorApp")
    project.run(app / "Contents" / "MacOS" / f"{name}Editor")


def with_program(tool, folder, source, name, config, program=None, into=None):
    program = program or name
    project.run(tool, "test", folder, "--config", config)
    app = folder / "build" / (into or f"{config}App") / f"{name}.app"
    shutil.copytree(source, app, dirs_exist_ok=True)
    shutil.copy2(folder / "build" / config / "bin" / program, app / "Contents" / "MacOS" / program)
    return app
