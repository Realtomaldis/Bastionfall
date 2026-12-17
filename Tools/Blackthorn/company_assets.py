"""Persistence checks for the friendly FBX importer, independent of editor state."""

REQUIRED = frozenset("idle walk run cut reverse guard parry counter loose salute kneel".split())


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
        if key == "run":
            # The 16-frame sprint travels 155 cm per cycle at the authored rate.
            take.set_editor_property("rate_scale", 430 * 16 / (155 * 30))
        persist(content, take, save)
        found.add(key)
    if REQUIRED - found:
        raise RuntimeError(f"BHCompany {role} missing takes: {sorted(REQUIRED - found)}")
