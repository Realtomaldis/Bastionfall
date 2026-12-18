"""Build stock Unreal material expressions. Large populations move on the GPU."""

import unreal as ue

MEL = ue.MaterialEditingLibrary


def animate(master, mode, base, rough, glow, node, wire, scalar):
    if not mode:
        return base, rough, glow

    def constant(value):
        if isinstance(value, tuple):
            return node(ue.MaterialExpressionConstant3Vector, -2600, 1800, constant=ue.LinearColor(*value, 1))
        return node(ue.MaterialExpressionConstant, -2600, 1500, r=float(value))

    def pair(kind, a, b):
        result = node(kind, -1450, 1350)
        wire(a, result, "A")
        wire(constant(b) if isinstance(b, (float, int, tuple)) else b, result, "B")
        return result

    def times(a, b):
        return pair(ue.MaterialExpressionMultiply, a, b)

    def plus(a, b):
        return pair(ue.MaterialExpressionAdd, a, b)

    def unary(kind, source):
        result = node(kind, -1180, 1300)
        wire(source, result, "")
        return result

    def sway(phase):
        return unary(ue.MaterialExpressionSine, phase)

    def project(axis):
        return pair(
            ue.MaterialExpressionDotProduct, node(ue.MaterialExpressionWorldPosition, -2800, 1400), axis
        )

    def displace(amount, xyz):
        if not MEL.connect_material_property(
            times(amount, xyz), "", ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
        ):
            raise RuntimeError(f"Could not connect {mode} displacement")

    time = node(ue.MaterialExpressionTime, -2520, 1110)
    if mode in {"Crown", "Grass", "Cloth", "Standard"}:
        # A travelling gust in +Y. Keep stems rooted and cloth fixed at its seam.
        wind = scalar("Wind", -1850, 1430, 0.23)
        wave = sway(plus(project((0.00072, 0.0014, 0.00083)), times(time, -0.38)))
        if mode == "Crown":
            anchor, offset = project((0, 0, 0.00081)), (2.5, 16, -0.8)
        elif mode == "Grass":
            anchor, offset = project((0, 0, 0.016)), (1.9, 9, -1.3)
        elif mode == "Standard":
            anchor, offset = project((0, 0.003, 0)), (31, 3, 11)
        else:
            anchor, offset = plus(project((0, 0, -0.035)), 9.18), (1.4, 9, 1)
        mask = unary(ue.MaterialExpressionSaturate, anchor)
        displace(times(times(wind, mask), plus(times(wave, 0.68), 0.56)), offset)
    elif mode in {"Water", "Current"}:
        wind = scalar("Wind", -1850, 1430, 0.23)
        if mode == "Current":
            # Moving glints have independent phases. The river collider stays still.
            phase = plus(times(time, 0.16), node(ue.MaterialExpressionPerInstanceRandom, -2200, 1230))
            flow = unary(ue.MaterialExpressionFrac, phase)
            pulse = sway(plus(phase, 0.25))
            drift = times(plus(flow, -0.5), (-165, 0, 0))
            dip = times(unary(ue.MaterialExpressionSaturate, plus(times(pulse, 8.0), -6.0)), (0, 0, -8))
            if not MEL.connect_material_property(
                plus(drift, dip), "", ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
            ):
                raise RuntimeError("Missing river current")
            base = times(base, plus(times(pulse, -0.32), plus(times(wind, 0.16), 0.76)))
        else:
            if mode == "Water":
                # Vertex displacement is centimetres. Keep foam visible at the crest.
                lift = sway(plus(project((.00057, .00061, 0)), times(time, 0.39)))
                displace(lift, (0, 0, 0.19))
            # Grade the river continuously from shallow green banks to the deep channel.
            # A pair of overlapping ripples breaks up reflected lanterns at the banks.
            banks = sway(plus(project((0.0, 0.001, 0.0)), -2.65))
            depth = unary(ue.MaterialExpressionSaturate, plus(times(banks, 0.52), 0.53))
            base = times(base, plus(times(depth, (-0.79, -0.67, -0.45)), 1.0))
            # Crossing ripples alter both reflections and colour without another water mesh.
            a = sway(plus(project((0.006, 0.016, 0)), times(time, 0.53)))
            b = sway(plus(project((0.013, -0.007, 0)), times(time, 1.08)))
            ripple = times(plus(a, b), plus(times(wind, 0.34), 0.22))
            normal = plus(times(a, (0.073, 0.025, 0)), times(b, (-0.022, 0.058, 0)))
            normal = unary(ue.MaterialExpressionNormalize, plus(times(normal, plus(wind, 0.54)), (0, 0, 1)))
            if not MEL.connect_material_property(normal, "", ue.MaterialProperty.MP_NORMAL):
                raise RuntimeError("Missing river normal")
            base = times(base, plus(times(ripple, 0.15), 1.0))
            rough = plus(rough, times(ripple, 0.085))
    else:
        glow = times(glow, scalar("Embers", -930, 1770, 1.0))
        if mode in {"Flame", "Lamp", "Votive"}:
            phase = node(ue.MaterialExpressionPerInstanceRandom, -2450, 1280)
            flutter = plus(
                sway(plus(times(time, 2.39), phase)), times(sway(plus(times(time, 4.57), phase)), 0.47)
            )
            glow = times(glow, plus(times(flutter, 0.17 if mode == "Flame" else 0.061), 1.0))
            if mode in {"Flame", "Votive"}:
                # Pin hearth flames to their coal bed and votive flames to candle wicks.
                height = project((0, 0, 1))
                base_z = 179 if mode == "Votive" else 91
                weight = unary(
                    ue.MaterialExpressionSaturate,
                    times(plus(height, -base_z), 0.1 if mode == "Votive" else 0.035),
                )
                displace(times(flutter, weight), (0.62, 0.27, 1.4) if mode == "Votive" else (4.7, 1.9, 9.2))
    return base, rough, glow


def uniform(master, handheld=False):
    """Vertex alpha distinguishes cloth from steel, including on mixed meshes."""
    vertex = MEL.create_material_expression(master, ue.MaterialExpressionVertexColor, -910, -400)
    metal = MEL.create_material_expression(master, ue.MaterialExpressionOneMinus, -700, -400)
    finish = MEL.create_material_expression(master, ue.MaterialExpressionLinearInterpolate, -480, -400)
    finish.set_editor_property("const_a", 1.)
    finish.set_editor_property("const_b", .42)
    if not (MEL.connect_material_expressions(vertex, "A", metal, "")
            and MEL.connect_material_expressions(metal, "", finish, "Alpha")
            and MEL.connect_material_property(metal, "", ue.MaterialProperty.MP_METALLIC)):
        raise RuntimeError("Missing harness metal mask")
    if handheld:
        finish.set_editor_property("const_a", .76)
        finish.set_editor_property("const_b", .32)
        if not (MEL.connect_material_property(vertex, "", ue.MaterialProperty.MP_BASE_COLOR)
                and MEL.connect_material_property(finish, "", ue.MaterialProperty.MP_ROUGHNESS)):
            raise RuntimeError("Missing equipment finish")
        return
    master.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
    master.set_editor_property("dither_opacity_mask", True)
    channels = []
    for index in range(5):
        channel = MEL.create_material_expression(
            master, ue.MaterialExpressionPerInstanceCustomData, -1000, index * 180
        )
        channel.set_editor_property("data_index", index)
        channels.append(channel)
    colour = channels[0]
    for channel in channels[1:3]:
        join = MEL.create_material_expression(master, ue.MaterialExpressionAppendVector, -750, 0)
        if not MEL.connect_material_expressions(
            colour, "", join, "A"
        ) or not MEL.connect_material_expressions(channel, "", join, "B"):
            raise RuntimeError("Incomplete uniform colour")
        colour = join
    for value, prop in (
        (colour, ue.MaterialProperty.MP_BASE_COLOR),
        (channels[3], ue.MaterialProperty.MP_ROUGHNESS),
        (channels[4], ue.MaterialProperty.MP_OPACITY_MASK),
    ):
        varying = MEL.create_material_expression(master, ue.MaterialExpressionVertexInterpolator, -360, 100)
        if not MEL.connect_material_expressions(value, "", varying, ""):
            raise RuntimeError("Could not interpolate uniform data")
        if value != channels[4]:
            product = MEL.create_material_expression(master, ue.MaterialExpressionMultiply, -180, 100)
            surface = vertex if value == colour else finish
            if not (MEL.connect_material_expressions(varying, "", product, "A")
                    and MEL.connect_material_expressions(surface, "", product, "B")):
                raise RuntimeError("Could not modulate equipment")
            varying = product
        if not MEL.connect_material_property(varying, "", prop):
            raise RuntimeError("Could not connect uniform instance data")


def raider_finish(master):
    """Reserve vertex alpha zero for the eyes, coals and enchanted fittings."""
    uniform(master, handheld=True)
    master.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
    master.set_editor_property("dither_opacity_mask", True)

    def node(kind, x, y, **props):
        expr = MEL.create_material_expression(master, kind, x, y)
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    fade = node(ue.MaterialExpressionScalarParameter, -340, 80, parameter_name="Veil", default_value=1.)
    vertex = node(ue.MaterialExpressionVertexColor, -1200, 400)
    scale = node(ue.MaterialExpressionMultiply, -980, 510, const_b=12.)
    clamp = node(ue.MaterialExpressionSaturate, -780, 510)
    coals = node(ue.MaterialExpressionOneMinus, -580, 510)
    strength = node(ue.MaterialExpressionMultiply, -390, 510, const_b=4.)
    glow = node(ue.MaterialExpressionMultiply, -180, 380)
    for src, output, dest, pin in (
        (vertex, "A", scale, "A"), (scale, "", clamp, ""), (clamp, "", coals, ""),
        (coals, "", strength, "A"), (vertex, "", glow, "A"), (strength, "", glow, "B")
    ):
        if not MEL.connect_material_expressions(src, output, dest, pin):
            raise RuntimeError("Missing raider emission connection")
    if not (MEL.connect_material_property(fade, "", ue.MaterialProperty.MP_OPACITY_MASK)
            and MEL.connect_material_property(glow, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)):
        raise RuntimeError("Missing raider veil or emission")
