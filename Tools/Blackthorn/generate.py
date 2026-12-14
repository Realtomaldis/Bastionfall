"""Run with UE's -ExecutePythonScript, via Tools/Open-Blackthorn.ps1."""

import os
import re
import sys
from collections import defaultdict
from pathlib import Path

import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(ROOT / "Tools" / "Blackthorn"))
from hollow import (
    FIELD_OF_VIEW,
    GATE,
    MAX_DISTANCE,
    NORTH,
    OVERVIEW,
    START,
    SURFACES,
    Hollow,
)

MEL = ue.MaterialEditingLibrary
ASSETS = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
WET = {
    "earth",
    "rut",
    "cobble",
    "silt",
    "lichen",
    "russet",
    "grit",
    "clay",
    "stone",
    "shale",
    "rock",
    "ash",
    "slate",
    "roof",
    "oak",
    "timber",
    "mortar",
    "bark",
    "iron",
}
GLOW = {"fire": 3.8, "glass": 1.52, "amber": 0.68, "rain": 0.26}


def save(asset):
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {asset.get_path_name()}")


def create(path, name, asset_type, factory):
    asset = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, path, asset_type, factory)
    if not asset:
        raise RuntimeError(f"Could not create {path}/{name}")
    return asset


def make_master(path):
    """Dry tint and roughness vary by surface. Wetness is driven in PIE."""
    master = create(path, "M_Hollow", ue.Material, ue.MaterialFactoryNew())
    master.set_editor_property("used_with_instanced_static_meshes", True)

    def node(kind, x, y, **properties):
        expression = MEL.create_material_expression(master, kind, x, y)
        for field, value in properties.items():
            expression.set_editor_property(field, value)
        return expression

    def wire(source, target, pin):
        if not MEL.connect_material_expressions(source, "", target, pin):
            raise RuntimeError(f"Could not wire {target.get_name()} input {pin}")

    tint = node(
        ue.MaterialExpressionVectorParameter,
        -1650,
        -660,
        parameter_name="Tint",
        default_value=ue.LinearColor(1, 1, 1, 1),
    )
    # Coarse world-space mottling stays the same size across a paving stone and
    # a whole bank. Limit the octaves to avoid high-frequency shimmer at distance.
    noise = node(
        ue.MaterialExpressionNoise, -2050, -520, scale=0.016, levels=3, output_min=0.6, output_max=1.28
    )
    # Fade both colour and wet highlights to their average by 65 m. Otherwise a
    # single command-view pixel samples a different patch every time we pan.
    depth = node(ue.MaterialExpressionPixelDepth, -2550, -285)
    distance = node(ue.MaterialExpressionMultiply, -2310, -285, const_b=1 / 6500)
    fade = node(ue.MaterialExpressionSaturate, -2050, -285)
    grain = node(ue.MaterialExpressionLinearInterpolate, -1650, -400, const_b=0.95)
    wire(depth, distance, "A")
    wire(distance, fade, "")
    wire(noise, grain, "A")
    wire(fade, grain, "Alpha")
    patina = node(ue.MaterialExpressionMultiply, -1320, -560)
    seed = node(ue.MaterialExpressionPerInstanceRandom, -1650, -140)
    spread = node(ue.MaterialExpressionMultiply, -1360, -140, const_b=0.22)
    shade = node(ue.MaterialExpressionAdd, -1110, -140, const_b=0.89)
    weathered = node(ue.MaterialExpressionMultiply, -880, -540)
    wire(tint, patina, "A")
    wire(grain, patina, "B")
    wire(seed, spread, "A")
    wire(spread, shade, "A")
    wire(patina, weathered, "A")
    wire(shade, weathered, "B")
    dark = node(ue.MaterialExpressionMultiply, -560, -340, const_b=0.67)
    colour = node(ue.MaterialExpressionLinearInterpolate, -280, -440)
    wet = node(ue.MaterialExpressionScalarParameter, -880, -80, parameter_name="Wetness", default_value=0.0)
    dry = node(
        ue.MaterialExpressionScalarParameter, -880, 150, parameter_name="DryRoughness", default_value=0.85
    )
    # Vary the sheen with the same worn patches to break up specular highlights.
    sheen = node(ue.MaterialExpressionMultiply, -570, 0, const_b=0.32)
    wire(grain, sheen, "A")
    rough = node(ue.MaterialExpressionLinearInterpolate, -280, 0)
    wire(sheen, rough, "B")
    glow = node(
        ue.MaterialExpressionVectorParameter,
        -280,
        250,
        parameter_name="Glow",
        default_value=ue.LinearColor(0, 0, 0, 1),
    )
    wire(weathered, dark, "A")
    wire(weathered, colour, "A")
    wire(dark, colour, "B")
    wire(wet, colour, "Alpha")
    wire(dry, rough, "A")
    wire(wet, rough, "Alpha")
    for source, output in (
        (colour, ue.MaterialProperty.MP_BASE_COLOR),
        (rough, ue.MaterialProperty.MP_ROUGHNESS),
        (glow, ue.MaterialProperty.MP_EMISSIVE_COLOR),
    ):
        if not MEL.connect_material_property(source, "", output):
            raise RuntimeError(f"Could not connect {output}")
    MEL.recompile_material(master)
    save(master)
    return master


def materials(path):
    master = make_master(path)
    result = {}
    for name, (hex_colour, roughness) in SURFACES.items():
        instance = create(
            path, "MI_" + name, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew()
        )
        MEL.set_material_instance_parent(instance, master)
        rgb = [(int(hex_colour[i : i + 2], 16) / 255) ** 2.2 for i in (0, 2, 4)]
        glow = [channel * GLOW.get(name, 0) for channel in rgb]
        for param, value in (("Tint", rgb), ("Glow", glow)):
            if not MEL.set_material_instance_vector_parameter_value(
                instance, param, ue.LinearColor(*value, 1)
            ):
                raise RuntimeError(f"Could not assign {name} {param}")
        if not MEL.set_material_instance_scalar_parameter_value(instance, "DryRoughness", roughness):
            raise RuntimeError(f"Could not assign {name} roughness")
        MEL.update_material_instance(instance)
        save(instance)
        result[name] = instance
    return result


def cm(metres):
    return ue.Vector(*(100 * value for value in metres))


def spawn(kind, group, label, location, yaw=0):
    actor = ue.get_editor_subsystem(ue.EditorActorSubsystem).spawn_actor_from_class(
        kind, cm(location), ue.Rotator(yaw=yaw)
    )
    if not actor:
        raise RuntimeError(f"Could not spawn {label}")
    actor.set_actor_label(label)
    actor.set_folder_path("Hollow/" + group)
    return actor


def place(layout, meshes, palette):
    batches = defaultdict(list)
    for part in layout.parts:
        roll, pitch, yaw = part.rotation
        transform = ue.Transform(
            location=cm(part.centre),
            scale=cm(part.size),
            rotation=ue.Rotator(roll=roll, pitch=pitch, yaw=yaw),
        )
        batches[part.group, part.mesh, part.surface, part.solid].append(transform)

    for (group, mesh, surface, solid), placements in batches.items():
        name = f"{group} {surface} {mesh}" + (" solid" if solid else "")
        batch = spawn(ue.BlackthornBatch, group, name, (0, 0, 0))
        batch.set_editor_property("rain_sensitive", surface in WET)
        batch.set_editor_property("scale_guide", group == "Scale Guide")
        if batch.populate(meshes[mesh], palette[surface], placements, solid) != len(placements):
            raise RuntimeError(f"Incomplete batch {name}")

    for i, (position, radius) in enumerate(layout.lights):
        actor = spawn(ue.PointLight, "Lanterns", f"Lantern {i + 1}", position)
        light = actor.get_component_by_class(ue.PointLightComponent)
        light.set_mobility(ue.ComponentMobility.MOVABLE)
        light.set_cast_shadows(False)
        light.set_editor_property("intensity_units", ue.LightUnits.LUMENS)
        light.set_intensity(320 * (radius / 5) ** 2)
        light.set_attenuation_radius(radius * 100)
        light.set_light_color(ue.LinearColor(1.0, 0.38, 0.09, 1.0))

    survey = spawn(ue.BlackthornSurvey, "Review", "Blackthorn Survey", (0, 0, 0))
    survey.set_editor_property("dusk_lighting", True)
    survey.set_editor_property("north_view", cm(NORTH))
    survey.set_editor_property("gate_view", cm(GATE))
    survey.set_editor_property("overview_view", cm(OVERVIEW))
    survey.set_editor_property("horizontal_fov", FIELD_OF_VIEW)
    survey.set_editor_property("max_distance", MAX_DISTANCE * 100)
    survey.set_editor_property("rain_material", palette["rain"])
    spawn(ue.PlayerStart, "Review", "North Road Start", START, 180)
    ue.log(f"Hollow placed {len(layout.parts)} instances in {len(batches)} batches")


def check_saved_level(editor, package, layout):
    """Catch missing actor or instance serialization before handing off to the editor."""
    if not editor.load_level(package):
        raise RuntimeError(f"Could not reopen {package}")
    actors = ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()
    for kind, expected in (
        (ue.PlayerStart, 1),
        (ue.BlackthornSurvey, 1),
        (ue.PointLight, len(layout.lights)),
    ):
        count = sum(isinstance(actor, kind) for actor in actors)
        if count != expected:
            raise RuntimeError(f"Expected {expected} {kind.__name__} actors, found {count}")
    survey = next(actor for actor in actors if isinstance(actor, ue.BlackthornSurvey))
    if not survey.get_editor_property("dusk_lighting"):
        raise RuntimeError("The saved survey actor lost the dusk lighting setting")
    total = 0
    for actor in actors:
        if isinstance(actor, ue.BlackthornBatch):
            pieces = actor.get_editor_property("pieces")
            if not pieces.get_material(0) or not pieces.get_instance_count():
                raise RuntimeError(f"Empty batch on reload: {actor.get_actor_label()}")
            total += pieces.get_instance_count()
    if total != len(layout.parts):
        raise RuntimeError(f"Expected {len(layout.parts)} instances on reload, found {total}")
    ue.log(f"Checked {total} instances on reload")


def main():
    folder = os.environ["BASTIONFALL_HOLLOW"]
    if not re.fullmatch("BlackthornHollow(_[A-Za-z0-9]+)?", folder):
        raise ValueError("Invalid Blackthorn Hollow destination")
    path = "/Game/" + folder
    destination = ROOT / "Content" / folder
    if destination.exists() or ASSETS.does_directory_exist(path):
        raise FileExistsError(f"Refusing to replace {path}")

    layout = Hollow().build()
    meshes = {
        mesh: ue.load_asset("/Engine/BasicShapes/" + mesh)
        for mesh in sorted({part.mesh for part in layout.parts})
    }
    if not all(meshes.values()):
        raise RuntimeError("Missing engine basic shapes")
    palette = materials(path + "/Materials")
    editor = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    package = path + "/L_BlackthornHollow"
    if not editor.new_level(package):
        raise RuntimeError("Could not create Blackthorn Hollow")
    place(layout, meshes, palette)
    ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(
        cm(NORTH), ue.Rotator(pitch=6.66, yaw=180)
    )
    if not editor.save_current_level():
        raise RuntimeError("Could not save Blackthorn Hollow")
    check_saved_level(editor, package, layout)
    # Only signal success after both asset and level saves. The launcher checks this too.
    (ROOT / "Saved" / (folder + ".pending")).unlink()
    ue.log(f"Blackthorn Hollow saved in {path}")


main()
