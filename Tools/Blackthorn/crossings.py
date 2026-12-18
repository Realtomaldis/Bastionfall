"""The ford, both timber crossings and the southern escarpment."""

from math import atan2, degrees, hypot, sin
from random import Random
from landscape import inset, track
from wild_meshes import shapes


def terrain_shell(scene, name):
    shape = shapes()[name]
    scene.add("chalk", shape.centre, shape.size, mesh=name, solid=True)


def ford(scene):
    scene.group = "Ford"
    rng = Random(932)
    # Shore slabs stop at 24 and 34. Collision follows a shallow wading bed instead
    # of the animated surface. One can climb out on either side without jumping.
    terrain_shell(scene, "ValeBanks")
    depth, run = 1.04, 2.2
    length = hypot(depth, run)
    scene.add("shale", (0, 29, -depth - 0.55), (156, 10, 1.1), solid=True)
    scene.add("river", (0, 29, -0.45), (156, 10, 0.22), mesh="Stream")
    for side in (-1, 1):
        scene.add(
            "silt",
            (0, 29 + side * (5 - run / 2 + 0.4 * depth / length), -depth / 2 - 0.4 * run / length),
            (156, length, 0.8),
            roll=-side * degrees(atan2(depth, run)),
            solid=True,
        )
        for i in range(174):
            x = -73 + 0.84 * i + rng.uniform(-0.14, 0.14)
            if abs(x) < 4.32 or abs(x - 27) < 2.42:
                continue
            d = rng.uniform(-0.18, 1.42)
            y = 29 + side * (5 - d - inset(x, side))
            r = rng.uniform(0.41, 1.28)
            z = -0.04 - depth / run * max(d, 0)
            scene.add(
                rng.choice(("shale", "shale", "lichen")),
                (x, y, z),
                (1.08 * r, 0.74 * r, 0.68 * r),
                mesh="Boulder",
                yaw=rng.uniform(-38, 38),
            )
            if rng.random() < 0.61:
                h = rng.uniform(0.54, 1.31)
                v = rng.uniform(0.03, 0.94)
                scene.add(
                    "rush",
                    (x + 0.29, 29 + side * (5 - v - inset(x, side)), 0.48 * h - depth / run * v - 0.04),
                    (0.61, 0.48, h),
                    mesh="Reeds",
                    yaw=i * 63,
                )

    # Break straight bank reflections with water-worn outcrops and paired wakes.
    rock = Random(195)
    for side in (-1, 1):
        for j in range(28):
            x = -70 + j * 5.1 + rock.uniform(-1, 1)
            if abs(x) < 5 or abs(x - 27) < 3:
                continue
            y = 29 + side * (rock.uniform(2.45, 3.62) - inset(x, side))
            for i in range(4):
                u, v = x + rock.uniform(-1, 1), y + rock.uniform(-0.53, 0.53)
                r = rock.uniform(0.46, 1.4)
                scene.add(
                    "lichen" if i == 0 else "shale",
                    (u, v, -0.54),
                    (r, 0.88 * r, 0.91 * r),
                    mesh="Crag",
                    yaw=i * 47,
                )
                if r > 0.7:
                    for sign in (-1, 1):
                        scene.add(
                            "foam",
                            (u - 0.36 * r, v + sign * 0.38 * r, -0.315),
                            (0.93 * r, 0.085, 0.024),
                            mesh="Ripple",
                            yaw=sign * 19,
                        )

        for i in range(114):
            x = i * 1.26 - 71 + rock.uniform(-0.46, 0.46)
            if abs(x) < 4.5 or abs(x - 27) < 2.45:
                continue
            y = 29 + side * (rock.uniform(4.71, 5.12) - inset(x, side))
            scene.add(
                "lichen",
                (x, y, -0.11),
                (rock.uniform(1, 2.6), rock.uniform(0.65, 1.3), 0.42),
                mesh="Boulder",
                yaw=rock.randrange(-20, 21),
            )
            if i % 3:
                scene.add("grass", (x + 0.18, y, 0.17), (1.7, 1.16, 0.65), mesh="Grass", yaw=i * 53)
            else:
                scene.add("fern", (x, y, 0.19), (1.19, 0.98, 0.57), mesh="Bracken", yaw=i * 51)

    # The tips sink beneath the surface as the current loops. Shorter eddies form
    # downstream of each brace and in the shallows.
    for i in range(198):
        x, y = rng.uniform(-73, 73), rng.uniform(24.89, 33.11)
        if abs(y-29) > 4.1-inset(x, 1 if y>29 else -1):
            continue
        scene.add(
            "foam",
            (x, y, -0.316),
            (rng.uniform(0.23, 1.14), rng.uniform(0.04, 0.16), 0.018),
            yaw=rng.uniform(-7, 7),
            mesh="Ripple",
        )
    for x, w in ((0, 6.8), (27, 2.6)):
        for i in range(5):
            for sign in (-1, 1):
                scene.add(
                    "foam",
                    (x - w / 2 - 1.02, 25 + i * 2 + sign * 0.21, -0.312),
                    (1.37, 0.11, 0.021),
                    yaw=sign * 16,
                    mesh="Ripple",
                )


def bridge_fittings(scene, x, w):
    for side in (-1, 1):
        u = x + side * (w / 2 - 0.09)
        # An arched cap rises above the unchanged walkable span.
        outer = u + side * 0.14

        def cap(t, outer=outer):
            return (outer, 24 + t, 1.04 + 0.45 * (1 - ((t - 5) / 5) ** 2))

        for j in range(10):
            scene.beam("oak", cap(j), cap(j + 1), 0.16)
            scene.beam("timber", (outer, 24 + j, 0.85), cap(j + 0.5), 0.084)
        for v in (26, 32):
            face = outer + side * 0.14
            scene.add("banner", (face, v, 0.715), (0.08, 0.74, 1.12))
            scene.add("banner", (face, v, 0.17), (0.059, 0.52, 0.52), roll=45)
            scene.add("brass", (face + side * 0.062, v, 0.76), (0.06, 0.35, 0.35), roll=45)
            scene.add("banner", (face + side * 0.103, v, 0.76), (0.035, 0.23, 0.23), roll=45)
            scene.add("oak", (face, v, 1.27), (0.15, 1.07, 0.13))
        for end in (24, 34):
            for row in range(4):
                for j in (-1, 1):
                    scene.add(
                        "stone",
                        (u + side * 0.13, end + j * 0.31, -0.66 + row * 0.27),
                        (0.77 - row * 0.06, 0.6, 0.265),
                        mesh="Ashlar",
                    )
            scene.add(
                "grass",
                (u + side * 0.46, end, -0.02),
                (0.35, 1.01, 0.57),
                mesh="Ivy",
                yaw=180 if side < 0 else 0,
            )
        for i in range(6):
            y = 24 + i * 2
            scene.add("oak", (u, y, 1.21), (0.31, 0.33, 0.089))
            scene.add("brass", (u, y, 1.286), (0.104, 0.104, 0.082), mesh="Cylinder")
            for z in (0.29, 0.368):
                scene.add("reed", (u, y, z), (0.304, 0.322, 0.061))
            for off in (-0.089, 0.089):
                scene.add("iron", (u + side * 0.153, y + off, 0.865), (0.075, 0.079, 0.079), mesh="Sphere")
        for y in (24, 34):
            scene.add("timber", (u, y, 1.71), (0.165, 0.176, 1.06))
            scene.add("oak", (u + side * 0.29, y, 2.25), (0.794, 0.12, 0.129))
            scene.beam("bark", (u, y, 1.86), (u + side * 0.36, y, 2.21), 0.095)
            scene.lantern(u + side * 0.55, y, 1.799, 3.77)
        for i in range(26):
            scene.add("iron", (u - side * 0.26, 24 + i * 0.4, 0.105), (0.067, 0.067, 0.035), mesh="Cylinder")


def rise(scene, height):
    scene.group = "South Rise"
    rng = Random(887)
    pitch = -degrees(atan2(height, 40))
    length = hypot(40, height)
    # Rotate the entire solid core about the walking surface. The old thin ramp
    # left a 2.9 metre void at the high end. Sink the lower face below grade.
    scene.add(
        "rock",
        (-38 - 2.3 * height / length, 0, height * 0.5 - 2.3 * 40 / length),
        (length, 7, 4.6),
        pitch=pitch,
        solid=True,
    )
    scene.add("rock", (-67, 0, height / 2), (18, 7, height), solid=True)
    terrain_shell(scene, "ValeHill")
    for side in (-1, 1):
        for i in range(112):
            x = -18.32 - i*.5
            z = min(height, (-x-18)*.1)
            mid = track(x)
            slope = pitch if x > -58 else 0
            if rng.random() < .68:
                scene.add("grass", (x, mid+side*rng.uniform(3.36,3.94), z+.15),
                          (.82,.73,rng.uniform(.37,.68)), mesh="Grass",yaw=rng.randrange(360))
            if rng.random() < .13:
                r = rng.uniform(.39,1.29)
                scene.add("lichen", (x,mid+side*4.18,z-.16), (1.36*r,r,.89*r),
                          mesh="Boulder", yaw=rng.randrange(180))
            for j in range(6):
                if rng.random() < .14 + .006*i: continue
                y = mid+side*(.24+.5*j+.035*sin(x+j))
                scene.add(rng.choice(("rock","grit","cobble")), (x,y,z+.041),
                          (rng.uniform(.33,.426),rng.uniform(.34,.406),.078),
                          mesh="Sett", pitch=slope, yaw=rng.uniform(-4,4))
    for i in range(-2, 3):
        scene.add("shale", (-75.2, i * 2.75, 4.03), (4.61, 4.88, 4.8 + sin(i)), mesh="Crag", yaw=i * 28)
    scene.add("rock", (-75.2, 0, 4.67), (1.7, 13.4, 1.6), solid=True)
