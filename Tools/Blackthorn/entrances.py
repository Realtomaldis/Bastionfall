"""Walk-in counters. Dimensions are metres. Local +Y points into the hall."""

from dataclasses import replace
from math import cos, radians, sin

# Site, world threshold, local rotation. Keep the existing open castle gate and ledger.
PORTALS = {
    "Barracks": ("Barracks", -6.3, -22.2, 90),
    "Food shop": ("Food shop", 14.85, 6.685, 0),
    "Blacksmith": ("Blacksmith", -17, 11.875, 0),
    "West Chapel": ("Chapel", 4.5, -34, -90),
}
HOMES = {
    "Cooper": (25, 8.65, 0, 5.8, 4.5, False, True, 1.9),
    "Scribe": (9, -23, 0, 5.25, 4.5, True, False, 1.9),
    "Potter": (-8, 17, 90, 5.3, 4.5, False, False, 1.9),
    "Spinner": (-14.8, -10, 180, 5.2, 4.4, False, True, 1.9),
    "Weavers": (36.8, -10, 180, 7.8, 5.82, True, False, 2.7),
    "Croft": (36.5, 10.5, 0, 6.8, 5.6, False, True, 3.2),
    "Chandler": (-10, -50.4, 90, 6.4, 5.7, False, False, 2.8),
    "Fishers": (-10, 42, 90, 7.3, 5.82, True, True, 2.8),
    "Orchard house": (20, -23, -90, 6.78, 5.56, False, True, 2.6),
    "Woodcutters": (-28, 16.3, 0, 7.32, 5.3, False, False, 2.29),
}
SHELTERS = {
    name: (name, x - inward_x * width / 2, y - inward_y * width / 2, yaw)
    for name, (x, y, yaw, _, width, *_) in HOMES.items()
    if name not in ("Chandler", "Fishers")
    for inward_x, inward_y in [(-round(sin(radians(yaw))), round(cos(radians(yaw))))]
}
SHELTERS["Bakehouse"] = ("Bakehouse", 22.15, 15.66, 0)
DOORS = {**PORTALS, **SHELTERS}
HINGE = 1.02
DEPTH = 3.04


def entrances():
    return {site: (x, y, 1.32) for site, x, y, _ in PORTALS.values()}


def inward(yaw):
    return (round(-sin(radians(yaw))), round(cos(radians(yaw))), 0)


def hinge_position(group, side):
    _, x, y, yaw = DOORS[group]
    u, v, _ = inward(yaw)
    return (x + side * HINGE * v, y - side * HINGE * u, 0)


def hall(scene, length, width, height, wall):
    """Replace the monolithic building collider with two returns, a back and a lintel."""
    room = 2.56
    for side in (-1, 1):
        scene.add(
            wall,
            (side * (length + room) / 4, width / 2, height / 2),
            ((length - room) / 2, width, height),
            solid=True,
        )
        scene.add(
            "mortar",
            (side * (length + room + 0.092) / 4, width / 2, 0.29),
            ((length - room + 0.228) / 2, width + 0.19, 0.58),
        )
        scene.add("timber", (side * 1.19, -0.042, 1.4), (0.22, 0.29, 2.8), solid=True)
    scene.add(wall, (0, (width + DEPTH) / 2, height / 2), (room, width - DEPTH, height), solid=True)
    scene.add(wall, (0, DEPTH / 2, (height + 2.67) / 2), (room, DEPTH, height - 2.67), solid=True)
    scene.add("oak", (0, -0.032, 2.595), (2.66, 0.35, 0.15))
    scene.add("stone", (0, -0.55, 0.048), (2.13, 1.09, 0.096), solid=True)
    for i in range(9):
        scene.add("oak", ((i - 4) * 0.28, DEPTH / 2, 0.045), (0.273, DEPTH, 0.09))
    scene.add("timber", (0, DEPTH / 2, 0.035), (room, DEPTH - 0.028, 0.07), solid=True)
    scene.add("banner", (0, 1.12, 0.102), (1.31, 1.91, 0.018))
    for side in (-1, 1):
        scene.add("wheat", (side * 0.59, 1.12, 0.116), (0.042, 1.84, 0.01))
        scene.add("oak", (side * 1.16, 2.93, 1.32), (0.19, 0.19, 2.62))
        scene.add("timber", (side * 0.69, 1.5, 2.55), (0.14, 2.96, 0.16))
    if scene.group in SHELTERS:
        scene.lantern(0.87, 2.69, 2.04, 3.2)
        scene.add("oak", (0, 2.89, 0.45), (2.1, 0.28, 0.12))
        for end in (-1, 1):
            scene.add("timber", (end * 0.89, 2.89, 0.23), (0.13, 0.24, 0.44))
    else:
        # A chest-high counter and a lit display behind it, visible from the street.
        scene.add("timber", (0, 2.52, 0.585), (2.5, 0.58, 1.05), solid=True)
        scene.add("oak", (0, 2.52, 1.14), (2.54, 0.73, 0.105))
        scene.add("oak", (0, 2.8, 1.56), (2.23, 0.42, 0.066))
        scene.add("brass", (0, 2.212, 0.73), (0.29, 0.045, 0.29), pitch=45)
        scene.lantern(0.78, 1.93, 2.05, 4.15)
        for i in range(-2, 3):
            x = i * 0.38
            if scene.group == "West Chapel":
                scene.add("brass", (x, 2.984, 2.113), (0.2, 0.08, 0.2), pitch=45)
                scene.add("canvas", (x, 2.72, 1.697), (0.065, 0.064, 0.205))
                scene.add("votive", (x, 2.72, 1.845), (0.051, 0.051, 0.104), mesh="FlameTip")
            elif scene.group == "Barracks":
                scene.add("crimson", (x, 2.74, 1.71), (0.32, 0.31, 0.22), mesh="Cylinder")
                scene.add("steel", (x, 2.74, 1.83), (0.32, 0.31, 0.31), mesh="Sphere")
                scene.add("iron", (x, 2.74, 1.78), (0.36, 0.36, 0.054), mesh="Cylinder")
            elif scene.group == "Food shop":
                scene.add("wheat", (x, 2.74, 1.71), (0.365, 0.29, 0.238), mesh="Sphere")
                scene.add("oat", (x, 2.74, 1.811), (0.13, 0.04, 0.052), yaw=20)
            else:
                for j in range(1 + abs(i) % 3):
                    scene.add(
                        "steel" if j % 2 else "iron",
                        (x, 2.74, 1.65 + 0.112 * j),
                        (0.33, 0.26, 0.101),
                        yaw=i * 5,
                    )
    for side in (-1, 1):
        # Each leaf is one pivoting assembly. Hinges stay at the jamb even on rotated buildings.
        start = len(scene.parts)
        mid = side * 0.51
        scene.add("timber", (mid, 0, 1.31), (0.998, 0.092, 2.38))
        for i in range(-2, 3):
            scene.add("oak", (mid + i * 0.197, -0.061, 1.31), (0.183, 0.045, 2.34))
        for z in (0.54, 2.04):
            scene.add("iron", (mid, -0.102, z), (0.984, 0.046, 0.113))
            for k in (-1, 1):
                scene.add("brass", (mid + k * 0.391, -0.135, z), (0.046, 0.03, 0.046))
        scene.add("iron", (side * 0.18, -0.096, 1.18), (0.18, 0.074, 0.18), pitch=45)
        scene.add("brass", (side * 0.18, -0.16, 1.18), (0.112, 0.098, 0.112), mesh="Sphere")
        for index in range(start, len(scene.parts)):
            scene.parts[index] = replace(scene.parts[index], leaf=side)
