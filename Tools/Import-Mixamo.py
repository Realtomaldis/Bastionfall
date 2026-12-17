"""Import a local Mixamo reference character and clips into a fresh Unreal folder."""
from pathlib import Path
import re
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
inbox = root / "Art/Mixamo"
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)


def import_file(source, folder, skeleton=None):
    options = ue.FbxImportUI()
    mesh = skeleton is None
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_SKELETAL_MESH
                                if mesh else ue.FBXImportType.FBXIT_ANIMATION)
    for key, value in dict(import_mesh=mesh, import_as_skeletal=True, import_animations=not mesh,
                           create_physics_asset=False, import_materials=False, import_textures=False).items():
        options.set_editor_property(key, value)
    if not mesh:
        options.set_editor_property("skeleton", skeleton)
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(source), destination_path=folder, automated=True,
                           options=options, save=True).items():
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    outputs = [ue.load_asset(path) for path in assets.list_assets(folder)]
    kind = ue.SkeletalMesh if mesh else ue.AnimSequence
    matches = [obj for obj in outputs if isinstance(obj, kind)]
    if len(matches) != 1:
        raise RuntimeError(f"Expected one {kind.__name__} from {source.name}")
    result = matches[0]
    if not mesh and result.get_editor_property("skeleton") != skeleton:
        raise RuntimeError(f"Unexpected skeleton for {source.name}")
    for obj in outputs:
        if not obj or not assets.save_loaded_asset(obj, only_if_is_dirty=False):
            raise RuntimeError(f"Failed to save an asset from {source.name}")
    return result


clips = sorted(f for f in inbox.glob("*") if f.suffix.lower() == ".fbx" and f.stem.lower() != "base")
if not clips:
    raise RuntimeError("Add at least one animation FBX without skin beside Base.fbx")
index = 1
while (root / f"Content/MixamoLocal/Batch{index}").exists() or assets.does_directory_exist(f"/Game/MixamoLocal/Batch{index}"):
    index += 1
batch = f"/Game/MixamoLocal/Batch{index}"
world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
ue.SystemLibrary.execute_console_command(world, "Interchange.FeatureFlags.Import.FBX 0")
base = import_file(inbox / "Base.fbx", batch + "/Character")
rig = base.get_editor_property("skeleton")
if not rig:
    raise RuntimeError("Base.fbx must contain the skinned character")
for number, clip in enumerate(clips, 1):
    label = re.sub(r"[^A-Za-z0-9_]", "_", clip.stem)
    import_file(clip, f"{batch}/Clip{number}_{label}", rig)
ue.log(f"Mixamo import complete. {len(clips)} clips in {batch}")
