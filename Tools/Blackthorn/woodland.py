"""Ground cover and forest placement in metres, after all village plots are known."""

from collections import defaultdict
from math import cos, hypot, radians, sin, tau
from random import Random

from patrol import STREETS, half_bounds
from wild_meshes import shapes


def reserves(scene):
    """Keep entire tree silhouettes outside the eaves, signs and service approaches."""
    boxes = {}
    for part in scene.parts:
        if part.group in {
            "Ground",
            "Clearings",
            "South Rise",
            "Roads",
            "Road shoulders",
            "Lanes",
            "Setts",
            "Cart tracks",
            "Verge stones",
            "Threshold",
            "Doorsteps",
            "Scale Guide",
            "East Bridge",
            "Footbridge",
            "Ford",
        }:
            continue
        x, y, _ = part.centre
        dx, dy, _ = half_bounds(part)
        if part.group in {"Hurdles", "North Road", "Boundary"}:
            yield x - dx, x + dx, y - dy, y + dy
            continue
        box = boxes.setdefault(part.group, [x, x, y, y])
        box[:] = min(x - dx, box[0]), max(x + dx, box[1]), min(y - dy, box[2]), max(y + dy, box[3])
    yield from boxes.values()


def plant(scene, plots):
    rng = scene.rng
    library = shapes()
    open_ground = [
        (-100, 100, 22.78, 35.25),
        (25.15, 28.7, 12, 44.5),
        (-76, -18, -10.3, 10.3),
        (-18, 73, -3.83, 3.83),
        (-3.78, 3.78, -74, 74),
        *((x - a - 0.24, x + a + 0.24, y - b - 0.24, y + b + 0.24) for x, y, a, b in plots),
        *((x0 - 1, x1 + 1, y0 - 1, y1 + 1) for x0, x1, y0, y1 in STREETS),
    ]
    protected = [*open_ground, *reserves(scene)]
    for part in scene.parts:
        if part.group == "Lanes" and part.surface == "silt":
            x, y, _ = part.centre
            a, b, _ = half_bounds(part)
            protected.append((x - a, x + a, y - b, y + b))
    # North pastures follow the road, with gaps for the cottage steps.
    scene.group = "North Verge"
    for side in (-1, 1):
        for x, n in ((43, 4), (52, 6)):
            for i in range(n + 1):
                scene.add("oak", (x + i * 1.6, side * 5.85, 0.57), (0.16, 0.15, 1.19), roll=i * 1.4)
            for z in (0.4, 0.92):
                scene.add(
                    "timber", (x + n * 0.8, side * 5.85, z), (n * 1.6 + 0.08, 0.14, 0.134), solid=z > 0.5
                )
            protected.append((x - 0.2, x + n * 1.6 + 0.2, side * 5.85 - 0.22, side * 5.85 + 0.22))

    def clear(x, y, dx, dy):
        return not any(
            left - dx < x < right + dx and lo - dy < y < hi + dy for left, right, lo, hi in protected
        )

    trees = []

    def tree(x, y, h, kind):
        shape = library[kind]
        scale = h / shape.size[2]
        width = scale * rng.uniform(0.84, 1.1)
        yaw = rng.uniform(-180, 180)
        c, s = cos(radians(yaw)), sin(radians(yaw))
        u, v, z = shape.centre
        mx, my = x + width * (u * c - v * s), y + width * (u * s + v * c)
        w, d = shape.size[0] * width, shape.size[1] * width
        if kind != "RimPine":
            dx = 0.5 * (abs(c) * w + abs(s) * d)
            dy = 0.5 * (abs(s) * w + abs(c) * d)
            if not clear(mx, my, dx + 0.15, dy + 0.15) or any(
                hypot(x - a, y - b) < 0.18 * (h + height) for a, b, height in trees
            ):
                return
            trees.append((x, y, h))
            # The stock trunk provides a simple upright collision core, clear of the crown.
            diameter = width * (0.59 if kind in {"Thorn", "Rowan"} else 0.47)
            scene.add(
                "bark", (x, y, scale * 1.06), (diameter, diameter, 2.2 * scale), mesh="Cylinder", solid=True
            )
        scene.add(
            rng.choice(("woodland", "woodland", "copse")), (mx, my, z * scale), (w, d, h), mesh=kind, yaw=yaw
        )

    # A lower detail stand at the perimeter breaks up the mountain silhouette.
    scene.group = "Distant ridge"
    for i in range(51):
        a = tau * i / 51
        r = rng.uniform(116, 148)
        h = rng.uniform(42, 96)
        for j in range(3):
            scene.add(
                "ridge",
                ((r - j * 9) * cos(a), (r - j * 9) * sin(a), -2),
                (rng.uniform(32, 59), rng.uniform(36, 57), h * (1 - 0.24 * j)),
                pitch=rng.uniform(-17, 17),
                yaw=i * 43 + j * 9,
                mesh="Massif",
            )
    for side in (-1, 1):
        for i in range(39):
            a = i * 4 - 76
            for x, y in ((a, side * 79), (side * 79, a)):
                height = rng.uniform(8, 14)
                # Continuous perimeter collision remains buried in the visible escarpment.
                scene.add("shale", (x, y, -0.72), (5.6, 5.6, height * 0.78), solid=True)
                scene.add("shale", (x, y, 0.24), (10, 11, height), mesh="Boulder", yaw=i * 39)
                scene.add("ridge", (x * 1.18, y * 1.18, 1), (27, 26, height * 2.7), mesh="Crag", yaw=i * 17)
                for _ in range(2):
                    tree(x + rng.uniform(-5, 4), y + rng.uniform(-5, 4), rng.uniform(11, 21), "RimPine")

    scene.group = "North Verge"
    for x, y, h, kind in (
        (46, -9.4, 9, "Fir"),
        (44, 10, 11, "Spruce"),
        (51, 7.7, 7, "Thorn"),
        (53, -11, 14, "Spruce"),
        (63, 9, 14, "Fir"),
        (64, -7.9, 8, "Fir"),
        (29, -12.3, 9, "Fir"),
        (38, 18, 10, "Thorn"),
        (13, 18, 9, "Spruce"),
    ):
        tree(x, y, h, kind)
    scene.group = "Forest"
    for _ in range(820):
        x, y = rng.uniform(-73, 73), rng.uniform(-72, 72)
        # Preserve open ground around the chapel and the meadow between the two bridges.
        if abs(x) < 32 and abs(y) < 53 and rng.random() < 0.7:
            continue
        kind = rng.choice(("Spruce", "Spruce", "Fir", "Fir", "Thorn"))
        if kind == "Thorn" and (x + y) % 5 < 2.64:
            kind = "Rowan"
        tree(x, y, rng.uniform(6.8, 12 if kind in {"Thorn", "Rowan"} or abs(x) < 38 else 18), kind)

    # Bracken, lichen and broken stones gather at tree roots, with lighter growth in sunny gaps.
    scene.group = "Forest floor"
    for x, y, _ in trees:
        for i in range(rng.randint(2, 5)):
            a = rng.random() * tau
            u, v = x + 1.37 * cos(a), y + 1.37 * sin(a)
            if not clear(u, v, 1.16, 1.16):
                continue
            r = rng.uniform(0.59, 1.32)
            if i % 2:
                scene.add(
                    "fern",
                    (u, v, r * 0.182),
                    (r, r * 0.87, r * 0.43),
                    mesh="Bracken" if (x + y) % 3 > 1 else "Bramble",
                    yaw=a * 57,
                )
            else:
                scene.add(
                    rng.choice(("rock", "shale", "lichen")),
                    (u, v, 0.154 * r),
                    (1.11 * r, 0.86 * r, r * 0.66),
                    mesh="Boulder" if i else "Crag",
                    roll=8,
                    yaw=a * 57,
                )

    scene.group = "Meadow"
    # Bring the short ground cover back around the foundations. Test the actual
    # low pieces instead of the generous roof footprints reserved for trees.
    grow = Random(312)
    near = []
    for part in scene.parts:
        x, y, z = part.centre
        if part.group in {"Ground", "Distant ridge", "Forest", "Forest floor", "Clearings", "Scale Guide"}:
            continue
        dx, dy, dz = half_bounds(part)
        if z - dz < 0.56 and z + dz > 0:
            near.append((x - dx, x + dx, y - dy, y + dy))
    grid = defaultdict(list)
    for box in near + open_ground:
        l, r, b, t = box
        for i in range(int((l - 1) // 3), int((r + 1) // 3) + 1):
            for j in range(int((b - 1) // 3), int((t + 1) // 3) + 1):
                grid[i, j].append(box)
    for _ in range(3950):
        x, y = grow.uniform(-33, 43), grow.uniform(-52, 49)
        if abs(x) > 21 and abs(y) > 24 or sin(0.7 * x) + cos(1.06 * y) < -0.8:
            continue
        for i in range(4):
            u, v = x + grow.uniform(-0.53, 0.53), y + grow.uniform(-0.53, 0.53)
            w = grow.uniform(0.35, 0.84)
            r = w * 0.72 + 0.035
            if any(a - r < u < b + r and c - r < v < d + r for a, b, c, d in grid[u // 3, v // 3]):
                continue
            shape = (
                "Bramble"
                if i == 2 and grow.random() < 0.23
                else ("Flowers" if i == 3 and grow.random() < 0.19 else "Grass")
            )
            h = 0.52 if shape == "Bramble" else 0.34 if shape == "Flowers" else grow.uniform(0.16, 0.31)
            scene.add(
                "fern" if shape == "Bramble" else "grass",
                (u, v, h * 0.44),
                (w, 0.91 * w, h),
                mesh=shape,
                yaw=grow.randrange(360),
            )
    # Broad irregular islands of short growth. The lower mossy skirt intersects
    # the soil. No flat grass cards hover above the lane or player clearings.
    for _ in range(5400):
        x, y = grow.uniform(-72, 72), grow.uniform(-71, 71)
        width = grow.uniform(1.23, 3.17)
        if not clear(x, y, width * 0.68, width * 0.68) or sin(x * 0.49) + sin(y * 0.72) < -0.75:
            continue
        h = grow.uniform(0.19, 0.36)
        scene.add("grass", (x, y, h * 0.067), (width, width * 0.72, h), mesh="Heath", yaw=grow.randrange(360))
    # Ribbons along verges plus irregular stands. One instance represents a whole tuft.
    for i in range(5900):
        if i < 840:
            x, y = rng.uniform(-17, 69), rng.choice((-1, 1)) * rng.uniform(4, 6.4)
        elif i < 1650:
            x, y = rng.choice((-1, 1)) * rng.uniform(4, 6.4), rng.uniform(-68, 68)
        else:
            x, y = rng.uniform(-73, 73), rng.uniform(-72, 72)
        if not clear(x, y, 0.4, 0.4) or (
            i >= 1650 and sin(x * 0.38) + cos(y * 0.53) + sin((x - y) * 0.31) < -0.64
        ):
            continue
        shade = "grass" if sin(x * 0.46) > sin(0.33 * y) else "sedge"
        for j in range(rng.randint(2, 5)):
            u, v = x + rng.uniform(-0.61, 0.61), y + rng.uniform(-0.61, 0.61)
            w = rng.uniform(0.41, 0.97)
            if not clear(u, v, w * 0.73, w * 0.73):
                continue
            flower = j == 1 and rng.random() < 0.11
            h = rng.uniform(0.27, 0.54) if flower else rng.uniform(0.14, 0.37)
            scene.add(
                shade,
                (u, v, h * 0.44),
                (w, w * 0.78, h),
                mesh="Flowers" if flower else "Grass",
                yaw=rng.uniform(-180, 180),
            )

    # A low screen of thorn at each of the four processional roads.
    scene.group = "Thickets"
    for side in (-1, 1):
        for axis in (0, 1):
            for row in range(2):
                for i in range(-5, 6):
                    u, v = side * (72.9 + row * 1.3), i * 0.89
                    h = grow.uniform(1.95, 3.3)
                    ground = 4 if axis == 0 and side < 0 else 0
                    scene.add("fern", (v if axis else u, u if axis else v, ground + h * .42),
                              (2.2, 2.2, h), mesh="Bramble", yaw=grow.randrange(360))
