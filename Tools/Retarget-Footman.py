"""Run inside the Unreal editor using Prepare-Animation.ps1 -Retarget."""
import os
import runpy
from pathlib import Path
import re
import sys
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(root / 'Tools/Blackthorn'))
from footman_mapping import export_clip, resolve, sword_clip

from footman_actions import archer_label

archer = os.environ.get('BH_ARCHERS') == '1'
role = 'Archer' if archer else 'Footman'
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
local = '/Game/MixamoLocal'
folder = os.environ.get('BH_FOOTMAN_LEVEL', 'BlackthornHollow_Duels')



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
    if match and (archer_label(path) if archer else sword_clip(path)):
        batches.setdefault(int(match[1]), []).append(path)
if not batches:
    raise RuntimeError(f'No {role} clips found in MixamoLocal/Batch folders')
batch = int(os.environ.get('BH_MIXAMO_BATCH') or max(batches))
source_mesh = single_mesh(f'{local}/Batch{batch}/Character')
clips = [a for a in map(ue.load_asset, sorted(batches[batch])) if isinstance(a, ue.AnimSequence)]
if not clips or any(a.get_editor_property('skeleton') != source_mesh.get_editor_property('skeleton') for a in clips):
    raise RuntimeError(f'Expected {role} sequences on the selected X Bot skeleton')
ue.log(f'{role} input Batch{batch} with {len(clips)} {role} clips for modular V2')
ue.log(f'Footman API {ue.IKRetargetBatchOperation.duplicate_and_retarget.__doc__}')
run = 1
while assets.does_directory_exist(f'{local}/{role}{run}') or (root/f'Content/MixamoLocal/{role}{run}').exists():
    run += 1
dest = f'{local}/{role}{run}'

# Import the original meshes against one new skeleton. The old
# gameplay skeleton and its authored actions stay untouched.
world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
ue.SystemLibrary.execute_console_command(world, "Interchange.FeatureFlags.Import.FBX 0")
material = ue.load_asset(f'/Game/{folder}/Materials/M_Hollow_Harness')


def import_module(suffix, skeleton=None):
    name = f'BH_{role}V2' + suffix
    options = ue.FbxImportUI()
    for key, value in dict(automated_import_should_detect_type=False,
                           mesh_type_to_import=ue.FBXImportType.FBXIT_SKELETAL_MESH,
                           import_as_skeletal=True, import_mesh=True, import_animations=False,
                           import_materials=False, import_textures=False, create_physics_asset=False).items():
        options.set_editor_property(key, value)
    if skeleton:
        options.set_editor_property('skeleton', skeleton)
    options.get_editor_property('skeletal_mesh_import_data').set_editor_property(
        'vertex_color_import_option', ue.VertexColorImportOption.REPLACE)
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(root/'Art'/'Blackthorn'/(name+'.fbx')),
                           destination_path=dest+'/Rig', automated=True, save=True, options=options).items():
        task.set_editor_property(key, value)
    tools.import_asset_tasks([task])
    mesh, = [obj for obj in task.get_objects() if isinstance(obj, ue.SkeletalMesh)]
    actual = mesh.get_editor_property('skeleton')
    if not actual or (skeleton and actual != skeleton):
        raise RuntimeError(f'Unexpected skeleton on {name}')
    slots = list(mesh.get_editor_property('materials'))
    if material and slots:
        slots[0].set_editor_property('material_interface', material)
        mesh.set_editor_property('materials', slots)
    save(mesh)
    return mesh


target_mesh = import_module('')
shared = target_mesh.get_editor_property('skeleton')
for prop in (('Bow',) if archer else ('Sword', 'Shield')):
    import_module(prop, shared)
save(shared)
ue.log(f'{role} modular rig {dest}/Rig with shared {role} skeleton')
src = make_rig(source_mesh, 'XBot', True)
dst = make_rig(target_mesh, role, False)
rt = tools.create_asset(f'RTG_XBot_{role}', dest, ue.IKRetargeter, ue.IKRetargetFactory())
control = ue.IKRetargeterController.get_controller(rt)
side = ue.RetargetSourceOrTarget
control.set_ik_rig(side.SOURCE, src)
control.set_ik_rig(side.TARGET, dst)
if hasattr(control, 'add_default_ops') and getattr(control, 'get_num_ops', lambda: 0)() == 0:
    control.add_default_ops()
if hasattr(control, 'auto_map_chains'):
    control.auto_map_chains(ue.AutoMapChainType.EXACT, True)
save(rt)
# Stage uniquely named copies so Unreal's beside-source batch export cannot
# alter the original import or collide with duplicate Mixamo take names.
for index, clip in enumerate(clips, 1):
    title = clip.get_path_name().split('/')[-2]
    label = archer_label(clip.get_path_name()) if archer else re.sub(r'^Clip\d+_sword_and_shield_?', '', title, flags=re.I)
    copy = tools.duplicate_asset(f'Src_V2_FK_{index:03}_{label}', dest+'/Sources', clip)
    save(copy)
    result = export_clip(ue.IKRetargetBatchOperation, assets.find_asset_data(copy.get_path_name()),
                         source_mesh, target_mesh, rt, dest)
    sequences = [item.get_asset() for item in result if isinstance(item.get_asset(), ue.AnimSequence)]
    if len(sequences) != 1 or sequences[0].get_editor_property('skeleton') != target_mesh.get_editor_property('skeleton'):
        raise RuntimeError(f'{role} export failed for {title}')
    if not ue.BlackthornBatch.bake_footman_motion(clip, sequences[0]):
        raise RuntimeError(f'{role} bake failed verification for {title}. Check frame counts and bone tracks.')
    save(sequences[0])
ue.log(f'{role} retarget complete. {len(clips)} sequences from Batch{batch} in {dest}/Clips')

if archer:
    runpy.run_path(str(root/'Tools/Apply-Footman.py'), init_globals={'archer_run': run})
