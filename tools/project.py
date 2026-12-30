import os
import platform
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CONFIGS = ("debug", "release", "dist")
PLATFORMS = ("mac", "web")
TOOLS = {
    "build": {"cmake": "cmake", "ninja": "ninja", "glslang": "glslang", "spirv-cross": "spirv-cross"},
    "web": {"emcmake": "emscripten"},
    "check": {
        "clang-tidy": "llvm",
        "shellcheck": "shellcheck",
        "actionlint": "actionlint",
        "clang-uml": "clang-uml",
        "dot": "graphviz",
        "black": "black",
        "shfmt": "shfmt",
    },
}
VERSIONS = {
    "cmake": "4.5.2",
    "ninja": "1.13.2",
    "glslang": "16.7.0",
    "emcmake": "7.0.5",
    "shellcheck": "0.12.0",
    "actionlint": "1.7.12",
    "shfmt": "3.15.0",
    "black": "24.10.0",
    "clang-uml": "0.7.0",
    "dot": "16.1.2",
}
OUTPUTS = ("bin", "bin-int", "build")
LLVM = os.pathsep.join(("/opt/homebrew/opt/llvm/bin", "/usr/local/opt/llvm/bin"))


def output_name(config, target):
    system = "web-wasm32" if target == "web" else f"macos-{platform.machine()}"
    return f"{config.title()}-{system}"


def fail(message):
    sys.exit(f"bfrost: {message}")


def run(*command, cwd=None, **options):
    return subprocess.run([str(part) for part in command], cwd=cwd or ROOT, check=True, **options)


def environment():
    values = dict(os.environ)
    homebrew = Path("/opt/homebrew/bin/python3")
    values.setdefault("EMSDK_PYTHON", str(homebrew) if homebrew.exists() else "python3")
    return values
