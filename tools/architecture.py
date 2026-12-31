import json
import pathlib
import re
import sys

import drawing
from drawing import outside_braces

ROOT = pathlib.Path.cwd()
NOTES = "docs/architecture/notes.json"
PICTURES = "docs/architecture/pictures.json"
CATALOGUE = "docs/architecture/classes.md"
DIAGRAMS = "docs/diagrams"
COMMAND = "python3 tools/architecture.py"
TYPE = re.compile(
    r"\b(class|struct|enum\s+class|enum)\s+(?:\[\[[^\]]*\]\]\s*)?([A-Za-z_]\w*)\s*(?:final\s*)?(:\s*[^;{()]+)?\{"
)
GROUPS = {
    "core": ("Core layer", ["base", "math", "platform"]),
    "systems": ("Systems layer", ["renderer", "world", "audio", "assets"]),
    "application": ("Application layer, runtime and editor", ["application", "runtime", "editor"]),
    "adapter": ("Adapters", ["raylib adapter"]),
    "tooling": ("Tooling: bfrostTool", ["tooling assets", "tooling package"]),
    "game-rules": ("Game rules", ["game", "game flight", "game combat", "game race", "game play"]),
    "game-view": ("Game view and sound", ["game view"]),
    "game-tests": ("Game test doubles", ["game tests"]),
}
LEGEND = [
    ("core", "core"),
    ("systems", "systems"),
    ("application", "application"),
    ("runtime", "runtime"),
    ("adapter", "adapter"),
    ("tooling", "tooling"),
    ("game", "game"),
    ("ghost", "dashed: drawn elsewhere, or not built"),
]


class Kind:
    def __init__(self, path, module, word, name, bases, body):
        self.path, self.module, self.word, self.name, self.bases, self.body = path, module, word, name, bases, body
        self.members = []


def clean(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"(?m)^[ \t]*#(?:.*\\\n)*.*$", "", text)
    pattern = r'("(?:\\.|[^"\\\n])*"|(?<![0-9A-Fa-f])\'(?:\\.|[^\'\\\n])*\')|//[^\n]*'
    return re.sub(pattern, lambda match: '""' if match[1] else "", text)


def closing(text, opening):
    depth = 0
    for position in range(opening, len(text)):
        depth += {"{": 1, "}": -1}.get(text[position], 0)
        if depth == 0:
            return position
    return len(text)


def members(word, name, body):
    if word.startswith("enum"):
        return [part.split("=")[0].strip() for part in body.split(",") if part.strip()]
    public, found = word == "struct", []
    for statement in outside_braces(TYPE.sub("{", body)).split(";"):
        parts = re.split(r"\b(public|private|protected):(?!:)", statement)
        if len(parts) > 1:
            public, statement = parts[-2] == "public", parts[-1]
        statement = re.sub(r"\[\[.*?\]\]|\btemplate\s*<[^>]*>", "", statement).strip()
        if not public or not statement or statement.startswith(("using ", "friend ", "static_assert")):
            continue
        if re.search(r"\boperator\b", statement):
            continue
        head = statement.split("=")[0]
        call = re.search(r"(~?\w+)\s*\(", head)
        if call:
            if call[1] != name.split("::")[-1] and not call[1].startswith("~"):
                found.append(f"{call[1]}()")
        elif field := re.search(r"(\w+)\s*(\[[^\]]*\])?\s*$", head):
            if field[1] not in {"public", "private", "protected", "class", "struct"}:
                found.append(field[1])
    return list(dict.fromkeys(found))


def parse_types(path, module, text):
    code, found, spans = clean(text), [], []
    for match in TYPE.finditer(code):
        opening = match.end() - 1
        end = closing(code, opening)
        outer = [name for start, stop, name in spans if start < opening < stop]
        name = f"{outer[-1]}::{match[2]}" if outer else match[2]
        spans.append((opening, end, name))
        bases = [
            re.sub(r"<.*", "", base.split()[-1]).split("::")[-1]
            for base in (match[3] or "").lstrip(":").split(",")
            if base.strip() and not match[1].startswith("enum")
        ]
        kind = Kind(path, module, " ".join(match[1].split()), name, bases, code[opening + 1 : end])
        kind.members = members(kind.word, name, kind.body)
        found.append(kind)
    return found


def free_functions(text):
    code = clean(text)
    while match := TYPE.search(code):
        code = code[: match.start()] + ";" + code[closing(code, match.end() - 1) + 1 :]
    while match := re.search(r"\bnamespace\b[\w:\s]*\{", code):
        end = closing(code, match.end() - 1)
        code = code[: match.start()] + ";" + code[match.end() : end] + ";" + code[end + 1 :]
    found = []
    for statement in outside_braces(code).split(";"):
        statement = re.sub(r"\[\[.*?\]\]|\btemplate\s*<[^>]*>", "", statement).strip(" \n}")
        call = re.match(r"(?:[\w:<>,*&]+\s+)+[*&]?(\w+)\s*\(", statement)
        if call:
            found.append(call[1])
    return list(dict.fromkeys(found))


def module_of(path):
    parts = path.parts
    if parts[:2] == ("source", "engine"):
        return parts[2] if parts[2] == "application" else parts[3]
    if parts[1] == "adapters":
        return f"{parts[2]} adapter"
    if parts[1] in {"runtime", "editor"}:
        return parts[1]
    if parts[1] == "tooling":
        return "tooling package" if parts[2] == "cli" else f"tooling {parts[2]}"
    if parts[2] == "tests":
        return "game tests"
    if len(parts) <= 4:
        return "game"
    return "game play" if parts[3] == "game" else f"game {parts[3]}"


def sources(root):
    found = {}
    for folder in ("source", "games"):
        for path in sorted((root / folder).rglob("*")):
            if path.suffix in {".h", ".cpp"} and not {"build", "dist"} & set(path.relative_to(root).parts):
                relative = path.relative_to(root)
                if not (
                    relative.parts[0] == "games" and relative.parts[2] == "tests" and path.name.endswith("Test.cpp")
                ):
                    found[relative] = path.read_text("utf-8", "replace")
    return found


def seen_by(texts):
    included = {
        path: [
            other
            for name in re.findall(r'(?m)^\s*#include [<"]([^">]+)[">]', text)
            for other in texts
            if f"/{other.as_posix()}".endswith(f"/{name}")
        ]
        for path, text in texts.items()
    }
    found = {}
    for path in texts:
        seen, waiting = set(), [path]
        while waiting:
            for other in included[waiting.pop()]:
                if other not in seen:
                    seen.add(other)
                    waiting.append(other)
        found[path] = seen
    return found


def users(kind, texts, sees):
    short = kind.name.split("::")[-1]
    word = re.compile(rf"\b{short}\b(?!\s*\()")
    own = pathlib.Path(kind.path).stem
    if "::" in kind.name or kind.path.suffix == ".cpp":
        return []
    return sorted(
        {
            path.stem
            for path, text in texts.items()
            if path.stem != own and kind.path in sees[path] and word.search(clean(text))
        }
    )


def depends(root):
    text = (root / "cmake/engine.cmake").read_text("utf-8")
    found = {}
    for name, rest in re.findall(r"(?m)^bfrost_add_module\((\w+) LAYER \w+([^)]*)\)", text):
        listed = re.search(r"(?<!_)DEPENDS ((?:[a-z]+\s?)+)", rest)
        found[name] = listed[1].split() if listed else []
    for target, rest in re.findall(r"target_link_libraries\((bfrost_\w+)([^)]*\)?[^)]*)\)", text):
        name = "raylib adapter" if target == "bfrost_raylib" else target.removeprefix("bfrost_")
        uses = ["raylib adapter" if used == "raylib" else used for used in re.findall(r"bfrost::(\w+)", rest)]
        found[name] = sorted({*found.get(name, []), *uses})
    return found


def described(kinds, headers, notes):
    wanted = {(kind.module, kind.name) for kind in kinds}
    given = {(module, name) for module, entries in notes["types"].items() for name in entries}
    for module, name in sorted(wanted - given):
        yield f"{NOTES}: describe {module} {name}"
    for module, name in sorted(given - wanted):
        yield f"{NOTES}: {module} {name} is not in the code"
    for path in sorted(set(headers) - set(notes["headers"])):
        yield f"{NOTES}: describe the functions of {path}"
    for path in sorted(set(notes["headers"]) - set(headers)):
        yield f"{NOTES}: {path} declares no functions now"
    for module in sorted({kind.module for kind in kinds} - set(notes["modules"])):
        yield f"{NOTES}: describe module {module}"
    grouped = {module for _, modules in GROUPS.values() for module in modules}
    for module in sorted({kind.module for kind in kinds} - grouped):
        yield f"tools/architecture.py: put module {module} in a group"


def called(pictures, root):
    for sequence in pictures["sequences"]:
        for step in sequence["steps"]:
            if len(step) < 5:
                continue
            path = root / step[3]
            if not path.is_file() or not re.search(rf"\b{step[4]}\b", path.read_text("utf-8", "replace")):
                yield f"{PICTURES}: {sequence['file']} names {step[4]}, which {step[3]} does not hold"


def cell(text):
    return text.replace("|", "\\|")


def catalogue(kinds, headers, texts, notes):
    sees = seen_by(texts)
    lines = [
        "---",
        'title: "Every class, struct and interface"',
        'description: "What each type and free function in source/ and games/ is for, and who uses it."',
        f"updatedAt: {notes['updatedAt']}",
        "---",
        "",
        "# Every class, struct and interface",
        "",
        "> **Context**: Generated from the code and `notes.json` by `tools/architecture.py`. Do not edit this file. "
        "Up: [architecture](../architecture.md).",
        "",
        f"{len(kinds)} types in {len({kind.module for kind in kinds})} modules. "
        '"Used by" lists the other files that name the type; "own files" means only its own header and source.',
    ]
    for stem, (title, modules) in GROUPS.items():
        inside = [kind for kind in kinds if kind.module in modules]
        functions = {path: names for path, names in headers.items() if module_of(pathlib.Path(path)) in modules}
        if not inside and not functions:
            continue
        lines += ["", f"## {title}", ""]
        if inside:
            lines += [f"![Classes: {title}](../diagrams/classes-{stem}.svg)", ""]
            lines += [f"Edit: [`classes-{stem}.drawio`](../diagrams/classes-{stem}.drawio)"]
        for module in modules:
            own = sorted((kind for kind in inside if kind.module == module), key=lambda kind: kind.name)
            if own:
                lines += ["", f"### {module}", "", cell(notes["modules"].get(module, {}).get("why", "")), ""]
                lines += ["| Type | Why it exists | What it does | Used by |", "|---|---|---|---|"]
            for kind in own:
                why, does = notes["types"].get(module, {}).get(kind.name, ["", ""])
                found = users(kind, texts, sees)
                by = ", ".join(found[:5]) + (f" and {len(found) - 5} more" if len(found) > 5 else "")
                word = "interface" if re.search(r"\bvirtual\b[^;{]*=\s*0", kind.body) else kind.word
                link = f"[`{kind.name}`](../../{kind.path.as_posix()})"
                lines.append(f"| {link}<br>{word} | {cell(why)} | {cell(does)} | {by or 'own files'} |")
        if functions:
            lines += ["", f"### Free functions: {title}", "", "| Header | Functions | What they do |", "|---|---|---|"]
            for path, names in sorted(functions.items()):
                listed = ", ".join(f"`{name}`" for name in names)
                link = f"[`{pathlib.Path(path).name}`](../../{path})"
                lines.append(f"| {link} | {listed} | {cell(notes['headers'].get(path, ''))} |")
    return "\n".join(lines) + "\n"


def outputs(root):
    notes = json.loads((root / NOTES).read_text("utf-8"))
    pictures = json.loads((root / PICTURES).read_text("utf-8"))
    texts = sources(root)
    kinds = [kind for path, text in texts.items() for kind in parse_types(path, module_of(path), text)]
    headers = {
        path.as_posix(): names
        for path, text in texts.items()
        if path.suffix == ".h" and (names := free_functions(text))
    }
    errors = [*described(kinds, headers, notes), *called(pictures, root)]
    pages = drawing.pages(GROUPS, LEGEND, kinds, notes, pictures, depends(root))
    files = {CATALOGUE: catalogue(kinds, headers, texts, notes)}
    for name, page in pages.items():
        files[f"{DIAGRAMS}/{name}.svg"] = page.svg()
        files[f"{DIAGRAMS}/{name}.drawio"] = page.drawio()
    return files, errors


def differences(root, files):
    present = {
        path.relative_to(root).as_posix()
        for path in (root / DIAGRAMS).glob("*")
        if path.is_file() and drawing.GENERATOR in path.read_text("utf-8", "replace")
    }
    changed = [
        name
        for name, text in files.items()
        if not (root / name).is_file() or (root / name).read_text("utf-8", "replace") != text
    ]
    return sorted({*changed, *(present - set(files))})


def read(root):
    if not (root / NOTES).is_file():
        return {}, [], []
    try:
        files, errors = outputs(root)
    except (OSError, ValueError, KeyError, TypeError, IndexError) as error:
        return {}, [f"{NOTES} or {PICTURES} not read: {type(error).__name__} {error}"], []
    return files, errors, differences(root, files)


def stale(root=ROOT):
    _, errors, changed = read(root)
    yield from errors
    yield from (f"{name} is stale: run {COMMAND}" for name in changed)


def write(root=ROOT):
    files, _, changed = read(root)
    for name in changed:
        path = root / name
        if name in files:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(files[name], "utf-8")
        else:
            path.unlink()
    return changed


def main():
    changed = write()
    errors = list(stale())
    print("\n".join([*(f"wrote {name}" for name in changed), *errors]) or "architecture: up to date")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
