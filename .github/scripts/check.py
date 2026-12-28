"""Repository checks. Standard library only. Run from the repository root."""

import os
import pathlib
import re
import subprocess
import sys
import urllib.parse

# Remove CODE when the owner starts build step 0 (AGENTS.md).
CODE = {".c", ".cc", ".cpp", ".h", ".hpp", ".hlsl", ".cmake"}
SECRET = re.compile(
    r"-----BEGIN [A-Z ]*PRIVATE KEY-----|\bgh[pousr]_[A-Za-z0-9]{36}|\bgithub_pat_\w{60}"
    r"|\bAKIA[0-9A-Z]{16}\b|\bsk-[A-Za-z0-9_-]{32}"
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
    if path.suffix in CODE or path.name == "CMakeLists.txt":
        yield "code is not allowed yet: documentation only"
    if path.suffix == ".drawio" and not path.with_suffix(".svg").exists():
        yield "diagram has no .svg export"
    try:
        text = path.read_text("utf-8")
    except UnicodeDecodeError:
        return
    if SECRET.search(text):
        yield "looks like a secret"
    if path.suffix not in {".md", ".mdc", ".html"}:
        return
    if name.startswith("docs/") and path.suffix == ".md":
        if missing := {"title", "description", "updatedAt"} - front_matter(text):
            yield f"front matter is missing {', '.join(sorted(missing))}"
        if re.search(r"(?m)^\s*```mermaid", text):
            yield "Mermaid block: use draw.io"
    if name.startswith(".claude/rules/"):
        if "description" not in front_matter(text):
            yield "rule has no description"
        pointer = pathlib.Path(".cursor/rules", path.relative_to(".claude/rules")).with_suffix(".mdc")
        if pointer.name == "engine.mdc":
            pointer = pointer.with_name("engine-core.mdc")
        if not pointer.exists():
            yield f"no Cursor pointer at {pointer}"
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


def main():
    listed = subprocess.run(["git", "ls-files", "-z"], check=True, capture_output=True, text=True)
    paths = [pathlib.Path(name) for name in listed.stdout.split("\0") if name]
    errors = [f"{path}: {error}" for path in paths if path.exists() for error in check(path)]
    print("\n".join(errors) or f"{len(paths)} files, all checks passed")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
