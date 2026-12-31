import json
import shutil
import sys

import builder
import project


def run(game, config):
    games = project.ROOT / "games"
    names = sorted(found.parent.name for found in games.glob("*/game.json"))
    if game not in names:
        project.fail(f"no game called '{game}', there is: {' '.join(names)}")
    if sys.platform != "darwin":
        project.fail("run opens a Mac app, so it needs a Mac")
    folder = games / game
    builder.install()
    tool = project.ROOT / "build" / "sdk" / "bin" / "bfrostTool"
    project.run(tool, "package", folder)
    name = json.loads((folder / "game.json").read_text())["name"]
    app = folder / "dist" / f"{name}.app"
    if config == "dist":
        project.run("open", "-n", app)
        return
    app = with_program(tool, folder, app, name, config)
    project.run(app / "Contents" / "MacOS" / name)


def with_program(tool, folder, packaged, name, config):
    project.run(tool, "test", folder, "--config", config)
    app = folder / "build" / f"{config}App" / f"{name}.app"
    shutil.copytree(packaged, app, dirs_exist_ok=True)
    shutil.copy2(folder / "build" / config / "bin" / name, app / "Contents" / "MacOS" / name)
    return app
