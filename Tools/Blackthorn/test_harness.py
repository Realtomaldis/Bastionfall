import re
import unittest
from collections import Counter
from pathlib import Path

from harness import harness


class EquipmentTest(unittest.TestCase):
    def test_slot_order(self):
        header = Path(__file__).resolve().parents[2] / 'Source/Bastionfall/Blackthorn/VillagePose.h'
        slots = header.read_text().split('enum Shape {')[1].split('ShapeCount')[0]
        self.assertEqual(re.findall(r'\w+', slots), ['Ball','Round','Box','Peak',*harness()])

    def test_closed_parts(self):
        for name, mesh in harness().items():
            with self.subTest(name=name):
                self.assertLess(len(mesh.faces), 5000)
                edges = Counter()
                for a,b,c in mesh.faces:
                    edges.update([(a,b),(b,c),(c,a)])
                    u,v,w = (mesh.points[i] for i in (a,b,c))
                    x,y,z = (i-j for i,j in zip(v,u))
                    l,m,n = (i-j for i,j in zip(w,u))
                    self.assertGreater((y*n-z*m)**2+(z*l-x*n)**2+(x*m-y*l)**2,1e-20)
                for (a,b), count in edges.items():
                    self.assertEqual((count,edges[b,a]),(1,1))
                for axis in zip(*mesh.points):
                    self.assertAlmostEqual(min(axis),-.5)
                    self.assertAlmostEqual(max(axis),.5)
                self.assertTrue(all(0 <= v <= 1 for c in mesh.colours for v in c))
