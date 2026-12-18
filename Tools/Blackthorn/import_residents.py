"""Import only new or revised residents. No level, combat rig or take is modified."""

import sys
from pathlib import Path

import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(root / "Tools/Blackthorn"))
from company_import import import_skeletal

world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
ue.SystemLibrary.execute_console_command(world, "Interchange.FeatureFlags.Import.FBX 0")
folder = "/Game/BlackthornResidents"
for source in sorted((root / "Art/Blackthorn/Residents").glob("BH_*.fbx")):
    package = root / "Content/BlackthornResidents" / (source.stem + ".uasset")
    if not package.exists() or package.stat().st_mtime_ns < source.stat().st_mtime_ns:
        mesh = import_skeletal(source, folder, replace=True)
        if mesh.get_path_name() != f"{folder}/{source.stem}.{source.stem}":
            raise RuntimeError(f"Unexpected resident path {mesh.get_path_name()}")
        ue.log(f"Imported resident {source.stem}")
