"""Run inside the Unreal editor using Prepare-Animation.ps1 -Retarget."""
import os
from pathlib import Path
import re
import sys
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(root / 'Tools/Blackthorn'))
from footman_mapping import export_clip, local_offset, resolve, sword_clip

assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
local = '/Game/MixamoLocal'
folder = os.environ.get('BH_FOOTMAN_LEVEL', 'BlackthornHollow_Duels')
target_folder = f'/Game/{folder}/Company/Footman'


def single_mesh(path):
    found = [a for a in map(ue.load_asset, assets.list_assets(path)) if isinstance(a, ue.SkeletalMesh)]
    if len(found) != 1:
        raise RuntimeError(f'Expected one skeletal mesh under {path}. Found {len(found)}')
    return found[0]


def save(obj):
    if not obj or not assets.save_loaded_asset(obj, only_if_is_dirty=False):
        raise RuntimeError(f'Could not save {obj}')


def make_rig(mesh, label, source):
    skeleton = mesh.get_editor_property('skeleton')
    names = None
    for obj in (skeleton, mesh):
        if hasattr(obj, 'get_reference_pose'):
            pose = obj.get_reference_pose()
            if hasattr(pose, 'get_bone_names'):
                names = pose.get_bone_names()
                break
    if names is None:
        modifier = ue.SkeletonModifier()
        modifier.set_skeletal_mesh(mesh)
        names = modifier.get_all_bone_names()
    pelvis, mapping = resolve(names, source)
    rig = tools.create_asset('IK_'+label, dest, ue.IKRigDefinition, ue.IKRigDefinitionFactory())
    controller = ue.IKRigController.get_controller(rig)
    controller.set_skeletal_mesh(mesh)
    controller.set_retarget_root(pelvis)
    for name, start, end in mapping:
        added = controller.add_retarget_chain(name, start, end, '')
        if str(added).lower() != name.lower():
            raise RuntimeError(f'{label} could not create {name} from {start} to {end}')
    save(rig)
    return rig


batches = {}
for path in assets.list_assets(local):
    match = re.match(r'/Game/MixamoLocal/Batch(\d+)/', path)
    if match and sword_clip(path):
        batches.setdefault(int(match[1]), []).append(path)
if not batches:
    raise RuntimeError('No Sword and Shield clips found in MixamoLocal/Batch folders')
batch = int(os.environ.get('BH_MIXAMO_BATCH') or max(batches))
source_mesh = single_mesh(f'{local}/Batch{batch}/Character')
target_mesh = single_mesh(target_folder)
clips = [a for a in map(ue.load_asset, sorted(batches[batch])) if isinstance(a, ue.AnimSequence)]
if not clips or any(a.get_editor_property('skeleton') != source_mesh.get_editor_property('skeleton') for a in clips):
    raise RuntimeError('Expected Sword and Shield sequences on the selected X Bot skeleton')
ue.log(f'Footman input Batch{batch} with {len(clips)} Sword and Shield clips for {target_folder}')
ue.log(f'Footman API {ue.IKRetargetBatchOperation.duplicate_and_retarget.__doc__}')
run = 1
while assets.does_directory_exist(f'{local}/Footman{run}') or (root/f'Content/MixamoLocal/Footman{run}').exists():
    run += 1
dest = f'{local}/Footman{run}'
src = make_rig(source_mesh, 'XBot', True)
dst = make_rig(target_mesh, 'Footman', False)
rt = tools.create_asset('RTG_XBot_Footman', dest, ue.IKRetargeter, ue.IKRetargetFactory())
control = ue.IKRetargeterController.get_controller(rt)
side = ue.RetargetSourceOrTarget
control.set_ik_rig(side.SOURCE, src)
control.set_ik_rig(side.TARGET, dst)
if hasattr(control, 'add_default_ops') and getattr(control, 'get_num_ops', lambda: 0)() == 0:
    control.add_default_ops()
if hasattr(control, 'auto_map_chains'):
    control.auto_map_chains(ue.AutoMapChainType.EXACT, True)
save(rt)
# The Footman has vertical bind axes even on horizontal/descending links.
# Derive directions from joint positions instead of bone axes or finger tips.
modifier = ue.SkeletonModifier()
modifier.set_skeletal_mesh(target_mesh)


def joint(name):
    return modifier.get_bone_transform(name, True)


def direction(parent, child):
    v = joint(child).translation - joint(parent).translation
    return v.x, v.y, v.z


def offset(name, start, end):
    q = joint(name).rotation
    values = local_offset((q.x, q.y, q.z, q.w), start, end)
    control.set_rotation_offset_for_retarget_pose_bone(name, ue.Quat(*values), side.TARGET)
    ue.log(f'Footman pose {name} {values}')


for suffix, opposite in (('_l', '_r'), ('_r', '_l')):
    upper = 'upper' + suffix
    down = direction(upper, 'lower' + suffix)
    outward = direction('upper' + opposite, upper)
    offset(upper, down, outward)
    # The sword and shield are built upright into the hand meshes.
    # Cancel the shoulder lift at the grip in the calibration pose.
    offset('hand' + suffix, outward, down)
save(rt)

# Stage uniquely named copies so Unreal's beside-source batch export cannot
# alter the original import or collide with duplicate Mixamo take names.
for index, clip in enumerate(clips, 1):
    title = clip.get_path_name().split('/')[-2]
    label = re.sub(r'^Clip\d+_sword_and_shield_?', '', title, flags=re.I)
    copy = tools.duplicate_asset(f'Src_{index:03}_{label}', dest+'/Clips', clip)
    save(copy)
    result = export_clip(ue.IKRetargetBatchOperation, assets.find_asset_data(copy.get_path_name()),
                         source_mesh, target_mesh, rt, dest)
    sequences = [item.get_asset() for item in result if isinstance(item.get_asset(), ue.AnimSequence)]
    if len(sequences) != 1 or sequences[0].get_editor_property('skeleton') != target_mesh.get_editor_property('skeleton'):
        raise RuntimeError(f'Footman export failed for {title}')
    save(sequences[0])
ue.log(f'Footman retarget complete. {len(clips)} sequences from Batch{batch} in {dest}/Clips')
