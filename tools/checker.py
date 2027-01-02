import os
import shutil
import subprocess
import sys

import architecture
import builder
import machine
import project


def format_code():
    project.run(project.ROOT / "tools" / "lint.sh", "format")


def staged_copy():
    local = project.run("git", "rev-parse", "--local-env-vars", stdout=subprocess.PIPE, text=True).stdout.split()
    clean = {name: value for name, value in os.environ.items() if name not in local}
    tree = project.run("git", "write-tree", stdout=subprocess.PIPE, text=True).stdout.strip()
    objects = project.run(
        "git", "rev-parse", "--path-format=absolute", "--git-path", "objects", stdout=subprocess.PIPE, text=True
    ).stdout.strip()
    copy = project.ROOT / "build" / "staged"
    copy.mkdir(parents=True, exist_ok=True)

    def git(*words, folder=copy):
        return project.run("git", *words, cwd=folder, env=clean, stdout=subprocess.PIPE, text=True).stdout

    git("init", "-q")
    (copy / ".git" / "objects" / "info" / "alternates").write_text(f"{objects}\n")
    git("read-tree", "--reset", "-u", tree)
    for name in git("ls-files", "-z", "-o", "--exclude-standard").split("\0"):
        if name and not name.endswith("/"):
            (copy / name).unlink()
    git("config", "submodule.active", ".")
    for entry in git("ls-files", "-s", "-z").split("\0"):
        if not entry.startswith("160000"):
            continue
        info, name = entry.split("\t", 1)
        commit = info.split()[1]
        git("init", "-q", name)
        git("fetch", "-q", "--depth", "1", project.ROOT / name, commit, folder=copy / name)
        git("checkout", "-q", "-f", commit, folder=copy / name)
    return copy, clean


def require_current_architecture(copy):
    changed = architecture.write(copy)
    for name in changed:
        source, target = copy / name, project.ROOT / name
        if source.is_file():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, target)
        else:
            target.unlink(missing_ok=True)
    if changed:
        project.fail(f"the architecture pages were redrawn, stage them and commit again: {' '.join(changed)}")


def check_staged():
    copy, clean = staged_copy()
    require_current_architecture(copy)
    project.run(sys.executable, copy / "bfrost", "check", "--quick", cwd=copy, env=clean)


def everything():
    machine.setup(["build", "web", "check"])
    format_code()
    check(False)


def test():
    project.run(sys.executable, "-B", "-m", "unittest", "discover", "-q", "-s", "tests/tooling")
    builder.build("debug", "mac", tests=True)
    sdk = project.ROOT / "bin-int" / "tooling" / "sdk"
    builder.package_engine("debug", sdk)
    builder.build_tool("debug", sdk, tests=True)
    game = project.ROOT / "bin-int" / "tooling" / "jetFighter"
    shutil.rmtree(game, ignore_errors=True)
    shutil.copytree(project.ROOT / "games" / "jetFighter", game, ignore=shutil.ignore_patterns("build", "dist"))
    project.run(sdk / "bin" / "bfrostTool", "test", game)
    made = project.ROOT / "bin-int" / "tooling" / "newGame"
    shutil.rmtree(made, ignore_errors=True)
    project.run(sdk / "bin" / "bfrostTool", "new", made)
    project.run(sdk / "bin" / "bfrostTool", "test", made)


def check(quick):
    machine.check_versions(["build", "check"] if quick else ["build", "check", "web"])
    scripts = project.ROOT / "tools"
    project.run(sys.executable, scripts / "rules.py")
    test()

    project.run(scripts / "lint.sh")
    if quick:
        return
    for config in ("release", "dist"):
        builder.build(config, "mac", tests=True)
    for config in ("debug", "dist"):
        builder.build(config, "web", tests=True)
    project.run(scripts / "lint.sh", "web", env=project.environment())
