"""Check the generated streets with the same C++ route finder used by recruits."""

import shutil
import subprocess
import tempfile
import unittest
from math import hypot
from pathlib import Path

from hollow import RIVER, SURFACES, Hollow
from patrol import CLEARANCE, LIVERY, MUSTER, POSTS, half_bounds, walk_cells
from village import SERVICES

HERE = Path(__file__).resolve().parent


class PatrolTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scene = Hollow().build()
        cls.cells = walk_cells(cls.scene)

    def test_yard(self):
        self.assertEqual(len(LIVERY), 13)
        self.assertLessEqual(set(LIVERY), set(SURFACES))
        pads = set(MUSTER)
        self.assertEqual(len(pads), len(MUSTER))
        self.assertLessEqual(pads | set(POSTS.values()), {(x, y) for x, y, _ in self.cells})
        bx, by, _ = SERVICES["Barracks"]
        for x, y in pads:
            self.assertTrue(x > bx and abs(y - by) > 1.2)
            self.assertGreaterEqual(min(hypot(x - u, y - v) for u, v in pads if (u, v) != (x, y)), 1.4)
        # Every possible single-player counter position leaves room for five hires.
        for i in range(-28, 29):
            for j in range(-28, 29):
                if hypot(i, j) <= 28:
                    free = sum(hypot(x - bx - i / 10, y - by - j / 10) >= 1.22 for x, y in pads)
                    self.assertGreaterEqual(free, 5)

    def test_clearance(self):
        # Index scenery separately from the generator. Include signs, plants,
        # beams and other shapes that have no player collision.
        by_column = {x: [] for x, _, _ in self.cells}
        for part in self.scene.parts:
            x, y, z = part.centre
            dx, dy, dz = half_bounds(part)
            if z + dz > 0.115 and z - dz <= 2.16:
                for column, objects in by_column.items():
                    if abs(column - x) <= dx + CLEARANCE:
                        objects.append((y, dy, part.group))
        for x, y, z in self.cells:
            self.assertTrue(0 <= z <= 0.115)
            if RIVER[0] <= y <= RIVER[1]:
                self.assertTrue(abs(x) <= 2.5 and z >= 0.069)
            for centre, extent, group in by_column[x]:
                self.assertGreater(abs(y - centre) - extent, CLEARANCE - 1e-6, (x, y, group))

    @unittest.skipUnless(shutil.which("g++"), "Native patrol checks need g++")
    def test_native_patrol(self):
        places = MUSTER + list(POSTS.values())
        lines = [f"{len(self.cells)} {len(MUSTER)} {len(POSTS)}"]
        lines.extend(" ".join(str(100 * v) for v in p) for p in self.cells + places)
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "patrol"
            headers = HERE.parents[1] / "Source" / "Bastionfall" / "Blackthorn"
            subprocess.run(
                [
                    "g++",
                    "-std=c++20",
                    "-Werror",
                    "-Wall",
                    "-Wextra",
                    "-Wshadow",
                    "-I",
                    headers,
                    HERE / "check_patrol.cpp",
                    "-o",
                    exe,
                ],
                check=True,
            )
            subprocess.run([exe], input="\n".join(lines), text=True, check=True, cwd=folder)
