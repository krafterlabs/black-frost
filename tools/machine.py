import os
import shutil

import builder
import project
import shell


def submodules():
    status = shell.run("git", "submodule", "status", capture_output=True, text=True).stdout.splitlines()
    missing = [line.split()[1] for line in status if line.startswith("-")]
    if missing:
        shell.run("git", "submodule", "update", "--init", "--depth", "1", "--", *missing)
    for line in status:
        if line.startswith("+"):
            print(f"warning: {line.split()[1]} is not at its pinned commit")


def setup(jobs):
    submodules()
    shell.run("git", "config", "core.hooksPath", ".githooks")
    jobs = {"build", *jobs}
    search = os.environ.get("PATH", "") + os.pathsep + project.LLVM
    missing = [
        package
        for job in sorted(jobs)
        for tool, package in project.TOOLS[job].items()
        if not shutil.which(tool, path=search)
    ]
    if missing:
        if not shutil.which("brew"):
            shell.fail(f"install these yourself, there is no Homebrew here: {' '.join(missing)}")
        shell.run("brew", "install", *missing, env=dict(os.environ, HOMEBREW_NO_ANALYTICS="1"))
    for job, target in (("build", "mac"), ("web", "web")):
        if job in jobs:
            builder.generate("debug", target)
    print("ready: make build")
