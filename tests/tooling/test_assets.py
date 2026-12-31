import collections
import pathlib
import unittest

ASSETS = pathlib.Path(__file__).resolve().parents[2] / "games" / "jetFighter" / "assetsSrc"


def read_model(path):
    points, faces, material = [], [], None
    for line in path.read_text().splitlines():
        kind, *values = line.split() or [""]
        if kind == "v":
            points.append(tuple(float(value) for value in values))
        elif kind == "usemtl":
            material = values[0]
        elif kind == "f":
            faces.append((material, tuple(int(value) - 1 for value in values)))
    return points, faces


class JetModel(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.points, cls.faces = read_model(ASSETS / "jet.obj")

    def test_every_face_is_a_triangle_of_real_points_with_a_known_colour(self):
        colours = {line.split()[1] for line in (ASSETS / "jet.mtl").read_text().splitlines() if "newmtl" in line}
        for material, corners in self.faces:
            self.assertEqual(len(set(corners)), 3)
            self.assertTrue(all(0 <= corner < len(self.points) for corner in corners))
            self.assertIn(material, colours)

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
