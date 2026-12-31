import collections
import importlib.util
import pathlib
import unittest

GAME = pathlib.Path(__file__).resolve().parents[2] / "games" / "jetFighter"
SPEC = importlib.util.spec_from_file_location("export", GAME / "models" / "export.py")
export = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(export)


def read_model(path):
    document, data = export.chunks(path.read_bytes())
    faces = []
    for part in document["meshes"][0]["primitives"]:
        material = document["materials"][part["material"]]
        corners = [at for (at,) in export.values(document, data, part["indices"])]
        faces += [(material, triangle) for triangle in zip(corners[::3], corners[1::3], corners[2::3])]
    return export.values(document, data, part["attributes"]["POSITION"]), faces


class JetModel(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.points, cls.faces = read_model(export.ASSETS / "jet.glb")

    def test_every_face_is_a_triangle_of_real_points_with_a_known_colour(self):
        for material, corners in self.faces:
            self.assertEqual(len(set(corners)), 3)
            self.assertTrue(all(0 <= corner < len(self.points) for corner in corners))
            self.assertEqual(len(material["pbrMetallicRoughness"]["baseColorFactor"]), 4)

    def test_surface_is_closed_and_faces_outwards(self):
        edges = collections.Counter()
        volume = 0.0
        for _, (a, b, c) in self.faces:
            edges.update([(a, b), (b, c), (c, a)])
            (ax, ay, az), (bx, by, bz), (cx, cy, cz) = self.points[a], self.points[b], self.points[c]
            volume += ax * (by * cz - bz * cy) - ay * (bx * cz - bz * cx) + az * (bx * cy - by * cx)

        self.assertEqual([edge for edge, uses in edges.items() if uses != 1 or edges[edge[::-1]] != 1], [])
        self.assertGreater(volume, 0.0)

    def test_left_side_mirrors_the_right_apart_from_the_probe_and_sensor(self):
        places = {tuple(round(value, 3) + 0.0 for value in point) for point in self.points}
        one_sided = {(-x + 0.0, y, z) for x, y, z in places} - places

        self.assertLess(len(one_sided), 0.05 * len(places))

    def test_size_matches_the_flight_model(self):
        xs, ys, zs = zip(*self.points)

        self.assertAlmostEqual(max(xs), 5.6, delta=0.2)
        self.assertAlmostEqual(min(zs), -9.15, delta=0.2)
        self.assertLess(max(zs), 6.8)
        self.assertAlmostEqual(max(ys), 3.2, delta=0.2)

    def test_detail_stays_within_budget(self):
        self.assertGreater(len(self.faces), 2000)
        self.assertLess(len(self.faces), 100000)
