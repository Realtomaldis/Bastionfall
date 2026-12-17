"""Blender smoke test for component-space transfer against the shipped FBX."""
import bpy
from mathutils import Quaternion, Vector
from pathlib import Path
from math import sin, pi

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.scale_length = .01
bpy.ops.import_scene.fbx(filepath=str(Path(__file__).resolve().parents[2]/'Art/Blackthorn/BH_FootmanV2.fbx'))
rig, = [obj for obj in bpy.context.scene.objects if obj.type == 'ARMATURE']
bones = rig.data.bones
worst = 0
for frame in range(60):
    yaw = Quaternion((0, 0, 1), pi/2)
    for suffix, sign in (('_l', 1), ('_r', -1)):
        for chain in [('clavicle','upper','lower','hand'), ('thigh','calf','foot')]:
            parent = Quaternion((0, 0, 1), sin(frame*.1))
            for index, (a, b) in enumerate(zip(chain,chain[1:])):
                bone = bones[a+suffix]
                bind = bone.matrix_local.to_quaternion()
                link = (bones[b+suffix].head_local-bone.head_local).normalized()
                # Synthetic source with different rest roll, yaw and elbow bend.
                source = Quaternion((1, 0, 0), sign*1.3)
                move = Quaternion((1, 0, 0), sin(frame*.2+index)*sign*1.4)
                posed = move @ source
                wanted = yaw @ move @ yaw.inverted() @ link
                goal = yaw @ posed @ source.inverted() @ yaw.inverted() @ bind
                axis = bind.inverted() @ link
                goal = (goal @ axis).rotation_difference(wanted) @ goal
                local = parent.inverted() @ goal
                parent = parent @ local
                worst = max(worst, (parent @ axis - wanted).length)
assert worst < .0001, worst
print('600 synthetic limb checks. Maximum unit vector error', worst)
