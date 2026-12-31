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


def triangle(node=None):
    points = struct.pack("<9f", 0, 0, 0, 1, 0, 0, 0, 1, 0)
    corners = struct.pack("<3H", 0, 1, 2)
    return glb(
        {
            "nodes": [{"mesh": 0, **(node or {})}],
            "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1, "material": 0}]}],
            "materials": [{"name": "red paint", "pbrMetallicRoughness": {"baseColorFactor": [1.0, 0.2158605, 0.0, 1]}}],
            "accessors": [
                {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"},
                {"bufferView": 1, "componentType": 5123, "count": 3, "type": "SCALAR"},
            ],
            "bufferViews": [{"byteOffset": 0, "byteLength": 36}, {"byteOffset": 36, "byteLength": 6}],
        },
        points + corners,
    )


class GameModels(unittest.TestCase):
    def test_a_triangle_becomes_obj_and_mtl_with_its_colour(self):
        source = triangle()

        obj, mtl = export.convert(source, "shape.mtl")

        self.assertEqual(
            obj.splitlines(),
            [
                "mtllib shape.mtl",
                "v 0.0000 0.0000 0.0000",
                "v 1.0000 0.0000 0.0000",
                "v 0.0000 1.0000 0.0000",
                "usemtl red-paint",
                "f 1 2 3",
            ],
        )
        self.assertEqual(mtl.splitlines(), ["newmtl red-paint", "Kd 1.0000 0.5020 0.0000"])

    def test_corners_in_one_place_become_one_point_and_flat_triangles_are_dropped(self):
        source = triangle({"scale": [1, 0, 1]})

        obj, _ = export.convert(source, "shape.mtl")

        self.assertEqual(obj.splitlines()[1:], ["v 0.0000 0.0000 0.0000", "v 1.0000 0.0000 0.0000", "usemtl red-paint"])

    def test_a_shared_shape_is_scaled_then_moved_into_place(self):
        source = triangle({"scale": [2, 3, 1], "translation": [10, 0, -1]})

        obj, _ = export.convert(source, "shape.mtl")

        self.assertEqual(
            obj.splitlines()[1:4],
            ["v 10.0000 0.0000 -1.0000", "v 12.0000 0.0000 -1.0000", "v 10.0000 3.0000 -1.0000"],
        )

    def test_a_turned_or_nested_node_is_refused(self):
        for node in ({"rotation": [0, 0, 0, 1]}, {"children": [0]}):
            with self.subTest(node=node):
                with self.assertRaises(ValueError):
                    export.convert(triangle(node), "shape.mtl")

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
            for path in sorted(SCRIPT.parents[1].glob(f"assetsSrc/jet-*-{side}.obj")):
                with self.subTest(part=path.stem):
                    across = [float(line.split()[1]) for line in path.read_text().splitlines() if line.startswith("v ")]

                    self.assertTrue(all(value * sign > 0 for value in across))

    def test_broken_input_is_refused(self):
        for source in (b"", b"not a model at all, not even close", triangle()[:40]):
            with self.subTest(size=len(source)):
                with self.assertRaises(ValueError):
                    export.convert(source, "shape.mtl")


if __name__ == "__main__":
    unittest.main()
