"""Source-level checks only. Play in Editor is still required for collision and lighting."""

import unittest
from math import ceil, cos, floor, hypot, isfinite, radians, sin, tan

from finishes import FAMILIES, FAMILY, FINISHES, GLOW, parameters
from hollow import (
    FIELD_OF_VIEW,
    GATE,
    MAX_DISTANCE,
    NORTH,
    OVERVIEW,
    PLOTS,
    RISE,
    RIVER,
    SPAN,
    START,
    SURFACES,
    WALL,
    Hollow,
)
from patrol import half_bounds
from village import HOMES, THATCHED_HOMES, SERVICES
from wild_meshes import shapes


class LayoutTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stage = Hollow().build()
        cls.bounds = [(p, half_bounds(p)) for p in cls.stage.parts]

    def test_repeatable(self):
        other = Hollow().build()
        self.assertEqual(self.stage.parts, other.parts)
        self.assertEqual(self.stage.lights, other.lights)

    def test_assets_and_transforms(self):
        for p in self.stage.parts:
            self.assertIn(p.surface, SURFACES)
            self.assertTrue(p.mesh in {"Sphere", "Cylinder", "Cube", "Cone"} or p.mesh in shapes(), p.mesh)
            self.assertTrue(all(isfinite(v) for v in p.centre + p.rotation + p.size))
            self.assertGreater(min(p.size), 0)
        bulbs = {p.centre for p in self.stage.parts if p.surface in {"fire", "flame"}}
        for position, radius in self.stage.lights:
            self.assertGreater(radius, 0)
            self.assertIn(position, bulbs)

    def test_rebuilt_landmarks(self):
        self.assertEqual(sum(p.mesh == "Firewood" for p in self.stage.parts), 70)
        self.assertFalse(any(p.group == "Clearings" for p in self.stage.parts))
        parts = self.stage.parts
        self.assertFalse(any(p.mesh == "Cone" for p in parts))
        self.assertEqual(sum(p.mesh == "Spire" for p in parts), 5)
        self.assertEqual(sum(p.mesh == "Stream" for p in parts), 1)
        self.assertEqual(sum(p.mesh == "Pennant" for p in parts), 1)
        for group in HOMES:
            meshes = {p.mesh for p in parts if p.group == group}
            roof = "Sheaf" if group in THATCHED_HOMES else "Shingle"
            self.assertTrue({roof, "Lead", "Ivy", "Hewn", "Ashlar"} <= meshes, group)
        for group in ("East Bridge", "Footbridge"):
            self.assertTrue(any(p.mesh == "Ashlar" and p.group == group for p in parts))

    def test_surface_finishes(self):
        self.assertCountEqual([s for surfaces in FAMILIES.values() for s in surfaces], SURFACES.keys())
        self.assertEqual(set(FAMILIES), set(FINISHES))
        self.assertTrue(set(GLOW).issubset(FAMILIES["Clean"]))
        spatial = {family: f.scale_cm for family, f in FINISHES.items() if f.scale_cm}
        self.assertEqual(set(spatial), {"Meadow", "Earth", "Masonry"})
        self.assertGreater(spatial["Meadow"], spatial["Earth"])
        self.assertGreater(spatial["Earth"], spatial["Masonry"])
        for surface, (_, dry) in SURFACES.items():
            family = FAMILY[surface]
            finish = FINISHES[family]
            params = parameters(family, dry)
            self.assertEqual(params["DryRoughness"], dry)
            self.assertLessEqual(finish.contrast, 0.12)
            self.assertLessEqual(finish.variation, 0.07)
            if family == "Clean":
                self.assertEqual(params, {"DryRoughness": dry})
            if "MinTone" in params:
                self.assertAlmostEqual(params["MinTone"] + params["MaxTone"], 2)
            if finish.wet_roughness is not None:
                self.assertTrue(0 < params["WetRoughness"] < dry)
                self.assertTrue(0 < params["WetTint"] <= 1)
        self.assertGreater(FINISHES["Thatch"].wet_roughness, FINISHES["Slate"].wet_roughness)
        self.assertGreater(FINISHES["Earth"].wet_roughness, FINISHES["Ruts"].wet_roughness)

    def test_thatch_and_slate(self):
        straw = [p for p in self.stage.parts if FAMILY[p.surface] == "Thatch"]
        houses = {"Cottage", "West yard", "Bakehouse", "Far bank"} | THATCHED_HOMES
        self.assertEqual({p.group for p in straw if p.surface == "thatch_base"}, houses)
        self.assertFalse(any(p.solid for p in straw))
        slate = {p.group for p in self.stage.parts if p.surface == "slate"}
        self.assertTrue(slate.isdisjoint(houses))
        self.assertTrue({"Food shop", "Barracks", "Blacksmith", "West Chapel"}.issubset(slate))
        for house in houses:
            pieces = [p for p in straw if p.group == house]
            caps = [p for p in pieces if p.mesh == "Cylinder" and p.rotation[1] == 90]
            self.assertEqual(len(caps), 1, house)
            eaves = [p for p in pieces if p.surface == "thatch_base"]
            self.assertEqual(len(eaves), 2, house)
            self.assertLess(eaves[0].rotation[0] * eaves[1].rotation[0], 0)
            for eave in eaves:
                self.assertGreater(caps[0].centre[2] - eave.centre[2], 2)
                bundles = [
                    p for p in pieces if p.rotation == eave.rotation and p.size[1] > 3 and p.size[0] > 0.3
                ]
                self.assertGreater(len(bundles), 10)
                self.assertGreater(len({p.surface for p in bundles}), 1)
                self.assertGreater(len({p.size[1] for p in bundles}), 1)

    def test_scale_guide_hides_only_wall_and_person(self):
        guide = [p for p in self.stage.parts if p.group == "Scale Guide"]
        self.assertFalse(any(p.solid for p in guide))
        self.assertEqual([p.size for p in guide if p.centre == WALL], [(0.33, 4, 2)])
        self.assertAlmostEqual(max(p.centre[2] + p.size[2] / 2 for p in guide if p.centre != WALL), 1.8)
        banks = [p for p in self.stage.parts if p.group == "Ground" and p.surface == "turf" and p.solid]
        self.assertEqual(len(banks), 2)
        self.assertEqual(tuple(p.centre[1] + sign * p.size[1] / 2 for p, sign in zip(banks, (1, -1))), RIVER)

    def test_plots_are_open(self):
        self.assertEqual(len(PLOTS), 4)
        for x, y, a, b in PLOTS:
            self.assertGreaterEqual(min(a, b), 4)
            for p, (dx, dy, dz) in self.bounds:
                if p.group in {"Clearings", "Scale Guide"} or p.centre[2] + dz <= 0:
                    continue
                if abs(x - p.centre[0]) < dx + a and abs(y - p.centre[1]) < dy + b:
                    self.fail(f"Plot {(x, y)} overlaps {p}")

    def test_walks(self):
        # Allow a 42 cm radius, 192 cm tall capsule. Check step and overhead clearance
        # separately from slopes, whose projected boxes include the high end of the road.
        walks = [
            ((SPAN, 0), GATE[:2]),
            ((10, -3), (64, -3)),
            ((10, 3), (64, 3)),
            ((0, 9), (0, SPAN)),
            ((0, -9), (0, -SPAN)),
            ((-10, 0), (-SPAN, 0)),
            ((27, 19), (27, 39)),
            ((10, -9), (10, 9)),
        ]
        self.assertEqual(START[1], 0)
        self.assertEqual(NORTH[1], 0)
        for (x0, y0), (x1, y1) in walks:
            for p, (dx, dy, dz) in self.bounds:
                if not p.solid or p.centre[2] + dz <= 0.25:
                    continue
                if p.group == "South Rise" and p.centre[1] == 0:
                    continue
                if p.centre[2] - dz >= 1.92:
                    continue
                x, y, _ = p.centre
                gap_x = max(0, min(x0, x1) - x - dx, x - max(x0, x1) - dx)
                gap_y = max(0, min(y0, y1) - y - dy, y - max(y0, y1) - dy)
                self.assertGreaterEqual(hypot(gap_x, gap_y), 0.42, f"{(x0, y0)} to {(x1, y1)} meets {p}")

    def test_paving_clearance(self):
        # Identical or nearly flush tops sharing screen pixels can alternate
        # under camera motion. Sweep in X, including the joints at the gate.
        groups = {
            "Roads",
            "Cart tracks",
            "Road shoulders",
            "Verge stones",
            "Setts",
            "Threshold",
            "Doorsteps",
            "Lanes",
        }
        # Include house paths and the road ends, excluding the upright boundary cairns.
        paving = [
            (p, bounds)
            for p, bounds in self.bounds
            if p.group in groups or p.mesh == "Sett" or (p.group == "Boundary" and p.surface == "silt")
        ]
        self.assertTrue((groups | {"Boundary"}).issubset({p.group for p, _ in paving}))
        active = []
        for p, (dx, dy, dz) in sorted(paving, key=lambda item: item[0].centre[0] - item[1][0]):
            x, y, z = p.centre
            active = [prior for prior in active if prior[0] > x - dx + 1e-6]
            for _, other, half_width, top in active:
                if abs(other.centre[1] - y) < dy + half_width - 1e-6:
                    self.assertGreaterEqual(abs(z + dz - top), 0.012, f"Near-flush faces: {other} and {p}")
            active.append((x + dx, p, dy, z + dz))

    def test_setts_stay_above_roadbed(self):
        road_top = max(p.centre[2] + dz for p, (_, _, dz) in self.bounds if p.group == "Roads")
        for p, (_, _, dz) in self.bounds:
            if p.group in {"Setts", "Threshold"}:
                self.assertGreater(p.centre[2] + dz - road_top, 0.03)
                self.assertFalse(p.solid, "Paving should not jolt the walking camera")

    def test_complete_building_clearance(self):
        # Compare entire silhouettes including eaves, counters, projecting signs and towers.
        # The former Riverside house missed the solid wall test but entered the turret.
        buildings = (
            "Bastion",
            "Cottage",
            "Food shop",
            "Bakehouse",
            "Barracks",
            "West yard",
            "West Chapel",
            "Blacksmith",
            "Far bank",
            "Well",
            "Carters yard",
            *HOMES,
        )
        plots = {}
        for name in buildings:
            parts = [(p, b) for p, b in self.bounds if p.group == name]
            box = [
                (min(p.centre[i] - b[i] for p, b in parts), max(p.centre[i] + b[i] for p, b in parts))
                for i in range(2)
            ]
            for other, prior in plots.items():
                gap = max(max(a - d, c - b) for (a, b), (c, d) in zip(box, prior))
                self.assertGreaterEqual(gap, 0.90, f"{name} too close to {other}")
            plots[name] = box
            for p, b in self.bounds:
                if p.group not in {
                    "Forest",
                    "North Verge",
                    "North Road",
                    "Hurdles",
                    "Graveyard",
                    "South Rise",
                }:
                    continue
                if all(lo - b[i] < p.centre[i] < hi + b[i] for i, (lo, hi) in enumerate(box)):
                    for q, d in parts:
                        if all(abs(p.centre[i] - q.centre[i]) < b[i] + d[i] for i in range(3)):
                            self.fail(f"{p} enters {q}")

    def test_reachable_services(self):
        # Flood the village floor from spawn on a quarter-metre grid. Inflate
        # static obstacles by the walker's radius and leave headroom below arches.
        self.assertEqual(set(SERVICES), {"Castle", "Food shop", "Chapel", "Barracks", "Blacksmith"})
        blocked = set()
        for p, (dx, dy, dz) in self.bounds:
            x, y, z = p.centre
            if not p.solid or z + dz < 0.25 or z - dz > 1.92:
                continue
            for i in range(max(-96, ceil((x - dx - 0.42) * 4)), min(201, floor((x + dx + 0.42) * 4) + 1)):
                for j in range(max(-160, ceil((y - dy - 0.42) * 4)), min(80, floor((y + dy + 0.42) * 4) + 1)):
                    blocked.add((i, j))
        start = (round(START[0] * 4), round(START[1] * 4))
        self.assertNotIn(start, blocked)
        reached = {start}
        frontier = [start]
        while frontier:
            x, y = frontier.pop()
            for i, j in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if -96 <= i <= 200 and -160 <= j < 80 and (i, j) not in blocked and (i, j) not in reached:
                    reached.add((i, j))
                    frontier.append((i, j))
        for name, (x, y, z) in SERVICES.items():
            self.assertTrue((round(x * 4), round(y * 4)) in reached, f"Cannot reach {name}")
            self.assertTrue(1 <= z <= 1.6)
            for other, (u, v, _) in SERVICES.items():
                if name != other:
                    self.assertGreater(hypot(x - u, y - v), 5.6, "Ambiguous service prompts")

    def test_village_clearances(self):
        buildings = [
            (p, extents) for p, extents in self.bounds if p.solid and p.surface in {"plaster", "limewash"}
        ]
        trunks = [(p, extents) for p, extents in self.bounds if p.solid and p.surface == "bark"]
        self.assertGreaterEqual(len(buildings), 7)
        for i, (p, (dx, dy, _)) in enumerate(buildings):
            for other, (ox, oy, _) in buildings[:i] + trunks:
                if p.group == other.group:  # Wall returns meet the lintel and rear wall of the same shop.
                    continue
                gap_x = abs(p.centre[0] - other.centre[0]) - dx - ox
                gap_y = abs(p.centre[1] - other.centre[1]) - dy - oy
                self.assertGreater(max(gap_x, gap_y), 1.0, f"Obstructed eaves: {p} near {other}")
        hurdles = [(p, extents) for p, extents in self.bounds if p.group == "Hurdles"]
        for p, (dx, dy, _) in self.bounds:
            if p.group == "Doorsteps":
                for rail, (ox, oy, _) in hurdles:
                    self.assertTrue(
                        abs(rail.centre[0] - p.centre[0]) > dx + ox
                        or abs(rail.centre[1] - p.centre[1]) > dy + oy,
                        "Blocked doorway",
                    )

    def test_house_and_bridge_faces(self):
        # Window bars, timbers and plank ends must not share vertical planes
        # where they cross. Compare rectangles facing the same way on each axis.
        groups = {
            "Cottage",
            "West yard",
            "Bakehouse",
            "Far bank",
            "Blacksmith",
            "Food shop",
            "Barracks",
            "East Bridge",
            "Footbridge",
            *HOMES,
        }
        planes = {}
        for part, extents in self.bounds:
            if (
                part.group not in groups
                or part.mesh not in {"Cube", "Hewn", "Ashlar"}
                or any(a % 90 for a in part.rotation)
            ):
                continue
            for axis in (0, 1):
                for side in (-1, 1):
                    plane = part.centre[axis] + side * extents[axis]
                    rectangles = planes.setdefault((axis, side, round(plane, 5)), [])
                    for other, bounds in rectangles:
                        self.assertTrue(
                            any(
                                abs(part.centre[i] - other.centre[i]) >= extents[i] + bounds[i] - 1e-6
                                for i in (1 - axis, 2)
                            ),
                            f"Coplanar faces on {part} and {other}",
                        )
                    rectangles.append((part, extents))

    def test_bridge_support(self):
        for group, x in (("East Bridge", 0), ("Footbridge", 27)):
            decks = [p for p in self.stage.parts if p.group == group and p.solid and p.centre[0] == x]
            self.assertEqual(len(decks), 1)
            deck = decks[0]
            self.assertLessEqual(deck.centre[1] - deck.size[1] / 2, RIVER[0])
            self.assertGreaterEqual(deck.centre[1] + deck.size[1] / 2, RIVER[1])
            self.assertGreaterEqual(deck.size[0], 2)
            self.assertLess(abs(deck.centre[2] + deck.size[2] / 2), 0.15)

    def test_overview_framing_at_16_by_9(self):
        # Test an entire rotation at the default pitch with centred focus.
        x, _, z = OVERVIEW
        distance = hypot(x, z)
        width = tan(radians(FIELD_OF_VIEW / 2))
        for radius in (distance, MAX_DISTANCE):
            for px, py, pz in [(SPAN, 0, 0), (-SPAN, 0, RISE), (0, SPAN, 0), (0, -SPAN, 0)]:
                for degrees in range(0, 360, 5):
                    angle = radians(degrees)
                    along = px * cos(angle) + py * sin(angle)
                    across = py * cos(angle) - px * sin(angle)
                    depth = radius - (x * along + z * pz) / distance
                    elevation = (x * pz - z * along) / distance
                    self.assertLess(abs(across), width * depth)
                    self.assertLess(abs(elevation), width * depth * 9 / 16)


if __name__ == "__main__":
    unittest.main()
