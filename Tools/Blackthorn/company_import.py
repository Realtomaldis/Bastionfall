"""Import a company mesh into a fresh local rig folder."""
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
tools = ue.AssetToolsHelpers.get_asset_tools()


def import_module(role, dest, material, suffix, skeleton=None):
    name = f'BH_{role}V2' + suffix
    return import_skeletal(root/'Art'/'Blackthorn'/(name+'.fbx'), dest+'/Rig', material, skeleton)


def import_skeletal(source, folder, material=None, skeleton=None, replace=False):
    name = source.stem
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
    for key, value in dict(filename=str(source), replace_existing=replace,
                           destination_path=folder, automated=True, save=True, options=options).items():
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
    if not ue.get_editor_subsystem(ue.EditorAssetSubsystem).save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {name}")
    return mesh
