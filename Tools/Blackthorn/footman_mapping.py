"""Mixamo import paths and matching chains for the 20-bone Footman."""
import re


def sword_clip(path):
    # Import-Mixamo.py preserves the original label on the directory.
    return bool(re.search(r'/Clip\d+_sword_+and_+shield(?:_|/)', path, re.I))


def chains(source):
    pairs = [('Spine', 'Spine', 'Spine2', 'spine', 'chest'),
             ('Head', 'Neck', 'Head', 'neck', 'head')]
    for side, suffix in [('Left', '_l'), ('Right', '_r')]:
        for label, a, b, c, d in (
            ('Shoulder', 'Shoulder', 'Shoulder', 'clavicle', 'clavicle'),
            ('Arm', 'Arm', 'Hand', 'upper', 'hand'),
            ('Leg', 'UpLeg', 'Foot', 'thigh', 'foot')):
            pairs.append((side+label, side+a, side+b, c+suffix, d+suffix))
    return [(name, a, b) if source else (name, c, d) for name,a,b,c,d in pairs]


def resolve(names, source):
    lookup = {str(n).lower():str(n) for n in names}
    def match(key):
        for prefix in (['mixamorig:', 'mixamorig_', 'mixamorig', ''] if source else ['']):
            if (prefix+key).lower() in lookup:
                return lookup[(prefix+key).lower()]
        raise ValueError(f"Missing bone {key} in {list(lookup)}")
    return match('Hips' if source else 'pelvis'), [(label,match(a),match(b)) for label,a,b in chains(source)]


def export_clip(operation, asset, source, target, rig, destination):
    # UE 5.9 inserts target_path after suffix. Keep it explicit.
    return operation.duplicate_and_retarget(
        [asset], source, target, rig, 'Src_', 'FM_', '', '',
        target_path=destination + '/Clips')
