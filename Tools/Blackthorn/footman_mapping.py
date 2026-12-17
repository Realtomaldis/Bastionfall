"""Mixamo import paths and matching chains for the 17-bone Footman."""
import re


def sword_clip(path):
    # Import-Mixamo.py preserves the original label on the directory.
    return bool(re.search(r'/Clip\d+_sword_+and_+shield(?:_|/)', path, re.I))


def chains(source):
    pairs = [('Spine', 'Spine', 'Spine2', 'spine', 'chest'),
             ('Head', 'Head', 'Head', 'head', 'head')]
    for side, suffix in [('Left', '_l'), ('Right', '_r')]:
        for label, a, b, c, d in (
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


def unit(v):
    length = sum(x*x for x in v)**0.5
    if length < 1e-6:
        raise ValueError('Degenerate reference pose direction')
    return tuple(x/length for x in v)


def rotation_between(start, end):
    """Shortest quaternion between joint directions, in xyzw order."""
    x, y, z = unit(start)
    a, b, c = unit(end)
    return unit((y*c-z*b, z*a-x*c, x*b-y*a, 1+x*a+y*b+z*c))


def rotate(q, v):
    x, y, z, w = q
    a, b, c = v
    i, j, k = 2*(y*c-z*b), 2*(z*a-x*c), 2*(x*b-y*a)
    return a+w*i+y*k-z*j, b+w*j+z*i-x*k, c+w*k+x*j-y*i


def local_offset(frame, start, end):
    x, y, z, w = frame
    inverse = (-x, -y, -z, w)
    return rotation_between(rotate(inverse, start), rotate(inverse, end))


def grip_axis(index_minus_pinky, forearm):
    """Thumb side of the fist, perpendicular to the forearm."""
    axis = unit(forearm)
    along = sum(a*b for a, b in zip(index_minus_pinky, axis))
    return unit(tuple(a-along*b for a, b in zip(index_minus_pinky, axis)))


def compose(a, b):
    x, y, z, w = a
    i, j, k, r = b
    return unit((w*i+x*r+y*k-z*j, w*j+y*r+z*i-x*k,
                 w*k+z*r+x*j-y*i, w*r-x*i-y*j-z*k))


def transfer_axis(vector, source_right, target_right):
    """Account for FBX yaw differences without reversing left and right."""
    a, b, _ = unit((*source_right[:2], 0))
    c, d, _ = unit((*target_right[:2], 0))
    cos, sin = a*c+b*d, a*d-b*c
    x, y, z = vector
    return x*cos-y*sin, x*sin+y*cos, z
