"""Outdoor civilian grid. Keep the combat lanes and their clearance unchanged."""

from math import ceil, floor
from patrol import half_bounds
from entrances import DOORS, inward


def civil_cells(scene):
    cells = {(i, j): 0.0 for i in range(-60, 78) for j in range(-74, 42)}
    for part in scene.parts:
        if part.leaf or part.group == "Scale Guide" or part.surface in ("grass", "rush", "fern", "sedge"):
            continue
        x, y, z = part.centre
        a, b, h = half_bounds(part)
        if z - h > 2.04 or z + h <= 0:
            continue
        pad = 0.6 if z + h > 0.21 else 0
        for i in range(max(-60, ceil(2 * (x - a - pad))), min(77, floor(2 * (x + a + pad))) + 1):
            for j in range(max(-74, ceil(2 * (y - b - pad))), min(41, floor(2 * (y + b + pad))) + 1):
                if pad:
                    cells.pop((i, j), None)
                elif (i, j) in cells:
                    cells[i, j] = max(cells[i, j], z + h)
    # The last few metres are traversed in the doorway frame.
    for _, x, y, yaw in DOORS.values():
        u, v, _ = inward(yaw)
        for i, j in list(cells):
            depth = (i / 2 - x) * u + (j / 2 - y) * v
            across = (i / 2 - x) * v - (j / 2 - y) * u
            if -0.8 < depth < 3 and abs(across) < 1.4:
                del cells[i, j]
    reached = set()
    queue = [(28, 0)]
    while queue:
        p = i, j = queue.pop()
        if p in cells and p not in reached:
            reached.add(p)
            queue.extend(((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)))
    return [(i / 2, j / 2, cells[i, j]) for i, j in sorted(reached)]
