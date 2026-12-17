"""Activate local gameplay copies without resaving the distributed map."""
import re
import sys
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(root/'Tools/Blackthorn'))
from footman_actions import actions

assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
runs = {}
for path in assets.list_assets('/Game/MixamoLocal'):
    m = re.match(r'/Game/MixamoLocal/Footman(\d+)/Clips/(FM_V2_FK_[^.]+)\.', path)
    if m:
        runs.setdefault(int(m[1]), {})[m[2]] = path
if not runs:
    raise RuntimeError('No FM_V2_FK_ clips. Run -Retarget first.')
number = max(runs)
clips = runs[number]
chosen = actions(clips)
base = f'/Game/MixamoLocal/Footman{number}'
meshes = [ue.load_asset(base+'/Rig/BH_FootmanV2'+part) for part in ('', 'Sword', 'Shield')]
if not all(meshes):
    raise RuntimeError('Missing modular Footman mesh')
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
    ue.log(f'Footman action {label} uses {source}')
kit = ue.BlackthornBatch.assemble_footman(*meshes, takes, dest)
if not kit:
    raise RuntimeError('Could not build Footman loadout')
for item in takes + [ue.load_asset(dest+'/BS_Footman'), ue.load_asset(dest+'/ABP_Footman'), kit]:
    if not item or not assets.save_loaded_asset(item, only_if_is_dirty=False):
        raise RuntimeError(f'Could not save {item}')
marker = root/'Saved/FootmanLoadout.txt'
pending = marker.with_suffix('.pending')
pending.write_text(kit.get_path_name(), encoding='ascii')
pending.replace(marker)
ue.log(f'Footman gameplay ready. {len(set(chosen.values()))} unique clips in {dest}')
