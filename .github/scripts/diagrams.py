"""Draws the code's call and type graphs with clang-uml and Graphviz. Run from the repository root."""

import json
import pathlib
import re
import shutil
import subprocess

ROOT = pathlib.Path.cwd()
WORK = ROOT / "build/diagrams"
OUTPUT = ROOT / "docs/diagrams"
CODE = ["source/engine", "source/runtime", "samples/jetFighter"]
ENTRIES = [
    "main()",
    "bfrost::application::Application::Step(void *)",
    "bfrost::application::Application::Application(std::unique_ptr<platform::Window>,std::unique_ptr<renderer::Renderer>,std::unique_ptr<Game>,f32)",
    "JetFighter::OnStart(bfrost::application::GameContext &)",
    "JetFighter::OnUpdate(bfrost::application::GameContext &,bfrost::f32)",
]
NOISE = ("Log::", "detail::AssertFailed")
COLORS = {
    "samples": "#cfe0ff",
    "application": "#d8efd3",
    "systems": "#efe0fa",
    "core": "#ffe0c2",
    "runtime": "#fff3b0",
}
CREATES = (
    "runtime::Run",
    "application::Application::Application",
    "application::Application::Run",
)
CALLBACKS = [("platform::RunMainLoop", "application::Application::Step")]
DERIVED = [
    ("JetFighter", "application::Game"),
    ("platform::RaylibWindow", "platform::Window"),
    ("renderer::RaylibRenderer", "renderer::Renderer"),
]
ARROWS = {
    "extension": 'arrowhead=empty, label="is a"',
    "composition": 'label="has"',
    "aggregation": 'label="has"',
    "association": 'label="refers to"',
}


def generate():
    database = ROOT / "build/.cache/dev"
    units = [
        entry["file"]
        for entry in json.loads((database / "compile_commands.json").read_text())
        if any(entry["file"].startswith(f"{ROOT / code}/") for code in CODE)
        and "/base/" not in entry["file"]
    ]
    units = [str(pathlib.Path(unit).relative_to(ROOT)) for unit in units]
    shared = {"glob": units, "include": {"paths": CODE}}
    config = {
        "compilation_database_dir": str(database),
        "output_directory": str(WORK),
        "relative_to": str(ROOT),
        "query_driver": ".",
        "diagrams": {
            "types": {
                "type": "class",
                **shared,
                "exclude": {"namespaces": ["std", "glm"]},
            },
            "calls": {
                "type": "sequence",
                **shared,
                "from": [{"function": name} for name in ENTRIES],
            },
        },
    }
    WORK.mkdir(parents=True, exist_ok=True)
    path = ROOT / ".clang-uml"
    path.write_text(json.dumps(config, indent=1))
    try:
        subprocess.run(["clang-uml", "-g", "json", "-q"], check=True)
    finally:
        path.unlink()


def layer(item):
    parts = item.get("source_location", {}).get("file", "").split("/")
    return (
        (parts[2] if parts[1] == "engine" else parts[1])
        if parts[0] == "source"
        else parts[0]
    )


def short(name):
    for noise in ("bfrost::", "(anonymous namespace)::", "(anonymous)::"):
        name = name.replace(noise, "")
    return name.split("(")[0]


def node(key, label, item):
    return f'    "{key}" [label="{label}", fillcolor="{COLORS.get(layer(item), "#ffffff")}"];'


def messages(items):
    for item in items:
        if item.get("type") == "message":
            yield item
        yield from messages(item.get("messages", []))
        yield from messages(item.get("branches", []))


def tidy(label):
    label = re.sub(r"::TypedPool<[^>]*>", "", label)
    return re.sub(r"(.*)::operator$", r"\1 lambda", label)


def calls(data):
    known = {}
    for participant in data["participants"]:
        if "activities" in participant:
            for method in participant["activities"]:
                name = f"{short(participant['full_name'])}::{short(method['name'])}"
                known[method["id"]] = (tidy(name), method)
        else:
            known[participant["id"]] = (
                tidy(short(participant["full_name"])),
                participant,
            )
    edges = dict.fromkeys(
        (
            known[message["from"]["activity_id"]][0],
            known[message["to"]["activity_id"]][0],
        )
        for sequence in data["sequences"]
        for message in messages(sequence.get("messages", []))
        if message["from"]["activity_id"] in known
        and message["to"]["activity_id"] in known
    )
    edges = [edge for edge in edges if not any(end.startswith(NOISE) for end in edge)]
    linked = {end for edge in edges for end in edge}
    labels = {label: item for label, item in known.values() if label in linked}
    jumps = [(a, b, "callback") for a, b in CALLBACKS if a in labels and b in labels]
    for name in labels:
        for derived, parent in DERIVED:
            base = name.replace(f"{derived}::", f"{parent}::")
            if base != name and base in labels:
                jumps.append((base, name, "virtual"))
    yield from (node(label, label, item) for label, item in labels.items())
    yield from (f'    "{a}" -> "{b}";' for a, b in edges)
    yield from (
        f'    "{a}" -> "{b}" [style=dashed, label="{why}"];' for a, b, why in jumps
    )


def types(data):
    known = {item["id"]: item for item in data["elements"]}
    links = [link for link in data["relationships"] if link["type"] in ARROWS]
    for key, item in known.items():
        rows = [field["name"] for field in item.get("members", [])]
        rows += [
            method["name"]
            for method in item.get("methods", [])
            if method.get("access") == "public"
        ]
        rows = [
            row
            for row in dict.fromkeys(rows)
            if not row.startswith(("~", "operator", item["name"]))
        ]
        label = (
            "{"
            + short(item["display_name"])
            + "|"
            + "".join(f"{row}\\l" for row in rows)
            + "}"
        )
        yield node(key, label.replace("<", "\\<").replace(">", "\\>"), item)
    for link in links:
        if link["source"] in known and link["destination"] in known:
            yield f'    "{link["source"]}" -> "{link["destination"]}" [{ARROWS[link["type"]]}];'


def flow(data, root):
    names, layers, children = {}, {}, {}
    for participant in data["participants"]:
        for method in participant.get("activities", [participant]):
            name = short(participant["full_name"])
            if method is not participant:
                name = f"{name}::{short(method['name'])}"
            names[method["id"]] = tidy(name)
            layers[tidy(name)] = layer(participant)
    for sequence in data["sequences"]:
        for message in messages(sequence.get("messages", [])):
            ends = message["from"]["activity_id"], message["to"]["activity_id"]
            if all(end in names for end in ends):
                children.setdefault(names[ends[0]], {})[names[ends[1]]] = None
    for derived, parent in DERIVED:
        for name in list(layers):
            if name.startswith(f"{derived}::"):
                base = name.replace(f"{derived}::", f"{parent}::")
                children.setdefault(base, {})[name] = None

    caller, constructor, following = CREATES
    order = list(children.get(caller, {}))
    if following in order and constructor in layers:
        order.insert(order.index(following), constructor)
        children[caller] = dict.fromkeys(order)

    def steps(name, seen):
        for child in children.get(name, {}):
            if child.startswith(NOISE) or child in seen:
                continue
            if "lambda" in child:
                yield from steps(child, {*seen, child})
            else:
                yield child

    def walk(name, seen):
        yield f'    "{name}" [label="{name}", fillcolor="{COLORS.get(layers.get(name), "#ffffff")}"];'
        if layers.get(name) in {"samples", "runtime", "application"}:
            for number, child in enumerate(dict.fromkeys(steps(name, seen)), 1):
                yield f'    "{name}" -> "{child}" [label="{number}"];'
                yield from walk(child, {*seen, child})

    yield from dict.fromkeys(walk(root, {root}))


def modules(data):
    text = (ROOT / "cmake/engine.cmake").read_text()
    for name, level, rest in re.findall(
        r"(?m)^bfrost_add_module\((\w+) LAYER (\w+)([^)]*)\)", text
    ):
        yield f'    "{name}" [fillcolor="{COLORS.get(level, "#ffffff")}"];'
        depends = re.search(r" DEPENDS ((?:[a-z]+ ?)+)", rest)
        yield from (
            f'    "{name}" -> "{other}";'
            for other in (depends[1].split() if depends else [])
        )
    yield f'    "runtime" [fillcolor="{COLORS["runtime"]}"];'
    yield f'    "jetFighter" [fillcolor="{COLORS["samples"]}"];'
    yield '    "runtime" -> "application"; "runtime" -> "base"; "jetFighter" -> "runtime";'


def draw(name, stem, title, shape, direction, body):
    data = json.loads((WORK / f"{name}.json").read_text())
    text = [
        "digraph G {",
        f'    graph [rankdir={direction}, ordering=out, nodesep=0.2, labelloc=t, fontname="Helvetica", label="{title}"];',
        f'    node [shape={shape}, style="rounded,filled", fontname="Helvetica", fontsize=12];',
        '    edge [fontname="Helvetica", fontsize=10];',
        *body(data),
        "}",
    ]
    subprocess.run(
        ["dot", "-Tsvg", "-o", OUTPUT / f"{stem}.svg"],
        input="\n".join(text),
        text=True,
        check=True,
    )


def stale():
    drawn = OUTPUT / "core-classes.svg"
    sources = [pathlib.Path(__file__), ROOT / "cmake/engine.cmake"]
    for code in CODE:
        sources += [ROOT / code, *(ROOT / code).rglob("*")]
    watched = [
        path
        for path in sources
        if path.is_dir() or path.suffix in {".cpp", ".h", ".py", ".cmake"}
    ]
    return not drawn.exists() or any(
        path.stat().st_mtime > drawn.stat().st_mtime for path in watched
    )


def main():
    if not stale():
        return
    if not (shutil.which("clang-uml") and shutil.which("dot")):
        print("graphs not updated: brew install clang-uml graphviz")
        return
    OUTPUT.mkdir(exist_ok=True)
    generate()
    legend = "Blue: game. Green: application. Purple: systems. Orange: core. Yellow: runtime."
    draw("calls", "modules", f"Which part uses which. {legend}", "box", "TB", modules)
    for stem, title, root in (
        ("flow-startup", "Start-up, in number order", "main"),
        (
            "flow-frame",
            "Every frame, in number order",
            "application::Application::Step",
        ),
    ):
        draw(
            "calls",
            stem,
            f"{title}. {legend}",
            "box",
            "LR",
            lambda data: flow(data, root),
        )
    draw("calls", "core-calls", f"Who calls whom. {legend}", "box", "LR", calls)
    draw(
        "types",
        "core-classes",
        f"How the types are linked. {legend}",
        "record",
        "BT",
        types,
    )
    print("updated docs/diagrams/")


if __name__ == "__main__":
    main()
