import json
import re
import shutil
import subprocess

import project

SOURCE = "docs/guide"
PAGE = ("index.html", "style.css", "app.js")
EXPLAINED = ("source/", "games/", "tools/", "cmake/")
SKIPPED = ("docs/handover.md", SOURCE + "/")


def tracked(root):
    listed = subprocess.run(["git", "ls-files", "-z"], cwd=root, check=True, capture_output=True, text=True)
    return [name for name in listed.stdout.split("\0") if name]


def document(root, name):
    text = (root / name).read_text("utf-8")
    title = re.search(r'\A---\n(?:.*\n)*?title:\s*"?(.*?)"?\s*\n', text)
    text = re.sub(r"\A---\n.*?\n---\n", "", text, flags=re.S)
    text = re.sub(r"\n## Sign-off\n.*?(?=\n## |\Z)", "", text, flags=re.S)
    heading = re.search(r"(?m)^# (.+)$", text)
    found = title or heading
    return {"path": name, "title": found[1] if found else name, "text": text}


def documents(root, names):
    wanted = [n for n in names if n.endswith(".md") and (n.startswith("docs/") or n == "README.md")]
    wanted = [n for n in wanted if not n.startswith(SKIPPED)]
    return [document(root, n) for n in sorted(wanted, key=lambda n: (n.rpartition("/")[0], n))]


def picture(path):
    text = path.read_text("utf-8")
    title = re.search(r"<text[^>]*>([^<]+)</text>", text)
    width = re.search(r'viewBox="\S+ \S+ ([\d.]+)', text)
    return {"file": path.name, "title": title[1] if title else path.stem, "width": round(float(width[1]))}


def warnings(root, names, files, flows):
    found = [
        f"{n} has no explanation"
        for n in names
        if n.startswith(EXPLAINED) and "/assetsSrc/" not in n and n not in files
    ]
    found += [f"{n} is explained but does not exist" for n in files if n not in names]
    for flow in flows:
        for step in flow["steps"]:
            path = root / step["file"]
            if not path.is_file():
                found.append(f"flow {flow['id']} points at {step['file']}, which does not exist")
            elif step["line"] > len(path.read_text("utf-8", errors="replace").splitlines()):
                found.append(f"flow {flow['id']} points past the end of {step['file']}")
    return found


def build(root, out):
    source = root / SOURCE
    names = tracked(root)
    (out / "data").mkdir(parents=True, exist_ok=True)
    (out / "diagrams").mkdir(exist_ok=True)
    for name in PAGE:
        shutil.copyfile(source / name, out / name)
    pictures = sorted((root / "docs" / "diagrams").glob("*.svg"))
    for path in pictures:
        shutil.copyfile(path, out / "diagrams" / path.name)
    read = {name: json.loads((source / name).read_text("utf-8")) for name in ("engine.json", "game.json", "flows.json")}
    last = subprocess.run(
        ["git", "log", "-1", "--format=%h %cs"], cwd=root, check=True, capture_output=True, text=True
    ).stdout.split()
    data = {
        **read,
        "classes.json": json.loads((root / "docs" / "architecture" / "notes.json").read_text("utf-8"))["types"],
        "docs.json": documents(root, names),
        "meta.json": {"commit": last[0], "date": last[1], "diagrams": [picture(path) for path in pictures]},
    }
    for name, value in data.items():
        (out / "data" / name).write_text(json.dumps(value, ensure_ascii=False), "utf-8")
    files = {**read["engine.json"]["files"], **read["game.json"]["files"]}
    return warnings(root, names, files, read["flows.json"]["flows"])


def guide():
    out = project.ROOT / "bin" / "guide"
    for warning in build(project.ROOT, out):
        print(f"warning: {warning}")
    print(f"guide built in {out}")
