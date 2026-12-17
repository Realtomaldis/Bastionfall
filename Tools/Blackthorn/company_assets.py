"""Persistence checks for the character FBX importer, independent of editor state."""

RAIDERS = ("Waxbound", "Wisp", "Warden")
ROLES = ("Footman", "Archer", *RAIDERS)
COMMON = frozenset("idle walk run cut reverse guard parry counter rebound reboundback stagger".split())


def required_takes(role):
    if role in RAIDERS:
        return COMMON | {"fall"} | ({"loose"} if role == "Wisp" else set())
    return COMMON | {"loose", "salute", "kneel"}


def persist(content, asset, save):
    package = asset.get_path_name().split(".", 1)[0]
    if not package.startswith("/Game/"):
        raise RuntimeError(f"Unexpected company package {package}")
    save(asset)
    file = content / (package[len("/Game/"):] + ".uasset")
    if not file.is_file() or not file.stat().st_size:
        raise RuntimeError(f"BHCompany missing or empty package after save: {file}")


def save_takes(content, role, takes, save):
    # Unreal can still resolve an unsaved animation in the importing process.
    # Explicitly persist every secondary FBX output before building references.
    found = set()
    for take in takes:
        key = take.get_name().rsplit("_", 1)[-1].lower()
        if key == "run" and role in RAIDERS:
            # Account for stride amplitude and component scale. The Warden
            # marches at wave speed, with the faster sample reserved for a rush.
            speed, scale, amplitude = {
                "Waxbound": (232, 1., .94), "Wisp": (205, .91, 1.06), "Warden": (280, 1.32, .78)
            }[role]
            take.set_editor_property("rate_scale", speed * 16 / (scale * amplitude * 155 * 30))
        elif key == "run":
            # The 16-frame sprint travels 155 cm per cycle at the authored rate.
            take.set_editor_property("rate_scale", 430 * 16 / (155 * 30))
        persist(content, take, save)
        found.add(key)
    missing = required_takes(role) - found
    if missing:
        raise RuntimeError(f"BHCompany {role} missing takes: {sorted(missing)}")
