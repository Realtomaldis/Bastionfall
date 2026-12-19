"""Import only new or revised residents. No level, combat rig or take is modified."""

import sys
from pathlib import Path

import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(root / "Tools/Blackthorn"))
from company_import import import_skeletal

world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
ue.SystemLibrary.execute_console_command(world, "Interchange.FeatureFlags.Import.FBX 0")
# Fresh packages prevent Unreal from reusing a broken mesh during reimport.
folder = "/Game/BlackthornResidents/RigV2"
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
destination = root / "Content/BlackthornResidents/RigV2"
for source in sorted((root / "Art/Blackthorn/Residents").glob("BH_*.fbx")):
    package = destination / (source.stem + ".uasset")
    skeleton_package = destination / (source.stem + "_Skeleton.uasset")
    if not package.exists() or not skeleton_package.exists() or package.stat().st_mtime_ns < source.stat().st_mtime_ns:
        mesh = import_skeletal(source, folder, replace=True)
        if mesh.get_path_name() != f"{folder}/{source.stem}.{source.stem}":
            raise RuntimeError(f"Unexpected resident path {mesh.get_path_name()}")
        skeleton = mesh.get_editor_property("skeleton")
        if not skeleton or not assets.save_loaded_asset(skeleton, only_if_is_dirty=False):
            raise RuntimeError(f"Could not persist skeleton for {source.stem}")
        if not skeleton_package.is_file() or not assets.save_loaded_asset(mesh, only_if_is_dirty=False):
            raise RuntimeError(f"Could not persist resident pair for {source.stem}")
        ue.log(f"Imported resident {source.stem} with {skeleton.get_path_name()}")
