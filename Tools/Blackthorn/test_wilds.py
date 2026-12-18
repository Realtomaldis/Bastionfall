"""Offline shape, map and walking checks for the Wilds walkthrough."""

from collections import Counter, defaultdict
from math import ceil, floor, hypot, isfinite, radians, sin, cos
import unittest

from draw_plan import detail_range
from hollow import Hollow, RISE, RIVER, START
from patrol import half_bounds
from village import HOMES
from wild_meshes import shapes


class WildsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scene = Hollow().build()

    def test_mesh_shells(self):
        """Every shell is closed, has positive volume and no zero-area faces."""
        for name, shape in shapes().items():
            with self.subTest(mesh=name):
                self.assertEqual(len(shape.points), len(shape.colours))
                for channel in zip(*shape.points):
                    self.assertAlmostEqual(min(channel), -0.5)
                    self.assertAlmostEqual(max(channel), 0.5)
                for c in shape.colours:
                    self.assertEqual(len(c), 3)
                    self.assertTrue(all(0 <= v <= 1 for v in c))
                edges = Counter()
                volumes = defaultdict(float)
                neighbours = defaultdict(set)
                for i, j, k in shape.faces:
                    p, q, r = (shape.points[n] for n in (i, j, k))
                    x, y, z = (a - b for a, b in zip(q, p))
                    u, v, w = (a - b for a, b in zip(r, p))
                    normal = (y * w - z * v, z * u - x * w, x * v - y * u)
                    self.assertGreater(hypot(*normal), 1e-8)
                    volumes[i] += sum(a * b for a, b in zip(p, normal)) / 6
                    for a, b in ((i, j), (j, k), (k, i)):
                        edges[a, b] += 1
                        neighbours[a].add(b)
                self.assertEqual(set(neighbours), set(range(len(shape.points))))
                for (a, b), count in edges.items():
                    self.assertEqual((count, edges[b, a]), (1, 1))
                while neighbours:
                    frontier = [next(iter(neighbours))]
                    volume = 0
                    while frontier:
                        n = frontier.pop()
                        if n in neighbours:
                            volume += volumes[n]
                            frontier.extend(neighbours.pop(n))
                    self.assertTrue(isfinite(volume) and volume > 0, (name, volume))

    def test_instancing(self):
        library = shapes()
        parts = [p for p in self.scene.parts if p.mesh in library]
        self.assertEqual(set(library), {p.mesh for p in parts})
        self.assertEqual({p.mesh for p in parts if p.solid}, {"ValeBanks", "ValeHill"})
        # Count actual triangle submissions in the worst case, before frustum culling.
        self.assertLess(sum(len(library[p.mesh].faces) for p in parts), 4_300_000)
        self.assertLess(sum(len(library[p.mesh].faces) for p in parts if detail_range(p) == 0), 850_000)
        self.assertLess(len(library["RimPine"].faces), len(library["Fir"].faces) / 3)
        for p in parts:
            if p.group == "Meadow":
                self.assertEqual(detail_range(p), 48)
                self.assertLess(p.centre[2] - p.size[2] / 2, 0)
        # Root positions include the offset between trunk and crown. The visible
        # trunk and its non-animated collision cylinder must share a centreline.
        cores = {
            (round(p.centre[0], 4), round(p.centre[1], 4))
            for p in self.scene.parts
            if p.group in {"North Verge", "Forest"} and p.surface == "bark" and p.solid
        }
        for p in parts:
            if p.mesh not in {"Fir", "Spruce", "Rowan", "Thorn"}:
                continue
            shape = library[p.mesh]
            dx, dy, dz = (a * b / c for a, b, c in zip(shape.centre, p.size, shape.size))
            yaw = radians(p.rotation[2])
            root = (p.centre[0] - dx * cos(yaw) + dy * sin(yaw), p.centre[1] - dx * sin(yaw) - dy * cos(yaw))
            self.assertAlmostEqual(p.centre[2], dz)
            cores.remove(tuple(round(x, 4) for x in root))
        self.assertFalse(cores)

    def test_ford_and_rise(self):
        ford = [p for p in self.scene.parts if p.group == "Ford"]
        (water,) = [p for p in ford if p.surface == "river"]
        self.assertFalse(water.solid)
        (bed,) = [p for p in ford if p.surface == "shale" and p.solid]
        floor_z = bed.centre[2] + bed.size[2] / 2
        self.assertTrue(0.45 < water.centre[2] + water.size[2] / 2 - floor_z < 0.85)
        slopes = sorted((p for p in ford if p.solid and p.surface == "silt"), key=lambda p: p.centre[1])
        self.assertEqual(len(slopes), 2)
        for bank, p in zip(RIVER, slopes):
            a = radians(p.rotation[0])
            reach = p.size[1] / 2
            sign = 1 if a > 0 else -1
            self.assertLess(abs(p.rotation[0]), 35)
            self.assertAlmostEqual(p.centre[1] + sin(a) * p.size[2] / 2 - sign * reach * cos(a), bank)
            z = p.centre[2] + cos(a) * p.size[2] / 2
            self.assertAlmostEqual(z + abs(sin(a)) * reach, 0)
            self.assertAlmostEqual(z - abs(sin(a)) * reach, floor_z)
        (ramp,) = [p for p in self.scene.parts if p.group == "South Rise" and p.solid and p.rotation[1]]
        a = radians(ramp.rotation[1])
        for side, x, z in ((1, -18, 0), (-1, -58, RISE)):
            u, v = side * ramp.size[0] / 2, ramp.size[2] / 2
            self.assertAlmostEqual(ramp.centre[0] + u * cos(a) - v * sin(a), x)
            self.assertAlmostEqual(ramp.centre[2] + u * sin(a) + v * cos(a), z)
            self.assertLess(ramp.centre[2] + u * sin(a) - v * cos(a), 0)

    def test_vale_repairs(self):
        from landscape import inset
        offsets = [(inset(x, -1)-inset(x, 1))/2 for x in range(-75, 76)]
        self.assertLess(min(offsets), -.8)
        self.assertGreater(max(offsets), .8)
        for x in (0, 27):
            self.assertEqual(inset(x, -1), inset(x, 1))
        tiles = [p for p in self.scene.parts if p.group == "Lanes" and p.mesh == "Sett"]
        for y in (16, 22, 35, 37):
            landing = [p.centre[0] for p in tiles if abs(p.centre[1]-y) < .31
                       and abs(p.centre[0]-27) < .76]
            self.assertGreaterEqual(len(landing), 3)
            self.assertAlmostEqual((max(landing)+min(landing))/2, 27)
        for side in (-1, 1):
            for depth in (6.34, 7.66):
                wall = [p for p in self.scene.parts if p.group == "Bastion"
                        and p.mesh == "Ashlar" and p.centre[1] == depth*side]
                self.assertGreater(len(wall), 70)
                for z in {p.centre[2] for p in wall}:
                    run = sorted((p.centre[0]-p.size[0]/2, p.centre[0]+p.size[0]/2)
                                 for p in wall if p.centre[2] == z)
                    for left, right in zip(run, run[1:]):
                        self.assertAlmostEqual(right[0]-left[1], .024)

    def test_house_paths(self):
        """Walk to every doorstep from the north road, crossing the water only on decks."""
        self.assertEqual(len(HOMES), 10)
        blocked = set()
        for p in self.scene.parts:
            x, y, z = p.centre
            dx, dy, dz = half_bounds(p)
            if not p.solid or z + dz < 0.25 or z - dz > 1.92:
                continue
            for i in range(max(-132, ceil((x - dx - 0.42) * 4)), min(202, floor((x + dx + 0.42) * 4)) + 1):
                for j in range(
                    max(-224, ceil((y - dy - 0.42) * 4)), min(200, floor((y + dy + 0.42) * 4)) + 1
                ):
                    blocked.add((i, j))
        start = tuple(round(v * 4) for v in START[:2])
        reached = {start}
        queue = [start]
        while queue:
            x, y = queue.pop()
            for i, j in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if not (-132 <= i <= 202 and -224 <= j <= 200) or (i, j) in blocked or (i, j) in reached:
                    continue
                if 96 < j < 136 and abs(i) > 10 and abs(i - 108) > 2:
                    continue
                reached.add((i, j))
                queue.append((i, j))
        for name, (x, y, yaw, _, width, *_) in HOMES.items():
            offset = width / 2 + 1.24
            step = (round(4 * (x + sin(radians(yaw)) * offset)), round(4 * (y - cos(radians(yaw)) * offset)))
            self.assertIn(step, reached, name)
            self.assertGreaterEqual(sum(p.group == name and p.mesh == "Sett" for p in self.scene.parts), 4)
        for i in (0, 108):
            for j in range(76, 157):
                self.assertIn((i, j), reached, "Bridge approach is blocked")
