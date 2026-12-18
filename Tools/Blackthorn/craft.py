"""Original carved details in local building coordinates. All decoration is non-blocking."""

from math import cos, sin, tau
from random import Random


def dressed(Shape, tint, kind):
    s = Shape(78)
    # Different silhouettes for clipped slate tails, split reeds and worn ashlar.
    if kind == "Shingle":
        outline = [
            (-0.49, -0.4),
            (-0.34, -0.48),
            (0.29, -0.5),
            (0.49, -0.34),
            (0.5, 0.39),
            (0.33, 0.48),
            (-0.28, 0.5),
            (-0.5, 0.36),
        ]
    else:
        outline = [
            (-0.5, -0.41),
            (-0.38, -0.5),
            (0.42, -0.5),
            (0.5, -0.39),
            (0.5, 0.42),
            (0.41, 0.5),
            (-0.42, 0.5),
            (-0.5, 0.39),
        ]
    if kind == "Sheaf":
        for i in range(6):
            x = (i - 2.5) * 0.17
            s.stem(
                (x, -0.5 + s.rng.random() * 0.05, 0),
                (x, 0.5 - s.rng.random() * 0.05, 0.02),
                0.098,
                0.09,
                s.rng.choice(("fff7dc", "fffefd", "e6d4b5")),
                6,
            )
    else:
        rows = []
        for z, scale, light in ((-0.5, 0.89, 0.51), (-0.37, 1, 0.78), (0.34, 1, 0.97), (0.5, 0.91, 1)):
            if kind == "Hewn" and abs(z) < 0.49:
                continue
            rows.append(
                [
                    s.vertex(
                        (x * scale, y * scale, z + 0.023 * sin(8 * x + 2 * y)),
                        tint("fffdf7", light * (0.96 + 0.04 * sin(x * 5 - y))),
                    )
                    for x, y in outline
                ]
            )
        s.loft(rows)
    return s


def spire(Shape, tint):
    """Split each flared skirt into staggered, individually lipped radial slates."""
    s = Shape(913)
    # Dark sarking closes the underside and the seams between the tiles.
    s.loft(
        [
            [s.vertex((r * cos(i * tau / 32), r * sin(i * tau / 32), z), tint("514e4b")) for i in range(32)]
            for r, z in ((0.96, 0), (0.55, 0.39), (0.21, 0.73), (0.02, 1))
        ]
    )
    for k in range(15):
        f = k / 15
        n = max(7, round(39 * (1 - f)))
        for j in range(n):
            a = tau * (j + 0.5 * (k % 2)) / n
            shade = s.rng.choice(("e1eafa", "fffbef", "c5d4de", "c4c7c5", "f1f8ff"))
            rows = []
            low = f + s.rng.uniform(-0.006, 0.006)
            for z, rim in ((low, 1.0), (low + 0.009, 1.035), (f + 0.084, 0.934)):
                radius = max(0.017, 1 - z) ** 1.13 * rim
                rows.append(
                    [
                        s.vertex(
                            (r * radius * cos(a + u * tau / n), r * radius * sin(a + u * tau / n), z),
                            tint(shade, v),
                        )
                        for u, r, v in (
                            (-0.51, 0.81, 0.42),
                            (-0.49, 1, 0.73),
                            (0, 1.018, 1),
                            (0.49, 1, 0.8),
                            (0.51, 0.81, 0.52),
                        )
                    ]
                )
            s.loft(rows)
    return s


def turned(Shape, tint, bell):
    s = Shape(91)
    profile = (
        [(0, 1), (0.08, 1), (0.15, 0.81), (0.39, 0.63), (0.76, 0.55), (0.9, 0.46), (1, 0.16)]
        if bell
        else [(0, 1), (0.12, 0.99), (0.22, 0.73), (0.74, 0.41), (0.83, 0.46), (1, 0.09)]
    )
    s.loft(
        [
            [
                s.vertex((r * cos(i * tau / 16), r * sin(i * tau / 16), z), tint("fff6da", 0.65 + 0.35 * z))
                for i in range(16)
            ]
            for z, r in profile
        ]
    )
    return s


def flame(Shape, tint):
    s = Shape(231)
    for side in (-1, 0, 1):
        length = 1 if not side else 0.62 + 0.13 * side
        rows = []
        for h, r, bend in ((0, 0.1, 0), (0.25, 0.18, 0.052), (0.65, 0.085, -0.058), (1, 0.008, 0.093)):
            rows.append(
                [
                    s.vertex(
                        (
                            bend + r * cos(i * tau / 7),
                            side * (0.11 + 0.13 * h) + r * sin(i * tau / 7),
                            h * length,
                        ),
                        tint("ffe197", 1 - 0.37 * h),
                    )
                    for i in range(7)
                ]
            )
        s.loft(rows)
    return s


def lattice(Shape):
    s = Shape(532)
    for sign in (-1, 1):
        for i in range(-3, 4):
            a, b = max(0, -i / 4), min(1, 1 - i / 4)
            s.stem((0, a, sign * (a + i / 4)), (0, b, sign * (b + i / 4)), 0.01, 0.01, "fee4c0", 4)
    return s


def garland(Shape, tint):
    s = Shape(891)
    # Pendulous, two-tone sprays of ivy and autumn berries over window sills.
    for j in range(8):
        y = j * 0.13
        length = s.rng.uniform(0.14, 0.61)
        s.stem((0, y, 0), (0.13, y, -length), 0.018, 0.007, "56512a")
        for k in range(6):
            a = k * 2.4 + j
            x = 0.13 * k / 6
            z = -length * k / 6
            hue = s.rng.choice(("919448", "667f37", "43592c", "98a74c", "bc5326"))
            ring = [
                s.vertex((x + 0.08 * cos(a + t), y + 0.095 * sin(a + t), z - 0.025), tint(hue, 0.82))
                for t in (0, 1.6, 3.1, 4.7)
            ]
            top = s.vertex((x, y, z + 0.04), tint(hue, 1.25))
            bot = s.vertex((x + 0.04, y, z - 0.11), tint(hue, 0.48))
            for i in range(4):
                s.faces.extend(((top, ring[i - 1], ring[i]), (bot, ring[i], ring[i - 1])))
        for k in range(3):
            s.stem(
                (0.09, y + 0.03 * k, 0),
                (0.13, y + 0.03 * k, 0.055 + 0.04 * sin(j + k)),
                0.03,
                0.022,
                "ee6534",
            )
    return s


def firewood(Shape, tint):
    """Tapered bark with fluting and concentric cut heartwood on both ends."""
    s = Shape(405)
    rings = []
    for radius, z, colour in (
        (0.23, -0.5, "975332"),
        (0.35, -0.499, "da924f"),
        (0.39, -0.498, "a56132"),
        (0.44, -0.497, "efb872"),
        (0.49, -0.49, "69432c"),
        (0.5, -0.19, "744227"),
        (0.48, 0.24, "63341f"),
        (0.46, 0.49, "754026"),
        (0.42, 0.497, "efbc78"),
        (0.36, 0.498, "ae632e"),
        (0.32, 0.499, "dda060"),
        (0.21, 0.5, "a46132"),
    ):
        row = []
        for i in range(14):
            a = tau * i / 14
            r = radius * (1 + 0.045 * sin(3 * a) + 0.035 * (-1) ** i)
            row.append(
                s.vertex(
                    (r * cos(a) + 0.025 * z, r * sin(a), z + 0.009 * cos(a)),
                    tint(colour, 0.77 + 0.2 * sin(5 * a)),
                )
            )
        rings.append(row)
    s.loft(rings)
    return s


def library(Shape, tint):

    return {
        **{key: dressed(Shape, tint, key) for key in ("Shingle", "Sheaf", "Ashlar", "Hewn")},
        "Spire": spire(Shape, tint),
        "LanternCap": turned(Shape, tint, False),
        "Stream": current(Shape, tint),
        "Pennant": pennant(Shape, tint),
        "Firewood": firewood(Shape, tint),
        **{f"MemorialRow{i}": memorial_row(Shape, tint, i) for i in range(4)},
        "FlameTip": flame(Shape, tint),
        "Bell": turned(Shape, tint, True),
        "Lead": lattice(Shape),
        "Ivy": garland(Shape, tint),
    }


def dress_house(scene, a, b, h, peak, tall):
    rng = Random(scene.group)
    for side in (-1, 1):
        u = side * (a + 0.15)
        # Pegged king post, fan braces and a small diamond attic light.
        for sign in (-1, 1):
            scene.beam("oak", (u, 0, h + 0.09), (u, sign * b * 0.54, h + peak * 0.46), 0.13)
            scene.beam("timber", (u, sign * b * 0.65, h + 0.03), (u, sign * b * 0.65, h + peak * 0.33), 0.105)
        scene.add("oak", (u, 0, h + peak * 0.53), (0.18, 0.76, 0.76), roll=45)
        scene.add("glass", (u + 0.1 * side, 0, h + peak * 0.53), (0.06, 0.48, 0.48), roll=45)
        for z in [1.72, 4.07] if tall else [1.72]:
            scene.add("iron", (side * (a + 0.225), 0, z), (0.022, 1.31, 1.3), mesh="Lead")
            scene.add("oak", (side * (a + 0.26), 0, z - 0.73), (0.44, 1.65, 0.16))
            scene.add(
                "grass",
                (side * (a + 0.42), 0, z - 0.83),
                (0.39, 1.57, rng.uniform(0.49, 0.84)),
                mesh="Ivy",
                yaw=0 if side > 0 else 180,
            )
            for x in (-a * 0.73, a * 0.73):
                scene.add("iron", (x, side * (b + 0.166), z - 0.05), (0.021, 0.94, 1.19), mesh="Lead", yaw=90)
                if rng.random() < 0.55:
                    scene.add(
                        "grass",
                        (x, side * (b + 0.31), z - 0.89),
                        (0.28, 1.16, 0.57),
                        mesh="Ivy",
                        yaw=90 * side,
                    )
        # Foundation courses stop short of the door.
        for row in range(2):
            n = round(b * 2 / 0.69) + row
            for j in range(n):
                scene.add(
                    "stone",
                    (side * (a + 0.056), -b + (j + 0.5) * 2 * b / n, 0.14 + row * 0.28),
                    (0.22, 2 * b / n - 0.01, 0.27),
                    mesh="Ashlar",
                )
    # Project a little weather hood over the upper window, on alternating gables.
    for side in (-1, 1):
        if not tall and side < 0:
            continue
        u = side * (a + 0.39)
        z = 5.13 if tall else 2.78
        for sign in (-1, 1):
            scene.add("oak", (u, sign * 0.52, z), (0.91, 1.18, 0.105), roll=sign * 24)
            scene.beam(
                "timber", (u + side * 0.37, 0, z + 0.24), (u + side * 0.37, sign * 1.07, z - 0.24), 0.092
            )
            scene.beam(
                "oak",
                (side * (a + 0.14), sign * 0.87, z - 0.59),
                (u + side * 0.29, sign * 0.87, z - 0.21),
                0.095,
            )
    # A cross-gable dormer breaks up the broadest slate roofs.
    if scene.group in {"Barracks", "Weavers", "Food shop", "Chandler"}:
        x = a * 0.27
        y = -b * 0.69
        z = h + peak * 0.57 + 0.48
        scene.add("timber", (x, y + 0.64, z - 0.41), (1.64, 1.38, 1.18))
        scene.add("amber", (x, y - 0.073, z - 0.36), (1.06, 0.053, 0.66))
        scene.add("iron", (x, y - 0.113, z - 0.36), (0.026, 1.06, 0.67), mesh="Lead", yaw=90)
        for sign in (-1, 1):
            scene.add("slate", (x + sign * 0.49, y + 0.65, z + 0.36), (1.24, 2.22, 0.18), pitch=-sign * 32)
            scene.beam("oak", (x, y - 0.45, z + 0.7), (x + sign * 1.01, y - 0.45, z + 0.06), 0.15)
            scene.add("oak", (x + sign * 0.69, y - 0.09, z - 0.3), (0.14, 0.18, 1.14))
        for j in range(4):
            scene.add("timber", (x, y + 0.59, z + 0.21 + j * 0.11), (1.32 - 0.32 * j, 1.56 - 0.02 * j, 0.109))


def current(Shape, tint):
    # A continuous shell with shallow crossed wavelets. Section planes run
    # along X, so the top edge is traversed from the east bank to the west.
    s = Shape(841)
    rows = []
    for i in range(161):
        x = i * 156 / 160
        row = [s.vertex((x, y, -0.215), tint("427481")) for y in (-5, 5)]
        for j in range(12, -1, -1):
            y = j * 10 / 12 - 5
            crest = sin(2.4 * x + y * 0.82) + cos(0.6 * x - 2.51 * y)
            row.append(s.vertex((x, y, 0.006 * crest), tint("c1e9fa", 0.84 + 0.075 * crest)))
        rows.append(row)
    s.loft(rows)
    return s


def pennant(Shape, tint):
    s = Shape(19)
    rows = []
    for i in range(25):
        t = i / 24
        x = sin(t * 10) * t * 0.16
        z = 0.08 * sin(t * 8)
        rows.append(
            [
                s.vertex((x + dx, t, z + h * (1 - 0.48 * t)), tint("ffe6c1"))
                for dx, h in ((-0.01, -0.5), (-0.01, 0.5), (0.01, 0.5), (0.01, -0.5))
            ]
        )
    s.loft(rows)
    return s


MEMORIALS = "ALDEN MIRA ROWAN ELLA OREN MAE IVAN WREN LENA EDWIN ARLO NORA".split()

# Lapidary capitals on a 3 by 5 grid, drawn from the viewer's left.
LETTERS = {
    "A": "0401102124 0222", "D": "04001021231404", "E": "20000424 0212",
    "I": "0020 1014 0424", "L": "000424", "M": "0400122024",
    "N": "04002420", "O": "10010314232110", "R": "040010211202 1224",
    "V": "001420", "W": "0004122420",
}


def memorial(Shape, tint, index, name):
    s = Shape(900 + index)
    # Vary the arch from a rounded Roman crown to a pointed lancet.
    rise = (.31, .43, .36)[index % 3]
    outline = [(-.39, .08), (.39, .08), (.39, 1.)]
    for j in range(1, 12):
        a = tau*j/24
        outline.append((.39*cos(a), 1 + rise*sin(a)**(1, 2.3, .65)[index % 3]))
    outline.append((-.39, 1.))

    def slab(profile, layers, centre):
        rows = []
        for x, scale, hue in layers:
            rows.append([s.vertex((x, y*scale, centre+(z-centre)*scale),
                                  tint(hue, s.rng.uniform(.84, 1))) for y, z in profile])
        s.loft(rows)

    slab(outline, [(-.14,.94,"929597"),(-.11,1,"bcbfbc"),(.10,1,"a3aaa9"),
                   (.14,.94,"ebe3cf"),(.145,.89,"aaa590"),(.125,.86,"596066"),
                   (.13,.83,"d1cebf")], .68)
    # Stepped, chamfered plinth with a darker weather line.
    base = [(-.42,0),(.42,0),(.46,.05),(.46,.13),(.38,.21),(-.38,.21),(-.46,.13),(-.46,.05)]
    slab(base, [(-.21,.89,"666e68"),(-.17,1,"93958a"),(.17,1,"adb1a5"),(.21,.89,"777975")], .1)

    def line(y, z, u, v, radius=.009, hue="312b29"):
        s.stem((.136,y,z),(.136,u,v),radius,radius,hue,6)

    for k, ch in enumerate(name):
        for path in LETTERS[ch].split():
            points = [((len(name)-1-2*k)*.057 + (1-int(a))*.035, .79-int(b)*.034)
                      for a,b in zip(path[::2],path[1::2])]
            for p,q in zip(points,points[1:]):
                line(*p,*q)
    # Brass sunburst with a dark stone boss and leaf-shaped rays.
    for j in range(8):
        a = tau*j/8
        length = .145 if j%2 == 0 else .098
        s.stem((.144,.045*cos(a),1.02+.045*sin(a)),
               (.144,length*cos(a),1.02+length*sin(a)),.024,.003,"cfa95c",5)
    s.stem((.128,0,1.02),(.165,0,1.02),.061,.039,"625044",8)
    for sign in (-1,1):
        line(sign*.04,.56,sign*.23,.56,.006,"71624b")
        for j in range(5):
            y = sign*(.05+j*.046)
            z = .32+.006*j*j
            line(y,z,y+sign*.046,z+.006*(2*j+1),.009,"556342")
            for side in (-1,1):
                s.stem((.148,y,z),(.15,y+sign*.041,z+side*.054),
                       .019,.002,"80915c",5)
    return s


def memorial_row(Shape, tint, row):
    """Batch three unique inscriptions together, retaining the three walkable gaps."""
    result = Shape(row)
    for i in range(3):
        marker = memorial(Shape, tint, i, MEMORIALS[3*row+i])
        offset = len(result.points)
        result.points.extend((x, y+3*(1-i), z) for x, y, z in marker.points)
        result.colours.extend(marker.colours)
        result.faces.extend(tuple(v+offset for v in face) for face in marker.faces)
    return result
