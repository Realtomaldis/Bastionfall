"""blender -b --factory-startup -P Tools/Blackthorn/build_rig.py

Original centimetre-scale, weighted undergarments and leader equipment.
Model in game coordinates, reflect Y for Blender and reverse face winding.
"""
from pathlib import Path
from math import sin, cos, tau
import sys
import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from harness import Kit, harness, tint

DEST = HERE.parents[1] / 'Art/Blackthorn'
KIT = harness()
BONES = {
    'base': (None,(0,0,0)),
    'pelvis': ('base',(0,0,88)),
    'spine': ('pelvis',(0,0,104)),
    'chest': ('spine',(0,0,122)),
    'head': ('chest',(3,0,163)),
}
for side, s in [('l',-1),('r',1)]:
    BONES.update({
        'thigh_'+side: ('pelvis',(0,s*10,88)),
        'calf_'+side: ('thigh_'+side,(0,s*10,49)),
        'foot_'+side: ('calf_'+side,(0,s*10,10)),
        'upper_'+side: ('chest',(0,s*23,135)),
        'lower_'+side: ('upper_'+side,(0,s*23,105)),
        'hand_'+side: ('lower_'+side,(0,s*23,76)),
    })


def build(name, design=None, animate=None, module=None):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    ctx = bpy.context
    ctx.scene.unit_settings.system = 'METRIC'
    ctx.scene.unit_settings.scale_length = .01
    rig = bpy.data.objects.new('Armature',bpy.data.armatures.new('Hollow'))
    ctx.collection.objects.link(rig)
    ctx.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bones = rig.data.edit_bones
    for bone,(parent,(x,y,z)) in BONES.items():
        b = bones.new(bone)
        b.head, b.tail = (x,-y,z),(x,-y,z+5)
        if parent:
            b.parent = bones[parent]
    if module:
        module.orient(bones)
    bpy.ops.object.mode_set(mode='OBJECT')
    points, faces, colours, weights = [],[],[],[]

    def append(k, deform, transform=lambda p:p):
        first = len(points)
        for p,c in zip(k.points,k.colours):
            x,y,z = transform(p)
            points.append((x,-y,z))
            colours.append((*c[:3], c[3] if len(c)>3 else 1))
            weights.append(deform(z) if callable(deform) else {deform:1.})
        faces.extend((first+a,first+c,first+b) for a,b,c in k.faces)

    def part(key, center, size, bind, rotate=False):
        def place(p):
            x,y,z = (a*b for a,b in zip(p,size))
            return Vector(center)+Vector((z,y,-x) if rotate else (x,y,z))
        append(KIT['Kit'+key],bind,place)

    def weave(code, rings, bind, y=0, folds=.12):
        k = Kit()
        k.shell(code, [(z,a,b,x,y) for z,a,b,x in rings],16,folds)
        append(k,bind)

    def gradient(low,high,z0,z1):
        def sample(z):
            u = min(1,max(0,(z-z0)/(z1-z0)))
            return {low:1-u,high:u}
        return sample

    if design:
        design(append, weave, gradient)
    else:
        arms = name == 'BH_Arms'
        leader = name == 'BH_Leader'
        if not arms:
            def back(z):
                return gradient('pelvis','spine',90,106)(z) if z<106 else gradient('spine','chest',106,126)(z)
            weave('403336',[(78,13,18,0),(88,17,21,0),(96,16,19,0),(103,15,18,0),
                (110,16,19,0),(117,17,20,0),(128,18,23,0),(135,15,25,0),(142,11,15,0),
                (149,10,11,0),(158,9,10,1)],back)
            if leader:
                part('Cuirass',(0,0,116),(43,55,76),back)
                part('Crest',(3,0,166),(36,36,46),'head')
                weave('482920',[(96,21,27,0),(97,22,28,0),(104,22,28,0),(105,21,27,0)],'spine')
                weave('b58a49',[(98,2,5,22),(104,2,5,22)],'spine',folds=0)
                part('Shield',(5,-23,76),(46,46,11),'hand_l',True)
                part('Inlay',(0,23,123),(2,7,76),'hand_r')
                weave('492e22',[(63,2,2,0),(86,2,2,0)],'hand_r',23,0)
                weave('b58a49',[(83,2,13,0),(86,2,13,0)],'hand_r',23,0)
        for suffix,s in [('l',-1),('r',1)]:
            y = s*23
            hand, lower, upper = [n+'_'+suffix for n in ('hand','lower','upper')]
            def arm(z):
                if z<87:
                    return gradient(hand,lower,76,85)(z)
                return gradient(lower,upper,98,113)(z)
            weave('563b2c',[(73,4,4,0),(78,5,5,0),(83,5,5,0),(88,5.3,5.3,0),
                (97,6,6,0),(101,6.3,6.6,0),(104,6.6,6.6,0),(107,6.8,6.9,0),
                (110,7,7,0),(114,7,7,0),(124,8.6,8.3,0),(133,9,9,0),(140,6,7,0)],arm,y,.24)
            weave('352622',[(69,3,4,0),(71,5,6,0),(76,5.6,6,0),(81,5,5,0),(83,4,4,0)],hand,y)
            for j in range(4):
                z=70.8+j*2.72
                weave('684634',[(z,1.5,2,3),(z+.4,2.8,4,3.6),(z+2.2,2.8,4,3.6),
                                 (z+2.6,1.5,2,3)],hand,y,0)
            weave('53392c',[(74,2,2,2),(78,3,2.6,3),(81,2,1.6,1)],hand,y-s*4)
            if leader:
                part('Spaulder',(0,y,135),(26,26,25),upper)
                part('Vambrace',(0,y,91),(15,15,25),lower)
            if arms:
                continue
            thigh,calf,foot = [n+'_'+suffix for n in ('thigh','calf','foot')]
            def leg(z):
                if z<25:
                    return gradient(foot,calf,10,19)(z)
                return gradient(calf,thigh,42,56)(z)
            y=s*10
            weave('37313a',[(10,6,6,0),(17,6,6,0),(27,7,7,0),(40,7,7,0),
                (44,7,7,0),(47,8,8,0),(50,8,8,0),(53,8.5,8,0),(57,9,8,0),
                (69,10,9,0),(78,11,9,0),(89,10,9,0)],leg,y,.29)
            weave('533629',[(9,6,6,0),(17,7,7,0),(22,7,7,0),(32,8,8,-1),
                              (38,8,8,0),(40,9,9,0),(42,8,8,0)],calf,y)
            for z in (18,35):
                weave('342421',[(z,8.5,8.5,0),(z+3,8.5,8.5,0)],calf,y,0)
            weave('302320',[(1,14,7,6),(4,14,7.6,6),(8,13,7,6),(11,9,7,2),(16,7,6,0)],foot,y)
            weave('1f1920',[(0,13,7,6),(1,14,8,6),(3,14,8,6)],foot,y,0)
    if module:
        points, faces, colours, weights = module.select(points, faces, colours, weights)
    data = bpy.data.meshes.new(name)
    data.from_pydata(points,[],faces)
    data.update()
    obj = bpy.data.objects.new(name,data)
    ctx.collection.objects.link(obj)
    obj.parent=rig
    groups={n:obj.vertex_groups.new(name=n) for n in BONES}
    for i,weight in enumerate(weights):
        assert abs(sum(weight.values())-1)<1e-6
        for bone,w in weight.items():
            if w>0:
                groups[bone].add([i],w,'REPLACE')
    attr = data.color_attributes.new(name='Finish',type='BYTE_COLOR',domain='CORNER')
    uv = data.uv_layers.new()
    for i,loop in enumerate(data.loops):
        attr.data[i].color = colours[loop.vertex_index]
        uv.data[i].uv = [(0,0),(1,0),(0,1)][i%3]
    for p in data.polygons:
        p.use_smooth=True
    data.materials.append(bpy.data.materials.new('Harness'))
    obj.modifiers.new('Skin','ARMATURE').object=rig
    obj.select_set(True)
    if animate:
        animate(rig)
    dest = DEST/(name+'.fbx')
    assert bpy.ops.export_scene.fbx(filepath=str(dest),use_selection=True,add_leaf_bones=False,
        bake_anim=bool(animate),bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0.0,use_mesh_modifiers=False,axis_forward='-Y',axis_up='Z',
        colors_type='LINEAR',mesh_smooth_type='FACE',path_mode='STRIP') == {'FINISHED'}
    print(name,len(points),len(faces),len(BONES))
    # Reopen what will ship and exercise real skin deformation.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system='METRIC'
    bpy.context.scene.unit_settings.scale_length=.01
    bpy.context.scene.render.fps = 30
    bpy.ops.import_scene.fbx(filepath=str(dest),use_anim=bool(animate),colors_type="LINEAR")
    rig, = [o for o in bpy.context.scene.objects if o.type=='ARMATURE']
    obj, = [o for o in bpy.context.scene.objects if o.type=='MESH']
    assert set(BONES)==set(rig.pose.bones.keys())
    assert all(v.groups for v in obj.data.vertices)
    if module:
        module.check_bind(rig)
    if module and module.prop:
        module.verify(rig, obj)
        return
    if name == 'BH_PlayerV2Arms':
        used = {obj.vertex_groups[g.group].name for v in obj.data.vertices for g in v.groups if g.weight > 0}
        assert used == {part+'_'+side for part in ('upper','lower','hand') for side in 'lr'}, used
    else:
        assert sum(len(v.groups)>1 for v in obj.data.vertices)>60
    assert len(obj.data.color_attributes)>0
    assert abs((rig.data.bones['upper_r'].head_local-rig.data.bones['upper_l'].head_local).length-46)<.01
    if animate:
        # Blender reconnects collinear bones on FBX import, suppressing
        # the vertical and lateral pelvis channels present in the file.
        bpy.context.view_layer.objects.active = rig
        bpy.ops.object.mode_set(mode='EDIT')
        rig.data.edit_bones['pelvis'].use_connect = False
        bpy.ops.object.mode_set(mode='OBJECT')
        takes = {a.name.split('|')[-1]: a for a in bpy.data.actions}
        expected = set('Idle Walk Run Cut Reverse Guard Parry Counter Rebound ReboundBack Stagger'.split())
        if name in ('BH_Footman','BH_Archer'):
            expected.update(('Loose','Salute','Kneel'))
        else:
            expected.add('Fall')
            if name == 'BH_Wisp':
                expected.add('Loose')
        assert set(takes) == expected, takes.keys()
        poses = {}
        for key,action in takes.items():
            poses[key]=[]
            rig.animation_data.action = action
            start,end = map(round,action.frame_range)
            for frame in range(start,end+1):
                bpy.context.scene.frame_set(frame)
                poses[key].append([p.head.copy() for p in rig.pose.bones])
                feet = [rig.pose.bones['foot_'+side].head.z for side in 'lr']
                if key != 'Fall':
                    assert abs(min(feet)-10)<.1, (key,frame,feet)
                elif frame == end:
                    assert rig.pose.bones['head'].head.z < 45
                if frame == start:
                    first = [p.head.copy() for p in rig.pose.bones]
                if frame == end and key in ('Idle','Walk','Run','Kneel'):
                    assert max((p.head-q).length for p,q in zip(rig.pose.bones,first))<.01
            print(name,key,end-start,'intervals')

        for action in expected - {'Idle','Walk','Run','Fall','Kneel','Salute'}:
            rest=poses['Idle'][0]
            for frame in (0,-1):
                assert max((p-q).length for p,q in zip(poses[action][frame],rest)) < .02, (action,frame)
            rear=rig.pose.bones.find('foot_r')
            assert max((pose[rear]-rest[rear]).length for pose in poses[action]) < .01, action
        for first,second in [('Parry','Counter'),('Cut','Rebound'),('Reverse','ReboundBack')]:
            for frame in range(11):
                assert max((p-q).length for p,q in zip(poses[first][frame],poses[second][frame])) < .01, (first,frame)
        rig.animation_data_clear()
        for bone in rig.pose.bones:
            bone.matrix_basis.identity()
    pose=rig.pose.bones['lower_r']
    pose.rotation_mode='XYZ'
    pose.rotation_euler.x=1.1
    dg=bpy.context.evaluated_depsgraph_get()
    deformed=obj.evaluated_get(dg).data
    assert max((v.co-deformed.vertices[v.index].co).length for v in obj.data.vertices)>18


if __name__ == '__main__':
    for model in ('BH_Body','BH_Arms','BH_Leader'):
        build(model)
