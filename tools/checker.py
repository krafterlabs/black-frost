import os
import shutil
import sys

import builder
import machine
import project
import shell


def require_staged_diagrams():
    status = shell.run(
        "git", "status", "--porcelain", "--untracked-files=all", "--", "docs/diagrams", capture_output=True, text=True
    ).stdout
    changed = [line[3:] for line in status.splitlines() if line[1] != " "]
    if changed:
        shell.fail(f"the diagrams changed, stage them and try again: {' '.join(changed)}")


def format_code():
    shell.run(project.ROOT / "tools" / "format.sh")


def everything():
    machine.setup(["build", "web", "check"])
    format_code()
    check(False)


def test():
    shell.run(sys.executable, "-B", "-m", "unittest", "discover", "-q", "-s", "tests/tooling")
    builder.build("debug", "mac")
    sdk = project.ROOT / "bin-int" / "tooling" / "sdk"
    builder.package_engine("debug", sdk)
    builder.build_tool("debug", sdk)
    game = project.ROOT / "bin-int" / "tooling" / "jetFighter"
    shutil.rmtree(game, ignore_errors=True)
    shutil.copytree(project.ROOT / "games" / "jetFighter", game, ignore=shutil.ignore_patterns("build", "dist"))
    shell.run(sdk / "bin" / "bfrostTool", "test", game)


def check(quick):
    scripts = project.ROOT / "tools"
    shell.run(sys.executable, scripts / "rules.py")
    test()
    shell.run(sys.executable, scripts / "diagrams.py")
    if quick and not os.environ.get("CI"):
        require_staged_diagrams()

    shell.run(scripts / "lint.sh")
    if quick:
        return
    for config in ("release", "dist"):
        builder.build(config, "mac")
    for config in ("debug", "dist"):
        builder.build(config, "web")
    shell.run(scripts / "lint.sh", "web", env=shell.environment())
