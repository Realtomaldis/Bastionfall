"""Compare the gameplay sole approximation with deformed FBX boots in Blender."""
import bpy
from pathlib import Path
from math import sin, cos, hypot
from mathutils import Vector, Quaternion

bind = {}
for role in ('Footman', 'Archer', 'Waxbound', 'Warden', 'Wisp'):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.scale_length = .01
    path = Path(__file__).resolve().parents[2]/'Art/Blackthorn'/f'BH_{role}V2.fbx'
    bpy.ops.import_scene.fbx(filepath=str(path))
    rig, = [a for a in bpy.context.scene.objects if a.type == 'ARMATURE']
    body, = [a for a in bpy.context.scene.objects if a.type == 'MESH']
    for joint in rig.data.bones:
        parent = joint.parent.name if joint.parent else None
        previous, matrix = bind.setdefault(joint.name, (parent, joint.matrix_local.copy()))
        assert previous == parent
        assert max(abs(v) for row in matrix-joint.matrix_local for v in row) < .001
    assert len(bind) == len(rig.data.bones) == 20
    boots = [v.index for v in body.data.vertices if v.co.z < 10]
    worst = 0
    for step in range(40):
        for suffix, sign in [('l', 1), ('r', -1)]:
            for name, angle in [('thigh', .5*sign*sin(step)), ('calf', .6+.5*sign*cos(step)),
                                ('foot', .35*sign*cos(step))]:
                joint = rig.pose.bones[name+'_'+suffix]
                axis = joint.bone.matrix_local.to_quaternion().inverted() @ Vector((0,1,0))
                joint.rotation_quaternion = Quaternion(axis, angle)
        rig.pose.bones['pelvis'].location.z = 60
        bpy.context.view_layer.update()
        levels = []
        for suffix in ('l', 'r'):
            foot = rig.pose.bones['foot_'+suffix]
            delta = foot.matrix @ foot.bone.matrix_local.inverted()
            centre = Vector((5, foot.bone.head_local.y, 0))
            levels.append((delta @ centre).z-hypot(15*delta[2][0],8.4*delta[2][1]))
        mesh = body.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
        actual = min(mesh.vertices[i].co.z for i in boots)
        worst = max(worst, abs(actual-min(levels)))
    print(role, 'worst sole estimate error in cm', worst)
    assert worst < 1
