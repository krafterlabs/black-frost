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


def read(source, names):
    document, data = chunks(source)
    points, materials, faces = {}, [], []
    for node in document["nodes"]:
        if names is not None and node["name"] not in names:
            continue
        if UNPLACED & node.keys():
            raise ValueError("a turned or nested node: rotate the shape in the script before naming it")
        for part in document["meshes"][node["mesh"]]["primitives"]:
            material = document["materials"][part["material"]]
            flat = {key: material[key] for key in ("name", "pbrMetallicRoughness")}
            if flat not in materials:
                materials.append(flat)
            places = [
                tuple(round(value, 4) + 0.0 for value in placed(node, point))
                for point in values(document, data, part["attributes"]["POSITION"])
            ]
            corners = [points.setdefault(places[at], len(points)) for (at,) in values(document, data, part["indices"])]
            triangles = zip(corners[::3], corners[1::3], corners[2::3])
            kept = [corner for triangle in triangles if len(set(triangle)) == 3 for corner in triangle]
            if kept:
                faces.append((materials.index(flat), kept))
    if not faces:
        raise ValueError("a model with no surface")
    return list(points), materials, faces


def write(points, materials, faces):
    blocks = [struct.pack(f"<{3 * len(points)}f", *(value for point in points for value in point))]
    accessors = [
        {
            "bufferView": 0,
            "componentType": 5126,
            "count": len(points),
            "type": "VEC3",
            "min": [min(axis) for axis in zip(*points)],
            "max": [max(axis) for axis in zip(*points)],
        }
    ]
    primitives = []
    for material, corners in faces:
        primitives.append({"attributes": {"POSITION": 0}, "indices": len(accessors), "material": material})
        accessors.append({"bufferView": len(blocks), "componentType": 5125, "count": len(corners), "type": "SCALAR"})
        blocks.append(struct.pack(f"<{len(corners)}I", *corners))
    views, data = [], b""
    for block in blocks:
        views.append({"buffer": 0, "byteOffset": len(data), "byteLength": len(block)})
        data += block
    document = {
        "asset": {"version": "2.0"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0}],
        "meshes": [{"primitives": primitives}],
        "materials": materials,
        "accessors": accessors,
        "bufferViews": views,
        "buffers": [{"byteLength": len(data)}],
    }
    text = json.dumps(document, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    body = struct.pack("<II", len(text), 0x4E4F534A) + text + struct.pack("<II", len(data), 0x004E4942) + data
    return struct.pack("<III", 0x46546C67, 2, 12 + len(body)) + body


def convert(source, names=None):
    try:
        return write(*read(source, names))
    except (struct.error, KeyError, IndexError, TypeError) as error:
        raise ValueError(f"broken model: {error}") from error


def split(stem):
    master = (MASTERS / f"{stem}.glb").read_bytes()
    names = [node["name"] for node in chunks(master)[0]["nodes"]]
    for target, parts in group(names, stem, stem in ANIMATED).items():
        model = convert(master, set(parts))
        (ASSETS / f"{target}.glb").write_bytes(model)
        sys.stdout.write(f"{target}: {len(model)} bytes\n")


def export(stem, folder):
    source, colours = LIVERIES.get(stem, (stem, {}))
    script = pathlib.Path(folder) / f"{stem}.sculta"
    script.write_text(prepare((MODELS / f"{source}.sculta").read_text(), colours))
    built = MASTERS / f"{stem}.glb"
    command = ["npx", "-y", SCULTA, "eval", "--strict", "--scene", "--out", str(built), str(script)]
    subprocess.run(command, check=True, stdout=subprocess.DEVNULL)
    split(stem)


def main():
    stems = sys.argv[1:] or sorted([script.stem for script in MODELS.glob("*.sculta")] + list(LIVERIES))
    MASTERS.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        for stem in stems:
            export(stem, folder)


if __name__ == "__main__":
    main()
