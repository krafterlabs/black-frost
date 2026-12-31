import importlib.util
import json
import pathlib
import struct
import unittest

SCRIPT = pathlib.Path(__file__).resolve().parents[2] / "games" / "jetFighter" / "models" / "export.py"
SPEC = importlib.util.spec_from_file_location("export", SCRIPT)
export = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(export)


def glb(document, data):
    text = json.dumps(document).encode()
    text += b" " * (-len(text) % 4)
    data += b"\0" * (-len(data) % 4)
    body = struct.pack("<II", len(text), 0x4E4F534A) + text + struct.pack("<II", len(data), 0x004E4942) + data
    return struct.pack("<III", 0x46546C67, 2, 12 + len(body)) + body


def triangle(node=None, points=((0, 0, 0), (1, 0, 0), (0, 1, 0)), corners=(0, 1, 2)):
    places = struct.pack(f"<{3 * len(points)}f", *(value for point in points for value in point))
    order = struct.pack(f"<{len(corners)}H", *corners)
    return glb(
        {
            "nodes": [{"mesh": 0, **(node or {})}],
            "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1, "material": 0}]}],
            "materials": [{"name": "red paint", "pbrMetallicRoughness": {"baseColorFactor": [1.0, 0.25, 0.0, 1]}}],
            "accessors": [
                {"bufferView": 0, "componentType": 5126, "count": len(points), "type": "VEC3"},
                {"bufferView": 1, "componentType": 5123, "count": len(corners), "type": "SCALAR"},
            ],
            "bufferViews": [
                {"byteOffset": 0, "byteLength": len(places)},
                {"byteOffset": len(places), "byteLength": len(order)},
            ],
        },
        places + order,
    )


def read(model):
    document, data = export.chunks(model)
    parts = document["meshes"][0]["primitives"]
    points = export.values(document, data, parts[0]["attributes"]["POSITION"])
    corners = [at for part in parts for (at,) in export.values(document, data, part["indices"])]
    return document, points, corners


class GameModels(unittest.TestCase):
    def test_a_triangle_stays_a_model_with_its_colour(self):
        source = triangle()

        document, points, corners = read(export.convert(source))

        self.assertEqual(points, [(0, 0, 0), (1, 0, 0), (0, 1, 0)])
        self.assertEqual(corners, [0, 1, 2])
        self.assertEqual(document["materials"], export.chunks(source)[0]["materials"])
        self.assertEqual(document["scenes"], [{"nodes": [0]}])

    def test_corners_in_one_place_become_one_point_and_flat_triangles_are_dropped(self):
        source = triangle(points=((0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 0)), corners=(0, 1, 2, 3, 1, 2, 0, 3, 1))

        _, points, corners = read(export.convert(source))

        self.assertEqual(len(points), 3)
        self.assertEqual(corners, [0, 1, 2, 0, 1, 2])

    def test_a_shared_shape_is_scaled_then_moved_into_place(self):
        source = triangle({"scale": [2, 3, 1], "translation": [10, 0, -1]})

        document, points, _ = read(export.convert(source))

        self.assertEqual(points, [(10, 0, -1), (12, 0, -1), (10, 3, -1)])
        self.assertEqual(document["nodes"], [{"mesh": 0}])

    def test_a_turned_or_nested_node_is_refused(self):
        for node in ({"rotation": [0, 0, 0, 1]}, {"children": [0]}):
            with self.subTest(node=node):
                with self.assertRaises(ValueError):
                    export.convert(triangle(node))

    def test_a_model_with_no_surface_is_refused(self):
        source = triangle({"scale": [1, 0, 1]})

        with self.assertRaises(ValueError):
            export.convert(source)

    def test_hidden_parts_stay_out_and_moving_parts_get_their_own_file(self):
        names = ["body", "gear_tyres", "cockpit_seat", "bay_missiles", "move_canard_left"]

        files = export.group(names, "jet", True)

        self.assertEqual(files, {"jet": ["body"], "jet-canard-left": ["move_canard_left"]})

    def test_a_still_model_keeps_its_moving_parts_in_one_file(self):
        names = ["body", "move_rudder", "gear_tyres"]

        files = export.group(names, "enemy", False)

        self.assertEqual(files, {"enemy": ["body", "move_rudder"]})

    def test_every_part_is_unwrapped_and_a_livery_swaps_its_colours(self):
        script = "_red = (1,0,0)\ndef f(x) = x\nhull = box(1,1,1)\nmove_fin = box(1,1,1)\n"

        text = export.prepare(script, {"_red": "(0,0,0)"})

        self.assertEqual(
            text.splitlines(),
            [
                "_red = (0,0,0)",
                "def f(x) = x",
                "hull = box(1,1,1)",
                "move_fin = box(1,1,1)",
                "hull = hull | unwrap()",
                "move_fin = move_fin | unwrap()",
            ],
        )

    def test_each_moving_part_of_the_jet_stays_on_its_own_side(self):
        for side, sign in (("left", -1), ("right", 1)):
            paths = sorted(export.ASSETS.glob(f"jet-*-{side}.glb"))
            self.assertTrue(paths)
            for path in paths:
                with self.subTest(part=path.stem):
                    _, points, _ = read(path.read_bytes())

                    self.assertTrue(all(point[0] * sign > 0 for point in points))

    def test_the_committed_models_are_what_their_masters_convert_to(self):
        expected = {}
        for master in sorted(export.MASTERS.glob("*.glb")):
            source = master.read_bytes()
            names = [node["name"] for node in export.chunks(source)[0]["nodes"]]
            for target, parts in export.group(names, master.stem, master.stem in export.ANIMATED).items():
                expected[f"{target}.glb"] = export.convert(source, set(parts))

        committed = {
            path.name: path.read_bytes() for path in export.ASSETS.iterdir() if path.suffix in (".glb", ".obj", ".mtl")
        }

        self.assertEqual(sorted(committed), sorted(expected))
        self.assertEqual([name for name in expected if committed[name] != expected[name]], [])

    def test_broken_input_is_refused(self):
        for source in (b"", b"not a model at all, not even close", triangle()[:40]):
            with self.subTest(size=len(source)):
                with self.assertRaises(ValueError):
                    export.convert(source)


if __name__ == "__main__":
    unittest.main()
