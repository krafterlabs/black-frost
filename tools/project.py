import os
import platform
from pathlib import Path

import shell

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
OUTPUTS = ("bin", "bin-int", "build")
LLVM = os.pathsep.join(("/opt/homebrew/opt/llvm/bin", "/usr/local/opt/llvm/bin"))


def output_name(config, target):
    system = "web-wasm32" if target == "web" else f"macos-{platform.machine()}"
    return f"{config.title()}-{system}"
