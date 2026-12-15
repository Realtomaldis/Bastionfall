"""Import only missing original recordings. Independent of the selected map."""
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
folder = "/Game/BlackthornAudio"
for source in sorted((root / "Audio").glob("*.wav")):
    path = folder + "/" + source.stem
    if assets.does_asset_exist(path):
        continue
    task = ue.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", False)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = assets.load_asset(path)
    if not isinstance(wave, ue.SoundWave):
        raise RuntimeError(f"Could not import {source}")
    wave.set_editor_property("looping", source.stem in {"Lanterns", "AshMarch"})
    if not assets.save_loaded_asset(wave, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {path}")
