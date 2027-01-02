import hashlib
import os
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

import builder
import project
import runner

VERSION_LINE = re.compile(r"(project\(bfrost VERSION )(\d+\.\d+\.\d+)")
TITLE = re.compile(r"(\w+)(?:\(([^)]*)\))?(!?): (.+)")
SECTIONS = {"breaking": "Breaking", "feat": "Added", "fix": "Fixed", "perf": "Faster"}
COMMENT = re.compile(r"/\*(?:[^*]|\*(?!/))*\*/|(?:^[ \t]*//[^\n]*\n)+", re.M)
LICENCE = re.compile(r"(?i)copyright \(c\)|licen[cs]e|public domain|permission is hereby")
DEBUG_SECTIONS = (b".debug_info", b"__debug_info")


def version(root=None):
    found = VERSION_LINE.search(((root or project.ROOT) / "CMakeLists.txt").read_text("utf-8"))
    if not found:
        project.fail("CMakeLists.txt names no version")
    return found[2]


def require_tag(tag, number):
    if tag != f"v{number}":
        project.fail(f"tag '{tag}' does not match version {number}: expected v{number}")


def next_version(current, part):
    numbers = [int(number) for number in current.split(".")]
    names = ("major", "minor", "patch")
    if part in names:
        at = names.index(part)
        return ".".join(map(str, [*numbers[:at], numbers[at] + 1, *[0] * (2 - at)]))
    if not re.fullmatch(r"\d+\.\d+\.\d+", part) or [int(number) for number in part.split(".")] <= numbers:
        project.fail(f"give major, minor, patch or a version above {current}")
    return part


def notes(number, titles):
    grouped = {key: [] for key in SECTIONS}
    for title in titles:
        found = TITLE.fullmatch(title)
        if not found:
            continue
        kind, scope, breaking, text = found.groups()
        section = "breaking" if breaking else kind
        if section in grouped:
            grouped[section].append(f"- {scope}: {text}" if scope else f"- {text}")
    parts = [f"## {number}"]
    for key, lines in grouped.items():
        if lines:
            parts += [f"### {SECTIONS[key]}", "\n".join(lines)]
    return "\n\n".join(parts) + "\n"


def titles_since(root):
    def git(*words):
        return subprocess.run(["git", *words], cwd=root, capture_output=True, text=True).stdout.strip()

    last = git("describe", "--tags", "--abbrev=0", "--match", "v*")
    return git("log", "--format=%s", f"{last}..HEAD" if last else "HEAD").splitlines()


def bump(root, part, titles):
    current = version(root)
    number = next_version(current, part)
    cmake = root / "CMakeLists.txt"
    cmake.write_text(VERSION_LINE.sub(rf"\g<1>{number}", cmake.read_text("utf-8")), "utf-8")
    for manifest in root.glob("games/*/game.json"):
        text = manifest.read_text("utf-8")
        manifest.write_text(text.replace(f'"engine": "{current}"', f'"engine": "{number}"'), "utf-8")
    changelog = root / "CHANGELOG.md"
    text = changelog.read_text("utf-8")
    at = text.find("\n## ") + 1 or len(text)
    changelog.write_text(f"{text[:at]}{notes(number, titles)}\n{text[at:]}", "utf-8")
    return number


def embedded_licences(folder):
    found = []
    for path in sorted(folder.iterdir()):
        if path.suffix not in {".h", ".c"}:
            continue
        comments = COMMENT.findall(path.read_text("utf-8", errors="replace"))
        licences = [comment for comment in comments if LICENCE.search(comment)]
        if licences:
            found.append(f"==== {path.name} ====\n" + "\n".join(licences))
    return "\n\n".join(found) + "\n"


def require_clean(stage, source):
    for path in sorted(stage.rglob("*")):
        if not path.is_file():
            continue
        name = path.relative_to(stage)
        is_template = name.parts[:2] == ("game", "template")
        if not is_template and (path.name.endswith("Test.cpp") or path.name.startswith("bfrost_test")):
            project.fail(f"a test would ship: {name}")
        body = path.read_bytes()
        if any(section in body for section in DEBUG_SECTIONS):
            project.fail(f"debug symbols would ship: {name}")
        if str(source).encode() in body:
            project.fail(f"a path of this machine would ship: {name} (move bin-int/ away and build again)")


def strip_debug(stage):
    flag = "-S" if sys.platform == "darwin" else "--strip-debug"
    programs = [path for path in (stage / "bin").iterdir() if path.name != "bfrostEdit"]
    libraries = [path for path in (stage / "debug").rglob("*") if path.suffix in (".a", ".so", ".dylib")]
    for path in [*sorted(libraries), *programs]:
        project.run("strip", flag, path)


def pack(stage, out):
    out.mkdir(parents=True, exist_ok=True)
    archive = out / f"{stage.name}.tar.gz"
    with tarfile.open(archive, "w:gz") as packed:
        packed.add(stage, arcname=stage.name)
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    (out / f"{archive.name}.sha256").write_text(f"{digest}  {archive.name}\n", "utf-8")
    return archive


def stage_sdk(stage, number):
    sdk = project.ROOT / "build" / "sdk"
    shutil.rmtree(stage, ignore_errors=True)
    shutil.copytree(sdk, stage, ignore=shutil.ignore_patterns("bfrostHub"))
    shutil.copy2(project.ROOT / "tools" / "editor.py", stage / "bin" / "bfrostEdit")
    shutil.copy2(project.ROOT / "tools" / "install.sh", stage / "install.sh")
    shutil.copy2(project.ROOT / "tools" / "install.txt", stage / "INSTALL.txt")
    for source, target in runner.editor_sources().items():
        if source.is_file() and source.name != "editorUser.ini":
            (stage / "share" / "editor" / target).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, stage / "share" / "editor" / target)
    vendor = project.ROOT / "vendor"
    external = embedded_licences(vendor / "raylib" / "src" / "external")
    inside_imgui = "".join(
        f"==== {path.name} ====\n" + "\n".join(c for c in COMMENT.findall(path.read_text("utf-8")) if LICENCE.search(c))
        for path in sorted((vendor / "imgui").glob("imstb_*.h"))
    )
    for config in project.CONFIGS:
        licences = stage / config / "licenses"
        (licences / "raylib-external.txt").write_text(external, "utf-8")
        (licences / "imgui-embedded.txt").write_text(inside_imgui + "\n", "utf-8")
        shutil.copy2(vendor / "doctest" / "LICENSE.txt", licences / "doctest.txt")
    commit = project.run("git", "rev-parse", "--short=12", "HEAD", capture_output=True, text=True).stdout.strip()
    compiler = subprocess.run(
        [project.environment().get("CXX", "c++"), "--version"], capture_output=True, text=True
    ).stdout.splitlines()[0]
    (stage / "VERSION").write_text(f"{number}\ncommit {commit}\ncompiler {compiler}\n", "utf-8")


def archive(tag):
    number = version()
    if tag is not None:
        require_tag(tag, number)
    os.environ["BFROST_ARCHIVE"] = "1"
    builder.install()
    system = "macos" if sys.platform == "darwin" else "linux"
    stage = project.ROOT / "build" / "archive" / f"blackfrost-{number}-{system}-{platform.machine()}"
    stage_sdk(stage, number)
    strip_debug(stage)
    require_clean(stage, project.ROOT)
    made = pack(stage, project.ROOT / "build" / "archive")
    print(f"made {made.relative_to(project.ROOT)}")


def smoke(made):
    made = Path(made).resolve()
    number = version()
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder).resolve()

        def run(*command, **options):
            return project.run(*command, cwd=root, **options)

        run("tar", "-xzf", made)
        engine = root / "engine"
        run("sh", root / made.name.removesuffix(".tar.gz") / "install.sh", engine)
        tool = engine / "bin" / "bfrostTool"
        said = run(tool, "--version", capture_output=True, text=True)
        if f"version={number} " not in said.stdout + said.stderr:
            project.fail(f"the installed tool does not report {number}")
        game = root / "myGame"
        run(tool, "new", game)
        run(tool, "test", game)
        run(tool, "test", game, "--config", "release")
        run(tool, "package", game)
        if not (game / "dist" / "MyGame.app" / "Contents" / "MacOS" / "MyGame").is_file():
            project.fail("the installed engine packaged no program")
        run(sys.executable, engine / "bin" / "bfrostEdit", game, "--no-open")
    print(f"smoke test passed for {made.name}")
