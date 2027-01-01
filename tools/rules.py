import os
import pathlib
import re
import subprocess
import sys
import urllib.parse

import architecture

SECRETS = (
    r"-----BEGIN [A-Z ]*PRIVATE KEY-----|\bgh[pousr]_[A-Za-z0-9]{36}|\bgithub_pat_\w{60}"
    r"|\bAKIA[0-9A-Z]{16}\b|\bsk-[A-Za-z0-9_-]{32}",
    r"\bxox[abposr]-[A-Za-z0-9-]{10,}",
    r"""(?i)(key|secret|token|password)\w*["']?\s*[:=]\s*["'][^"'\s]{8,}["']""",
)


def prose(text):
    return re.sub(r"`[^`\n]*`", "", re.sub(r"(?ms)^```.*?^```", "", text))


def anchors(path):
    found, seen = set(), {}
    text = re.sub(r"(?ms)^```.*?^```", "", path.read_text("utf-8"))
    for heading in re.findall(r"(?m)^#{1,6} +(.*)$", text):
        slug = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading.strip()).lower()
        slug = re.sub(r"[^\w\- ]", "", slug).replace(" ", "-")
        count = seen.get(slug, 0)
        seen[slug] = count + 1
        found.add(f"{slug}-{count}" if count else slug)
    return found


def front_matter(text):
    match = re.match(r"---\n(.*?)\n---\n", text, re.S)
    return set(re.findall(r"(?m)^(\w+):\s*\S", match[1])) if match else set()


def check(path):
    name = path.as_posix()
    if path.suffix == ".drawio" and not path.with_suffix(".svg").exists():
        yield "diagram has no .svg export"
    try:
        text = path.read_text("utf-8")
    except UnicodeDecodeError:
        return
    if path.suffix not in {".md", ".html"}:
        return
    if name.startswith("docs/") and path.suffix == ".md":
        if missing := {"title", "description", "updatedAt"} - front_matter(text):
            yield f"front matter is missing {', '.join(sorted(missing))}"
        if re.search(r"(?m)^\s*```mermaid", text):
            yield "Mermaid block: use draw.io"
    if name.startswith(".claude/rules/"):
        if "description" not in front_matter(text):
            yield "rule has no description"
    for first, second in re.findall(r'\]\(([^)\s]+)\)|(?:src|href)="([^"]+)"', prose(text)):
        link = first or second
        if re.match(r"[a-z]+:", link):
            continue
        file, _, anchor = urllib.parse.unquote(link).partition("#")
        target = pathlib.Path(os.path.normpath(path.parent / file)) if file else path
        if not target.exists():
            yield f"broken link {link}"
        elif anchor and target.suffix == ".md" and anchor not in anchors(target):
            yield f"broken anchor {link}"


def rule_ids(paths):
    texts = {path: path.read_text("utf-8") for path in paths if path.suffix == ".md" and path.exists()}
    defined = [
        name
        for path, text in texts.items()
        if path.as_posix().startswith(".claude/rules/")
        for name in re.findall(r"(?m)^- \*\*([A-Z]+-\d+) ·", text)
    ]
    for name in sorted({name for name in defined if defined.count(name) > 1}):
        yield f"rule {name} is defined twice"
    prefixes = "|".join(sorted({name.split("-")[0] for name in defined}))
    for path, text in texts.items():
        for name in sorted(set(re.findall(rf"\b(?:{prefixes})-\d+\b", text)) - set(defined)):
            yield f"{path}: no rule {name}"


CAMEL = re.compile(r"[a-z][a-zA-Z0-9]*")
KEBAB = re.compile(r"[a-z0-9]+([-.][a-z0-9]+)*")
NAMED_BY_TOOLS = {
    "README.md",
    "CLAUDE.md",
    "AGENTS.md",
    "CONTRIBUTING.md",
    "SECURITY.md",
    "CHANGELOG.md",
    "SKILL.md",
    "TODO.md",
    "CODEOWNERS",
    "CMakeLists.txt",
    "CMakePresets.json",
    "CMakeUserPresets.json",
    "Makefile",
    "main.cpp",
    "ISSUE_TEMPLATE",
}
JUNK_NAMES = {"utils", "common", "misc", "helpers"}
CONTROL = re.compile(r"\s*(if|for|while|switch|catch)\b")
HEAD_END = re.compile(r"\)\s*((const|noexcept|override|final)\b\s*|->[^;{}]*|:(?!:)[^;{}]*)*$")


def stripped(text):
    pattern = r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|#include <new>'
    return re.sub(pattern, lambda match: "\n" * match[0].count("\n"), text, flags=re.S)


def in_tests(path):
    return bool({"tests", "bench"} & set(path.parts))


def is_cpp(path):
    return path.suffix in {".cpp", ".h"}


def is_source(path):
    return path.suffix in {".cpp", ".h", ".py", ".hlsl", ".cmake"} or path.name == "CMakeLists.txt"


def modules():
    text = pathlib.Path("cmake/engine.cmake").read_text("utf-8")
    found = {}
    for name, rest in re.findall(r"(?m)^bfrost_add_module\((\w+) LAYER \w+([^)]*)\)", text):
        depends, mode = {name}, ""
        for word in rest.split():
            if word in {"DEPENDS", "PUBLIC_DEPENDS", "PRIVATE_DEPENDS", "SOURCES"}:
                mode = word
            elif mode == "DEPENDS":
                depends.add(word)
        found[name] = depends
    return found


def includes(path, text):
    parts = path.parts
    if not is_cpp(path) or parts[:2] != ("source", "engine") or len(parts) < 5:
        return
    known = modules()
    module = parts[2] if parts[2] == "application" else parts[3]
    allowed = known.get(module, {module})
    for name in re.findall(r"(?m)^\s*#include <(\w+)/", text):
        if name in known and name not in allowed:
            yield f"{module} includes {name}, which is not in its DEPENDS"


def file_length(path, text):
    lines = text.splitlines()
    if is_source(path) and len(lines) > 500 and "generated" not in lines[0].lower():
        yield f"{len(lines)} lines, over 500"


def function_length(path, text):
    if not is_cpp(path):
        return
    code, opened, head_start = stripped(text), [], 0
    for position, character in enumerate(code):
        if character in ";{}":
            head = code[head_start:position]
            if character == "{":
                is_function = bool(HEAD_END.search(head)) and not CONTROL.match(head)
                opened.append((position, is_function))
            elif character == "}" and opened:
                start, is_function = opened.pop()
                length = code.count("\n", start, position) + 1
                if is_function and length > 80:
                    yield f"function of {length} lines, over 80"
            head_start = position + 1


def secrets(path, text):
    if path.as_posix().startswith("docs/design/"):
        return
    for pattern in SECRETS:
        for match in re.finditer(pattern, text):
            yield f"line {text.count(chr(10), 0, match.start()) + 1} looks like a secret"


def allocation(path, text):
    name = path.as_posix()
    if not is_cpp(path) or in_tests(path) or "/memory/" in name:
        return
    code = re.sub(r"=\s*delete\b|\boperator\s+(new|delete)\b|(\.|->)free\s*\(", "", stripped(text))
    if match := re.search(r"\b(new|delete)\b|\b(malloc|calloc|realloc|free)\s*\(", code):
        yield f"raw allocation: {match[0].strip('( ')}"


def block_spacing(path, text):
    if not is_cpp(path):
        return
    lines = stripped(text).split("\n")
    for number, (line, after) in enumerate(zip(lines, lines[1:]), 1):
        closes = re.fullmatch(r"\s*\}[\s)\];,]*", line)
        if closes and after.strip() and not re.match(r"\s*([})\],.#?:&|]|else\b)", after):
            yield f"{number}: no empty line after a closing brace (CLS-20)"


def shared_ownership(path, text):
    name = path.as_posix()
    if not is_cpp(path) or name.startswith(("source/editor/", "source/tools/")) or "base/src/log/" in name:
        return
    if name.startswith(
        (
            "source/adapters/",
            "source/engine/",
            "source/runtime/",
            "samples/",
            "games/",
            "src/",
        )
    ):
        if re.search(r"\b(shared_ptr|weak_ptr)\b", stripped(text)):
            yield "shared ownership"


def adapter_reach(path, text):
    name = path.as_posix()
    if is_cpp(path) and not name.startswith("source/editor/"):
        if re.search(r"(?m)^\s*#\s*include\s*[<\"](?:imgui|ImGuizmo)", text):
            yield "includes Dear ImGui; only source/editor may"

    if not is_cpp(path) or name.startswith(("source/adapters/", "tests/raylib/")):
        return
    if re.search(r"(?m)^\s*#\s*include\s*[<\"](adapters/|raylib\.h|raymath\.h|rlgl\.h)", text):
        yield "includes the adapter or its library; call the engine"
    if re.search(r"\braylib::", stripped(text)):
        yield "names the adapter; call the engine"


def threads(path, text):
    if is_cpp(path) and not path.as_posix().startswith("source/engine/core/jobs/"):
        if re.search(r"\bstd::(thread|async)\b|\.detach\(\)", stripped(text)):
            yield "a thread outside jobs"


def output(path, text):
    name = path.as_posix()
    if not is_cpp(path) or in_tests(path) or name.startswith("source/tools/"):
        return
    if name.endswith("base/src/assert.cpp") or "base/src/log/" in name:
        return
    if re.search(r"\b(printf|fprintf|puts)\s*\(|\bstd::(cout|cerr)\b", stripped(text)):
        yield "prints directly; log instead"


def names(path, text):
    if path.parts[0].startswith(".") or path.parts[:4] == (
        "docs",
        "design",
        "assets",
        "appIcons",
    ):
        return
    for index, part in enumerate(path.parts):
        if part.startswith((".", "__")) or part in NAMED_BY_TOOLS or "assetsSrc" in path.parts[:index]:
            continue
        is_file = index == len(path.parts) - 1
        suffix = pathlib.Path(part).suffix
        stem = part[: len(part) - len(suffix)] if suffix else part
        if not is_file or suffix in {".cmake", ".cpp", ".h", ".hlsl"}:
            if not CAMEL.fullmatch(stem):
                yield f"{part} is not camelCase"
        elif suffix == ".py":
            if not re.fullmatch(r"[a-z0-9_]+", stem):
                yield f"{part} is not snake_case"
        elif not KEBAB.fullmatch(part):
            yield f"{part} is not kebab-case"


def cmake_place(path, text):
    if path.parts[0] in {"samples", "games", "cmake"}:
        return
    if (path.name == "CMakeLists.txt" and len(path.parts) > 1) or path.suffix == ".cmake":
        yield "CMake files live at the root or in cmake/"


def game_build_reach(path, text):
    if path.suffix != ".cmake" and path.name != "CMakeLists.txt":
        return
    if path.parts[0] == "games" or path.parts[:2] == ("cmake", "game"):
        return
    if re.search(r"(cmake|CMAKE_CURRENT_(LIST|SOURCE)_DIR\})/game\b", text):
        yield "engine CMake reaches into cmake/game/"


def job_names(path, text):
    for part in path.parts:
        if pathlib.Path(part).stem in JUNK_NAMES and "shaders/common/" not in path.as_posix():
            yield f"{part} names no job"


def headers(path, text):
    if path.suffix != ".h":
        return
    if re.search(r"\busing\s+namespace\b", stripped(text)):
        yield "using namespace in a header"
    if "include" in path.parts:
        for name in re.findall(r"(?m)^\s*#include <([^>]+)>", text):
            if ("/" in name or name.endswith(".h")) and not name.startswith(
                tuple(f"{folder}/" for folder in [*modules(), "glm"])
            ):
                yield f"public header includes {name}"


INTERNAL_HEADERS = {
    "base/assert.h",
    "platform/mainLoop.h",
}


def umbrella(path, text):
    if path.as_posix() != "source/engine/application/include/engine.h":
        return
    for header in sorted(pathlib.Path("source/engine").rglob("include/**/*.h")):
        name = header.as_posix().split("/include/")[1]
        if name != "engine.h" and name not in INTERNAL_HEADERS and f"<{name}>" not in text:
            yield f"engine.h does not include {name}"


UNPINNED = {
    "workflows": r"(?m)^\s*(?:- +)?uses: +(?!\./)(?![^\s@]+@[0-9a-f]{40}(?!\S))(\S+)",
    "Dockerfile": r"(?m)^FROM +(?!\S+@sha256:[0-9a-f]{64}(?!\S))(\S+)",
    "devcontainer.json": r'"([\w-]+(?:\.[\w-]+)+/(?![^"]*@sha256:[0-9a-f]{64}")[^"]*)"\s*:\s*\{',
}


def pinned(path, text):
    kind = path.parent.name if path.parent.name == "workflows" else path.name
    if path.parts[0] in {".github", ".devcontainer"} and kind in UNPINNED:
        for name in re.findall(UNPINNED[kind], text):
            yield f"{name} is not pinned by hash"


FAKE = "abcd" + "efgh1234"
RULES = {
    umbrella: ("source/engine/application/include/engine.h", "#pragma once\n"),
    includes: (
        "source/engine/core/base/src/planted.cpp",
        "#include <math/types/types.h>\n",
    ),
    file_length: ("source/long.cpp", "int x;\n" * 501),
    function_length: ("source/long.cpp", "void Long() {\n" + "    x();\n" * 80 + "}\n"),
    secrets: ("source/planted.cpp", f'const auto api_key = "{FAKE}";\n'),
    allocation: ("source/planted.cpp", "int* x = new int;\n"),
    block_spacing: ("source/planted.cpp", "if (a) {\n}\nrun();\n"),
    shared_ownership: (
        "source/engine/core/base/src/planted.cpp",
        "std::shared_ptr<int> x;\n",
    ),
    adapter_reach: ("source/planted.cpp", "#include <raylib.h>\n"),
    threads: ("source/planted.cpp", "std::thread worker;\n"),
    output: ("source/planted.cpp", 'std::printf("x");\n'),
    names: ("source/Bad_Name.cpp", ""),
    cmake_place: ("source/engine/CMakeLists.txt", ""),
    job_names: ("source/utils/a.cpp", ""),
    game_build_reach: ("cmake/engine.cmake", "include(cmake/game/tool.cmake)\n"),
    headers: ("source/planted.h", "using namespace std;\n"),
    pinned: (".devcontainer/Dockerfile", "FROM ubuntu:24.04\n"),
}


def broken_rules():
    for rule, (path, text) in RULES.items():
        if not list(rule(pathlib.Path(path), text)):
            yield f"the {rule.__name__} rule misses its planted fault"


def code_rules(paths):
    for path in paths:
        if path.parts[0] == "vendor" or not path.is_file():
            continue
        try:
            text = path.read_text("utf-8")
        except UnicodeDecodeError:
            text = ""
        for rule in RULES:
            for error in rule(path, text):
                yield f"{path}: {error}"


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, text=True).stdout


def third_party():
    for line in git("ls-files", "-s", "-z", "--", "vendor").split("\0"):
        if not line:
            continue
        info, path = line.split("\t", 1)
        if not info.startswith("160000"):
            yield f"{path}: vendor/ holds git submodules only"
            continue
        key = f"submodule.{path}.shallow"
        if git("config", "-f", ".gitmodules", "--get", key).strip() != "true":
            yield f"{path}: set shallow = true in .gitmodules"
    for path in [
        pathlib.Path("CMakeLists.txt"),
        *pathlib.Path("cmake").glob("*.cmake"),
    ]:
        if re.search(
            r"(?i)fetchcontent|externalproject|file\(\s*download",
            path.read_text("utf-8"),
        ):
            yield f"{path}: third-party code comes from vendor/, not a download"


def main():
    listed = subprocess.run(
        ["git", "ls-files", "-z", "-co", "--exclude-standard"],
        check=True,
        capture_output=True,
        text=True,
    )
    paths = [pathlib.Path(name) for name in listed.stdout.split("\0") if name]
    errors = [f"{path}: {error}" for path in paths if path.is_file() for error in check(path)]
    errors += rule_ids(paths)
    errors += third_party()
    errors += broken_rules()
    errors += code_rules(paths)
    errors += architecture.stale(pathlib.Path.cwd())
    print("\n".join(errors) or f"{len(paths)} files, all checks passed")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
