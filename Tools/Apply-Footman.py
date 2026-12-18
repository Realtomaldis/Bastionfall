"""Activate local gameplay copies without resaving the distributed map."""
import os
import re
import sys
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(root/'Tools/Blackthorn'))
from footman_actions import actions, archer_actions, WEAPONS, enemy_actions, player_actions

assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()


def assemble(role, meshes, chosen, clips, dest):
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
    kit = ue.BlackthornBatch.assemble_local_company(*meshes, takes, dest, role)
    if not kit:
        raise RuntimeError(f'Could not build {role} loadout')
    for item in takes + [ue.load_asset(dest+f'/BS_{role}'), ue.load_asset(dest+f'/ABP_{role}'), kit]:
        if not item or not assets.save_loaded_asset(item, only_if_is_dirty=False):
            raise RuntimeError(f'Could not save {item}')
    return kit



def install_units(units, message):
    from company_import import import_module
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    ue.SystemLibrary.execute_console_command(world, 'Interchange.FeatureFlags.Import.FBX 0')
    pending = []
    for role, weapon in units.items():
        source = 'Archer' if role == 'Wisp' else 'Footman'
        # Pin the exact FK run the player verified, ignoring newer preview attempts.
        marker_path = root/f'Saved/{source}Loadout.txt'
        if not marker_path.is_file():
            raise RuntimeError(f'Activate the local {source} before installing {role}')
        active = marker_path.read_text(encoding='ascii').strip()
        match = re.match(rf'(/Game/MixamoLocal/{source}\d+)/Gameplay', active)
        if not match:
            raise RuntimeError(f'Activate the local {source} before installing {role}')
        base = match[1]
        if not assets.does_asset_exist(active):
            raise RuntimeError(f'Missing active {source} kit {active}')
        clips = {p.split('/')[-1].split('.')[0]:p for p in assets.list_assets(base+'/Clips')}
        if role == 'Footman':
            chosen = actions(clips)
        elif role == 'Player':
            chosen = player_actions(clips)
        else:
            chosen = enemy_actions(role, clips)
        skeleton = ue.load_asset(clips[chosen['Idle']]).get_editor_property('skeleton')
        run = 1
        prefix = base+'/Gameplay' if role == 'Footman' else f'/Game/MixamoLocal/{role}'
        while assets.does_directory_exist(prefix+str(run)):
            run += 1
        dest = prefix+str(run)
        if role in ('Player', 'Footman'):
            if role == 'Player':
                import_module(role, dest, None, 'Arms', skeleton)
            meshes = [ue.load_asset(base+'/Rig/BH_FootmanV2'+part) for part in ('', 'Sword', 'Shield')]
            if not all(meshes):
                raise RuntimeError('Missing modular Footman gear')
        else:
            meshes = [import_module(role, dest, None, part, skeleton) for part in ('', weapon)] + [None]
        kit = assemble(role, meshes, chosen, clips, dest)
        marker = root/f'Saved/{role}Loadout.txt'
        temp = marker.with_suffix('.pending')
        temp.write_text(kit.get_path_name(), encoding='ascii')
        pending.append((temp, marker))
    for temp, marker in pending:
        temp.replace(marker)
    ue.log(message)


if os.environ.get('BH_REFRESH_MELEE') == '1':
    # Refresh active sword and maul kits. Keep the exact active FK run
    # and publish their new markers only after all selected kits have saved.
    active_roles = {role: WEAPONS.get(role) for role in ('Footman', 'Player', 'Waxbound', 'Warden')
                    if (root/f'Saved/{role}Loadout.txt').is_file()}
    if not active_roles:
        raise RuntimeError('No active melee loadouts found')
    install_units(active_roles, 'Melee refresh complete: ' + ', '.join(active_roles))
elif os.environ.get('BH_PLAYER') == '1':
    install_units({'Player': None}, 'Player gameplay ready')
elif os.environ.get('BH_ENEMIES') == '1':
    install_units(WEAPONS, 'Enemy gameplay ready. Waxbound, Warden and Wisp')
else:
    archer = 'archer_run' in globals()
    role = 'Archer' if archer else 'Footman'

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
    kit = assemble(role, meshes, chosen, clips, dest)
    marker = root/f'Saved/{role}Loadout.txt'
    pending = marker.with_suffix('.pending')
    pending.write_text(kit.get_path_name(), encoding='ascii')
    pending.replace(marker)
    ue.log(f'{role} gameplay ready. {len(set(chosen.values()))} unique clips in {dest}')
