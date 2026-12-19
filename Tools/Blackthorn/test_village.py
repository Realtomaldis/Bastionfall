"""Clearance and draw budgets for the Living level. Units are metres."""

import unittest
from dataclasses import replace
from math import cos, radians, sin

from draw_plan import MOVEMENT, batch_key, detail_range
from entrances import DOORS, PORTALS, SHELTERS, hinge_position, inward
from hollow import Hollow
from patrol import half_bounds
from village import SERVICES


def swung(piece, degrees):
    x, y, _ = hinge_position(piece.group, piece.leaf)
    dx, dy = piece.centre[0] - x, piece.centre[1] - y
    angle = radians(-degrees * piece.leaf)
    return replace(
        piece,
        centre=(
            x + dx * cos(angle) - dy * sin(angle),
            y + dx * sin(angle) + dy * cos(angle),
            piece.centre[2],
        ),
        rotation=(*piece.rotation[:2], piece.rotation[2] - degrees * piece.leaf),
    )


class VillageTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.scene = Hollow().build()

    def test_doors(self):
        self.assertEqual({p[0] for p in PORTALS.values()}, set(SERVICES) - {"Castle"})
        for group, (name, x, y, yaw) in DOORS.items():
            if group in PORTALS:
                self.assertEqual(SERVICES[name], (x, y, 1.32))
            nx, ny, _ = inward(yaw)
            pieces = [p for p in self.scene.parts if p.group == group]
            leaves = [p for p in pieces if p.leaf]
            self.assertEqual({p.leaf for p in leaves}, {-1, 1})
            self.assertFalse(any(p.solid for p in leaves))
            for degrees in range(0, 87, 2):
                for part in leaves:
                    moved = swung(part, degrees)
                    dx, dy, dz = half_bounds(moved)
                    u, v, z = moved.centre
                    across = ((u - x) * ny - (v - y) * nx) * part.leaf
                    extent = abs(ny) * dx + abs(nx) * dy
                    # Never hit the opposite leaf, jamb, floor or lintel.
                    self.assertGreater(across - extent, 0, (name, degrees, moved))
                    self.assertLess(across + extent, 1.08, (name, degrees, moved))
                    self.assertTrue(z - dz > 0.11 and z + dz < 2.52)
                    if degrees == 86:
                        self.assertGreater(across - extent, 0.55)
            # Clear 1.10 m wide path to the counter. Check decorative pieces too.
            for part in pieces:
                if part.leaf:
                    continue
                dx, dy, dz = half_bounds(part)
                u, v, z = part.centre
                if z + dz < 0.23 or z - dz > 2.09:
                    continue
                depth = (u - x) * nx + (v - y) * ny
                if depth + abs(nx) * dx + abs(ny) * dy < -2.8 or depth - abs(nx) * dx - abs(ny) * dy > 1.98:
                    continue
                self.assertGreater(
                    abs((u - x) * ny - (v - y) * nx) - abs(ny) * dx - abs(nx) * dy, 0.55, part
                )

    def test_draw_plan(self):
        batches = set()
        for part in self.scene.parts:
            batches.add(batch_key(part))
            if part.solid or part.leaf or part.group in {"Clearings", "Scale Guide"}:
                self.assertEqual(detail_range(part), 0)
        # Each additional hinged door needs five independent material batches per leaf.
        housing = {key for key in batches if key[0] in SHELTERS and key[-1]}
        self.assertLessEqual(len(housing), 10 * len(SHELTERS))
        self.assertLess(len(batches - housing), 210)
        self.assertLess(sum(detail_range(p) == 0 for p in self.scene.parts), 6000)
        self.assertLessEqual(set(MOVEMENT), {p.surface for p in self.scene.parts})
        # Keep emissive doorways and the keep recognisable when tiny objects are culled.
        for p in self.scene.parts:
            if p.surface in {"glass", "fire", "flame", "amber", "standard"}:
                self.assertEqual(detail_range(p), 0)
