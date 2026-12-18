"""Original, reusable Blackthorn shapes. Right-handed faces, linear vertex tints.

Vertices fit a unit box for the same placement convention as the engine primitives.
The root of a tree need not be at the centre of its crown.
"""

from functools import lru_cache
from math import cos, hypot, sin, tau
from random import Random

import craft
import landscape


def tint(hex_code, factor=1):
    return tuple(min(1, factor * (int(hex_code[i : i + 2], 16) / 255) ** 2.2) for i in (0, 2, 4))


def radial(point, a, r, dz):
    x, y, z = point
    return x + r * cos(a), y + r * sin(a), z + dz


class Shape:
    def __init__(self, seed):
        self.rng = Random(seed)
        self.points = []
        self.colours = []
        self.faces = []

    def vertex(self, p, colour):
        self.points.append(p)
        self.colours.append(colour)
        return len(self.points) - 1

    def loft(self, rows):
        """Join successive counterclockwise cross sections, including the two ends."""
        for lower, upper in zip(rows, rows[1:]):
            for i in range(len(lower)):
                self.faces.append((lower[i - 1], lower[i], upper[i]))
                self.faces.append((lower[i - 1], upper[i], upper[i - 1]))
        for i in range(2, len(rows[0])):
            self.faces.append((rows[0][0], rows[0][i], rows[0][i - 1]))
            self.faces.append((rows[-1][0], rows[-1][i - 1], rows[-1][i]))

    def stem(self, start, end, base, tip, wood="654533", sides=5):
        dx, dy, dz = (b - a for a, b in zip(start, end))
        d, length = hypot(dx, dy), hypot(dx, dy, dz)
        u, v = (dx / d, dy / d) if d else (1, 0)
        rows = []
        for (x, y, z), r, shade in ((start, base, 0.55), (end, tip, 1)):
            row = []
            for j in range(sides):
                a = tau * j / sides
                w = r * sin(a)
                h = r * cos(a) * dz / length
                p = (x + u * h - v * w, y + v * h + u * w, z - r * cos(a) * d / length)
                row.append(self.vertex(p, tint(wood, shade * (1 + 0.17 * cos(4 * a)))))
            rows.append(row)
        self.loft(rows)

    def unit_box(self):
        limits = [(min(axis), max(axis)) for axis in zip(*self.points)]
        self.size = tuple(b - a for a, b in limits)
        self.centre = tuple((a + b) * 0.5 for a, b in limits)
        self.points = [tuple((v - c) / s for v, c, s in zip(p, self.centre, self.size)) for p in self.points]
        return self


def stone(seed, paving=False):
    shape = Shape(seed)
    rand = shape.rng.uniform
    if paving:
        # Preserve a nearly flat crown while chipping each of the four corners.
        outline = [
            (-0.38, -0.5),
            (0.36, -0.5),
            (0.50, -0.34),
            (0.49, 0.39),
            (0.35, 0.49),
            (-0.39, 0.50),
            (-0.50, 0.36),
            (-0.49, -0.42),
        ]
        levels = ((0, 0.91, 0.56), (0.61, 1, 0.79), (0.97, 0.88, 1))
    else:
        outline = [(cos(i * tau / 9) * rand(0.73, 1), sin(i * tau / 9) * rand(0.8, 1)) for i in range(9)]
        levels = ((0, 0.71, 0.33), (0.33, 1, 0.58), (0.73, 0.83, 0.86), (0.94, 0.46, 1))
    rows = []
    for z, scale, light in levels:
        row = []
        for x, y in outline:
            slope = 0.018 if paving else 0.14
            p = (x * scale + slope * z, y * scale + slope * sin(z * 7), z + slope * rand(-0.78, 0.78))
            row.append(
                shape.vertex(
                    p, tint("fffaf1" if paving or z < 0.7 or x < 0 else "b7c385", light * rand(0.86, 1.06))
                )
            )
        rows.append(row)
    shape.loft(rows)
    return shape


def blade(shape, foot, angle, reach, height, width, colour, bend):
    # A folded, tapering blade with a ridge and a pointed, wind-swept tip.
    rows = []
    for r, dz, w, tone in ((0, 0, 0.8, 0.28), (0.28, 0.59, 1, 0.76), (1, 1, 0.045, 1.18)):
        mid = radial(foot, angle, r * reach, dz * height)
        a = angle + bend * r
        rows.append(
            [
                shape.vertex(radial(mid, a + turn * tau, width * w * f, 0), tint(colour, tone * k))
                for turn, f, k in ((0, 0.23, 0.85), (0.25, 1, 0.91), (0.5, 0.32, 1.15), (0.75, 1, 0.92))
            ]
        )
    shape.loft(rows)


def meadow(kind):
    shape = Shape(71)
    rng = shape.rng
    reed = kind == "Reeds"
    for i in range(12 if reed else 15):
        a = i * 2.4
        p = radial((0, 0, 0), a, rng.uniform(0, 0.58 if reed else 0.96), 0)
        hue = rng.choice(("918b49", "726d3f", "b19952") if reed else ("667842", "819050", "617441", "9f974c"))
        if not reed:
            # A folded triangular cross section keeps the blade visible from either side.
            reach, height, width = rng.uniform(0.14, 0.63), rng.uniform(0.44, 1.27), rng.uniform(0.039, 0.068)
            rows = []
            for t in (0, 0.57) if i % 2 else (0,):
                m = radial(p, a, reach * t * 0.45, height * t)
                rows.append(
                    [
                        shape.vertex(radial(m, a + turn, scale * width, 0), tint(hue, light * (0.33 + t)))
                        for turn, scale, light in ((0, 0.31, 0.88), (tau / 4, 1, 0.77), (-tau / 4, 1, 1.09))
                    ]
                )
            lo, hi = rows[0], rows[-1]
            tip = shape.vertex(radial(p, a + 0.06, reach, height), tint(hue, 1.34))
            shape.faces.append((lo[2], lo[1], lo[0]))
            for j in range(3):
                if len(rows) == 1:
                    shape.faces.append((lo[j - 1], lo[j], tip))
                    continue
                shape.faces.extend(
                    ((lo[j - 1], lo[j], hi[j]), (lo[j - 1], hi[j], hi[j - 1]), (hi[j - 1], hi[j], tip))
                )
            continue
        blade(
            shape, p, a, rng.uniform(0.11, 0.73), rng.uniform(0.46, 1.1), rng.uniform(0.044, 0.10), hue, 0.52
        )
        if reed and i % 4 == 0:
            top = radial(p, a, 0.2, rng.uniform(1.05, 1.56))
            shape.stem(p, top, 0.019, 0.012, "daba68", 4)
            shape.stem(top, radial(top, a, 0.03, 0.22), 0.046, 0.036, "994e27")
    return shape


def wildflowers():
    s = Shape(322)
    for i in range(7):
        a = 2.4 * i
        base = radial((0, 0, 0), a, s.rng.uniform(0.24, 0.97), 0)
        p = radial(base, a, 0.25, s.rng.uniform(0.52, 1.1))
        s.stem(base, p, 0.021, 0.011, "8e9747", 3)
        blade(s, base, a + 0.6, 0.42, 0.41, 0.09, "889646", -0.4)
        for k in range(5):
            blade(s, p, a + k * tau / 5, 0.13, 0.064, 0.058, "ebe5be" if i % 3 else "9f97ea", 0)
        s.stem(p, radial(p, a, 0.003, 0.06), 0.058, 0.036, "ffb83a")
    return s


def spruce(seed, far=False):
    """Layered radial fans. Each fan has a dark keel and separate drooping tips."""
    s = Shape(seed)
    rng = s.rng
    fir = seed == 184
    s.stem((0, 0, -0.22), (0, 0, 3.6), 0.37, 0.23, sides=5 if far else 9)
    s.stem((0, 0, 3.42), (0, 0, 9.93), 0.25, 0.042, sides=4 if far else 7)
    if not far:
        for i in range(8):
            a = i * tau / 8
            end = radial((0, 0, 0), a, rng.uniform(0.88, 1.31), -0.054)
            s.stem((0, 0, rng.uniform(0.34, 0.85)), end, 0.23, 0.048)
        for i in range(9):
            s.stem((0, 0, 2.3 + i * 0.24), radial((0, 0, 0), i * 2.4, 1.45, 1.86 + i * 0.24), 0.082, 0.03)
    for j in range(4 if far else 9):
        f = j / (3 if far else 8)
        z = (2.9 if fir else 3.54) + (6.2 if fir else 5.56) * f
        n = (5 if far else 9) - int(3 * f)
        for i in range(n):
            a = tau * i / n + j * 1.94 + rng.uniform(-0.14, 0.14)
            radius = (0.36 + (1 - f) * (1.75 if fir else 2.35)) * rng.uniform(0.8, 1.14)
            foot = (0, 0, z + rng.uniform(-0.49, 0.35))
            # Fill the distant crown with overlapping sprays all the way to the leader.
            if far:
                radius += 0.72 * f
                foot = (0, 0, 3.9 + 4.54 * f + 0.11 * sin(i * 2.3))
            hue = rng.choice(("426655", "506d56", "345842") if fir else ("345d54", "335049", "426259"))
            tone = (0.66 + 0.57 * f) * rng.uniform(0.81, 1.14)

            def tip(turn, width, up, brightness):
                return s.vertex(radial(foot, a + turn, radius * width, up), tint(hue, brightness * tone))

            peak = tip(0, 0.025, 1.86 if far else 0.61 + 0.49 * f, 1.5)
            keel = tip(0, 0.04, -0.81 if far else -0.33, 0.31)
            # Small broken sprays along the outer edges let light through the tiers.
            if not far and j < 7:
                for side in (-1, 1):
                    direction = a + side * (0.23 + 0.095 * sin(j + i))
                    anchor = radial(foot, direction, radius * 0.57, -0.12 * radius)
                    end = radial(
                        foot,
                        direction,
                        radius * (1.09 + 0.13 * sin(i + side * j)),
                        -(0.41 + 0.14 * cos(i * j + side)) * radius,
                    )
                    upper = s.vertex(radial(anchor, direction, 0, radius * 0.18), tint(hue, tone * 1.24))
                    lower = s.vertex(radial(anchor, direction, 0, -radius * 0.18), tint(hue, tone * 0.41))
                    ring = [
                        s.vertex(radial(anchor, direction, -radius * 0.23, 0), tint(hue, tone * 0.67)),
                        s.vertex(
                            radial(anchor, direction - 1.08, 0.22 * radius, -0.05), tint(hue, tone * 0.81)
                        ),
                        s.vertex(end, tint(hue, tone * 1.31)),
                        s.vertex(
                            radial(anchor, direction + 1.08, 0.22 * radius, -0.05), tint(hue, tone * 0.8)
                        ),
                    ]
                    for k in range(4):
                        s.faces.extend(((upper, ring[k - 1], ring[k]), (lower, ring[k], ring[k - 1])))
            fan = [tip(-1.8, 0.13, 0.14, 0.75)]
            for k in range(-2 if far else -4, 3 if far else 5):
                frac = k / (2 if far else 4)
                width = (1 - 0.42 * abs(frac)) * (1 if k % 2 == 0 else 0.77)
                fan.append(
                    tip(
                        frac * 3.95 / n,
                        width,
                        -radius * width * 0.32 + rng.uniform(-0.13, 0.14),
                        1.25 if k % 2 == 0 else 0.81,
                    )
                )
            fan.append(tip(1.8, 0.13, 0.14, 0.65))
            for ix, left in enumerate(fan):
                right = fan[ix - 1]
                s.faces.extend(((peak, right, left), (keel, left, right)))
    return s


def thorn(tips=None):
    s = Shape(382)
    s.stem((0, 0, -0.23), (0, 0, 2.63), 0.42, 0.33, sides=9)
    for i in range(8):
        s.stem((0, 0, 0.65), radial((0, 0, 0), i * 0.79, 1.16, -0.08), 0.22, 0.056)
    for i in range(9):
        a = i * 2.4
        fork = radial((0, 0, 0), a, s.rng.uniform(0.74, 1.89), s.rng.uniform(3.2, 5.2))
        s.stem((0, 0, 1.67 + i * 0.093), fork, 0.23, 0.133)
        for j in range(3):
            b = a + (j - 1) * 0.87
            end = radial(fork, b, s.rng.uniform(0.46, 1.29), s.rng.uniform(0.76, 1.89))
            s.stem(fork, end, 0.129, 0.05)
            if tips is not None:
                tips.append(end)
            for k in (-1, 1):
                s.stem(end, radial(end, b + k * 0.91, 0.62, s.rng.uniform(0.36, 1.39)), 0.051, 0.009, sides=4)
    return s


def bracken():
    s = Shape(968)
    for i in range(8):
        a = i * 2.4
        h = s.rng.uniform(0.65, 1.15)

        def point(t):
            return radial((0, 0, 0), a, t, h * (1.95 * t - 1.39 * t * t))

        for j in range(3):
            s.stem(point(j / 3), point((j + 1) / 3), 0.023, 0.015, "819341", 3)
        for j in range(5):
            t = 0.28 + 0.142 * j
            for side in (-1, 1):
                root = point(t)
                direction = a + side * (1.28 - t * 0.66)
                p = radial(root, direction, 0.37 - t * 0.16, 0.13 - 0.14 * t)
                # Solid diamond leaflets, visible from both sides.
                mid = radial(root, direction, 0.14, 0.07 - 0.07 * t)
                loop = [
                    s.vertex(radial(mid, direction + q * tau / 4, r, z), tint("80a054", c))
                    for q, r, z, c in (
                        (0, 0, 0.026, 0.9),
                        (1, 0.055, 0, 0.69),
                        (2, 0, -0.015, 0.41),
                        (3, 0.055, 0, 0.74),
                    )
                ]
                start = s.vertex(root, tint("455732"))
                end = s.vertex(p, tint("acc25d"))
                for k in range(4):
                    s.faces.extend(((start, loop[k - 1], loop[k]), (end, loop[k], loop[k - 1])))
    return s


def leaf_mass(s, p, span, hue, phase):
    # Scalloped edge and an overhanging lower skirt on each spray of leaves.
    x, y, z = p
    rim = []
    for dz, radius, tone in ((-0.38, 0.45, 0.31), (-0.12, 1, 0.64), (0.30, 0.69, 1.11)):
        row = []
        for i in range(9):
            a = i * tau / 9 + phase
            r = span * radius * s.rng.uniform(0.76, 1.15)
            q = (x + r * cos(a), y + r * sin(a), z + span * (dz + s.rng.uniform(-0.116, 0.116)))
            row.append(s.vertex(q, tint(hue, tone * s.rng.uniform(0.66, 1.19))))
        rim.append(row)
    s.loft(rim)


def rowan():
    # Clusters of the last russet leaves catch the light above the hedgerows.
    ends = []
    s = thorn(ends)
    for i, position in enumerate(ends):
        leaf_mass(
            s, position, s.rng.uniform(0.72, 1.49), s.rng.choice(("935136", "bd7938", "8e6337", "bd883f")), i
        )
    return s


def bramble():
    s = Shape(333)
    for i in range(8):
        a = i * 2.4
        p = radial((0, 0, 0), a, s.rng.uniform(0.2, 0.59), s.rng.uniform(0.27, 0.7))
        s.stem((0, 0, -0.09), p, 0.055, 0.02)
        leaf_mass(s, p, s.rng.uniform(0.39, 0.64), s.rng.choice(("516431", "697836", "45593a")), a)
        blade(s, p, a, 0.68, 0.22, 0.12, "93a744", -0.5)
    return s


def heath():
    s = Shape(47)
    rows = []
    for z, radius, col in (
        (-0.14, 0.6, "343d31"),
        (-0.038, 1, "404e3a"),
        (0.034, 0.65, "58673e"),
        (0.057, 0.32, "536539"),
    ):
        row = []
        for i in range(13):
            a = tau * i / 13
            pos = radial((0, 0, z), a, radius * s.rng.uniform(0.76, 1.1), s.rng.uniform(-0.018, 0.012))
            row.append(s.vertex(pos, tint(col, s.rng.uniform(0.81, 1.21))))
        rows.append(row)
    s.loft(rows)
    for i in range(27):
        a = i * 2.4
        p = radial((0, 0, -0.04), a, s.rng.random() ** 0.5 * 0.87, 0)
        ring = [s.vertex(radial(p, a + tau * j / 3, 0.033, 0), tint("485435")) for j in range(3)]
        end = s.vertex(
            radial(p, a, s.rng.uniform(0.047, 0.158), s.rng.uniform(0.12, 0.235)),
            tint(s.rng.choice(("97a658", "859244", "788845", "ac9652"))),
        )
        s.faces.append((ring[2], ring[1], ring[0]))
        for j in range(3):
            s.faces.append((ring[j - 1], ring[j], end))
    return s


def massif():
    """A steep, offset crest and folded spurs for the far side of the valley."""
    s = Shape(151)
    rows = []
    for scale, z in ((1, -1), (0.89, -0.03), (0.52, 0.38), (0.31, 0.57), (0.12, 0.77)):
        row = []
        for i in range(17):
            a = i * tau / 17
            r = scale * (1 + 0.23 * cos(7 * a) + 0.19 * sin(5 * a))
            crest = 0.23 * sin(a * 3) + 0.11 * cos(a * 4)
            row.append(
                s.vertex(
                    (r * cos(a) + z * 0.26, r * sin(a), z + max(0, z) * crest),
                    tint("e2efff" if z > 0.37 else "8596a4", 0.76 + 0.22 * cos(7 * a)),
                )
            )
        rows.append(row)
    s.loft(rows)
    return s


def ripple():
    s = Shape(43)
    rows = []
    for k in range(8):
        f = k / 7
        w = 0.06 + sin(f * tau / 2)
        rows.append(
            [
                s.vertex((f, f * f * 0.4 + u * w, v * w), tint("f1ffff", w))
                for u, v in ((0.17, 0), (0, 0.08), (-0.17, 0), (0, -0.07))
            ]
        )
    s.loft(rows)
    return s


@lru_cache(maxsize=1)
def shapes():
    return {
        name: part.unit_box()
        for name, part in {
            **craft.library(Shape, tint),
            "ValeBanks": landscape.banks(Shape, tint),
            "ValeHill": landscape.hillside(Shape, tint, -76, -18),
            "Massif": massif(),
            "Heath": heath(),
            "Rowan": rowan(),
            "Bramble": bramble(),
            "Spruce": spruce(709),
            "Fir": spruce(184),
            "Thorn": thorn(),
            "RimPine": spruce(73, True),
            "Boulder": stone(91),
            "Crag": stone(102),
            "Sett": stone(86, True),
            "Ripple": ripple(),
            "Grass": meadow("Grass"),
            "Reeds": meadow("Reeds"),
            "Flowers": wildflowers(),
            "Bracken": bracken(),
        }.items()
    }
