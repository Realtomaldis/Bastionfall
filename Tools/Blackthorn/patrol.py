"""Bake clear footpaths from the finished scene, including non-colliding scenery.
Positions are metres. VillagePaths uses the same 50 cm spacing in the game.
"""

from math import ceil, cos, floor, radians, sin

# Indexed by HollowPose::Cloth in VillagePose.h.
LIVERY = (
    "iron",
    "steel",
    "boot",
    "leather",
    "canvas",
    "brass",
    "crimson",
    "forest_cloth",
    "shadow",
    "skin",
    "umber",
    "ridge",
    "wheat",
)

# Keep the centre of the steps clear. There are spares if a player stands on a pad.
MUSTER = [
    (-4, -23.5),
    (-4, -20.5),
    (-3.5, -25),
    (-3.5, -19),
    (-2.5, -23.5),
    (-2.5, -20.5),
    (-2, -25),
    (-2, -19),
]

POSTS = {
    "Board": (-3.5, -24.5),
    "Yard": (-1.5, -18),
    "Chapel": (1.5, -34),
    "Well": (4.5, -11),
    "Gate": (9.5, 0),
    "Colours": (10, -2.5),
    "Bakery": (14, 2.5),
    "Cottage": (19, -3),
    "North": (30, 1.5),
    "Bridge": (1.5, 27),
    "FarBank": (-1.5, 36),
    "Forge": (-15, 8.5),
    "South": (-15, -1.5),
    "Lantern": (-1, 10.5),
    "Crossing": (10, 8.5),
    "WestYard": (-1, -37),
    "Orchard": (-1, -28),
    "Corner": (12, -10),
    "WestWall": (-9.5, -9.5),
    "EastWall": (-9, 10),
    "SouthWall": (-12, 4),
    "Riverbank": (2, 19),
    "Green": (21, 2),
    "Carters": (24, -2),
}

# Join the four streets around (not through) the keep, plus the barracks
# forecourt, chapel, smithy, market and the main bridge.
STREETS = (
    (-2.5, 2.5, -38, -9),
    (-4.5, 0, -26, -18.5),
    (-4.5, -2, -36, -33),
    (-11.5, 11.5, -12, -9),
    (-12.5, -9, -11, 11),
    (9.5, 12, -11, 10.5),
    (-11.5, 10, 9, 11.5),
    (8.5, 34, -3, 3),
    (-17, -10, -2.5, 2.5),
    (-17, -14, 0, 10),
    (-2.5, 2.5, 10, 38),
)

# Only the water crossing has a raised walkable deck. Grass, mud and paving
# are shallow enough to walk over. Leave room for a 2 m figure with a swinging gait.
CLEARANCE = 0.96
STEP = 0.5


def walk_cells(scene):
    cells = {
        (i * STEP, j * STEP): 0.0
        for x0, x1, y0, y1 in STREETS
        for i in range(round(x0 / STEP), round(x1 / STEP) + 1)
        for j in range(round(y0 / STEP), round(y1 / STEP) + 1)
    }
    for part in scene.parts:
        x, y, z = part.centre
        dx, dy, dz = half_bounds(part)
        if z + dz < 0 or z - dz > 2.16:
            continue
        ground = z + dz <= 0.115
        pad = 0 if ground else CLEARANCE
        if x + dx + pad < -17 or x - dx - pad > 34 or y + dy + pad < -38 or y - dy - pad > 38:
            continue
        for i in range(ceil((x - dx - pad) / STEP), floor((x + dx + pad) / STEP) + 1):
            for j in range(ceil((y - dy - pad) / STEP), floor((y + dy + pad) / STEP) + 1):
                key = (i * STEP, j * STEP)
                if key in cells:
                    if ground:
                        cells[key] = max(cells[key], z + dz)
                    else:
                        del cells[key]

    # Keep only the component reachable from the barracks. Movement between
    # diagonals in the game also requires both intermediate cells to be open.
    reached = set()
    queue = [MUSTER[0]]
    while queue:
        key = queue.pop()
        if key in cells and key not in reached:
            reached.add(key)
            x, y = key
            queue.extend(((x + STEP, y), (x - STEP, y), (x, y + STEP), (x, y - STEP)))
    missing = (set(MUSTER) | set(POSTS.values())) - reached
    if missing:
        raise ValueError(f"Unreachable troop stops or spawn pads: {sorted(missing)}")
    return [(x, y, cells[x, y]) for x, y in sorted(reached)]


def half_bounds(part):
    """Conservative world bounds of a rotated local box, in Unreal's axis convention."""
    roll, pitch, yaw = map(radians, part.rotation)
    cr, cp, cy = cos(roll), cos(pitch), cos(yaw)
    sr, sp, sy = sin(roll), sin(pitch), sin(yaw)
    axes = (
        (cp * cy, cp * sy, sp),
        (sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp),
        (-cr * sp * cy - sr * sy, -cr * sp * sy + sr * cy, cr * cp),
    )
    return tuple(sum(abs(axis[i]) * side / 2 for axis, side in zip(axes, part.size)) for i in range(3))
