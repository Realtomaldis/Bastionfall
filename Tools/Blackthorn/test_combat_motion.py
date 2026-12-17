import unittest

from combat_motion import exchange, footing, sample
from company_assets import ROLES


class CombatCurves(unittest.TestCase):
    def test_cubic_continues_through_contact_without_overshoot(self):
        for role in ROLES:
            for action, keys in exchange(role, (23,30,-24,-44,0,0,0)).items():
                for (a, left), (b, right) in zip(keys, keys[1:]):
                    for i in range(11):
                        pose = sample(keys, a+(b-a)*i/10)
                        for x, y, value in zip(left, right, pose):
                            self.assertTrue(min(x,y)-1e-6 <= value <= max(x,y)+1e-6, (role, action))
                if action in ('Cut','Reverse','Counter'):
                    f = 21 if action == 'Counter' else 10
                    before, after = sample(keys,f-.01), sample(keys,f+.01)
                    self.assertGreater(abs(after[1]-before[1]), .02, (role, action))

    def test_lead_foot_lands_before_contact_and_returns(self):
        for role in ROLES:
            for action, keys in exchange(role, (23,30,-24,-44,0,0,0)).items():
                end = keys[-1][0]
                for frame in (0, end):
                    self.assertEqual(footing(role, action, frame, end), (0.,)*5)
                if action not in ('Loose','Stagger'):
                    for frame in (8, 9, 10, 11):
                        step, lift, *_ = footing(role, action, frame, end)
                        self.assertGreater(step, 0)
                        self.assertAlmostEqual(lift, 0)
