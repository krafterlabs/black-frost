import re
import textwrap
from xml.sax.saxutils import escape, quoteattr

FILLS = {
    "core": "#ffe0c2",
    "systems": "#efe0fa",
    "application": "#d8efd3",
    "runtime": "#fff3b0",
    "adapter": "#d6e8fa",
    "tooling": "#e3e3e3",
    "game": "#ffd9df",
    "ghost": "#ffffff",
    "plain": "#ffffff",
}
CHARACTER = 7.2
LINE = 16
WRAP = 34
MOST_MEMBERS = 6

GENERATOR = "tools/architecture.py"


class Page:
    def __init__(self, title):
        self.title = title
        self.boxes, self.lines, self.labels = [], [], []

    def box(self, x, y, width, height, lines, kind, bold=True):
        self.boxes.append((x, y, width, height, lines, kind, bold))

    def line(self, points, dashed=False, arrow=True):
        self.lines.append((points, dashed, arrow))

    def label(self, x, y, text, anchor="start"):
        self.labels.append((x, y, text, anchor))

    def legend(self, kinds, notes):
        x, y = 20, self.size()[1] + 10
        self.label(x, y, "Legend")
        for kind, text in kinds:
            y += 26
            self.box(x, y - 14, 34, 20, [""], kind)
            self.label(x + 44, y, text)
        for text in notes:
            y += 22
            self.label(x, y, text)

    def size(self):
        right = [x + width for x, _, width, *_ in self.boxes]
        right += [x + len(text) * CHARACTER / (2 if anchor == "middle" else 1) for x, _, text, anchor in self.labels]
        right += [x for points, *_ in self.lines for x, _ in points]
        low = [y + height for _, y, _, height, *_ in self.boxes]
        low += [y for _, y, *_ in self.labels] + [y for points, *_ in self.lines for _, y in points]
        right.append(len(self.title) * 9)
        return int(max(right, default=0)) + 30, int(max(low, default=50)) + 20

    def svg(self):
        width, height = self.size()
        out = [
            f'<svg xmlns="http://www.w3.org/2000/svg" data-generator="{GENERATOR}" width="{width}" height="{height}" '
            f'viewBox="0 0 {width} {height}" font-family="Helvetica, Arial, sans-serif" font-size="12">',
            '<defs><marker id="arrow" markerWidth="10" markerHeight="10" refX="9" refY="4" orient="auto">'
            '<path d="M0,0 L9,4 L0,8" fill="none" stroke="#333"/></marker></defs>',
            f'<rect width="{width}" height="{height}" fill="#ffffff"/>',
            f'<text x="20" y="28" font-size="17" font-weight="bold">{escape(self.title)}</text>',
        ]
        for points, dashed, arrow in self.lines:
            path = " ".join(f"{x:g},{y:g}" for x, y in points)
            extra = (' stroke-dasharray="6 4"' if dashed else "") + (' marker-end="url(#arrow)"' if arrow else "")
            out.append(f'<polyline points="{path}" fill="none" stroke="#333"{extra}/>')
        for x, y, wide, tall, lines, kind, bold in self.boxes:
            dashes = ' stroke-dasharray="5 4"' if kind == "ghost" else ""
            out.append(
                f'<rect x="{x:g}" y="{y:g}" width="{wide:g}" height="{tall:g}" rx="6" fill="{FILLS[kind]}" '
                f'stroke="#555"{dashes}/>'
            )
            top = y + (tall - LINE * len(lines)) / 2 + 12
            for number, text in enumerate(lines):
                weight = ' font-weight="bold"' if bold and number == 0 else ""
                out.append(
                    f'<text x="{x + wide / 2:g}" y="{top + number * LINE:g}" text-anchor="middle"{weight}>'
                    f"{escape(text)}</text>"
                )
        for x, y, text, anchor in self.labels:
            out.append(
                f'<text x="{x:g}" y="{y:g}" text-anchor="{anchor}" fill="#222" stroke="#fff" stroke-width="4" '
                f'paint-order="stroke">{escape(text)}</text>'
            )
        return "\n".join([*out, "</svg>", ""])

    def drawio(self):
        cells = ['<mxCell id="0"/>', '<mxCell id="1" parent="0"/>']

        def vertex(value, style, x, y, width, height):
            cells.append(
                f'<mxCell id="{len(cells)}" value={quoteattr(value)} style="{style}" vertex="1" parent="1">'
                f'<mxGeometry x="{x:g}" y="{y:g}" width="{width:g}" height="{height:g}" as="geometry"/></mxCell>'
            )

        vertex(self.title, "text;html=1;fontSize=17;fontStyle=1", 20, 10, len(self.title) * 9, 24)
        for points, dashed, arrow in self.lines:
            middle = "".join(f'<mxPoint x="{x:g}" y="{y:g}"/>' for x, y in points[1:-1])
            style = f"html=1;rounded=0;endArrow={'open' if arrow else 'none'};dashed={int(dashed)}"
            cells.append(
                f'<mxCell id="{len(cells)}" style="{style}" edge="1" parent="1"><mxGeometry relative="1" as="geometry">'
                f'<mxPoint x="{points[0][0]:g}" y="{points[0][1]:g}" as="sourcePoint"/>'
                f'<mxPoint x="{points[-1][0]:g}" y="{points[-1][1]:g}" as="targetPoint"/>'
                f'<Array as="points">{middle}</Array></mxGeometry></mxCell>'
            )
        for x, y, width, height, lines, kind, bold in self.boxes:
            texts = [escape(text) for text in lines]
            if bold and texts[0]:
                texts[0] = f"<b>{texts[0]}</b>"
            style = f"rounded=1;html=1;whiteSpace=wrap;fillColor={FILLS[kind]};strokeColor=#555555;fontSize=12"
            vertex("<br>".join(texts), f"{style};dashed={int(kind == 'ghost')}", x, y, width, height)
        for x, y, text, anchor in self.labels:
            wide = len(text) * CHARACTER
            left = x - wide / 2 if anchor == "middle" else x
            vertex(
                escape(text), f"text;html=1;align={'center' if anchor == 'middle' else 'left'}", left, y - 14, wide, 18
            )
        width, height = self.size()
        return (
            f'<mxfile host="{GENERATOR}"><diagram name={quoteattr(self.title)}><mxGraphModel pageWidth="{width}" pageHeight="{height}">'
            "<root>\n" + "\n".join(cells) + "\n</root></mxGraphModel></diagram></mxfile>\n"
        )


class Node:
    def __init__(self, lines, kind, edge=""):
        self.lines, self.kind, self.edge, self.children = lines, kind, edge, []
        self.width = max(len(line) for line in lines) * CHARACTER + 24
        self.height = LINE * len(lines) + 14


def tree(page, roots, gap=120):
    widths = []

    def measure(node, depth):
        if depth == len(widths):
            widths.append(0)
        widths[depth] = max(widths[depth], node.width)
        for child in node.children:
            measure(child, depth + 1)

    for root in roots:
        measure(root, 0)
    lefts = [20]
    for width in widths[:-1]:
        lefts.append(lefts[-1] + width + gap)

    def extent(node):
        return max(node.height + 10, sum(extent(child) for child in node.children))

    def place(node, depth, top):
        middle = top + extent(node) / 2
        below = middle - sum(extent(child) for child in node.children) / 2
        left = lefts[depth]
        page.box(left, middle - node.height / 2, node.width, node.height, node.lines, node.kind)
        for child in node.children:
            end = lefts[depth + 1]
            turn = end - gap + 14
            child_middle = place(child, depth + 1, below)
            below += extent(child)
            page.line([(left + node.width, middle), (turn, middle), (turn, child_middle), (end, child_middle)])
            if child.edge:
                page.label(turn + 6, child_middle - 5, child.edge)
        return middle

    top = 50
    for root in roots:
        place(root, 0, top)
        top += extent(root) + 14


def style_of(module):
    if module.startswith("game"):
        return "game"
    if module.startswith("tooling"):
        return "tooling"
    if module.endswith("adapter"):
        return "adapter"
    return {
        "base": "core",
        "math": "core",
        "platform": "core",
        "application": "application",
        "runtime": "runtime",
    }.get(module, "systems")


def class_box(kind, notes, edge):
    why = notes["types"].get(kind.module, {}).get(kind.name, [""])[0]
    lines = [kind.name, *textwrap.wrap(why, WRAP)]
    shown = [member if len(member) <= WRAP else f"{member[:WRAP]}…" for member in kind.members[:MOST_MEMBERS]]
    if shown:
        lines += ["—" * 10, *shown]
    if len(kind.members) > MOST_MEMBERS:
        lines.append(f"and {len(kind.members) - MOST_MEMBERS} more")
    return Node(lines, style_of(kind.module), edge)


def outside_braces(text):
    depth, kept = 0, []
    for character in text:
        if character == "{":
            depth += 1
        elif character == "}":
            depth -= 1
            if depth == 0:
                kept.append(";")
        elif depth == 0:
            kept.append(character)
    return "".join(kept)


def held(kind, others):
    nested = {other.name.rpartition("::")[2] for other in others if other.name.startswith(f"{kind.name}::")}
    fields = " ".join(
        f"{statement};" for statement in outside_braces(kind.body).split(";") if "(" not in statement.split("=")[0]
    )
    found = []
    for other in others:
        if other is kind or "::" in other.name or other.name in nested or kind.word.startswith("enum"):
            continue
        if other.module != kind.module and other.path.suffix != ".h":
            continue
        if re.search(rf"\b{other.name}\b(?:\s*[>&*]+\s*\w*|\s+\w+|\s*,)\s*(?:[;,=\[]|>)", fields):
            found.append(other)
    return found


def classes(title, modules, kinds, notes):
    inside = sorted((kind for kind in kinds if kind.module in modules), key=lambda kind: (kind.module, kind.name))
    if not inside:
        return None
    links = {}
    for kind in inside:
        nested = [("declares", other) for other in inside if other.name.rpartition("::")[0] == kind.name]
        holds = [("holds", other) for other in held(kind, kinds) if other.word != "enum" or other in inside]
        derived = [
            ("implemented by", other)
            for other in kinds
            if kind.name in other.bases and other is not kind and "::" not in kind.name
        ]
        links[id(kind)] = [*derived, *nested, *holds]
    reached = {id(other) for found in links.values() for _, other in found if other in inside}
    drawn = set()

    def grow(kind, edge):
        drawn.add(id(kind))
        node = class_box(kind, notes, edge)
        for label, other in links[id(kind)]:
            if other in inside and id(other) not in drawn:
                node.children.append(grow(other, label))
            else:
                where = "see its box" if other in inside else other.module
                node.children.append(Node([other.name, f"({where})"], "ghost", label))
        return node

    roots = []
    for module in modules:
        own = [kind for kind in inside if kind.module == module]
        if not own:
            continue
        root = Node([module, "module"], style_of(module))
        for kind in [*(kind for kind in own if id(kind) not in reached), *own]:
            if id(kind) not in drawn:
                root.children.append(grow(kind, ""))
        if root.children:
            roots.append(root)
    page = Page(f"Classes: {title}")
    tree(page, roots)
    return page


def mind_map(notes):
    root = Node(["Blackfrost"], "plain")
    areas = {}
    for module, entry in notes["modules"].items():
        area = entry["area"]
        if area not in areas:
            areas[area] = Node([area], "ghost" if area.startswith("Not built") else "plain")
            root.children.append(areas[area])
        missing = area.startswith("Not built")
        branch = Node([module, *textwrap.wrap(entry["why"], 40)], "ghost" if missing else style_of(module))
        if entry["provides"]:
            branch.children.append(Node(entry["provides"], "ghost" if missing else style_of(module)))
        areas[area].children.append(branch)
    page = Page("Mind map: the whole system, by area and module")
    tree(page, [root], 60)
    return page


def system(spec, legend):
    page = Page(spec["title"])
    for box in spec["boxes"]:
        page.box(*box["at"], box["lines"], box["kind"])
    for arrow in spec["arrows"]:
        page.line([tuple(point) for point in arrow["points"]], arrow.get("dashed", False))
        x, y = arrow["labelAt"]
        for number, text in enumerate(arrow["label"]):
            page.label(x, y + number * LINE, text)
    page.legend(legend, ["An arrow points from the one that calls to the one that is called."])
    return page


def matrix(depends):
    order = list(depends)
    side, left, top = 34, 150, 150
    page = Page("Who may use whom: every link in cmake/engine.cmake")
    for column, name in enumerate(order):
        page.box(
            left + column * side,
            top - 100 + (column % 4) * 22,
            max(side, len(name) * 7 + 8),
            20,
            [name],
            style_of(name),
        )
        page.line(
            [(left + column * side + side / 2, top - 80 + (column % 4) * 22), (left + column * side + side / 2, top)],
            True,
            False,
        )
    for row, name in enumerate(order):
        y = top + row * side
        page.box(20, y + 4, left - 30, side - 8, [name], style_of(name))
        for column, other in enumerate(order):
            used = other in depends[name]
            page.box(left + column * side, y, side, side, ["●" if used else ""], style_of(name) if used else "plain")
    page.legend(
        LEGEND_NOTE,
        ["Read along a row: a dot means the module on the left uses the module above.", "An empty cell means no link."],
    )
    return page


LEGEND_NOTE = [("core", "core"), ("systems", "systems"), ("application", "application"), ("runtime", "runtime")]


def sequence(spec):
    page = Page(spec["title"])
    actors, space = spec["actors"], spec.get("space", 210)
    at = {name: 110 + number * space for number, name in enumerate(actors)}
    y = 110
    for step in spec["steps"]:
        source, target, text = step[:3]
        if source == target:
            x = at[source]
            page.line([(x, y - 8), (x + 30, y - 8), (x + 30, y + 8), (x + 2, y + 8)])
            page.label(x + 36, y + 4, text)
        else:
            start, end = at[source], at[target]
            page.line([(start, y), (end, y)], text.startswith("returns"))
            page.label((start + end) / 2, y - 6, text, "middle")
        y += 40
    for name, x in at.items():
        width = max(len(name) * CHARACTER + 24, 120)
        page.box(x - width / 2, 46, width, 34, [name], spec.get("kinds", {}).get(name, "plain"))
        page.lines.insert(0, ([(x, 80), (x, y)], True, False))
    page.label(20, y + 26, "Legend: read top to bottom. Solid arrow: a call. Dashed arrow: what comes back.")
    for number, note in enumerate(spec.get("notes", [])):
        page.label(20, y + 48 + number * 20, note)
    return page


def pages(groups, legend, kinds, notes, pictures, depends):
    found = {
        "system-map": system(pictures["system"], legend),
        "mind-map": mind_map(notes),
        "module-links": matrix(depends),
    }
    for spec in pictures["sequences"]:
        found[spec["file"]] = sequence(spec)
    for stem, (title, modules) in groups.items():
        if page := classes(title, modules, kinds, notes):
            page.legend(
                legend,
                [
                    "implemented by: a class derives from the one on the left. holds: a member of that type.",
                    "declares: a type written inside another. Members listed are the public ones.",
                ],
            )
            found[f"classes-{stem}"] = page
    return found
