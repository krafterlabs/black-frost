#!/usr/bin/env python3
import json
import pathlib
import re
import struct
import subprocess
import sys
import tempfile

MODELS = pathlib.Path(__file__).resolve().parent
ASSETS = MODELS.parent / "assetsSrc"
MASTERS = MODELS / "glb"
SCULTA = "sculta-3d@0.6.0"
HIDDEN = ("gear_", "cockpit_", "bay_")
ANIMATED = {"jet"}
LIVERIES = {"ace": ("enemy", {"_blue": "(0.11,0.12,0.15)", "_deep": "(0.62,0.47,0.14)"})}

UNPLACED = {"rotation", "matrix", "children"}
FORMATS = {5121: "B", 5123: "H", 5125: "I", 5126: "f"}
WIDTHS = {"SCALAR": 1, "VEC3": 3}


def chunks(source):
    magic, version, length = struct.unpack_from("<III", source, 0)
    if magic != 0x46546C67 or version != 2 or length != len(source):
        raise ValueError("not a whole binary glTF file")
    size = struct.unpack_from("<I", source, 12)[0]
    document = json.loads(source[20 : 20 + size])
    return document, source[28 + size :]


def values(document, data, index):
    accessor = document["accessors"][index]
    view = document["bufferViews"][accessor["bufferView"]]
    width = WIDTHS[accessor["type"]]
    layout = "<" + FORMATS[accessor["componentType"]] * width
    start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    step = view.get("byteStride", struct.calcsize(layout))
    return [struct.unpack_from(layout, data, start + step * at) for at in range(accessor["count"])]


def srgb(linear):
    return linear * 12.92 if linear <= 0.0031308 else 1.055 * linear ** (1 / 2.4) - 0.055


def placed(node, point):
    scale = node.get("scale", (1, 1, 1))
    move = node.get("translation", (0, 0, 0))
    return tuple(value * by + to for value, by, to in zip(point, scale, move))


def group(names, stem, is_animated):
    files = {}
    for name in names:
        if name.startswith(HIDDEN):
            continue
        is_loose = is_animated and name.startswith("move_")
        target = f"{stem}-{name[5:].replace('_', '-')}" if is_loose else stem
        files.setdefault(target, []).append(name)
    return files


def prepare(script, colours):
    lines = []
    for line in script.splitlines():
        name = line.split(" = ")[0]
        lines.append(f"{name} = {colours[name]}" if name in colours else line)
    parts = [line.split(" = ")[0] for line in lines if re.match(r"[a-z]\w* = ", line)]
    lines += [f"{name} = {name} | unwrap()" for name in dict.fromkeys(parts)]
    return "\n".join(lines) + "\n"


def read(source, library, names):
    document, data = chunks(source)
    points, faces, colours = {}, [], {}
    for node in document["nodes"]:
        if names is not None and node["name"] not in names:
            continue
        if UNPLACED & node.keys():
            raise ValueError("a turned or nested node: rotate the shape in the script before naming it")
        for part in document["meshes"][node["mesh"]]["primitives"]:
            material = document["materials"][part["material"]]
            name = "-".join(material["name"].split())
            colour = material["pbrMetallicRoughness"]["baseColorFactor"][:3]
            colours[name] = " ".join(f"{srgb(value):.4f}" for value in colour)
            places = [
                " ".join(f"{value + 0.0:.4f}" for value in placed(node, point))
                for point in values(document, data, part["attributes"]["POSITION"])
            ]
            corners = [points.setdefault(places[at], len(points) + 1) for (at,) in values(document, data, part["indices"])]
            triangles = zip(corners[::3], corners[1::3], corners[2::3])
            faces.append((name, [triangle for triangle in triangles if len(set(triangle)) == 3]))
    obj = [f"mtllib {library}"] + [f"v {point}" for point in points]
    for name, triangles in faces:
        obj.append(f"usemtl {name}")
        obj += [f"f {a} {b} {c}" for a, b, c in triangles]
    mtl = [line for name, colour in colours.items() for line in (f"newmtl {name}", f"Kd {colour}")]
    return "\n".join(obj) + "\n", "\n".join(mtl) + "\n"


def convert(source, library, names=None):
    try:
        return read(source, library, names)
    except (struct.error, KeyError, IndexError, TypeError) as error:
        raise ValueError(f"broken model: {error}") from error


def export(stem, folder):
    source, colours = LIVERIES.get(stem, (stem, {}))
    script = pathlib.Path(folder) / f"{stem}.sculta"
    script.write_text(prepare((MODELS / f"{source}.sculta").read_text(), colours))
    built = MASTERS / f"{stem}.glb"
    command = ["npx", "-y", SCULTA, "eval", "--strict", "--scene", "--out", str(built), str(script)]
    subprocess.run(command, check=True, stdout=subprocess.DEVNULL)
    master = built.read_bytes()
    names = [node["name"] for node in chunks(master)[0]["nodes"]]
    for target, parts in group(names, stem, stem in ANIMATED).items():
        obj, mtl = convert(master, f"{target}.mtl", set(parts))
        (ASSETS / f"{target}.obj").write_text(obj)
        (ASSETS / f"{target}.mtl").write_text(mtl)
        sys.stdout.write(f"{target}: {obj.count(chr(10) + 'f ')} triangles\n")


def main():
    stems = sys.argv[1:] or sorted([script.stem for script in MODELS.glob("*.sculta")] + list(LIVERIES))
    MASTERS.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        for stem in stems:
            export(stem, folder)


if __name__ == "__main__":
    main()
