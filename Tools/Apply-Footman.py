"""Activate local gameplay copies without resaving the distributed map."""
import re
import sys
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(root/'Tools/Blackthorn'))
from footman_actions import actions, archer_actions

archer = 'archer_run' in globals()
role = 'Archer' if archer else 'Footman'

assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
runs = {}
for path in assets.list_assets('/Game/MixamoLocal'):
    m = re.match(rf'/Game/MixamoLocal/{role}(\d+)/Clips/(FM_V2_FK_[^.]+)\.', path)
    if m:
        runs.setdefault(int(m[1]), {})[m[2]] = path
if not runs:
    raise RuntimeError('No FM_V2_FK_ clips. Run -Retarget first.')
number = globals().get('archer_run', max(runs))
clips = runs[number]
chosen = archer_actions(clips) if archer else actions(clips)
base = f'/Game/MixamoLocal/{role}{number}'
meshes = [ue.load_asset(base+f'/Rig/BH_{role}V2'+part) for part in (('', 'Bow') if archer else ('', 'Sword', 'Shield'))]
if not all(meshes):
    raise RuntimeError(f'Missing modular {role} mesh')
if archer:
    meshes.append(None)
run = 1
while assets.does_directory_exist(f'{base}/Gameplay{run}'):
    run += 1
dest = f'{base}/Gameplay{run}'
takes = []
for label, source in chosen.items():
    original = ue.load_asset(clips[source])
    if not isinstance(original, ue.AnimSequence):
        raise RuntimeError(f'Invalid sequence {source}')
    copy = tools.duplicate_asset('Game_'+label, dest, original)
    if not copy:
        raise RuntimeError(f'Could not duplicate {source}')
    takes.append(copy)
    ue.log(f'{role} action {label} uses {source}')
kit = ue.BlackthornBatch.assemble_footman(*meshes, takes, dest)
if not kit:
    raise RuntimeError(f'Could not build {role} loadout')
for item in takes + [ue.load_asset(dest+f'/BS_{role}'), ue.load_asset(dest+f'/ABP_{role}'), kit]:
    if not item or not assets.save_loaded_asset(item, only_if_is_dirty=False):
        raise RuntimeError(f'Could not save {item}')
marker = root/f'Saved/{role}Loadout.txt'
pending = marker.with_suffix('.pending')
pending.write_text(kit.get_path_name(), encoding='ascii')
pending.replace(marker)
ue.log(f'{role} gameplay ready. {len(set(chosen.values()))} unique clips in {dest}')
