"""Hand-placed village buildings. A local gable faces +X, the street door faces -Y."""

from contextlib import contextmanager
from dataclasses import replace
from math import cos, pi, radians, sin
from random import Random

from craft import dress_house
from entrances import PORTALS, entrances, hall


@contextmanager
def site(scene, group, x, y, yaw=0):
    """Assemble around the local hearth, then turn the building and its lamps together."""
    first, lamp = len(scene.parts), len(scene.lights)
    previous = scene.group
    scene.group = group
    c, s = cos(radians(yaw)), sin(radians(yaw))

    def world(location):
        u, v, h = location
        return (x + c * u - s * v, y + s * u + c * v, h)

    yield
    for i in range(first, len(scene.parts)):
        part = scene.parts[i]
        roll, pitch, angle = part.rotation
        scene.parts[i] = replace(part, centre=world(part.centre), rotation=(roll, pitch, angle + yaw))
    for i in range(lamp, len(scene.lights)):
        position, radius = scene.lights[i]
        scene.lights[i] = world(position), radius
    scene.group = previous


def barrel(scene, x, y, height=1.0):
    for z, d, h in ((0.15, 0.67, 0.3), (0.5, 0.74, 0.42), (0.85, 0.67, 0.3)):
        scene.add("oak", (x, y, height * z), (d, d, height * h), mesh="Cylinder")
    for z, d in ((0.12, 0.7), (0.32, 0.78), (0.68, 0.78), (0.88, 0.7)):
        scene.add("iron", (x, y, height * z), (d, d, 0.055), mesh="Cylinder")
    scene.beam("timber", (x - 0.29, y, height), (x + 0.29, y, height), 0.06)


def house(scene, length, width, tall=False, thatch=False, shop=False):
    a, b = length / 2, width / 2
    h = 5.16 if tall else 3.26
    peak = width * (0.51 if thatch else 0.44)
    wall = "plaster" if tall else "limewash"
    open_shop = scene.group in PORTALS
    if open_shop:
        with site(scene, scene.group, 0, -b):
            hall(scene, length, width, h, wall)
    else:
        scene.add(wall, (0, 0, h / 2), (length, width, h), solid=True)
        scene.add("mortar", (0, 0, 0.29), (length + 0.16, width + 0.19, 0.58))
    scene.gable(0, 0, h - 0.13, length + 1.18, width + 1.23, peak + 0.53, thatch=thatch)
    dress_house(scene, a, b, h, peak, tall)
    gable_height = peak + 0.38
    for i in range(15):
        scene.add(
            wall,
            (0, 0, h + gable_height * (i + 0.5) / 15),
            (length - 0.03, width * (1 - i / 15), gable_height / 15),
        )
    # String courses, boxed corners and braces continue round the back.
    for side in (-1, 1):
        for z in [0.61, 2.76, h + 0.091] + ([3.01] if tall else []):
            if not (open_shop and side == -1 and z < 2.6):
                scene.add("timber", (0, side * b, z), (length + 0.34, 0.22, 0.17))
            scene.add("oak", (side * a, 0, z + 0.012), (0.21, width + 0.25, 0.18))
        for i in range(-2, 3):
            if open_shop and side == -1 and i == 0:
                continue
            scene.add("timber", (a * i * 0.5, side * b, h / 2), (0.185, 0.235, h))
        for sign in (-1, 1):
            scene.beam(
                "timber",
                (side * (a + 0.02), 0, h + peak - 0.23),
                (side * (a + 0.02), sign * b, h - 0.08),
                0.19,
            )
            scene.beam(
                "timber", (side * (a + 0.03), sign * b, 0.64), (side * (a + 0.03), sign * 0.96, 2.75), 0.15
            )
            if tall:
                scene.beam("timber", (sign * a * 0.51, side * b, 3.1), (sign * a, side * b, 5.1), 0.16)
            # Corbels below projecting eaves.
            scene.beam("oak", (side * a, sign * b, h - 0.79), (side * a, sign * (b + 0.5), h + 0.04), 0.16)
        scene.add("timber", (side * a, 0, (h + peak) / 2), (0.23, 0.21, h + peak))
        for z in [1.72, 4.07] if tall else [1.72]:
            scene.add("bark", (side * (a + 0.125), 0, z), (0.125, 1.52, 1.51))
            scene.add("glass" if side == 1 else "amber", (side * (a + 0.197), 0, z), (0.045, 1.3, 1.29))
            for v in (-0.32, 0, 0.32):
                scene.add("timber", (side * (a + 0.24), v, z), (0.07, 0.061, 1.36))
            scene.add("oak", (side * (a + 0.25), 0, z + 0.11), (0.08, 1.36, 0.073))
            for sign in (-1, 1):
                scene.add(
                    "russet", (side * (a + 0.16), sign * 1.05, z), (0.09, 0.45, 1.31), yaw=sign * side * 11
                )
                for dz in (-0.41, 0.41):
                    scene.add("iron", (side * (a + 0.25), sign * 1.05, z + dz), (0.075, 0.49, 0.065))
        for u in (-0.73 * a, 0.73 * a):
            for z in [1.67, 4.07] if tall else [1.67]:
                scene.add("oak", (u, side * (b + 0.07), z), (1.13, 0.11, 1.39))
                scene.add("amber" if side > 0 else "glass", (u, side * (b + 0.135), z), (0.93, 0.042, 1.18))
                scene.add("timber", (u, side * (b + 0.18), z), (0.07, 0.08, 1.33))
                scene.add("timber", (u, side * (b + 0.177), z + 0.04), (1.08, 0.076, 0.07))
                scene.add("oak", (u, side * (b + 0.17), z - 0.72), (1.24, 0.39, 0.11))

    if not open_shop:
        scene.add("bark", (0, -b - 0.15, 1.23), (1.77, 0.14, 2.46))
        for i in range(-3, 4):
            scene.add("oak" if i % 3 else "timber", (i * 0.199, -b - 0.248, 1.18), (0.183, 0.08, 2.22))
        for z in (0.54, 1.96):
            scene.add("iron", (0, -b - 0.31, z), (1.39, 0.064, 0.11))
        scene.add("brass", (0.44, -b - 0.39, 1.13), (0.13, 0.14, 0.13), mesh="Sphere")
        scene.add("stone", (0, -b - 0.47, 0.097), (1.93, 1.05, 0.194), solid=True)
    if scene.group != "Blacksmith":
        scene.add("iron", (1.37, -b - 0.32, 2.56), (0.083, 0.71, 0.086))
        scene.lantern(1.37, -b - 0.54, 2.12, 4.35)
    if shop:
        # Oxblood and unbleached linen over the open counter.
        for j in range(-8, 6):
            fabric = "canvas" if j % 2 else "banner"
            scene.add(fabric, (j * 0.47, -b - 1.03, 2.96), (0.468, 2.28, 0.079), roll=-18)
            scene.add("awning" if j % 2 else "flag", (j * 0.47, -b - 2.08, 2.48), (0.46, 0.067, 0.29))
        for u in (-3.88, 2.45):
            scene.add("timber", (u, -b - 2.04, 1.34), (0.143, 0.14, 2.68), solid=True)
            scene.beam("oak", (u, -b - 2.04, 1.95), (u, -b - 0.93, 2.87), 0.13)
        scene.add("timber", (-0.72, -b - 2.05, 2.64), (6.71, 0.126, 0.12))
        with site(scene, scene.group, -1.49, 0):
            scene.add("oak", (-0.9, -b - 1.68, 0.51), (2.9, 0.68, 1.02), solid=True)
            scene.add("timber", (-0.9, -b - 1.68, 1.04), (3.06, 0.84, 0.117))
            provisions(scene)

    # Uneven chimney courses and a pair of clay pots.
    for i in range(10):
        scene.add(
            "shale" if i % 3 else "stone",
            (-a * 0.55, b * 0.56, h + peak * 0.42 + i * 0.224),
            (0.89, 0.79, 0.221),
            yaw=(i % 3 - 1) * 3,
        )
    z = h + peak * 0.42 + 2.21
    scene.add("mortar", (-a * 0.55, b * 0.56, z), (1.04, 0.91, 0.21))
    for dx in (-0.21, 0.21):
        scene.add("russet", (-a * 0.55 + dx, b * 0.56, z + 0.31), (0.32, 0.32, 0.52), mesh="Cylinder")
    if not shop and scene.group != "Blacksmith":
        barrel(scene, -a + 0.69, -b - 1, 0.9)
        barrel(scene, -a + 1.47, -b - 0.82, 1.07)


def well(scene):
    # Alternating joints around a low stone well.
    scene.add("deep", (0, 0, 0.48), (1.78, 1.78, 0.91), mesh="Cylinder", solid=True)
    for row in range(4):
        for i in range(14):
            angle = (i + 0.5 * (row % 2)) * 360 / 14
            scene.add(
                "ash" if (row + 2 * i) % 5 == 0 else "stone",
                (1.01 * cos(radians(angle)), 1.01 * sin(radians(angle)), 0.14 + 0.275 * row),
                (0.42, 0.443, 0.269),
                yaw=angle,
            )
    for x in (-1.13, 1.13):
        scene.add("timber", (x, 0, 1.48), (0.19, 0.21, 2.96))
    scene.add("oak", (0, 0, 1.92), (0.22, 0.22, 2.99), mesh="Cylinder", pitch=90)
    scene.add("reed", (0, 0, 1.43), (0.043, 0.043, 0.91))
    scene.gable(0, 0, 2.49, 3.46, 2.21, 0.92)
    scene.lantern(1.14, 0.25, 2.1, 3.7)


def handcart(scene):
    scene.add("timber", (0, 0, 0.69), (2.13, 1.28, 0.2), solid=True)
    for side in (-1, 1):
        for i in range(3):
            scene.add("oak", (0, side * 0.61, 0.91 + 0.22 * i), (2.14, 0.1, 0.19))
        for u in (-0.95, 0.95):
            scene.add("timber", (u, side * 0.69, 1.07), (0.1, 0.1, 0.83))
        scene.beam("oak", (0.88, side * 0.5, 0.72), (2.74, side * 0.5, 0.07), 0.11)
        for i in range(12):
            angle = i * pi / 6
            u = 0.595 * cos(angle)
            h = 0.595 * sin(angle)
            scene.add("iron", (u, side * 0.84, 0.64 + h), (0.328, 0.114, 0.082), pitch=90 + i * 30)
            scene.beam("oak", (0, side * 0.84, 0.64), (u, side * 0.84, 0.64 + h), 0.063)
        scene.add("timber", (0, side * 0.84, 0.64), (0.22, 0.22, 0.35), mesh="Cylinder", roll=90)
    barrel(scene, -1.62, 0.41)
    for i in range(3):
        scene.add("reed", (-0.62 + 0.56 * i, 0, 1.19), (0.64, 1.06, 1.21 - 0.14 * i), mesh="Sphere")


def sign(scene, x, y):
    """A projecting sign with the brass eclipse used at the gate."""
    scene.add("oak", (x, y - 0.88, 3.06), (0.16, 1.92, 0.16))
    scene.beam("timber", (x, y, 2.46), (x, y - 0.72, 3.05), 0.14)
    for offset in (-1.65, -0.92):
        scene.add("iron", (x, y + offset, 2.87), (0.063, 0.064, 0.48))
    scene.add("iron", (x, y - 1.28, 2.27), (0.19, 1.13, 1.18))
    scene.add("russet", (x, y - 1.28, 2.27), (0.23, 0.96, 1.01))
    for side in (-1, 1):
        scene.add("brass", (x + 0.131 * side, y - 1.28, 2.30), (0.70, 0.70, 0.05), mesh="Cylinder", pitch=90)
        scene.add(
            "russet", (x + 0.168 * side, y - 1.28, 2.35), (0.55, 0.55, 0.045), mesh="Cylinder", pitch=90
        )


def cottage_back(scene):
    # The older cottage is also seen from the well and the chapel.
    with site(scene, "Cottage", 20, -9):
        for z in (0.78, 2.89, 3.45):
            scene.add("oak", (-4, 0, z), (0.21, 6.36, 0.18))
            scene.add("timber", (0, -3.095, z), (8.36, 0.22, 0.14))
        for i in range(-2, 3):
            scene.add("timber", (-4, 1.5 * i, 1.96), (0.25, 0.16, 3.92))
            scene.add("timber", (2 * i, -3.04, 1.96), (0.17, 0.23, 3.92))
        scene.add("timber", (-4.07, 0, 4.8), (0.17, 0.18, 2.73))
        for side in (-1, 1):
            scene.beam("oak", (-4.04, 0, 5.88), (-4.04, side * 2.68, 3.61), 0.15)
            scene.beam("oak", (-4.03, side * 1.61, 0.84), (-4.03, side * 2.92, 2.79), 0.14)
            scene.add("oak", (-4.1, side * 0.74, 1.86), (0.135, 1.27, 1.49))
            scene.add("amber", (-4.19, side * 0.74, 1.87), (0.074, 1.04, 1.21))
            scene.add("timber", (-4.24, side * 0.74, 1.97), (0.082, 1.11, 0.079))
            scene.add("timber", (-4.245, side * 0.74, 1.87), (0.085, 0.071, 1.34))
            scene.beam("oak", (side * 2.06, -3.06, 0.9), (side * 3.96, -3.06, 2.8), 0.16)
        barrel(scene, -4.61, -2.02, 1.15)
        barrel(scene, -4.74, -1.15, 0.89)
    with site(scene, "Cottage", 20, -9, 180):
        sign(scene, 1.96, -3.0)


def doorsteps(scene):
    # The last few stones of each short walk disappear into the grass.
    rng = Random(735)
    for x, y, yaw, rows in (
        (19, -4.92, 90, 2),
        (-5.64, -22.2, 0, 4),
        (-5.99, -35.28, 0, 5),
        (5.83, -11.15, 180, 4),
        (5.91, 43, 180, 4),
        (-17, 10.75, -90, 14),
    ):
        with site(scene, "Doorsteps", x, y, yaw):
            for i in range(rows):
                for j in (-1, 0, 1):
                    scene.add(
                        rng.choice(("rock", "cobble", "silt")),
                        (0.17 + i * 0.411, j * 0.44, 0.006),
                        (0.36, 0.384, rng.uniform(0.094, 0.124)),
                        mesh="Sett",
                        yaw=rng.uniform(-3, 3),
                    )


# The guide points to the shop thresholds and to the open castle ledger.
SERVICES = {"Castle": (1.55, 0, 1.32), **entrances()}


def provisions(scene):
    # Bread with split crusts and two shallow apple trays under the awning.
    for u in (-1.78, -0.12):
        for j in range(2):
            scene.add("oak", (u, -4.5, 1.14 + j * 0.085), (1.22, 0.71, 0.074))
        for edge in (-1, 1):
            scene.add("timber", (u, -4.5 + edge * 0.35, 1.29), (1.26, 0.046, 0.16))
            scene.add("timber", (u + edge * 0.6, -4.5, 1.29), (0.046, 0.67, 0.15))
    for i in range(3):
        u = -2.15 + i * 0.38
        scene.add("straw", (u, -4.5, 1.38), (0.352, 0.62, 0.32), mesh="Sphere")
        for j in (-1, 0, 1):
            scene.add("oat", (u, -4.5 + j * 0.133, 1.53 - abs(j) * 0.024), (0.161, 0.041, 0.032), yaw=28)
    for row in range(3):
        for i in range(6):
            u, v = -0.60 + i * 0.191, -4.69 + row * 0.19
            scene.add(
                "banner" if (row + i) % 4 else "moss", (u, v, 1.35), (0.192, 0.194, 0.207), mesh="Sphere"
            )
            scene.add("bark", (u, v, 1.47), (0.021, 0.021, 0.071), roll=16)
    scene.lantern(-2.29, -5.08, 2.13, 3.4)
    # A sheaf above the counter.
    scene.add("timber", (0, -4.94, 2.81), (0.97, 0.13, 0.97), roll=0, pitch=45)
    for i in (-1, 0, 1):
        scene.beam("wheat", (0, -5.03, 2.38), (0.236 * i, -5.03, 3.14), 0.045)
        scene.add("brass", (0.19 * i, -5.04, 3), (0.128, 0.06, 0.38), mesh="Sphere", pitch=-i * 18)
    scene.add("russet", (0, -5.065, 2.64), (0.37, 0.054, 0.092))


def barracks(scene):
    # Twin standards and a brass boss on the garrison colours.
    for side in (-1, 1):
        u = 2.22 * side
        scene.add("oak", (u, -3.69, 5.02), (1.56, 0.127, 0.13))
        scene.add("banner", (u, -3.62, 3.81), (1.23, 0.067, 2.33))
        for off in (-0.49, 0.49):
            scene.add("brass", (u + off, -3.673, 3.81), (0.043, 0.035, 2.27))
        for surf, d, v in (("brass", 0.79, -3.71), ("iron", 0.672, -3.78), ("brass", 0.235, -3.84)):
            scene.add(surf, (u, v, 3.84), (d, d, 0.093), mesh="Cylinder", roll=90)
        scene.add("brass", (u, -3.73, 3.19), (0.25, 0.08, 0.25), pitch=45)
    # The muster board carries small pinned enlistment sheets.
    scene.add("oak", (-2.18, -3.76, 1.71), (1.53, 0.21, 1.06))
    for i in (-1, 0, 1):
        scene.add("canvas", (-2.18 + i * 0.45, -3.88, 1.71), (0.382, 0.035, 0.68), pitch=6 * i)
        scene.add("iron", (-2.18 + i * 0.45, -3.909, 1.98), (0.061, 0.041, 0.064))
        for j in range(3):
            scene.add(
                "oak",
                (-2.18 + i * 0.45, -3.91, 1.8 - j * 0.126),
                (0.24 - 0.035 * j, 0.021, 0.027),
                pitch=i * 6,
            )


def forge(scene):
    # An open stone hearth with a stepped hood and a soot-dark stack.
    u, v = 2.17, -3.46
    scene.add("mortar", (u, v, 0.45), (2.0, 1.54, 0.9), solid=True)
    for side in (-1, 1):
        scene.add("shale", (u + side * 0.81, v, 1.36), (0.35, 1.49, 0.96))
    scene.add("iron", (u, v + 0.54, 1.35), (1.35, 0.34, 0.95))
    for i in range(6):
        scene.add(
            "shale" if i % 2 else "stone", (u, v, 1.9 + i * 0.19), (2.14 - i * 0.23, 1.62 - i * 0.14, 0.185)
        )
    scene.add("mortar", (u, v, 4.05), (0.84, 0.83, 2.3))
    for i in range(3):
        scene.add("iron" if i % 2 else "shale", (u, v, 3.25 + 0.93 * i), (0.99, 0.97, 0.167))
    for i in range(-3, 4):
        scene.add(
            "ember" if i % 2 else "flame",
            (u + i * 0.17, v - 0.12, 1.03),
            (0.26, 0.38, 0.37 + 0.29 * cos(i * 4)),
            mesh="FlameTip",
            pitch=7 * i,
        )
    scene.lights.append(((u, v - 0.12, 1.03), 5.2))
    scene.add("iron", (-1.39, -2.94, 2.8), (0.09, 0.91, 0.082))
    scene.lantern(-1.39, -3.29, 2.36, 3.22)
    # Low iron anvil on a ringed stump, beside the quench tub.
    scene.add("bark", (-1.51, -4.05, 0.33), (0.78, 0.78, 0.66), mesh="Cylinder", solid=True)
    for z in (0.14, 0.56):
        scene.add("iron", (-1.51, -4.05, z), (0.822, 0.822, 0.071), mesh="Cylinder")
    for z, w, d, h in ((0.718, 0.67, 0.5, 0.143), (0.89, 0.37, 0.33, 0.22), (1.071, 0.856, 0.391, 0.168)):
        scene.add("iron", (-1.51, -4.05, z), (w, d, h))
    scene.add("iron", (-0.909, -4.05, 1.055), (0.222, 0.367, 0.482), mesh="LanternCap", pitch=90)
    barrel(scene, -2.71, -3.52, 0.9)
    scene.add("deep", (-2.71, -3.52, 0.916), (0.631, 0.631, 0.055), mesh="Cylinder")


def sacred_sites(scene):
    with site(scene, "Bastion", 1.75, 1.21):
        # A ledger beside the inner castle door, clear of the through path.
        scene.add("timber", (0, 0, 0.49), (0.42, 0.43, 0.98))
        scene.add("oak", (0, 0, 1.06), (0.72, 1.02, 0.12), pitch=-18)
        for side in (-1, 1):
            scene.add("canvas", (0.025, side * 0.206, 1.164), (0.54, 0.402, 0.061), pitch=-18, roll=-side * 8)
            for i in range(4):
                scene.add(
                    "oak",
                    (0.141 - 0.068 * i, side * 0.201, 1.179 + 0.022 * i),
                    (0.018, 0.249, 0.02),
                    pitch=-18,
                )
        scene.add("banner", (0.058, 0, 1.176), (0.66, 0.05, 0.022), pitch=-18)
    with site(scene, "West Chapel", 3.58, -36.39):
        # Votive chains on the west porch.
        scene.add("timber", (0, 0, 0.52), (0.52, 1.32, 1.04))
        scene.add("banner", (0, 0, 1.081), (0.67, 1.43, 0.085))
        for side in (-1, 1):
            scene.add("brass", (0, side * 0.56, 1.61), (0.058, 0.059, 1.02))
        scene.add("oak", (0, 0, 2.08), (0.094, 1.37, 0.092))
        for i in (-1, 0, 1):
            scene.add("brass", (0, i * 0.34, 1.87), (0.027, 0.024, 0.41))
            scene.add("brass", (0, i * 0.34, 1.58), (0.085, 0.231, 0.231), roll=45)
            scene.add("amber", (-0.061, i * 0.34, 1.58), (0.054, 0.148, 0.148), roll=45)


# Local doors face -Y. Residents live outside the four future building plots.
# x, y, yaw, length, width, upper storey, thatch, approach length
HOMES = {
    "Weavers": (36.8, -10, 180, 7.8, 5.82, True, False, 2.7),
    "Croft": (36.5, 10.5, 0, 6.8, 5.6, False, True, 3.2),
    "Chandler": (-10, -50.4, 90, 6.4, 5.7, False, False, 2.8),
    "Fishers": (-10, 42, 90, 7.3, 5.82, True, True, 2.8),
    "Orchard house": (20, -23, -90, 6.78, 5.56, False, True, 2.6),
    "Woodcutters": (-28, 16.3, 0, 7.32, 5.3, False, False, 2.29),
}
THATCHED_HOMES = {name for name, plan in HOMES.items() if plan[6]}


def residences(scene):
    for name, (x, y, yaw, length, width, tall, straw, path) in HOMES.items():
        a, b = length / 2, width / 2
        with site(scene, name, x, y, yaw):
            house(scene, length, width, tall=tall, thatch=straw)
            # Worn stepping stones end just short of the lane.
            for i in range(int(path / 0.47)):
                scene.add(
                    "cobble" if i % 3 else "shale",
                    (0.055 * sin(i), -b - 1.3 - i * 0.47, 0.003),
                    (1.31 + 0.21 * cos(i), 0.404, 0.126),
                    mesh="Sett",
                    yaw=sin(i) * 1.94,
                )
            if tall:
                # A shallow overhanging gallery, with knee braces and a slatted rail.
                scene.add("oak", (0, -b - 0.62, 2.96), (length - 0.25, 1.18, 0.18))
                for j in range(-4, 5):
                    u = j * (length - 0.54) / 8
                    scene.add("timber", (u, -b - 1.112, 3.47), (0.117, 0.124, 0.89))
                    if j in (-3, -2, 2, 3):
                        scene.beam("oak", (u, -b, 2.02), (u, -b - 1.08, 2.91), 0.146)
                scene.add("oak", (0, -b - 1.11, 3.95), (length - 0.29, 0.183, 0.138))
                for j, fabric in enumerate(
                    ("canvas", "banner", "forest_cloth") if name == "Weavers" else ("forest_cloth", "leather")
                ):
                    scene.add(
                        fabric,
                        (-1.19 + j * 0.96, -b - 1.246, 3.52),
                        (0.78, 0.072, 0.96 + 0.15 * j),
                        pitch=2 - j,
                    )
            if name in {"Woodcutters", "Croft"}:
                # Split wood with pale cut ends under a little lean-to.
                for sign in (-1, 1):
                    scene.add("timber", (a + 0.88, sign * 1.25, 0.86), (0.144, 0.156, 1.79), solid=True)
                scene.add("roof", (a + 0.67, 0, 1.81), (1.53, 2.93, 0.145), pitch=-16)
                for i in range(4):
                    for j in range(7 - i):
                        v = (j - (6 - i) * 0.5) * 0.318
                        depth = 0.69 + 0.082 * sin(i * 5 + j)
                        scene.add(
                            "bark",
                            (a + 0.59, v, 0.161 + i * 0.284),
                            (0.31, 0.31, depth),
                            mesh="Cylinder",
                            pitch=90,
                        )
                        scene.add(
                            "oak",
                            (a + 0.59 + depth / 2, v, 0.161 + i * 0.284),
                            (0.26, 0.26, 0.024),
                            mesh="Cylinder",
                            pitch=90,
                        )
            elif name == "Fishers":
                # Oars and cork floats drying against the gable.
                for side in (-1, 1):
                    scene.beam("oak", (a + 0.59, side * 1.54, 0), (a + 0.3, -side * 1.57, 3.13), 0.096)
                    scene.add("timber", (a + 0.35, -side * 1.42, 2.99), (0.11, 0.37, 0.92), roll=side * 44)
                for j in range(9):
                    scene.add(
                        "russet" if j % 2 else "canvas",
                        (a + 0.35, (j - 4) * 0.263, 0.71 + 0.046 * (j - 4) ** 2),
                        (0.18, 0.21, 0.24),
                        mesh="Sphere",
                    )
            else:
                # A boarded shelf carrying skeins, wax pillars or the orchard's fruit.
                u = a * 0.68
                scene.add("oak", (u, -b - 0.67, 0.88), (1.69, 0.77, 0.116))
                for sign in (-1, 1):
                    scene.add("timber", (u + sign * 0.62, -b - 0.66, 0.404), (0.14, 0.59, 0.83), solid=True)
                for i in range(5):
                    h = 0.33 + 0.12 * sin(i * 4)
                    if name == "Orchard house":
                        for j in (-1, 0, 1):
                            scene.add(
                                "russet" if (i + j) % 3 else "moss",
                                (u + (i - 2) * 0.25, -b - 0.67 + j * 0.21, 1.05),
                                (0.21, 0.196, 0.217),
                                mesh="Sphere",
                            )
                    else:
                        wax = name == "Chandler"
                        hue = "canvas" if wax else ("forest_cloth", "banner", "canvas")[i % 3]
                        scene.add(
                            hue,
                            (u + (i - 2) * 0.29, -b - 0.67, 0.94 + h / 2),
                            (0.197, 0.197, h),
                            mesh="Cylinder",
                        )
                        scene.add(
                            "bark",
                            (u + (i - 2) * 0.29, -b - 0.67, 0.97 + h),
                            (0.033, 0.033, 0.074),
                            mesh="Cylinder",
                        )


def village(scene):
    residences(scene)
    sacred_sites(scene)
    cottage_back(scene)
    doorsteps(scene)
    with site(scene, "Food shop", 14.85, 9.49):
        house(scene, 6.38, 5.61, tall=True, shop=True)
    with site(scene, "Bakehouse", 22.15, 18.65):
        house(scene, 7.5, 5.98, thatch=True)
    with site(scene, "Barracks", -9.6, -22.2, 90):
        house(scene, 9.4, 6.6, tall=True)
        barracks(scene)
    with site(scene, "West yard", -9.5, -35.28, 90):
        house(scene, 6.8, 5.64, thatch=True)
    with site(scene, "Blacksmith", -17, 14.4):
        house(scene, 6.61, 5.05)
        forge(scene)
    with site(scene, "Far bank", 9.7, 43, -90):
        house(scene, 7.85, 5.75, thatch=True)
    with site(scene, "Well", 7.12, -11.15):
        well(scene)
    with site(scene, "Carters yard", 27.88, -6.33, 9):
        handcart(scene)

    # Low woven hurdles around the barracks and chapel close.
    rng = Random(217)
    with site(scene, "Hurdles", 0, 0):
        for x, y, count in ((-5, -42, 4), (-5, -18, 4), (4.29, -49, 8), (4.29, -29.8, 5), (30.95, 14.2, 5)):
            for i in range(count + 1):
                scene.add("bark", (x, y + 1.25 * i, 0.59), (0.126, 0.115, 1.26), roll=rng.uniform(-5, 5))
            scene.add("timber", (x, y + 0.625 * count, 0.995), (0.131, 1.25 * count, 0.12), solid=True)
            for row in range(6):
                for i in range(count):
                    offset = (-1) ** (row + i) * 0.088
                    scene.beam(
                        "oak" if row % 3 else "timber",
                        (x + offset, y + 1.25 * i, 0.19 + 0.144 * row),
                        (x - offset, y + 1.25 * (i + 1), 0.21 + 0.144 * row),
                        0.102,
                    )
