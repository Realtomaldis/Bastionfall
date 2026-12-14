"""Batch by render state. Keep hinges, collision and the switchable scale guide separate."""

from entrances import PORTALS


def detail_range(part):
    """Metres. Zero preserves the silhouette at all command zooms."""
    if part.solid or part.leaf or part.group in {"Scale Guide", "Clearings", "Roads", "Threshold"}:
        return 0
    if part.surface in {"fire", "amber", "glass", "flame", "ember", "flag", "banner", "awning"}:
        return 0
    if part.surface in {"rush", "fern", "foam"}:
        return 48
    if part.group in {"Setts", "Cart tracks", "Doorsteps", "Road shoulders", "Verge stones"}:
        return 86
    if part.group == "Ground" and part.surface == "shale":
        return 96
    if max(part.size) < 0.48:
        return 44
    # Foliage detail drops away while full crowns and trunks remain visible.
    if part.group in {"Forest", "North Verge", "Distant ridge"} and max(part.size) < 2.8:
        return 84
    if part.surface in {"straw", "wheat", "oat"}:
        return 86
    if max(part.size) < 1.12:
        return 86
    return 0


def batch_key(part):
    if part.leaf:
        owner = part.group
        assert owner in PORTALS and not part.solid
    elif part.group == "Scale Guide":
        owner = part.group
    else:
        owner = "Landscape" if part.group in {"Forest", "Distant ridge", "North Verge"} else "Village"
    return owner, part.mesh, part.surface, part.solid, detail_range(part), part.leaf


# Material motion is opt-in. A flag and an apple can use the same red dye
# without the fruit being pushed around by the wind.
MOVEMENT = {
    "pine": "Crown",
    "fir": "Crown",
    "rush": "Grass",
    "fern": "Grass",
    "standard": "Standard",
    "flag": "Cloth",
    "awning": "Cloth",
    "foam": "Current",
    "river": "Water",
    "deep": "Water",
    "fire": "Lamp",
    "flame": "Flame",
    "votive": "Votive",
    "ember": "Flame",
    "glass": "Window",
    "amber": "Window",
}


def control(surface):
    motion = MOVEMENT.get(surface)
    if motion in {"Crown", "Grass", "Cloth", "Standard"}:
        return "Wind"
    if motion in {"Water", "Current"}:
        return "Water"
    if motion:
        return "Glow"
    return "None"
