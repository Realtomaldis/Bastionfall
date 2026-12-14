"""Surface-specific material recipes shared by the editor generator and source checks."""

from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True)
class Finish:
    # Fractional variation per instance. A zero scale disables spatial patterns.
    variation: float = 0.0
    scale_cm: float = 0.0
    contrast: float = 0.0
    levels: int = 1
    wet_tint: float = 1.0
    wet_roughness: float | None = None


# Clean surfaces and individually toned pieces skip
# procedural noise entirely, including its depth fade and all the texture lookups.
FINISHES = {
    "Clean": Finish(),
    "Foliage": Finish(variation=0.048),
    "Meadow": Finish(scale_cm=510, contrast=0.085, levels=1, wet_tint=0.86, wet_roughness=0.74),
    "Earth": Finish(scale_cm=192, contrast=0.115, levels=1, wet_tint=0.75, wet_roughness=0.51),
    "Ruts": Finish(variation=0.02, wet_tint=0.66, wet_roughness=0.26),
    "Masonry": Finish(variation=0.043, scale_cm=37, contrast=0.042, wet_tint=0.79, wet_roughness=0.46),
    "Timber": Finish(variation=0.065, wet_tint=0.74, wet_roughness=0.54),
    "Slate": Finish(variation=0.032, wet_tint=0.73, wet_roughness=0.32),
    "Thatch": Finish(variation=0.039, wet_tint=0.8, wet_roughness=0.81),
    "Iron": Finish(wet_tint=0.9, wet_roughness=0.29),
}

# The colour of each straw bundle comes from its geometry, with only a slight
# variation between neighbours. Plaster, water, textiles and light stay clean.
FAMILIES = {
    "Clean": (
        "plaster",
        "limewash",
        "glass",
        "amber",
        "fire",
        "rain",
        "banner",
        "standard",
        "flag",
        "awning",
        "flame",
        "votive",
        "ember",
        "canvas",
        "river",
        "deep",
        "foam",
        "brass",
        "ridge",
        "chalk",
        "steel",
        "boot",
        "leather",
        "crimson",
        "forest_cloth",
        "shadow",
        "skin",
        "umber",
    ),
    "Foliage": ("fern", "rush", "reed", "grass", "sedge", "woodland", "copse"),
    "Meadow": ("turf", "moss"),
    "Earth": ("earth", "clay", "silt"),
    "Ruts": ("rut",),
    "Masonry": ("stone", "ash", "rock", "cobble", "grit", "mortar", "shale", "lichen"),
    "Timber": ("oak", "timber", "bark", "russet"),
    "Slate": ("slate", "roof"),
    "Thatch": ("straw", "wheat", "oat", "thatch_base"),
    "Iron": ("iron",),
}
FAMILY = {surface: family for family, surfaces in FAMILIES.items() for surface in surfaces}
GLOW = {"votive": 3.1, "ember": 2.05, "flame": 4.7, "fire": 3.8, "glass": 1.52, "amber": 0.68, "rain": 0.26}


def master_for(family):
    """Share one master across unpatterned pieces, keeping each spatial scale separate."""
    if family == "Clean" or FINISHES[family].scale_cm:
        return family
    return "Pieces"


def has_piece_tone(graph):
    return graph == "Pieces" or FINISHES[graph].variation > 0


def parameters(family, dry):
    finish = FINISHES[family]
    graph = master_for(family)
    values = {"DryRoughness": dry}
    if has_piece_tone(graph):
        values["MinTone"] = 1 - finish.variation
        values["MaxTone"] = 1 + finish.variation
    if graph != "Clean":
        values["WetTint"] = finish.wet_tint
        values["WetRoughness"] = dry if finish.wet_roughness is None else finish.wet_roughness
    return values
