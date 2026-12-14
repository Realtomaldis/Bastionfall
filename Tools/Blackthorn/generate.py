"""Run with UE's -ExecutePythonScript, via Tools/Open-Blackthorn.ps1."""

import os
import re
import sys
from collections import defaultdict
from pathlib import Path

import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(ROOT / "Tools" / "Blackthorn"))
from finishes import FAMILY, FINISHES, GLOW, has_piece_tone, master_for, parameters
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
from patrol import LIVERY, MUSTER, POSTS, walk_cells
from village import SERVICES

TROOP_SHAPES = ("Sphere", "Cylinder", "Cube", "Cone")

MEL = ue.MaterialEditingLibrary
ASSETS = ue.get_editor_subsystem(ue.EditorAssetSubsystem)


def save(asset):
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {asset.get_path_name()}")


def create(path, name, asset_type, factory):
    asset = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, path, asset_type, factory)
    if not asset:
        raise RuntimeError(f"Could not create {path}/{name}")
    return asset


def make_master(path, graph):
    """Dry tint and roughness vary by surface. Wetness is driven in PIE."""
    master = create(path, "M_Hollow_" + graph, ue.Material, ue.MaterialFactoryNew())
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
    # Only ground and stone have spatial detail. Fade that detail to neutral by
    # 65 metres to keep the command view stable. Never use it to drive specular.
    base = tint
    if graph in FINISHES and FINISHES[graph].scale_cm:
        recipe = FINISHES[graph]
        noise = node(
            ue.MaterialExpressionNoise,
            -2050,
            -530,
            scale=1 / recipe.scale_cm,
            levels=recipe.levels,
            output_min=1 - recipe.contrast,
            output_max=1 + recipe.contrast,
        )
        depth = node(ue.MaterialExpressionPixelDepth, -2550, -285)
        distance = node(ue.MaterialExpressionMultiply, -2310, -285, const_b=1 / 6500)
        fade = node(ue.MaterialExpressionSaturate, -2050, -285)
        grain = node(ue.MaterialExpressionLinearInterpolate, -1650, -400, const_b=1.0)
        wire(depth, distance, "A")
        wire(distance, fade, "")
        wire(noise, grain, "A")
        wire(fade, grain, "Alpha")
        base = node(ue.MaterialExpressionMultiply, -1320, -560)
        wire(tint, base, "A")
        wire(grain, base, "B")

    def scalar(name, x, y, default):
        return node(ue.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=default)

    if has_piece_tone(graph):
        # One constant tint per board, tile, block or bundle, stable as the camera moves.
        tone = node(ue.MaterialExpressionLinearInterpolate, -1150, -250)
        wire(scalar("MinTone", -1450, -270, 1.0), tone, "A")
        wire(scalar("MaxTone", -1450, -80, 1.0), tone, "B")
        wire(node(ue.MaterialExpressionPerInstanceRandom, -1450, 120), tone, "Alpha")
        toned = node(ue.MaterialExpressionMultiply, -880, -540)
        wire(base, toned, "A")
        wire(tone, toned, "B")
        base = toned

    colour = base
    rough = scalar("DryRoughness", -880, 150, 0.85)
    if graph != "Clean":
        wet = scalar("Wetness", -880, -60, 0.0)
        dark = node(ue.MaterialExpressionMultiply, -560, -340)
        wire(base, dark, "A")
        wire(scalar("WetTint", -880, -300, 1.0), dark, "B")
        colour = node(ue.MaterialExpressionLinearInterpolate, -280, -440)
        wire(base, colour, "A")
        wire(dark, colour, "B")
        wire(wet, colour, "Alpha")

        sheen = node(ue.MaterialExpressionLinearInterpolate, -280, 0)
        wire(rough, sheen, "A")
        wire(scalar("WetRoughness", -580, 230, 0.5), sheen, "B")
        wire(wet, sheen, "Alpha")
        rough = sheen

    glow = node(
        ue.MaterialExpressionVectorParameter,
        -280,
        320,
        parameter_name="Glow",
        default_value=ue.LinearColor(0, 0, 0, 1),
    )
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
    masters = {}
    result = {}
    for name, (hex_colour, roughness) in SURFACES.items():
        family = FAMILY[name]
        graph = master_for(family)
        if graph not in masters:
            masters[graph] = make_master(path, graph)
        instance = create(
            path, "MI_" + name, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew()
        )
        MEL.set_material_instance_parent(instance, masters[graph])
        rgb = [(int(hex_colour[i : i + 2], 16) / 255) ** 2.2 for i in (0, 2, 4)]
        glow = [channel * GLOW.get(name, 0) for channel in rgb]
        for param, value in (("Tint", rgb), ("Glow", glow)):
            if not MEL.set_material_instance_vector_parameter_value(
                instance, param, ue.LinearColor(*value, 1)
            ):
                raise RuntimeError(f"Could not assign {name} {param}")
        for param, value in parameters(family, roughness).items():
            if not MEL.set_material_instance_scalar_parameter_value(instance, param, value):
                raise RuntimeError(f"Could not assign {name} {param}")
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
        batch.set_editor_property("rain_sensitive", FINISHES[FAMILY[surface]].wet_roughness is not None)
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
    survey.set_editor_property("service_points", {name: cm(point) for name, point in SERVICES.items()})
    survey.set_editor_property("walk_cells", [cm(point) for point in walk_cells(layout)])
    survey.set_editor_property("muster_points", [cm((*point, 0)) for point in MUSTER])
    survey.set_editor_property("patrol_posts", {name: cm((*point, 0)) for name, point in POSTS.items()})
    survey.set_editor_property("troop_materials", [palette[name] for name in LIVERY])
    survey.set_editor_property("troop_shapes", [meshes[name] for name in TROOP_SHAPES])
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
    if {str(name) for name in survey.get_editor_property("service_points")} != set(SERVICES):
        raise RuntimeError("Village entrances missing on reload")
    if {str(name) for name in survey.get_editor_property("patrol_posts")} != set(POSTS):
        raise RuntimeError("Missing patrol destinations on reload")
    for field, expected in (
        ("walk_cells", walk_cells(layout)),
        ("muster_points", MUSTER),
        ("troop_materials", LIVERY),
        ("troop_shapes", TROOP_SHAPES),
    ):
        values = survey.get_editor_property(field)
        if len(values) != len(expected) or any(value is None for value in values):
            raise RuntimeError(f"Incomplete {field} on reload")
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
        for mesh in sorted({part.mesh for part in layout.parts}.union(TROOP_SHAPES))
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
