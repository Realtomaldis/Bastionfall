"""Blackthorn Hollow residents. Run with blender -b --factory-startup -P Tools/Blackthorn/residents.py

Centimetres in the Hollow rest skeleton, +X forward. Each garment, lock and tool
is built in bind space. build_rig handles the coordinate change and FBX round trip.
"""

import sys
from itertools import pairwise
from math import copysign, cos, pi, sin, tau
from pathlib import Path

from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_rig
from harness import BRASS, EDGE, RIM, STEEL, Kit, tint

# Shirt, second cloth, hair, complexion, legwear, shoulder breadth adjustment.
COSTUMES = {
    "Priest": ("343049", "eee0b9", "eee0ce", "864b33", "30293a", 1),
    "Smith": ("edd1a7", "902f27", "9b4826", "c47749", "493838", 4),
    "Merchant": ("712d49", "235556", "302127", "a35a39", "204944", -1),
    "Armorer": ("33475d", "9c3a34", "493332", "bd7851", "413941", 2),
    "LaborerA": ("a44132", "7f713b", "2f2022", "955235", "51474a", 1),
    "LaborerB": ("395c65", "8e3827", "783323", "e7a471", "3b393f", 3),
    "LaborerC": ("758044", "3b414b", "352225", "c5784b", "624436", 0),
    "VillagerA": ("56657e", "353655", "ce8c4b", "ecaf80", "914531", -1),
    "VillagerB": ("802f30", "62672e", "ad471f", "eaa076", "732e32", 0),
    "VillagerC": ("507e74", "62354a", "45302a", "9c5739", "3a3946", 0),
    "FarmerA": ("d48b31", "737343", "6e301f", "d88b5b", "704731", -1),
    "FarmerB": ("85a294", "884131", "372225", "a66038", "453637", 1),
}
HIDE, SEAM, LINEN, DARK, GOLD, IRON = "653a28", "d29b5e", "f2d9b3", "392221", "edb655", "464552"
SIDES = (-1, 1)


class Tailor(Kit):
    """Sculpted cross sections, fluted fabric and tapered strokes in 3D."""

    def paint(self, p, c, light=1):
        return self.vertex(
            p,
            (
                *tint(c, light * self.rng.uniform(0.955, 1.045)),
                0.18 if c in (STEEL, EDGE, RIM, BRASS, GOLD, IRON) else 1,
            ),
        )

    def form(self, c, rings, x=0, y=0, n=20, power=1, fold=0, warp=None):
        rows = []
        for ring in rings:
            z, a, b, *shift = ring
            dx, dy = (shift + [0, 0])[:2]
            row = []
            for j in range(n):
                t = tau * j / n
                f = fold * (sin(9 * t + z * 0.055) + 0.45 * cos(6 * t - z * 0.09))
                u, v = cos(t), sin(t)
                p = (
                    x + dx + (a + f) * copysign(abs(u) ** power, u),
                    y + dy + (b + f) * copysign(abs(v) ** power, v),
                    z,
                )
                row.append(self.paint(warp(*p, t) if warp else p, c, 1 + 0.14 * f))
            rows.append(row)
        self.loft(rows)

    def bud(self, c, x, y, z, a, b, h, n=10):
        self.form(
            c,
            [
                (z + h * i, a * w, b * w)
                for i, w in ((-0.98, 0.2), (-0.64, 0.78), (0, 1), (0.64, 0.78), (0.98, 0.2))
            ],
            x,
            y,
            n,
        )

    def cord(self, c, points, r, n=7):
        pts = list(map(Vector, points))
        axis = None
        rows = []
        for i, p in enumerate(pts):
            d = (pts[min(len(pts) - 1, i + 1)] - pts[max(0, i - 1)]).normalized()
            if axis is None:
                axis = d.orthogonal()
            axis = (axis - d * axis.dot(d)).normalized()
            other = d.cross(axis)
            w = r[i] if isinstance(r, (list, tuple)) else r
            rows.append(
                [
                    self.paint(
                        tuple(p + w * (axis * cos(tau * j / n) + other * sin(tau * j / n))),
                        c,
                        0.94 + 0.08 * cos(tau * j / n),
                    )
                    for j in range(n)
                ]
            )
        self.loft(rows)

    def loop(self, c, x, y, z, a, b, r):
        self.cord(c, [(x, y + a * cos(i * tau / 24), z + b * sin(i * tau / 24)) for i in range(25)], r)

    def buckle(self, x, y, z, a=4, b=3, c=GOLD):
        points = [
            (-a + 1, -b),
            (a - 1, -b),
            (a, -b + 1),
            (a, b - 1),
            (a - 1, b),
            (-a + 1, b),
            (-a, b - 1),
            (-a, -b + 1),
            (-a + 1, -b),
        ]
        self.cord(c, [(x, y + u, z + v) for u, v in points], 0.59)
        self.cord(c, [(x + 0.2, y - a, z), (x + 0.45, y - 0.4, z)], 0.42)

    def panel(self, c, x, y, z, w, h, depth=1):
        self.form(
            c,
            [
                (z - h, 0.8 * depth, 0.91 * w),
                (z - h + 0.9, depth, w),
                (z + h - 0.9, depth, w),
                (z + h, depth * 0.85, w * 0.93),
            ],
            x,
            y,
            12,
            0.36,
        )

    def stitch(self, x, y, z, w, h):
        for s in SIDES:
            for u in (-0.65, 0, 0.65):
                for a, b in ((s * w, u * h), (u * w, s * h)):
                    self.cord(
                        SEAM, [(x, y + a - 0.5, z + b - 0.6), (x + 0.12, y + a + 0.5, z + b + 0.6)], 0.23, 5
                    )


def portrait(k, name, skin, hair):
    lady = name.startswith("Farmer") or name in ("VillagerB", "Merchant", "Armorer")
    elder, smith = name == "Priest", name == "Smith"
    curly = name in ("LaborerA", "VillagerC", "Priest")
    jaw = 8 if lady else 11.5 if smith else 9.3
    brow = hair if elder else "5a3021" if hair in ("ce8c4b", "ad471f") else "382126"
    # Jaw, cheekbones, eye sockets and temples. Brow and bridge stand proud.
    k.form(
        skin,
        [
            (147, 5, 5, 7),
            (149, 8, jaw, 5.5),
            (154, 10.6, jaw + 1.5, 3.9),
            (159, 12.1, 12.2, 2.5),
            (162, 12.5, 12.6, 2.3),
            (165, 12, 12.4, 2.25),
            (168, 12.6, 12.7, 2.45),
            (173, 12, 12.2, 2.1),
            (178, 8, 9, 1),
            (180, 3, 4, 1),
        ],
        n=32,
        power=0.79,
    )
    k.form(
        skin,
        [
            (157.5, 1.4, 2, 15),
            (158.6, 2.25, 3, 15.3),
            (160, 2.52, 2, 15.5),
            (163, 1.8, 1.42, 14.6),
            (167, 1.3, 1.65, 14),
        ],
        n=14,
    )
    for s in SIDES:
        k.bud(skin, 1, s * 12.6, 160, 2.7, 2.4, 4.4)
        k.bud("864530", 3.12, s * 13, 160, 1.18, 1.5, 2.7)
        k.bud(skin, 4, s * 12.65, 159, 1, 0.9, 1.4)
        k.bud("68372a", 16.72, s * 1.65, 158.38, 0.52, 0.68, 0.34)
        y = s * 5.38
        eye = 1.87 if lady or name == "VillagerA" else 1.5
        k.bud("fff0d8", 13.42, y, 163.35, 1.16, 2.89, eye, 16)
        k.bud("432723", 14.46, y, 163.35, 0.49, 1.49, eye * 0.99, 14)
        k.bud(
            "678064" if name in ("FarmerA", "VillagerB", "LaborerB") else "a76227",
            14.79,
            y,
            163.15,
            0.25,
            1.15,
            eye * 0.76,
        )
        k.bud("241821", 14.97, y, 163.46, 0.22, 0.84, eye * 0.71)
        k.bud("fff9df", 15.2, y - 0.42, 164, 0.16, 0.35, 0.36, 7)
        k.cord(
            "392122",
            [
                (14.45, s * 2.65, 163.25),
                (14.6, s * 4.5, 163.4 + eye),
                (14.2, s * 6.5, 163.28 + eye),
                (13.35, s * 8.82, 163.65),
            ],
            [0.12, 0.37, 0.45, 0.15],
        )
        tilt = -1 if smith or name in ("LaborerA", "Armorer") else 0.75 if elder else 0
        k.cord(
            brow,
            [
                (15.05, 1.88 * s, 167 + tilt),
                (15, 4 * s, 167.55 + tilt),
                (14.46, 7 * s, 168),
                (13.4, 9.6 * s, 166.55),
            ],
            [0.49, 1.16, 1, 0.26],
            9,
        )
        if name.startswith("Farmer") or name == "VillagerB":
            for i in range(6):
                k.stud(14.55 - 0.25 * i, s * (5 + i * 0.84), 160 + sin(i * 2), 0.28, "a45132")
        if name == "Merchant" or name == "Armorer":
            k.loop(GOLD, 3.55, 13.25 * s, 154.5, 1.7, 2.58, 0.45)
    k.bud("a34a37" if lady else skin, 14.2, 0, 153.16, 0.79, 3.21, 0.94)
    smile = 1.14 if "Villager" in name or elder else 0.52
    k.cord(
        "602b25",
        [(14.86 - 0.42 * i * i, i * 4.55, 154 + smile * i * i) for i in (-1, -0.6, 0, 0.6, 1)],
        [0.1, 0.33, 0.41, 0.33, 0.1],
    )
    # Sculpt the hairline around the brow. Separate overlapping locks break the silhouette.
    first_hair = len(k.points)
    k.form(
        hair,
        [
            (153, 5, 8, -6),
            (162, 8, 13, -5),
            (169, 12, 14, -2),
            (172, 14, 14.1, 0.6),
            (177, 13, 13, 0),
            (181, 9, 9),
            (182, 4, 5),
        ],
        n=28,
        fold=0.42,
    )
    if curly:
        for j in range(4):
            count = 15 - j * 2
            for i in range(count):
                a = tau * (i + j * 0.45) / count
                rad = 13 - j * 1.52
                z = 160 + 5 * j + 12 * max(0, cos(a)) * (1 - j / 4) + sin(4 * a)
                k.bud(hair, rad * cos(a), rad * sin(a), z, 3.5, 3.36, 3.57, 9)
    else:
        for s in SIDES:
            for j in range(5):
                u = 1.1 + j * 0.59
                x, y = 12 * cos(u), s * 12 * sin(u)
                k.cord(
                    hair,
                    [
                        (x * 0.67, y * 0.67, 179),
                        (x, y, 173),
                        (x * 1.13, y * 1.12, 167),
                        (x * 1.05 - 3, y * 1.15, 161),
                        (x - 4, y * 1.3, 157 + 2 * cos(u)),
                    ],
                    [2, 4, 4.35, 3, 0.28],
                    10,
                )
            for j in range(3):
                k.cord(
                    hair,
                    [
                        (9 - 4 * j, -s * 1.2, 175 + j),
                        (13 - 3 * j, s * 4, 178 + j),
                        (13 - 3 * j, s * 10, 173 + j),
                        (9 - 4 * j, s * 15, 170 + j),
                        (7 - 4 * j, s * 17, 172 + j),
                    ],
                    [2, 3.64, 3.7, 2.54, 0.12],
                    10,
                )
        k.cord(
            hair,
            [(5, 2, 179), (11, 2, 181), (15, 1, 178), (16, -3, 172), (15, -7, 171), (14, -9, 173)],
            [2, 3.4, 3.4, 2.81, 1.75, 0.12],
            10,
        )
    if name.startswith("Farmer") or name in ("Merchant", "Armorer", "VillagerB", "LaborerC"):
        for i in range(first_hair, len(k.points)):
            x, y, z = k.points[i]
            f = max(0, min(1, (z - 169) / 10))
            k.points[i] = (x * (1 - 0.24 * f), y * (1 - 0.24 * f), z - 6 * f)
    if smith or elder or name == "LaborerB":
        k.form(
            hair,
            [(142 if elder else 144, 3, 5, 12), (147, 8, 10, 7), (150, 9.5, 11.9, 5), (153, 8, 11.76, 5)],
            power=0.74,
        )
        for s in SIDES:
            k.cord(
                hair,
                [(5, s * 11.7, 163), (6, s * 11.5, 156), (10, s * 10, 151), (14, s * 6, 149), (15, 0, 146)],
                [1, 2.3, 3.5, 4, 2],
                10,
            )
            k.cord(
                hair,
                [
                    (15.5, 0, 156.5),
                    (16, s * 3, 156.5),
                    (15.8, s * 6.1, 155),
                    (15, s * 8.9, 153),
                    (14, s * 11, 153.6),
                ],
                [0.88, 1.65, 1.4, 0.89, 0.1],
                10,
            )
            if smith:
                k.cord(
                    hair,
                    [
                        (14, s * 3, 151),
                        (16, s * 4, 147),
                        (17, s * 4.5, 142),
                        (18, s * 4.7, 137),
                        (19, s * 5, 134),
                    ],
                    [3, 4.5, 3.35, 1.47, 0.2],
                    12,
                )
                k.form(GOLD, [(137, 1.8, 1.8), (138, 2, 2), (140, 2.48, 2.45)], 18, s * 4.7, 12)
            if elder:
                for i in range(5):
                    k.cord(
                        hair,
                        [
                            (15 - i, s * (1 + i * 2), 151),
                            (16 - i * 0.6, s * (1 + i * 1.84), 148),
                            (15 - i * 0.65, s * i * 1.8, 141 + i),
                        ],
                        [1.2, 2.1, 0.19],
                    )


def headwear(k, name, cloth, hair):
    if name == "FarmerB":
        # A narrower upturned rush hat, plait tucked down the back.
        k.form(
            "b97840",
            [
                (169, 15, 15),
                (170, 24, 24),
                (173, 25, 25),
                (172, 21, 21),
                (174, 16, 16),
                (185, 13, 13),
                (191, 7, 7),
                (192, 3, 3),
            ],
            n=40,
            fold=0.34,
            warp=lambda x, y, z, t: (x, y, z + 2.8 * cos(t) + 1.7 * sin(2 * t)),
        )
        k.ring(cloth, 176, 16.3, 16.3, 4)
        for i in range(3):
            k.cord(
                "edc57a", [(13, 10, 177), (13, 15 + i, 182), (10, 18 + i * 2, 188 + i * 3)], [0.44, 1.36, 0.18]
            )
    if name == "FarmerA":
        straw = "dca456"

        def brim(x, y, z, t):
            return x, y, z + (1.6 * cos(3 * t) + 1.18 * sin(2 * t) + 3.6 * cos(t)) * ((x * x + y * y) / 860)

        k.form(
            straw,
            [
                (171, 30, 29),
                (172, 30.4, 29.3),
                (176, 19, 18),
                (177, 15, 15),
                (184, 12, 12),
                (187, 7, 7),
                (188, 3, 3),
            ],
            n=64,
            fold=0.25,
            warp=brim,
        )
        for i in range(5):
            r = 29 - i * 2.6
            k.cord(
                "efbc69",
                [
                    brim(r * cos(a), r * 0.97 * sin(a), 172.7 + i * 0.94, a)
                    for a in (tau * j / 64 for j in range(65))
                ],
                0.38,
                5,
            )
        for i in range(48):
            a = tau * i / 48
            k.cord(
                straw,
                [
                    brim(28 * cos(a), 27 * sin(a), 172.45, a),
                    brim(30.8 * cos(a + 0.03), 30 * sin(a + 0.03), 171.4, a + 0.03),
                ],
                [0.65, 0.92],
            )
        k.ring(cloth, 176.8, 16, 15.8, 4)
        for s in SIDES:
            k.cord(
                cloth,
                [(-15, 0, 179), (-22, 3 * s, 176), (-31, 6 * s, 171), (-26, 8 * s, 159 + s * 3)],
                [2, 2.86, 2.3, 1.2],
            )
    if name == "LaborerA":
        k.form(
            cloth,
            [
                (169, 15.6, 15.7),
                (173, 16, 16),
                (178, 16.2, 16, -2),
                (183, 14, 14, -5),
                (185, 8, 10, -9),
                (186, 3, 4, -9),
            ],
            n=36,
            fold=0.55,
            warp=lambda x, y, z, t: (x, y, z + 3.15 * cos(t) - 1.8 * sin(t)),
        )
        k.form(
            cloth,
            [(167, 15.7, 16), (168, 17, 17), (173, 17, 17), (174, 16, 16)],
            n=40,
            fold=0.23,
            warp=lambda x, y, z, t: (x, y, z + 3.15 * cos(t) - 1.8 * sin(t)),
        )
        for i in range(5):
            k.cord(SEAM, [(-17 - i * 0.8, 1, 166 + i * 3), (-17 - i * 0.8, 3, 167 + i * 3)], 0.32)
    if name in ("Merchant", "VillagerB", "Armorer", "LaborerC"):
        k.form(
            cloth,
            [(160, 10, 11, -7), (166, 14, 15, -5), (174, 16, 16, -2), (181, 13, 13, -2), (184, 6, 7, -1)],
            n=28,
            fold=0.33,
        )
        for i in range(3):
            k.cord(
                cloth,
                [
                    (16 * cos(a) - 2, 15.15 * sin(a), 165 + i * 3 + 9.6 * cos(a) + 2.6 * sin(a + i))
                    for a in (j * tau / 34 for j in range(35))
                ],
                2.32,
                9,
            )
        for s in SIDES:
            k.cord(
                cloth,
                [(-16, 0, 162), (-19, s * 3, 156), (-22, s * 6, 146), (-20, s * 7, 133 + s * 4)],
                [2, 4, 3.8, 1],
            )
        k.bud(GOLD, 11, 11.7, 174, 2.3, 3.65, 3.65)
        k.bud("82462b", 13, 11.7, 174, 1.27, 2.23, 2.23)
    if name == "VillagerB":
        for s in SIDES:
            for i in range(9):
                a = 0.32 + i * 0.31
                k.bud(hair, 15 * cos(a), s * 14 * sin(a), 166 + 8 * cos(a) + 1.3 * (i % 2), 3.5, 3.3, 3.8)


def plait(k, hair, band, s, back=False):
    for j in range(9):
        u = j / 8
        x = -13 - 6 * u if back else 2 + 18 * min(1, 2 * u)
        y = s * (12.6 + 2 * sin(pi * u))
        z = 158 - j * 5.3
        for side in SIDES:
            k.cord(
                hair,
                [(x, y + side * 3, z + 3), (x + 1.7, y + side * 2, z), (x + 1, y - side, z - 4.3)],
                [2.6, 3.5 - u, 2.6 - u],
                9,
            )
    k.form(band, [(110, 3.2, 4.1), (111, 3.7, 4.6), (114, 3.7, 4.6), (115, 3.4, 4.3)], x, y)
    k.cord(hair, [(x, y, 111), (x + 1, y, 106), (x + 2, y - s * 2, 101)], [2.65, 3.7, 0.38])


def limbs(append, gradient, name, shirt, trim, _hair, skin, pants, bulk):
    smith, armor, robe = name == "Smith", name == "Armorer", name == "Priest"
    work = name.startswith("Laborer")
    for s, side in zip(SIDES, ("l", "r")):
        upper, lower, hand = [p + "_" + side for p in ("upper", "lower", "hand")]
        thigh, calf, foot = [p + "_" + side for p in ("thigh", "calf", "foot")]
        k = Tailor()
        y = 10 * s
        k.form(
            pants,
            [
                (29, 6.6, 6.4),
                (34, 7, 7),
                (36, 8, 8),
                (39, 10, 9, -1),
                (42, 9, 9, 1),
                (44, 8, 8),
                (49, 10, 9, 1),
                (58, 10, 9.5),
                (68, 11, 10),
                (78, 12, 10),
                (88, 11, 10),
            ],
            y=y,
            n=24,
            fold=0.43,
        )
        if name.startswith("Farmer"):
            k.panel("9b5f38", 10.06, y, 48, 5.4, 5.4)
            k.stitch(11.04, y, 48, 5.4, 5.4)
        if work:
            for i in range(6):
                k.cord(SEAM, [(0, y + s * 9.34, 42 + 4 * i), (1, y + s * 9.72, 44 + 4 * i)], 0.35)
        append(k, gradient(calf, thigh, 43, 55))
        k = Tailor()
        k.form(DARK, [(10, 6.5, 6), (16, 7, 7), (20, 6.5, 6), (28, 7, 6.6), (35, 7.55, 7.66)], y=y)
        if work:
            for i in range(6):
                k.form(
                    "c3a071" if i % 2 else "d9b887",
                    [
                        (16 + i * 3.5, 7, 7),
                        (17 + i * 3.5, 8.1 + i * 0.27, 8.1 + i * 0.25),
                        (21 + i * 3.5, 8.4 + i * 0.28, 8.4 + i * 0.27),
                        (22 + i * 3.5, 8 + i * 0.29, 8 + i * 0.28),
                    ],
                    y=y,
                    warp=lambda x, y, z, t, i=i: (x, y, z + (-1) ** i * 2.13 * sin(t)),
                )
        else:
            high = 33 if smith or armor else 23
            k.form(HIDE, [(12, 7, 7), (16, 8, 7), (18, 7, 7), (high, 8, 8)], y=y, fold=0.36)
            k.form(
                "77452f",
                [(high - 3, 9, 8.8), (high - 2, 9.5, 9), (high + 4, 9, 8.5), (high + 5, 8, 8)],
                y=y,
                fold=0.3,
            )
            k.buckle(9, y, high, 2.2, 1.7, BRASS)
        append(k, calf)
        k = Tailor()
        k.form(DARK, [(0, 13.4, 7, 5), (1, 14, 7.8, 5), (3, 14, 7.8, 5), (4, 13.5, 7.5, 5)], y=y, power=0.72)
        k.form(
            "74432a",
            [
                (3, 13.7, 7.5, 5),
                (5, 13.82, 7.5, 5),
                (8, 12.76, 7.2, 5),
                (10, 10, 7, 3),
                (14, 8, 7),
                (19, 7.4, 7),
            ],
            y=y,
            power=0.8,
        )
        k.form(
            IRON if smith or armor else "613423",
            [(3.4, 5.9, 7.62), (6, 6, 7.5), (9.1, 5.3, 6.4), (10.35, 3.4, 5)],
            13,
            y,
            power=0.8,
        )
        for i in range(3):
            for d in SIDES:
                k.cord(
                    SEAM,
                    [
                        (10 - i, y + 3 * d, 10 + i * 2.5),
                        (9 - i, y, 12 + i * 2.5),
                        (8 - i, y - 3 * d, 13 + i * 2.5),
                    ],
                    0.37,
                )
        append(k, foot)
        k = Tailor()
        y = s * 23
        size = bulk * 0.45
        sleeve = LINEN if name.startswith("Villager") else shirt
        k.form(
            skin if not robe else shirt,
            [
                (74, 4.8, 4.3),
                (82, 5, 4.8),
                (92, 6.6 + size, 6 + size),
                (98, 6.7 + size, 6.3 + size),
                (104, 6, 5.8),
                (111, 7, 7),
                (124, 7, 7),
            ],
            y=y,
        )
        k.form(
            sleeve,
            [
                (103, 7, 7),
                (109, 8.7, 8),
                (114, 10.1, 9.5),
                (117, 9, 9),
                (123, 10 + size, 10 + size),
                (132, 10 + size, 10 + size),
                (138, 8, 8),
                (141, 4, 4),
            ],
            y=y,
            n=24,
            fold=0.53,
        )
        if name == "VillagerB":
            k.form(
                trim,
                [(115, 10, 10), (121, 11.6, 11.3), (129, 11.7, 11.5), (137, 9.1, 9), (141, 4.2, 4.2)],
                y=y,
                n=28,
                fold=0.57,
            )
        k.form(sleeve, [(101, 7, 7), (102, 9.8, 9.7), (108, 10.3, 10.1), (110, 8, 8)], y=y, n=24, fold=0.41)
        glove = smith and s < 0 or armor
        if glove or robe or name == "Merchant":
            cuff = HIDE if glove else shirt
            k.form(cuff, [(76, 6, 5.8), (81, 6.6, 6), (93, 8, 7.6), (99, 9.2, 9), (100, 8, 8)], y=y)
            for z, r in ((79, 6.8), (96, 9)):
                k.form(GOLD if not glove else BRASS, [(z, r, r), (z + 1, r, r)], y=y)
            if armor:
                for i in range(3):
                    k.form(
                        STEEL,
                        [(82 + 4 * i, 7 + i * 0.65, 7 + i * 0.65), (85 + 4 * i, 8 + i * 0.65, 8 + i * 0.65)],
                        y=y,
                    )
        append(k, gradient(lower, upper, 99, 112))
        k = Tailor()
        c = HIDE if glove else skin
        k.form(c, [(65, 4.9, 3), (68, 6.2, 3.7), (73, 5.7, 4.1), (78, 4.9, 4.2)], y=y)
        for j in range(4):
            x = 4.16 - j * 2.78
            z = 56 + abs(j - 1) * 1.28
            k.cord(
                c,
                [
                    (x, y, 68),
                    (x, y + 0.36 * s, 63),
                    (x, y - s * 0.41, z + 1.4),
                    (x + 0.3, y - 1.8 * s, z),
                    (x + 0.4, y - 2 * s, z - 0.55),
                ],
                [1.51, 1.52, 1.38, 1.22, 0.58],
                9,
            )
        k.cord(
            c,
            [
                (3.7, y - s, 73),
                (6, y - 2 * s, 70),
                (7.1, y - 4 * s, 67),
                (6.9, y - 5 * s, 64),
                (6.3, y - 5 * s, 63.6),
            ],
            [2.7, 2.4, 2, 1.65, 0.9],
            10,
        )
        k.points = [(1.15 * x, y + (v - y) * 1.11, 76 + (z - 76) * 1.07) for x, v, z in k.points]
        append(k, hand)


def bag(k, x, y, z, book=False):
    k.panel(HIDE, x, y, z, 8, 10, 4)
    k.panel(LINEN if book else "82452a", x + 0.8, y, z, 7.8, 9.6, 3.75)
    k.panel("6c3025" if book else HIDE, x + 4.75, y, z, 8, 10, 0.65)
    if not book:
        k.panel("925735", x + 5.5, y, z + 5, 8, 5)
        for s in SIDES:
            k.panel(HIDE, x + 6.4, y + s * 4, z + 1, 1.65, 6, 0.58)
            k.buckle(x + 7, y + s * 4, z + 1, 1.86, 2.1)
    else:
        sun(k, x + 5.6, y, z, 2.6)
        for d in SIDES:
            k.panel(BRASS, x + 5.4, y, z + d * 8, 7.74, 1)


def sun(k, x, y, z, r):
    k.bud(GOLD, x, y, z, 1.32, r, r, 14)
    k.loop(BRASS, x, y, z, r + 0.5, r + 0.5, 0.42)
    for i in range(12):
        a = tau * i / 12
        k.cord(
            GOLD,
            [(x, y + v * cos(a), z + v * sin(a)) for v in (r, r * 1.4, r * (2 - i % 2 * 0.5))],
            [0.7, 0.57, 0.1],
        )


def herb(k, x, y, z, s, c):
    k.cord(c, [(x, y, z), (x + 0.1, y + s, z + 3), (x, y - s, z + 7), (x, y, z + 11)], 0.27)
    for i in range(5):
        d = (-1) ** i * s
        k.cord(
            c,
            [(x, y, z + 2 * i), (x + 0.3, y + 2 * d, z + 2 * i + 1), (x, y + 3 * d, z + 2 * i + 3)],
            [0.15, 0.83, 0.1],
        )


def hem(k, name, shirt, trim):
    priest, merchant, smith = name == "Priest", name == "Merchant", name == "Smith"
    farm, dress, village = name.startswith("Farmer"), name == "VillagerB", name.startswith("Villager")
    robe = priest or merchant or dress
    low = 14 if priest else 24 if robe else 56 if farm else 62 if smith else 65
    cloth = trim if merchant or farm or dress else HIDE if smith else shirt
    rx, ry = (26, 33) if robe else (22, 28) if farm or smith else (20, 25)
    k.form(
        cloth,
        [
            (low, rx, ry),
            (low + 1, rx + 0.5, ry + 0.5),
            (low + 9, rx - 1, ry - 1),
            (82, 18, 23),
            (92, 17.3, 21),
            (100, 15, 19),
        ],
        n=52,
        fold=0.85,
        warp=lambda x, y, z, t: (x, y, z + max(0, 80 - z) * (0.18 * sin(t) if smith else 0.024 * sin(4 * t))),
    )
    # Open coat fronts, with a shaped cut and separate turned edging.
    start = 38 if priest else 47 if merchant else 60 if farm else low
    if not dress:

        def surface(t, v, offset=0):
            u = (1 - v) * (0.16 if priest else 0.32 if farm or merchant else 0.1) + 0.035
            a = u + t * (pi - u)
            z = (
                start
                + v * (97 - start)
                + (1 - v) * (-8 * sin(a) if merchant else 7 * sin(3 * a) if farm else 0)
            )
            w = 0.46 * sin(9 * a + v * 2) + offset
            return ((rx + 1.6 - (rx - 16) * v + w) * cos(a), (ry + 1.6 - (ry - 20) * v + w) * sin(a), z)

        piping = GOLD if priest or merchant else "c47847" if village else SEAM
        for s in SIDES:

            def at(t, v, o=0, s=s):
                x, y, z = surface(t, v, o)
                return x, y * s, z

            rows = []
            for j in range(7):
                # Thin double-sided fabric, closed at both edges.
                edge = [
                    at(i / 32, j / 6, r)
                    for r, span in ((0, range(33)), (-0.7, range(32, -1, -1)))
                    for i in span
                ]
                rows.append([k.paint(p, shirt if merchant else cloth) for p in edge[::s]])
            # Only join the side walls. Capping this concave outline would span the opening.
            for a, b in pairwise(rows):
                for i in range(len(a)):
                    k.faces.extend(((a[i - 1], a[i], b[i]), (a[i - 1], b[i], b[i - 1])))
            for row in (rows[0][::-1], rows[-1]):
                for i in range(32):
                    k.faces.extend(((row[i], row[i + 1], row[-1 - i]), (row[-1 - i], row[i + 1], row[-2 - i])))
            k.cord(piping, [at(i / 32, 0.03, 0.28) for i in range(33)], 0.39)
            k.cord(piping, [at(0.006, i / 12, 0.3) for i in range(13)], 0.43)
            if merchant:
                for v in (0.1, 0.35, 0.6):
                    x, y, z = at(0.054, v, 0.84)
                    herb(k, x, y, z, s, GOLD)
            if village:
                k.cord(piping, [at(i / 48, 0.095 + 0.032 * (-1) ** i, 0.55) for i in range(49)], 0.33)
    if robe:
        for z in (low + 2, low + 5):
            k.ring(BRASS, z, rx + 0.91, ry + 0.91, 0.61)
    if dress:
        k.form(
            LINEN,
            [(35, 1, 16, 26), (37, 1.45, 18, 26), (55, 1.25, 17, 24), (84, 1, 11, 18), (96, 1, 9, 16)],
            power=0.48,
        )
        for s in SIDES:
            herb(k, 26.3, 5 * s, 44, s, "727732")
    if smith:
        for s in SIDES:
            k.panel("91362c", s * 23.65, 5, 64, 8, 9)
            k.stitch(s * 24.71, 5, 64, 8, 9)
    if priest:
        for z in range(36, 94, 10):
            k.stud(27 - (z - 36) * 0.2, 0, z, 1.17, GOLD)
    k.ring(DARK, 92, 19.4, 23, 8)
    k.ring(HIDE, 92.6, 19.9, 23.55, 6.8)
    k.buckle(20.5, 0, 96, 4.5, 3.75)
    for s in SIDES:
        k.panel("75412b", 17.94, s * 10, 96, 1.63, 5.7)
        k.stud(19.1, s * 10, 92, 0.77)
        for j in range(2):
            k.stud(19.7 - j * 0.57, (6 + 2 * j) * s, 96, 0.49, DARK)
    if merchant or farm:
        x, y = 18, 15 if merchant else -15
        k.loop(BRASS, x, y, 91, 2.2, 3.7, 0.68)
        k.form(
            "c18a4c" if merchant else "dab276",
            [(74, 3, 4), (76, 5, 6), (80, 5.4, 6.44), (87, 2.72, 3), (89, 4, 4)],
            x,
            y,
            24,
            fold=0.43,
        )
        k.form(HIDE, [(86, 3.54, 4), (87, 3.62, 4)], x, y)
        herb(k, 23.36, y, 75, 1, trim if farm else GOLD)
    if priest or merchant or village and not dress:
        bag(k, 14, -17 if priest or merchant else 17, 80, priest)
    if dress:
        for j in range(3):
            y = -14 + j * 3
            k.loop(GOLD, 18, y, 88, 1.68, 2.4, 0.44)
            k.cord(GOLD, [(18, y, 86), (20, y, 76 + j), (20, y + 1.6, 76 + j)], 0.71)
    if farm:
        k.panel("b68554", 18, 14, 86, 5.5, 6, 2)
        for j in range(4):
            k.cord("ba8c59", [(18, 10 + j * 2.6, 83), (20, 12 + j * 2.65, 73 + abs(j - 1))], [1.56, 1.16])
    if name.startswith("Laborer") or smith or name == "Armorer":
        s = 1 if smith else -1
        k.cord("995931", [(16, s * 15, 94), (20, s * 18, 66)], 2.12, 12)
        k.panel(
            STEEL if smith or name == "Armorer" else "b8793e", 20, s * 17, 91 if smith else 68, 7, 4.03, 4.28
        )
        k.form(HIDE, [(83, 3.05, 3.05), (87, 3, 3)], 17, s * 16)
        if smith or name == "Armorer":
            for d in SIDES:
                k.cord(
                    STEEL,
                    [
                        (17, -s * 14, 93),
                        (19, -s * 14 + 3 * d, 89),
                        (20, -s * 14, 82),
                        (21, -s * 14 - 4 * d, 68),
                    ],
                    0.91,
                )
            k.stud(21, -s * 14, 82, 1.6, GOLD)
        else:
            for j in range(3):
                k.loop("d8a566" if j % 2 else "bb8346", 18 + j * 1.45, 16, 81 + j, 7 - j, 13 - j, 1)
            k.panel(HIDE, 21, 16, 92, 2.6, 4.8)
            k.cord(SEAM, [(21, 18, 88), (24, 23, 76), (23, 21, 65)], 1)


def torso(k, name, shirt, trim, hair, skin, _pants, bulk):
    priest, smith, armor = name == "Priest", name == "Smith", name == "Armorer"
    village = name.startswith("Villager") and name != "VillagerB"
    work = name.startswith("Laborer")
    k.form(skin, [(132, 11, 12), (143, 8, 8), (153, 8, 8, 2), (156, 7, 8, 2)])
    k.form(
        shirt,
        [
            (91, 15, 18),
            (100, 16, 19),
            (105, 17, 20),
            (111, 16, 19),
            (121, 17 + bulk * 0.35, 21 + bulk),
            (131, 16 + bulk * 0.4, 23 + bulk),
            (136, 13, 22 + bulk),
            (140, 10, 13),
            (141, 9, 9),
        ],
        n=36,
        fold=0.42,
    )
    if work or village or name == "Merchant":
        k.form(
            LINEN if not work else skin,
            [(124, 1, 1, 17), (132, 2, 6, 15), (138, 2.5, 9, 11), (141, 3, 9, 7)],
            power=0.68,
        )
        for d in SIDES:
            k.cord(
                shirt if work else LINEN,
                [(17, 0, 124), (16, d * 6, 131), (11, d * 10, 139), (7, d * 11, 144), (-4, d * 9, 143)],
                1.45,
            )
            if work:
                k.cord(SEAM, [(17.7, d * 2, 129), (18, -d * 2, 125)], 0.42)
    if work or village:
        d = 1 if work else -1
        for side in SIDES:
            strip = [
                (side * x, y * d, z)
                for x, y, z in [
                    (3, 19, 138),
                    (12, 16, 135),
                    (16, 10, 129),
                    (18.6, 2, 121),
                    (17, -6, 113),
                    (13, -14, 104),
                    (7, -20, 98),
                ]
            ]
            for j in range(-3, 4):
                k.cord(HIDE if abs(j) < 3 else "885231", [(x, y + j, z) for x, y, z in strip], 0.96)
            k.buckle(19.7 * side, d * 2, 121, 3.5, 3)
        if work:
            k.form(
                "9c613c",
                [(128, 13, 14), (132, 14, 14.6), (138, 13, 13), (142, 8, 8), (143, 3, 4)],
                y=23,
                warp=lambda x, y, z, t: (x, y, z - 3 * sin(t)),
            )
            for j in range(14):
                a = j * tau / 14
                k.stud(13.9 * cos(a), 24 + 13.9 * sin(a), 132 - 3 * sin(a), 0.64, SEAM)
    if smith:
        k.form(HIDE, [(97, 6, 19, 13), (110, 4, 19, 14), (122, 3, 16, 16), (129, 3, 15, 15)], power=0.53)
        k.panel("844532", 19.6, 0, 116, 7.5, 5.6)
        k.stitch(20.7, 0, 116, 7.5, 5.6)
        for s in SIDES:
            for i in range(-2, 3):
                k.cord(
                    HIDE,
                    [
                        (18, s * 12 + i, 124),
                        (15, s * 14 + i, 134),
                        (4, s * 17 + i, 140),
                        (-7, s * 15 + i, 138),
                        (-17, s * 7 + i, 128),
                        (-18, i, 120),
                        (-16, -s * 8 + i, 112),
                        (-9, -s * 17 + i, 100),
                    ],
                    1.05,
                )
            k.buckle(16.3, s * 14, 132, 3.39, 3)
        k.buckle(-19, 0, 120)
        k.form(
            trim,
            [(134, 15, 17), (137, 17, 19), (142, 15, 17), (144, 12, 14)],
            n=32,
            fold=0.56,
            warp=lambda x, y, z, t: (x, y, z - 6 * max(0, cos(t)) ** 4),
        )
    if priest or village:
        c = shirt if priest else trim

        def mantle(x, y, z, t):
            return x, y, z + max(0, cos(t)) ** 4 * (137 - z) * 0.74

        k.form(
            c,
            [(114, 22, 40), (116, 23, 40), (132, 20, 36), (140, 16, 31), (143, 11, 16)],
            n=48,
            fold=0.45,
            warp=mantle,
        )
        for h in (115, 117):
            k.cord(
                SEAM,
                [mantle(23.3 * cos(a), 40.33 * sin(a), h, a) for a in (j * tau / 64 for j in range(65))],
                0.39,
            )
        k.form(
            c,
            [(119, 4, 6, -21), (127, 8, 16, -18), (137, 9, 22, -14), (143, 9, 20, -11), (145, 7, 16, -9)],
            fold=0.7,
        )
        for s in SIDES:
            k.cord(
                c,
                [
                    (18, 0, 132),
                    (15, s * 12, 137),
                    (2, s * 19, 141),
                    (-11, s * 18, 141),
                    (-22, s * 12, 136),
                    (-26, 0, 132),
                ],
                [1, 3, 4, 4, 4, 3],
            )
        if village:
            for j in range(5):
                a = j * tau / 5
                k.cord(GOLD, [(20, -6 + v * cos(a), 134 + v * sin(a)) for v in (0, 3, 5.5)], [0.5, 1.47, 0.1])
            k.stud(20, -6, 134, 1.43)
    if village or priest:
        # Stitched hood roll and a pair of brass clasps.
        for d in SIDES:
            k.cord(
                c,
                [
                    (18, 0, 133),
                    (18, d * 9, 136),
                    (13, d * 17, 141),
                    (4, d * 21, 143),
                    (-9, d * 20, 142),
                    (-19, d * 16, 139),
                    (-25, d * 8, 134),
                ],
                [1.7, 2.6, 3.2, 3, 3.3, 3.2, 1.5],
            )
            k.stud(18, d * 4, 133, 1.1, GOLD)
    if name == "VillagerB":
        k.form(LINEN, [(132, 17, 16), (137, 15, 18), (141, 10, 14)], fold=0.34)
    if priest:
        k.ring(LINEN, 141, 10, 11, 3)
        for s in SIDES:
            k.cord(GOLD, [(10, 10 * s, 143), (17, 9 * s, 137), (22, 5 * s, 132), (24, 0, 127)], 0.56)
        sun(k, 23, 0, 123, 3.5)
    if armor:
        k.ring(trim, 137, 14, 16, 6)
        k.form(
            STEEL,
            [(104, 17, 20), (109, 18, 21), (118, 20, 23), (126, 20, 24), (133, 16, 22), (137, 11, 13)],
            power=0.84,
        )
        for s in SIDES:
            for j in range(3):
                z = 121 + j * 5
                k.form(STEEL, [(z, 12, 12), (z + 2, 12.6, 12), (z + 8, 11, 10), (z + 11, 7, 7)], y=s * 25)
                k.form(BRASS, [(z, 12.3, 12.2), (z + 1, 12.7, 12.3)], y=s * 25)
                k.stud(12.6, s * 25, z + 3, 0.85, GOLD)
            k.cord(GOLD, [(21, 0, 113), (19.6, s * 7, 119), (19.3, s * 7, 128), (21, 0, 126)], 0.74)
            k.cord(GOLD, [(21, 0, 123), (21, 3 * s, 120)], 0.67)
    if name == "VillagerB":
        for i in range(4):
            for s in SIDES:
                k.cord(SEAM, [(17, s * 5, 104 + i * 6), (18, 0, 107 + i * 6), (17, -s * 5, 110 + i * 6)], 0.52)
                k.stud(17, s * 5, 104 + i * 6, 0.93, GOLD)
    if name.startswith("Farmer"):
        plait(k, hair, trim, 1 if name == "FarmerA" else -1, name == "FarmerB")
        for s in SIDES:
            k.loop("874d29", 14, s * 2.4, 137, 2.65, 1.35, 0.5)
            k.cord("874d29", [(15, 0, 137), (17, s * 2, 133), (18.6, s * 2.3, 127)], 0.47)
    if name == "Merchant":
        for s in SIDES:
            plait(k, hair, GOLD, s)
            plait(k, hair, GOLD, s, True)
            herb(k, 17, 8 * s, 113, s, GOLD)
            k.cord(GOLD, [(18, 0, 115), (18, s * 7, 122), (16, s * 11, 134)], 0.39)
        for z in range(106, 125, 6):
            k.stud(17.65, 0, z, 1.05, GOLD)


def design(name):
    def dress(append, weave, gradient):
        shirt, trim, hair, skin, _, _ = COSTUMES[name]

        def back(z):
            return (
                gradient("pelvis", "spine", 90, 106)(z) if z < 106 else gradient("spine", "chest", 106, 126)(z)
            )

        limbs(append, gradient, name, *COSTUMES[name])
        k = Tailor()
        hem(k, name, shirt, trim)
        torso(k, name, *COSTUMES[name])
        if name == "Priest":
            for s in SIDES:
                path = [
                    (28, 15, 36),
                    (28, 14, 49),
                    (25, 12, 66),
                    (22, 11, 83),
                    (20, 10, 98),
                    (18, 10, 108),
                    (20, 12, 119),
                    (19, 12, 130),
                    (15, 11, 139),
                    (5, 12, 141),
                ]
                for i in range(-6, 7):
                    k.cord(BRASS if abs(i) == 6 else LINEN, [(x, s * y + i, z) for x, y, z in path], 0.82)
                    k.cord(GOLD, [(28, s * 15 + i, 36), (28, s * 15 + i, 31 + cos(i))], [0.42, 0.6])
                sun(k, 28.88, s * 14, 52, 2.85)
        append(k, back)
        k = Tailor()
        portrait(k, name, skin, hair)
        headwear(k, name, trim if name != "VillagerB" else LINEN, hair)
        if name == "Smith":
            k.points = [(x * 1.07, y * 1.14, z) for x, y, z in k.points]
        append(k, "head")

    return dress


if __name__ == "__main__":
    build_rig.DEST = build_rig.DEST / "Residents"
    build_rig.DEST.mkdir(exist_ok=True)
    selection = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else COSTUMES
    for model in selection:
        build_rig.build("BH_" + model, design(model))
