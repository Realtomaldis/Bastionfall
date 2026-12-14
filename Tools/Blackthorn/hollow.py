"""Blackthorn Hollow, in metres. +X north, +Y east, +Z up.
Geometry is independent of Unreal so the same plan can be checked before baking.
"""

from dataclasses import dataclass
from math import atan2, cos, degrees, hypot, pi, sin
from random import Random

from village import village

# sRGB, dry roughness. Metalwork, roofs and soil get different wet responses.
SURFACES = {
    "turf": ("465241", 0.93),
    "moss": ("616c48", 0.95),
    "rush": ("988451", 0.94),
    "fern": ("384638", 0.92),
    "pine": ("233831", 0.92),
    "fir": ("324d43", 0.91),
    "shale": ("465158", 0.84),
    "stone": ("74757a", 0.82),
    "ash": ("8b8b7e", 0.85),
    "mortar": ("45474a", 0.91),
    "roof": ("303e4b", 0.63),
    "slate": ("445465", 0.59),
    "timber": ("50392b", 0.82),
    "oak": ("79553a", 0.8),
    "bark": ("382e2c", 0.88),
    "plaster": ("bda37e", 0.87),
    "clay": ("88684e", 0.92),
    "earth": ("806550", 0.94),
    "rut": ("574439", 0.76),
    "grit": ("988775", 0.86),
    "rock": ("625e55", 0.85),
    "iron": ("191f25", 0.46),
    "brass": ("dfbe81", 0.38),
    "banner": ("963e34", 0.9),
    "river": ("315662", 0.21),
    "foam": ("587b80", 0.42),
    "deep": ("203f50", 0.18),
    "fire": ("ffa04f", 0.38),
    "glass": ("ff9b45", 0.45),
    "rain": ("93b5c6", 0.45),
    "chalk": ("cdc3aa", 0.86),
    "cobble": ("706a63", 0.79),
    "silt": ("65543f", 0.91),
    "lichen": ("585c48", 0.92),
    "limewash": ("a29378", 0.9),
    "russet": ("744337", 0.84),
    "reed": ("8a6742", 0.94),
    "straw": ("c7974d", 0.96),
    "wheat": ("d5ad65", 0.95),
    "oat": ("b98945", 0.97),
    "thatch_base": ("94652f", 0.98),
    "canvas": ("c9ad81", 0.96),
    "amber": ("e88536", 0.58),
    "ridge": ("374651", 0.94),
    "steel": ("8192a3", 0.46),
    "boot": ("39211d", 0.83),
    "leather": ("925332", 0.76),
    "crimson": ("c03936", 0.87),
    "forest_cloth": ("387062", 0.94),
    "shadow": ("161826", 0.86),
    "skin": ("e8a674", 0.85),
    "umber": ("ad6c47", 0.85),
}

# Buildable clearings (centre, half-lengths). No landmarks or trees within.
PLOTS = ((25, 8, 5, 4), (9, -23, 4, 4), (-8, 17, 4, 4), (-14, -10, 4, 4))
START = (47, 0, 1.15)
NORTH = (42, 0, 1.68)
OVERVIEW = (70.154, 0, 150.45)
FIELD_OF_VIEW = 84.0
MAX_DISTANCE = 200.0
GATE = (1, 0, 1.68)
WALL = (25, 7, 1.0)
RIVER = (24, 34)
SPAN = 66
RISE = 4.0


@dataclass(frozen=True)
class Part:
    group: str
    mesh: str
    surface: str
    centre: tuple
    size: tuple
    rotation: tuple  # roll, pitch, yaw in degrees
    solid: bool


class Hollow:
    def __init__(self, seed=1701):
        self.rng = Random(seed)
        self.parts = []
        self.lights = []
        self.group = "Ground"

    def add(self, surface, centre, size, *, mesh="Cube", roll=0, pitch=0, yaw=0, solid=False):
        self.parts.append(Part(self.group, mesh, surface, centre, size, (roll, pitch, yaw), solid))

    def beam(self, surface, start, end, width, depth=None):
        dx, dy, dz = (b - a for a, b in zip(start, end))
        middle = tuple((a + b) / 2 for a, b in zip(start, end))
        length = hypot(dx, dy)
        self.add(
            surface,
            middle,
            (hypot(length, dz), width, depth or width),
            yaw=degrees(atan2(dy, dx)),
            pitch=degrees(atan2(dz, length)),
        )

    def lantern(self, x, y, z, radius=5):
        self.add("fire", (x, y, z), (0.24, 0.24, 0.43))
        for h in (-0.24, 0.24):
            self.add("iron", (x, y, z + h), (0.35, 0.35, 0.075))
        for i in (-0.12, 0.12):
            for j in (-0.12, 0.12):
                self.add("iron", (x + i, y + j, z), (0.028, 0.028, 0.46))
        self.add("brass", (x, y, z + 0.33), (0.32, 0.32, 0.19), mesh="Cone")
        self.lights.append(((x, y, z), radius))

    def terrain(self):
        self.group = "Ground"
        # Banks are separate solid slabs. Both crossings have real walkable decks.
        self.add("ridge", (0, 0, -2.6), (560, 560, 1.1), solid=True)
        for left, right in ((-78, RIVER[0]), (RIVER[1], 78)):
            self.add("turf", (0, (left + right) / 2, -1), (156, right - left, 2), solid=True)
        self.add("river", (0, 29, -0.44), (156, 10, 0.2), solid=True)
        self.add("deep", (0, 29, -0.345), (156, 5.8, 0.067))
        for _ in range(240):
            self.add(
                "foam",
                (self.rng.uniform(-69, 69), self.rng.uniform(24.3, 33.7), -0.288),
                (self.rng.uniform(0.12, 0.64), 0.042, 0.018),
                yaw=self.rng.uniform(-8, 8),
            )
        for y in (23.9, 34.1):
            for _ in range(140):
                x = self.rng.uniform(-68, 68)
                if abs(x) < 4 or abs(x - 27) < 2:
                    continue
                self.add("shale", (x, y, -0.42), (0.85, 0.8, 0.9), roll=17, yaw=x * 9)
                for _ in range(3):
                    self.add(
                        "rush",
                        (x + self.rng.uniform(-0.25, 0.25), y, 0.23),
                        (0.04, 0.04, self.rng.uniform(0.5, 1.4)),
                        roll=self.rng.uniform(-20, 20),
                    )

        self.roads()
        self.bridge(0, 6.8)
        self.bridge(27, 2.6)
        self.group = "South Rise"
        pitch = -degrees(atan2(RISE, 40))
        self.add("rock", (-38, 0, RISE / 2 - 0.55), (hypot(40, RISE), 12, 1.1), pitch=pitch, solid=True)
        self.add("earth", (-38, 0, RISE / 2 + 0.033), (hypot(40, RISE), 6.2, 0.04), pitch=pitch)
        self.add("rock", (-66, 0, RISE / 2), (16.2, 13, RISE), solid=True)
        self.add("earth", (-66, 0, RISE + 0.02), (16, 6.2, 0.04))
        for s in (-1, 1):
            for i in range(17):
                x = -20 - 2.6 * i
                h = min(RISE, (-x - 18) * 0.1)
                self.add(
                    "shale",
                    (x, s * 6.4, h / 2),
                    (3.59, 2.52, h + 1.25),
                    yaw=8 * sin(x),
                    roll=s * (9 + 6 * cos(i)),
                    pitch=11 * cos(2 * i),
                    solid=True,
                )
                self.add(
                    "lichen",
                    (x + sin(x), s * 7.35, h * 0.19),
                    (5.6, 4.92, h * 1.35 + 1.1),
                    mesh="Sphere",
                    pitch=9 * sin(x),
                )
                self.add(
                    "rock",
                    (x + 0.33, s * 5.1, h + 0.12),
                    (2.53, 1.74, 0.76 + 0.42 * cos(x)),
                    mesh="Sphere",
                    roll=s * 12,
                    yaw=27 * i,
                )
            for x in (-55, -39, -23):
                self.add("ash", (x, s * 4.35, (-x - 18) * 0.1 + 0.49), (0.43, 0.43, 1.1), solid=True)

        self.group = "Clearings"
        for x, y, a, b in PLOTS:
            self.add("moss", (x, y, 0.012), (2 * a, 2 * b, 0.02))
            for i in (-a, a):
                for j in (-b, b):
                    self.add("chalk", (x + i, y + j, 0.075), (0.28, 0.28, 0.18), yaw=9)

    def paving(self):
        # Keep the exposed faces in separate courses. At low camera angles even a
        # few overlapping coplanar centimetres can sparkle as the camera moves.
        rng = Random(730)
        self.group = "Threshold"
        for i in range(11):
            self.add(
                rng.choice(("stone", "rock", "cobble")),
                (0.99 + i * 0.79, 0, 0.021),
                (0.73, 3.47, 0.113),
                yaw=rng.uniform(-0.45, 0.45),
            )

        self.group = "Setts"
        # Stagger joints across the lane, preserving a corridor for each wheel.
        # Each sett fits inside its own cell, including its small rotation.
        for i in range(118):
            x = 9.68 + i * 0.48
            track = 0.095 * sin(0.39 * x)
            for lo, hi in ((-2.79, -1.39 + track), (-0.78 + track, 0.78 + track), (1.39 + track, 2.79)):
                count = 3 + (i % 2)
                step = (hi - lo) / count
                for j in range(count):
                    if x > 14 and rng.random() < 0.48 + 0.25 * cos(x * 0.54):
                        continue
                    y = lo + step * (j + 0.5)
                    # The lowest exposed face stands over 3 cm above the roadbed.
                    self.add(
                        rng.choice(("rock", "cobble", "clay", "rock", "grit", "cobble")),
                        (x, y, 0.016),
                        (
                            rng.uniform(0.387, 0.428),
                            step - rng.uniform(0.05, 0.082),
                            rng.uniform(0.086, 0.112),
                        ),
                        yaw=rng.uniform(-2.3, 2.3),
                    )

        self.group = "Cart tracks"
        for side in (-1, 1):
            for i in range(39):
                x = 10.15 + 1.45 * i
                self.add(
                    "rut",
                    (x, 1.085 * side + 0.095 * sin(0.39 * x), 0.01),
                    (1.392, rng.uniform(0.27, 0.385), 0.068),
                    yaw=2.1 * cos(0.39 * x),
                )
        self.group = "Verge stones"
        for side in (-1, 1):
            for i in range(170):
                x = 7.2 + 0.345 * i
                if rng.random() < 0.25:
                    continue
                self.add(
                    rng.choice(("rock", "grit", "clay")),
                    (x, side * rng.uniform(3.06, 3.72), 0.025),
                    (rng.uniform(0.13, 0.225), rng.uniform(0.10, 0.18), rng.uniform(0.087, 0.15)),
                    mesh="Sphere",
                    yaw=rng.uniform(0, 180),
                )

    def roads(self):
        self.group = "Roads"
        for lo, hi in ((-SPAN, -3.5), (3.5, 24), (34, SPAN)):
            self.add("earth", (0, (lo + hi) / 2, -0.015), (6.6, hi - lo, 0.08))
        self.add("earth", (24, 0, -0.015), (84, 7, 0.08))

        # Broken earth shoulders, including the lanes either side of the river.
        self.group = "Road shoulders"
        rng = Random(129)
        for side in (-1, 1):
            for i in range(55):
                x = -17.22 + i * 1.51
                self.add(
                    rng.choice(("silt", "earth", "silt")),
                    (x, side * 3.48, -0.012),
                    (1.40, rng.uniform(0.39, 0.81), 0.11),
                    yaw=rng.uniform(-4, 4),
                )
            for i in range(-43, 44):
                y = i * 1.5
                if abs(y) < 5 or 23 < y < 35:
                    continue
                self.add(
                    "silt",
                    (side * 3.28, y, -0.012),
                    (rng.uniform(0.37, 0.76), 1.4, 0.11),
                    yaw=rng.uniform(-4, 4),
                )

        self.paving()
        self.group = "North Road"

        for x, y in ((11.32, 3.94), (33, -3.95), (48, 4.15)):
            side = 1 if y > 0 else -1
            self.add("timber", (x, y, 1.63), (0.22, 0.22, 3.3), solid=True)
            self.add("oak", (x, y - 0.34 * side, 3.05), (0.17, 1.23, 0.15))
            self.beam("timber", (x, y, 2.4), (x, y - 0.6 * side, 3.05), 0.13)
            self.lantern(x, y - 0.77 * side, 2.57)

    def bridge(self, x, w):
        self.group = "East Bridge" if x == 0 else "Footbridge"
        self.add("timber", (x, 29, -0.15), (w, 10.6, 0.44), solid=True)
        # Let the planks overhang the deck so their edges never share its side face.
        for i in range(26):
            self.add("oak" if i % 3 else "timber", (x, 24 + i * 0.4, 0.074), (w + 0.1, 0.378, 0.048))
        for s in (-1, 1):
            for i in range(6):
                self.add("timber", (x + s * (w / 2 - 0.09), 24 + i * 2, 0.04), (0.24, 0.28, 2.3))
                self.add("iron", (x + s * (w / 2 - 0.09), 24 + i * 2, 1), (0.265, 0.29, 0.12))
            self.add("oak", (x + s * (w / 2 - 0.09), 29, 0.87), (0.18, 10.48, 0.17), solid=True)
            self.add("timber", (x + s * (w / 2 - 0.09), 29, 0.42), (0.15, 10.43, 0.16), solid=True)
            for i in range(5):
                u = x + s * (w / 2 - 0.09)
                v = 24 + i * 2
                self.beam("timber", (u, v, 0.4), (u, v + 2, 0.87), 0.11)
                self.beam("oak", (u + 0.06 * s, v, 0.87), (u + 0.06 * s, v + 2, 0.4), 0.10)

    def thatch(self, x, y, eave, length, width, height):
        """Lay bundles down each pitch, with a folded cap and paired hazel spars."""
        # Independent of the forest/road stream. Re-roofing a house must not move a tree.
        rng = Random(self.group)
        run = hypot(height, width / 2)
        slope = degrees(atan2(height, width / 2))
        across, rise = width / (2 * run), height / run
        peak = eave + height
        count = round(length / 0.39)
        spacing = length / count
        for side in (-1, 1):
            # Distance down the pitch and depth above it are measured in metres.
            def on_slope(u, down, depth, side=side):
                return (
                    x + u,
                    y + side * (across * down + rise * depth),
                    peak - rise * down + across * depth,
                )

            self.add("reed", on_slope(0, run / 2, 0), (length, run, 0.24), roll=side * slope)
            # A darker, packed edge below the long dress coat.
            self.add(
                "thatch_base",
                on_slope(0, run - 0.12, 0.052),
                (length + 0.04, 0.46, 0.38),
                roll=side * slope,
            )
            for i in range(count):
                u = (i + 0.5) * spacing - length / 2
                tip = run + rng.uniform(0.165, 0.32)
                top = rng.uniform(0.287, 0.345)
                straw = rng.choice(("straw", "straw", "wheat", "oat"))
                self.add(
                    straw,
                    on_slope(u, tip / 2, top - 0.152),
                    (spacing - 0.006, tip, 0.304),
                    roll=side * slope,
                )
                # Coarse, broken strands run parallel to the drainage direction.
                # Keep their width visible from the street, without hairline geometry.
                for sign in (-1, 1):
                    start = rng.uniform(0.22, 1.21)
                    end = tip + rng.uniform(-0.28, 0.06)
                    self.add(
                        rng.choice(("wheat", "straw", "oat")),
                        on_slope(u + sign * 0.094, (start + end) * 0.5, top),
                        (rng.uniform(0.061, 0.106), end - start, 0.055),
                        roll=side * slope,
                    )
                fold = 0.93 + 0.063 * cos(i * 0.82)
                self.add(
                    "oat" if i % 3 else "straw",
                    on_slope(u, fold / 2, 0.374),
                    (spacing - 0.009, fold, 0.143),
                    roll=side * slope,
                )
            # Round the verges at both ends, including where they face the north road.
            for sign in (-1, 1):
                u = sign * length / 2
                self.add(
                    "straw",
                    on_slope(u, run * 0.508, 0.14),
                    (0.32, 0.48, run + 0.24),
                    roll=side * (90 + slope),
                    mesh="Cylinder",
                )
                self.add(
                    "timber", on_slope(u, run / 2, -0.11), (0.19, run + 0.18, 0.155), roll=side * slope
                )
            ties = round(length / 1.07)
            for i in range(ties):
                u = length * ((i + 0.5) / ties - 0.5)
                self.beam("oak", on_slope(u - 0.33, -0.2, 0.475), on_slope(u + 0.33, 0.94, 0.475), 0.075)
                self.beam("oak", on_slope(u + 0.33, -0.2, 0.502), on_slope(u - 0.33, 0.94, 0.502), 0.073)
        self.add("wheat", (x, y, peak + 0.38), (0.54, 0.70, length + 0.25), mesh="Cylinder", pitch=90)

    def gable(self, x, y, eave, length, width, height, thatch=False):
        if thatch:
            self.thatch(x, y, eave, length, width, height)
            return
        slope = degrees(atan2(height, width / 2))
        run = hypot(height, width / 2)
        for s in (-1, 1):
            self.add(
                "roof",
                (x, y + s * width / 4, eave + height / 2),
                (length, run, 0.21),
                roll=s * slope,
            )
            # Split the roof into overlapping courses with staggered vertical seams.
            for i in range(10):
                f = (i + 0.5) / 10
                count = round(length / 1.09) + i % 2
                for j in range(count):
                    tile = x - length / 2 + length * (j + 0.5) / count
                    finish = "slate" if (i * 3 + j * 5) % 7 < 3 else "roof"
                    self.add(
                        finish,
                        (tile, y + s * width * f / 2, eave + height * (1 - f) + 0.155),
                        (length / count - 0.015, run / 10 + 0.023, 0.095),
                        roll=s * (slope + 7),
                    )
            for side in (-1, 1):
                self.add(
                    "timber",
                    (x + side * length * 0.5, y + s * width / 4, eave + height / 2),
                    (0.21, run + 0.23, 0.34),
                    roll=s * slope,
                )
        self.add("iron", (x, y, eave + height + 0.09), (length + 0.33, 0.32, 0.33), roll=45)

    def cottage(self):
        self.group = "Cottage"
        # Ridge faces the viewer travelling south. Entrance and log store face the road.
        self.add("plaster", (20, -9, 1.98), (8, 6, 3.84), solid=True)
        self.add("mortar", (20, -9, 0.37), (8.23, 6.2, 0.74))
        for i in range(11):
            self.add("plaster", (20, -9, 4 + 0.2 * i), (8, 5.95 - 0.5 * i, 0.2))
        self.gable(20, -9, 3.48, 9.3, 7.65, 3, thatch=True)
        for x in (15.96, 18, 20, 22, 24.04):
            self.add("timber", (x, -5.98, 2), (0.19, 0.23, 4))
        # Project rails past the posts so their crossing faces stay distinct in rain.
        for z in (0.76, 2.86, 3.48):
            self.add("oak", (20, -5.94, z), (8.35, 0.18, 0.18))
            self.add("timber", (24.074, -9, z), (0.18, 6.28, 0.14))
        for y in (-12, -10.48, -7.52):
            self.add("timber", (24.045, y, 2), (0.19, 0.19, 4))
        for s in (-1, 1):
            self.beam("timber", (24.08, -9, 5.92), (24.08, -9 + s * 2.63, 3.65), 0.16)
            self.beam("oak", (24.09, -9 + s * 1.54, 0.84), (24.09, -9 + s * 2.88, 2.79), 0.15)
        self.add("timber", (24.045, -9, 3.04), (0.19, 0.19, 6.08))
        self.add("bark", (24.12, -9, 1.84), (0.16, 1.95, 1.72))
        self.add("glass", (24.22, -9, 1.84), (0.08, 1.64, 1.45))
        for j in range(-2, 3):
            self.add("oak", (24.29, -9 + 0.34 * j, 1.84), (0.12, 0.055, 1.46))
        for z in (1.43, 1.96, 2.45):
            self.add("timber", (24.324, -9, z), (0.09, 1.7, 0.066))
        for x in (17, 21, 23):
            self.add("bark", (x, -5.93, 1.87), (1.49, 0.18, 1.51))
            self.add("glass", (x, -5.823, 1.87), (1.25, 0.04, 1.24))
            for offset in (-0.35, 0, 0.35):
                self.add("timber", (x + offset, -5.779, 1.87), (0.064, 0.11, 1.28))
                self.add("oak", (x, -5.756, 1.87 + offset), (1.32, 0.108, 0.064))
            self.add("oak", (x, -5.76, 1.08), (1.66, 0.46, 0.16))
        self.add("bark", (19, -5.86, 1.25), (1.63, 0.2, 2.58))
        for i in range(7):
            self.add("oak" if i % 2 else "timber", (18.43 + i * 0.19, -5.73, 1.25), (0.18, 0.14, 2.3))
        for z in (0.54, 1.85):
            self.add("iron", (19, -5.635, z), (1.21, 0.074, 0.12))
        self.add("brass", (19.47, -5.58, 1.18), (0.12, 0.135, 0.12), mesh="Sphere")
        self.add("stone", (19, -5.52, 0.1), (1.86, 0.84, 0.22), solid=True)
        self.add("roof", (19, -5.27, 2.9), (2.35, 1.6, 0.2), roll=21)
        self.lantern(20, -5.54, 2.29, 4)
        for i in range(13):
            self.add(
                ["ash", "shale", "stone"][i % 3],
                (17, -10.8, 4.42 + i * 0.24),
                (0.91, 0.86, 0.235),
                yaw=i % 2,
            )
        self.add("mortar", (17, -10.8, 7.49), (1.1, 1.05, 0.3))
        for row in range(4):
            for i in range(8 - row):
                self.add(
                    "oak" if i % 2 else "timber",
                    (21 + (0.23 * i) + row * 0.11, -5.48, 0.14 + 0.207 * row),
                    (0.225, 0.225, self.rng.uniform(0.68, 0.99)),
                    mesh="Cylinder",
                    roll=90,
                )

    def arch(self, x, base, radius, width):
        # Radial blocks in the YZ plane, plus a taller keystone.
        n = 17
        for i in range(n):
            angle = (i + 0.5) * pi / n
            h = width * (1.45 if i == n // 2 else 1)
            r = radius + h / 2
            self.add(
                "ash" if i % 3 else "stone",
                (x, r * cos(angle), base + r * sin(angle)),
                (0.54, (radius + width) * pi / n * 0.98, h),
                roll=90 - degrees(angle),
            )

    def keep(self):
        self.group = "Bastion"
        # A walkable, open gate. Hidden detail collisions never narrow the throat.
        for s in (-1, 1):
            self.add("mortar", (6, s * 4.3, 3), (2.1, 4.6, 6), solid=True)
            self.add("stone", (-0.25, s * 7, 2.03), (12.6, 1.32, 4.06), solid=True)
            for i in range(9):
                self.add("shale", (5.75 - i * 1.48, s * 7, 4.49), (0.8, 1.46, 0.95))
            for z in (1, 3.9):
                self.add("ash", (0, s * 7, z), (13.5, 1.47, 0.21))
            self.add("stone", (-6, s * 4.2, 2.03), (1.6, 4.6, 4.06), solid=True)
            self.spire(5.75, s * 5.45, 2.27, 8.41, 4.5)
            self.spire(-6, s * 6, 1.46, 5.85, 2.9)
            for i in range(7):
                self.add(
                    ["ash", "stone", "stone"][i % 3],
                    (7.14, s * 2.31, 0.21 + 0.421 * i),
                    (0.62, 0.63, 0.406),
                )
            self.add("iron", (7.35, s * 2.31, 2.82), (0.39, 0.81, 0.15))
            self.add("timber", (7.35, s * 3, 1.52), (0.41, 0.49, 3.05))
            self.add("oak", (7.73, s * 3, 3.22), (1.62, 0.21, 0.22))
            self.beam("timber", (7.4, s * 3, 2.45), (8.23, s * 3, 3.14), 0.18)
            self.lantern(8.14, s * 3, 2.7, 7.5)
            # Folded gate leaves inside the arch.
            for j in range(6):
                self.add(
                    "oak" if j % 2 else "timber", (5.28 + 0.32 * j, s * 1.97, 1.56), (0.307, 0.16, 3.12)
                )
            for z in (0.48, 1.45, 2.66):
                self.add("iron", (6, s * 1.86, z), (1.87, 0.08, 0.14))
            self.add("banner", (8.06, s * 5.45, 5.9), (0.085, 1.38, 3.75))
            for t in (-0.56, 0.56):
                self.add("brass", (8.115, s * 5.45 + t, 5.9), (0.04, 0.045, 3.6))
            for surf, w in (("brass", 0.8), ("banner", 0.6)):
                self.add(
                    surf,
                    (8.11 + (0.021 if w == 0.6 else 0), s * 5.45, 6.31),
                    (w, w, 0.025),
                    mesh="Cylinder",
                    pitch=90,
                )
            self.add("brass", (8.165, s * 5.45, 5.68), (0.026, 0.1, 1.24))
        self.add("stone", (6, 0, 5.72), (2.11, 5.35, 1.62), solid=True)
        # Fill the spandrels between the round arch and the flat lintel.
        for side in (-1, 1):
            self.add("mortar", (6, side * 1.84, 4.53), (2.08, 0.42, 0.96))
            self.add("stone", (6, side * 1.43, 4.77), (2.14, 0.44, 0.46))
        self.arch(7.12, 2.92, 2.02, 0.59)
        self.arch(4.91, 2.92, 2.02, 0.52)
        self.add("oak", (6, 0, 6.51), (2.91, 7.14, 0.34))
        for y in range(-3, 4):
            self.add("shale", (6, y, 6.98), (2.78, 0.61, 0.76))
        self.add("iron", (7.65, 0, 6.12), (0.29, 1.01, 1.01), roll=45)
        self.add("brass", (7.82, 0, 6.12), (0.09, 0.65, 0.65), roll=45)
        self.add("fire", (7.89, 0, 6.12), (0.08, 0.4, 0.4), roll=45)
        self.spire(-3.05, 0, 3.32, 13.44, 10.1)
        # A second lit threshold visible through the open gate.
        self.add("iron", (0.34, 0, 1.9), (0.27, 2.32, 3.84))
        for i in range(11):
            self.add("oak" if i % 2 else "timber", (0.49, (i - 5) * 0.19, 1.65), (0.13, 0.17, 3.31))
        for z in (0.5, 2.8):
            self.add("iron", (0.58, 0, z), (0.09, 2.18, 0.14))
        self.add("glass", (0.51, 0, 3.57), (0.09, 1.95, 0.34))
        for s in (-1, 1):
            self.lantern(0.53, s * 1.43, 2.47, 4.3)
            self.add("ash", (0.38, s * 1.19, 2), (0.4, 0.27, 4.1))
        self.add("ash", (0.39, 0, 4.12), (0.41, 2.71, 0.22))
        self.add("brass", (-3.05, 0, 23.72), (0.19, 0.19, 2.6), mesh="Cylinder")
        self.add("banner", (-3.05, 1.82, 24.17), (0.06, 3.55, 1.18), pitch=4, roll=9)
        for x in (-5, 4):
            for s in (-1, 1):
                self.add("timber", (x, s * 3.87, 0.94), (0.23, 0.23, 1.88))
                self.lantern(x, s * 3.87, 2.03, 3.6)

        self.ramparts()

    def ramparts(self):
        rng = Random(303)
        for s in (-1, 1):
            # Stagger block joints and darken the courses beside the damp ground.
            for row in range(8):
                count = 11 + row % 2
                for i in range(count):
                    x = -5.48 + (i + 0.5) * 10.72 / count
                    stone = rng.choice(
                        ("lichen", "shale", "stone")
                        if row < 2
                        else ("ash", "stone", "stone", "stone", "shale")
                    )
                    self.add(
                        stone,
                        (x, s * 7.64, 0.25 + row * 0.49),
                        (10.72 / count - 0.035, rng.uniform(0.14, 0.23), 0.46),
                    )
            for x in (-3.14, 0, 3.14):
                self.add("mortar", (x, 7.80 * s, 1.75), (0.62, 0.49, 3.51))
                self.add("ash", (x, 7.82 * s, 3.58), (0.8, 0.66, 0.29))
                self.add("shale", (x, 7.89 * s, 0.52), (0.86, 0.72, 1.04))
            for x in (-1.58, 1.58):
                self.add("iron", (x, s * 7.79, 2.57), (0.15, 0.082, 1.16))
                self.add("ash", (x, s * 7.8, 3.25), (0.56, 0.14, 0.21))
            # A lantern on each return makes the lane ends legible in mist.
            self.add("oak", (0, s * 8.14, 3.43), (0.18, 1.24, 0.19))
            self.lantern(0, s * 8.56, 2.95, 4.4)
            self.add("banner", (-6.87, s * 3.55, 2.67), (0.1, 1.1, 2.56))
            self.add("brass", (-6.96, s * 3.55, 2.94), (0.07, 0.5, 0.5), roll=45)
            self.add("banner", (-7.01, s * 3.55, 2.94), (0.07, 0.3, 0.3), roll=45)
        self.add("oak", (-6.97, 0, 4.14), (0.71, 9.27, 0.32))

    def porch(self):
        # Bell chapel. Recessed planks and a small lit quatrefoil above the door.
        for i in range(11):
            self.add("oak" if i % 3 else "timber", (4.15, -35.06 + i * 0.212, 1.66), (0.17, 0.197, 3.32))
        for z in (0.78, 2.51):
            self.add("iron", (4, -34, z), (0.15, 2.29, 0.137))
        self.add("iron", (3.99, -34, 1.72), (0.15, 0.103, 3.42))
        for side in (-1, 1):
            y = -34 + 1.48 * side
            for j in range(8):
                self.add("ash" if j % 3 else "stone", (4.17, y, 0.234 + j * 0.465), (0.64, 0.46, 0.442))
            self.beam("ash", (4.03, y, 3.65), (4.03, -34, 4.52), 0.35)
            self.lantern(3.68, y, 2.4, 4.07)
            self.add(
                "amber", (3.815, -34 + 0.4 * side, 5.96), (0.61, 0.61, 0.12), mesh="Cylinder", pitch=90
            )
            self.add(
                "amber", (3.815, -34, 5.96 + 0.4 * side), (0.61, 0.61, 0.12), mesh="Cylinder", pitch=90
            )
            for x in (5, 7.5, 10, 12.5, 15):
                self.add("shale", (x, -34 + side * 3.12, 0.49), (0.74, 1.05, 1.0))
        self.add("brass", (3.73, -34, 5.96), (0.11, 0.33, 0.33), roll=45)
        self.add("shale", (3.77, -34, 0.079), (1.38, 3.28, 0.16))
        self.add("timber", (14, -35.83, 12.17), (0.25, 2.88, 0.23))
        self.add("brass", (14, -35.83, 10.89), (1.25, 1.25, 0.16), mesh="Cylinder")
        self.add("iron", (14, -35.83, 10.74), (0.21, 0.21, 0.27), mesh="Sphere")
        for i in range(4):
            x = 6.23 + i * 2.5
            self.add("iron", (x, -30.75, 3.14), (0.43, 0.076, 0.092))
            if i < 3:
                self.add("ash", (x - 1.23, -37.09, 2.45), (0.49, 0.61, 4.91))
                self.add("iron", (x, -37.07, 3.06), (0.77, 0.19, 2.86))
                self.add("amber", (x, -37.18, 3.10), (0.38, 0.09, 2.48))
                self.add("iron", (x, -37.25, 3.14), (0.43, 0.076, 0.092))
        for y in (-31, -37):
            self.add("mortar", (10, y, 0.41), (11.08, 0.47, 0.8))

    def spire(self, x, y, radius, h, top):
        d = radius * 2
        self.add("stone", (x, y, h / 2), (d, d, h), mesh="Cylinder", solid=True)
        for z in (0.6, h * 0.47, h - 0.6, h - 0.18):
            self.add("shale", (x, y, z), (d + 0.45, d + 0.45, 0.33), mesh="Cylinder")
        # Stagger visible stone courses and leave recessed mortar joints.
        count = round(2 * pi * radius / 0.88)
        for k in range(int(h * 0.77 / 0.48)):
            for j in range(count):
                a = (j + (k % 2) / 2) * 2 * pi / count
                surface = ("stone", "stone", "ash", "stone", "stone", "shale")[
                    (j * 37 + k * 17 + j * k) % 6
                ]
                r = radius - 0.082
                self.add(
                    surface,
                    (x + r * cos(a), y + r * sin(a), k * 0.48 + 0.24),
                    (0.22, 2 * radius * sin(pi / count) * 0.966, 0.456),
                    yaw=degrees(a),
                )
        for i in range(12):
            a = i * pi / 6
            u, v = cos(a), sin(a)
            self.add("mortar", (x + radius * u, y + radius * v, h - 1.92), (0.16, 0.48, 1.56), yaw=i * 30)
            self.add(
                "glass",
                (x + (radius + 0.09) * u, y + (radius + 0.09) * v, h - 1.91),
                (0.06, 0.21, 1.07),
                yaw=i * 30,
            )
            if i % 2:
                self.add(
                    "ash", (x + radius * u, y + radius * v, h * 0.36), (0.52, 0.53, h * 0.72), yaw=i * 30
                )
        self.add("roof", (x, y, h + top / 2), (d + 1.6, d + 1.6, top), mesh="Cone")
        for k in range(1, 8):
            f = k / 8
            size = (d + 1.6) * (1 - f) + 0.1
            self.add("slate" if k % 2 else "roof", (x, y, h + top * f), (size, size, 0.14), mesh="Cylinder")
        self.add("slate", (x, y, h + 0.43), (d + 1.9, d + 1.9, 0.96), mesh="Cone")
        self.add("brass", (x, y, h + top), (0.36, 0.36, 0.52), mesh="Sphere")

    def chapel(self):
        self.group = "West Chapel"
        self.add("stone", (10, -34, 2.93), (11, 6, 5.86), solid=True)
        self.gable(10, -34, 5.2, 12.31, 7.04, 4.08)
        for i in range(10):
            self.add("stone", (10, -34, 6.02 + i * 0.32), (10.93, 5.55 - i * 0.55, 0.32))
        for x in (5, 7.5, 10, 12.5, 15):
            self.add("shale", (x, -30.98, 2.56), (0.53, 0.82, 5.12))
            if x < 15:
                self.add("iron", (x + 1.23, -30.93, 3.06), (0.77, 0.19, 2.86))
                self.add("glass", (x + 1.23, -30.82, 3.1), (0.38, 0.09, 2.48))
        self.add("mortar", (4.38, -34, 2), (0.35, 2.74, 4.05))
        self.add("ash", (4.24, -34, 5.96), (0.54, 2.08, 2.08), roll=45)
        self.add("iron", (3.94, -34, 5.96), (0.17, 1.55, 1.55), roll=45)
        self.add("stone", (14, -35.83, 5), (3, 3, 10), solid=True)
        # Face the join between the tower and nave without widening either collider.
        self.add("stone", (15.51, -35.83, 5), (0.12, 2.99, 9.98))
        for y in (-37, -34.66):
            self.add("ash", (14, y, 11.14), (2, 0.59, 2.55))
        self.add("shale", (14, -35.83, 12.61), (2.21, 3.43, 0.49))
        self.add("brass", (14, -35.83, 11.65), (1.12, 1.12, 1.5), mesh="Cone")
        self.porch()
        self.group = "Graveyard"
        for x in (7, 10, 13, 16):
            for y in (-41, -44, -47):
                self.add(
                    "stone", (x, y, 0.64), (0.38, 0.86, 1.37), roll=self.rng.uniform(-17, 17), solid=True
                )
                self.add("shale", (x + 1, y, 0.12), (1.92, 0.91, 0.24))

    def tree(self, x, y, h):
        rng = self.rng
        self.add("bark", (x, y, h * 0.32), (0.057 * h, 0.057 * h, h * 0.64), mesh="Cylinder", solid=True)
        for k in range(5):
            a = k * 1.257 + h
            self.beam("bark", (x, y, 0.65), (x + 1.3 * cos(a), y + 1.3 * sin(a), 0.01), 0.21)
        if rng.random() < 0.26:
            # Bare thorn coppice
            for i in range(8):
                a = rng.random() * 2 * pi
                root = (x, y, h * rng.uniform(0.25, 0.56))
                elbow = (x + h * 0.17 * cos(a), y + h * 0.17 * sin(a), root[2] + h * 0.135)
                self.beam("bark", root, elbow, h * 0.024)
                for delta in (-0.65, 0.65):
                    self.beam(
                        "bark",
                        elbow,
                        (
                            elbow[0] + h * 0.12 * cos(a + delta),
                            elbow[1] + h * 0.12 * sin(a + delta),
                            elbow[2] + h * 0.2,
                        ),
                        h * 0.011,
                    )
        else:
            for k in range(5):
                d = h * (0.427 - k * 0.051) * rng.uniform(0.92, 1.11)
                self.add(
                    "fir" if k in (1, 4) else "pine",
                    (x + 0.07 * k, y, h * (0.435 + k * 0.106)),
                    (d, d, h * 0.385),
                    mesh="Cone",
                    roll=rng.uniform(-5, 5),
                    pitch=rng.uniform(-6, 6),
                )
            # Tilt the outer boughs down independently to break up the cone outlines.
            # A separate seed preserves tree positions and open sightlines.
            branches = Random(round((x + 79) * 301 + y))
            for k in range(3):
                for j in range(6 - k):
                    angle = j * 2 * pi / (6 - k) + k * 2 + h
                    radius = h * (0.154 - 0.026 * k) * branches.uniform(0.81, 1.12)
                    d = h * (0.165 - k * 0.017)
                    self.add(
                        "fir" if (k + j) % 3 == 0 else "pine",
                        (
                            x + radius * cos(angle),
                            y + radius * sin(angle),
                            h * (0.346 + 0.118 * k) + branches.uniform(-0.35, 0.35),
                        ),
                        (d * 0.84, d, h * (0.255 - k * 0.026)),
                        mesh="Cone",
                        pitch=35,
                        yaw=degrees(angle),
                    )
            for i in range(9):
                a = i * 2.4
                self.beam(
                    "bark",
                    (x, y, h * 0.37),
                    (x + h * 0.16 * cos(a), y + h * 0.16 * sin(a), h * (0.22 + 0.013 * i)),
                    0.097,
                )

    def woods(self):
        rng = self.rng
        self.group = "Distant ridge"
        for i in range(51):
            a = i * 0.1232
            r = rng.uniform(96, 139)
            h = rng.uniform(17, 48)
            self.add(
                "ridge",
                ((r + 15) * cos(a), (r + 15) * sin(a), -2),
                (rng.uniform(39, 65), rng.uniform(46, 84), h * 1.65),
                pitch=rng.uniform(-24, 24),
                roll=8,
                yaw=i * 17,
                mesh="Sphere",
            )
            for j in range(3):
                self.add(
                    "ridge",
                    ((r + 15) * cos(a) + j * 4, (r + 15) * sin(a) - j * 5, h * 0.24),
                    (13 + j * 5, 18 + j * 4, h * (1.25 - 0.11 * j)),
                    pitch=18 + j * 4,
                    roll=9,
                    yaw=61 * i,
                    mesh="Sphere",
                )
        # Rounded outcrops soften the sharp ridgeline and enclose the walking area.
        rim = Random(17)
        for side in (-1, 1):
            for i in range(40):
                a = i * 4 - 78
                for x, y in ((a, side * 79), (side * 79, a)):
                    h = rim.uniform(6, 13)
                    self.add("shale", (x, y, 0), (9, 9, h), solid=True, mesh="Sphere")
                    self.add("ridge", (x * 1.21, y * 1.21, 0), (26, 25, h * 2.7), mesh="Sphere")
                    for j in range(2):
                        u, v = rim.uniform(-4, 4), rim.uniform(-4, 4)
                        height = rim.uniform(9, 20)
                        for k in range(3):
                            self.add(
                                "pine" if k != 1 else "fir",
                                (x + u, y + v, height * (0.4 + 0.16 * k)),
                                (8 - 1.7 * k, 8 - 1.7 * k, height * 0.48),
                                pitch=4 * sin(height),
                                roll=5 * cos(height),
                                mesh="Cone",
                            )
        self.group = "Forest"
        trees = []
        for _ in range(280):
            x, y = rng.uniform(-73, 73), rng.uniform(-71, 71)
            if (
                abs(x) < 8
                or abs(y) < 11
                or 21 < y < 37
                or (abs(x) < 38 and abs(y) < 51)
                or (x > 0 and abs(y) < 21)
                or (abs(x - 27) < 4 and y > 18)
            ):
                continue
            if all(hypot(x - a, y - b) > 4.5 for a, b in trees):
                self.tree(x, y, rng.uniform(6, 18))
                trees.append((x, y))
        self.group = "North Verge"
        for x, y in [
            (9.8, 18),
            (18.7, -20.6),
            (11.2, 21.03),
            (29, -13),
            (32, -16),
            (35, 8),
            (38, -8.8),
            (42, 8),
            (46, -6),
            (51, 6),
            (53, -11),
            (58, -6),
            (61, 9),
            (65, -12),
        ]:
            self.tree(x, y, rng.uniform(8.8, 14.2))
        brush_start = len(self.parts)
        for _ in range(161):
            x = rng.uniform(9, 63)
            y = rng.choice((-1, 1)) * rng.uniform(4.6, 17)
            if (14 < x < 32 and -14 < y < -4) or (10 < x < 32 and 3 < y < 22):
                continue
            for j in range(rng.randrange(2, 6)):
                self.add(
                    rng.choice(["fern", "moss", "rock", "fir"]),
                    (x + rng.uniform(-0.7, 0.7), y, 0.27),
                    (rng.uniform(0.55, 1.63), rng.uniform(0.7, 1.24), rng.uniform(0.49, 1.2)),
                    mesh="Sphere" if j < 3 else "Cube",
                    roll=28,
                    yaw=rng.randrange(180),
                )
        for _ in range(360):
            x = rng.uniform(8.6, 64)
            y = rng.choice((-1, 1)) * rng.uniform(3.77, 5.15)
            if (10 < x < 31 and y > 0) or (15 < x < 31 and y < 0):
                continue
            for _ in range(7):
                h = rng.uniform(0.12, 0.46)
                self.add(
                    rng.choice(["rush", "moss", "fern"]),
                    (x + rng.uniform(-0.21, 0.21), y, h * 0.46),
                    (0.043, 0.028, h),
                    pitch=rng.uniform(-33, 33),
                    roll=rng.uniform(-35, 35),
                )
        # Leave the two paths past the gate towers open. Trim after sampling
        # so clearing the verge does not move the trees elsewhere in the village.
        self.parts[brush_start:] = [
            p
            for p in self.parts[brush_start:]
            if not (7.1 < p.centre[0] < 14.4 and -13.4 < p.centre[1] < -2.4)
            and not (7.1 < p.centre[0] < 12.4 and 2.4 < p.centre[1] < 13)
        ]
        # Stands behind the chapel and beyond the river frame the long views.
        for x0, y0 in [(-35, 16), (-26, -30), (28, 43), (-15, 48), (26, -29), (9, -56)]:
            for i in range(6):
                self.tree(x0 + 4 * (i % 3), y0 + 5 * (i // 3), rng.uniform(8, 15))
        for s in (-1, 1):
            for x in (36, 51):
                for i in range(6):
                    self.add("oak", (x + i * 1.6, s * 5.8, 0.57), (0.165, 0.155, 1.16), roll=i * 2)
                for z in (0.38, 0.88):
                    self.beam("timber", (x, s * 5.8, z), (x + 7.8, s * 5.8, z + 0.06), 0.128)

    def build(self):
        self.group = "Scale Guide"
        self.add("chalk", WALL, (0.33, 4, 2))
        # 1.8 m human scale marker beside a 4 x 2 m wall, no placement logic.
        self.add("banner", (26, 4.7, 1.07), (0.42, 0.56, 0.94))
        self.add("ash", (26, 4.7, 1.67), (0.26, 0.26, 0.26), mesh="Sphere")
        for y in (4.56, 4.84):
            self.add("bark", (26, y, 0.36), (0.19, 0.2, 0.72))
        self.terrain()
        self.keep()
        self.cottage()
        self.chapel()
        village(self)
        self.woods()
        return self
