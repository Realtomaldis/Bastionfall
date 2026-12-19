"""Check the live resident roster against the generated village and rig exports."""

import re
import subprocess
import tempfile
import unittest
from collections import Counter
from math import hypot
from pathlib import Path

from entrances import PORTALS, inward
from hollow import Hollow
from patrol import half_bounds

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Source/Bastionfall/Blackthorn"


def stands():
    halls = {name: (x, y, yaw) for name, x, y, yaw in PORTALS.values()}
    source = (SOURCE / "VillageResidents.cpp").read_text()
    for model, numbers, shop in re.findall(
        r'\{TEXT\("(\w+)"\), ([\d., -]+?)(?:, TEXT\("([\w ]+)"\))?\}', source
    ):
        x, y, z, _, scale = map(float, numbers.split(","))
        if shop:
            px, py, yaw = halls[shop]
            u, v, _ = inward(yaw)
            x, y = px * 100 + v * x + u * y, py * 100 - u * x + v * y
        yield model, x / 100, y / 100, z / 100, scale, shop


class Residents(unittest.TestCase):
    def test_cast(self):
        cast = Counter(row[0] for row in stands())
        expected = Counter(
            [
                "Priest",
                "Smith",
                "Merchant",
                "Armorer",
                "LaborerA",
                "LaborerB",
                "LaborerC",
                "FarmerA",
                "FarmerB",
                "FarmerA",
            ]
        )
        expected.update(["VillagerA", "VillagerB", "VillagerC"] * 2)
        self.assertEqual(cast, expected)
        self.assertEqual(
            {shop: model for model, *_, shop in stands() if shop},
            {"Chapel": "Priest", "Blacksmith": "Smith", "Barracks": "Armorer", "Food shop": "Merchant"},
        )
        files = list((ROOT / "Art/Blackthorn/Residents").glob("BH_*.fbx"))
        self.assertEqual({p.stem[3:] for p in files}, set(cast))
        for path in files:
            with path.open("rb") as f:
                self.assertTrue(f.read(24).startswith(b"Kaydara FBX Binary"))

    def test_stands(self):
        cast = list(stands())
        floors = [0.0] * len(cast)
        for part in Hollow().build().parts:
            x, y, z = part.centre
            a, b, h = half_bounds(part)
            if z + h < 0 or z - h > 2.15 or part.group in ("Scale Guide", "Meadow"):
                continue
            for i, (model, px, py, base, scale, shop) in enumerate(cast):
                d = hypot(max(0, abs(px - x) - a), max(0, abs(py - y) - b))
                if z + h <= 0.13:
                    if d < 0.14:
                        floors[i] = max(floors[i], z + h)
                elif z - h < base + 1.93 * scale:
                    self.assertGreater(d, 0.4 * scale, (model, part))
        for row, floor in zip(cast, floors):
            self.assertAlmostEqual(row[3], floor, delta=0.036, msg=row)

    def test_idle(self):
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "residents"
            subprocess.run(
                [
                    "c++",
                    "-std=c++20",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-I",
                    str(SOURCE),
                    "-x",
                    "c++",
                    "-",
                    "-o",
                    str(binary),
                ],
                check=True,
                text=True,
                input=r"""
#include "ResidentPose.h"
#include <cassert>
int main()
{
    for (int i=0; i<16; ++i)
    for (int f=0; f<600; ++f)
    {
        auto b = HollowResidents::Idle(i, f/30.);
        assert(std::abs(b.Yaw) <= 11.);
        for (const auto& l : b.LegsAndArms)
        {
            assert(l.Ankle.Z == 10.);
            assert(std::abs((l.Knee-l.Ankle).Length()-39) < .25);
            assert(std::abs((l.Elbow-l.Shoulder).Length()-30) < .25);
            assert(std::abs((l.Wrist-l.Elbow).Length()-29) < 1.);
        }
    }
}
""",
            )
            subprocess.run([binary], check=True)

    def test_routines(self):
        from civil_paths import civil_cells
        from entrances import DOORS

        cells = civil_cells(Hollow().build())
        rows = [str(len(cells))]
        rows.extend(f"{100 * x} {100 * y} {100 * z}" for x, y, z in cells)
        locations = (SOURCE / "VillageResidents.cpp").read_text().split("Homes[] = {")[1].split("};")[0]
        homes = iter(re.findall(r'TEXT\("([^"]+)"\)', locations))
        for i, (_, x, y, _, _, shop) in enumerate(stands()):
            site = shop or next(homes)
            _, a, b, yaw = next(p for p in DOORS.values() if p[0] == site)
            u, v, _ = inward(yaw)
            side = 53 if i in (6, 9, 15) else -53
            row = (
                100 * x,
                100 * y,
                100 * a,
                100 * b,
                100 * a - 150 * u,
                100 * b - 150 * v,
                100 * a + 205 * u + side * v,
                100 * b + 205 * v - side * u,
            )
            rows.append(" ".join(map(str, row)))
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "life"
            subprocess.run(
                [
                    "c++",
                    "-std=c++20",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-I",
                    str(SOURCE),
                    str(Path(__file__).with_name("check_residents.cpp")),
                    "-o",
                    str(binary),
                ],
                check=True,
            )
            subprocess.run([binary], input="\n".join(rows), text=True, check=True)
