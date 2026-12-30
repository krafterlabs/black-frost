import os
import re
import shutil
import subprocess

import builder
import project


def submodules():
    status = project.run("git", "submodule", "status", capture_output=True, text=True).stdout.splitlines()
    missing = [line.split()[1] for line in status if line.startswith("-")]
    if missing:
        project.run("git", "submodule", "update", "--init", "--depth", "1", "--", *missing)
    for line in status:
        if line.startswith("+"):
            print(f"warning: {line.split()[1]} is not at its pinned commit")


def search_path():
    return os.environ.get("PATH", "") + os.pathsep + project.LLVM


def check_versions(jobs):
    for job in sorted(jobs):
        for tool in project.TOOLS[job]:
            pinned = project.VERSIONS.get(tool)
            program = "emcc" if tool == "emcmake" else tool
            found = shutil.which(program, path=search_path())
            if not pinned or not found:
                continue
            flag = "-V" if tool == "dot" else "--version"
            result = subprocess.run([found, flag], capture_output=True, text=True, env=project.environment())
            match = re.search(r"\d+\.\d+\.\d+", result.stdout + result.stderr)
            version = match[0] if match else "unknown"
            if version != pinned:
                print(f"warning: {program} is {version}, pinned {pinned}", flush=True)


def setup(jobs):
    submodules()
    project.run("git", "config", "core.hooksPath", ".githooks")
    jobs = {"build", *jobs}
    missing = [
        package
        for job in sorted(jobs)
        for tool, package in project.TOOLS[job].items()
        if not shutil.which(tool, path=search_path())
    ]
    if missing:
        if not shutil.which("brew"):
            project.fail(f"install these yourself, there is no Homebrew here: {' '.join(missing)}")
        project.run("brew", "install", *missing, env=dict(os.environ, HOMEBREW_NO_ANALYTICS="1"))
    check_versions(jobs)
    for job, target in (("build", "mac"), ("web", "web")):
        if job in jobs:
            builder.generate("debug", target)
    print("ready: make build")
