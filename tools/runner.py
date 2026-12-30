import json
import sys

import builder
import project


def run(game):
    games = project.ROOT / "games"
    names = sorted(found.parent.name for found in games.glob("*/game.json"))
    if game not in names:
        project.fail(f"no game called '{game}', there is: {' '.join(names)}")
    if sys.platform != "darwin":
        project.fail("run opens a Mac app, so it needs a Mac")
    folder = games / game
    builder.install()
    project.run(project.ROOT / "build" / "sdk" / "bin" / "bfrostTool", "package", folder)
    name = json.loads((folder / "game.json").read_text())["name"]
    project.run("open", "-n", folder / "dist" / f"{name}.app")
