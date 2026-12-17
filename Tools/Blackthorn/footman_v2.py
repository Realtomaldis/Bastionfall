"""Original modular Footman. blender -b --python-exit-code 1 -P Tools/Blackthorn/footman_v2.py"""
import sys
from pathlib import Path
from mathutils import Vector
import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
import friendly
from build_rig import BONES, build


def skeleton():
    BONES['neck'] = ('chest', (0, 0, 145))
    BONES['head'] = ('neck', (3, 0, 157))
    for side, sign in [('l', -1), ('r', 1)]:
        BONES['clavicle_'+side] = ('chest', (0, sign*6, 135))
        BONES['upper_'+side] = ('clavicle_'+side, (0, sign*23, 135))
        BONES['lower_'+side] = ('upper_'+side, (0, sign*53, 135))
        BONES['hand_'+side] = ('lower_'+side, (0, sign*76, 135))
    # Edit bones must be created parent first.
    for key in list(BONES):
        if key.startswith(('head', 'upper_', 'lower_', 'hand_')):
            BONES[key] = BONES.pop(key)


class Module:
    def __init__(self, prop=None, arms=False):
        self.arms = arms
        self.prop = prop

    def orient(self, bones):
        for bone in bones:
            name = bone.name
            if name.startswith('foot'):
                bone.tail = bone.head + Vector((17, 0, -5))
            elif name.startswith('hand'):
                bone.tail = bone.head + Vector((0, 13 if name.endswith('l') else -13, 0))
            elif name == 'head':
                bone.tail = bone.head + Vector((0, 0, 24))
            elif name != 'base':
                child = {'pelvis':'spine', 'chest':'neck'}.get(name)
                bone.tail = (bones[child] if child else bone.children[0]).head
            bone.align_roll(Vector((1, 0, 0)) if not name.startswith('foot') else Vector((0, 0, 1)))

    def select(self, points, faces, colours, weights):
        remap, verts, finish, skin = {}, [], [], []
        for i, (x, y, z) in enumerate(points):
            w = weights[i]
            prop = next((p for p in ('sword', 'shield', 'bow') if p in w), None)
            if self.arms and not any(n.startswith(('upper_', 'lower_', 'hand_')) for n in w):
                continue
            if prop != self.prop:
                continue
            sign = 1 if y > 0 else -1
            if prop:
                sign = 1 if prop in ("shield", "bow") else -1
                # Blade and shield top along thumb (+X), shield face dorsal (+Z).
                # Keep the mesh winding under the change of basis.
                x, y, z = z-76, -(y-sign*23)+sign*82, 135+x
                if prop == 'bow':
                    # Recurve towards the elbow, with tips along thumb axis.
                    y, z = 82+(z-135), 135-(y-82)
                w = {'hand_l' if prop in ('shield', 'bow') else 'hand_r': 1}
            elif any(n.startswith(('upper_', 'lower_', 'hand_')) for n in w):
                y, z = sign*(23+135-z), 135+sign*(y-sign*23)
                if len(w)>1 and any(n.startswith('hand_') for n in w):
                    side = 'l' if sign>0 else 'r'
                    t = max(0, min(1, (abs(y)-72)/8))
                    w = {'lower_'+side:1-t, 'hand_'+side:t}
            remap[i] = len(verts)
            verts.append((x,y,z))
            finish.append(colours[i])
            skin.append(w)
        tris = [tuple(remap[j] for j in f) for f in faces if all(j in remap for j in f)]
        return verts, tris, finish, skin

    reference = {}

    def check_bind(self, rig):
        for b in rig.data.bones:
            parent, (x,y,z) = BONES[b.name]
            assert (b.parent.name if b.parent else None) == parent
            assert (b.head_local-Vector((x,-y,z))).length < .01
            ref = self.reference.setdefault(b.name, b.matrix_local.copy())
            assert max(abs(v) for row in (ref-b.matrix_local) for v in row) < .001

    def verify(self, rig, obj):
        hand = 'hand_l' if self.prop in ('shield', 'bow') else 'hand_r'
        assert all(len(v.groups)==1 and obj.vertex_groups[v.groups[0].group].name==hand
                   for v in obj.data.vertices)
        joint = rig.pose.bones[hand]
        joint.rotation_mode = 'XYZ'
        joint.rotation_euler.z = 1.25
        mesh = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
        delta = joint.matrix @ joint.bone.matrix_local.inverted()
        assert max((delta@v.co-mesh.vertices[v.index].co).length for v in obj.data.vertices)<.01


if __name__ == '__main__':
    from functools import partial
    friendly.archer = "--archer" in sys.argv
    skeleton()
    if '--player' in sys.argv:
        build('BH_PlayerV2Arms', partial(friendly.tailor, modular=True), module=Module(arms=True))
        sys.exit(0)
    name = 'BH_ArcherV2' if friendly.archer else 'BH_FootmanV2'
    for prop in ((None, 'bow') if friendly.archer else (None, 'sword', 'shield')):
        build(name+(prop or '').title(), partial(friendly.tailor, modular=True),
              module=Module(prop))
