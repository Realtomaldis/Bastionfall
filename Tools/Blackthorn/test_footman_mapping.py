from unittest import TestCase
from footman_mapping import sword_clip, resolve


class FootmanMapping(TestCase):
    def test_packs(self):
        self.assertTrue(sword_clip('/Game/MixamoLocal/Batch2/Clip46_sword_and_shield_slash__3_/Take.Take'))
        self.assertFalse(sword_clip('/Game/MixamoLocal/Batch2/Clip22_standing_draw_arrow/Take.Take'))

    def test_matching_chains(self):
        target = 'base pelvis spine chest neck head clavicle_l clavicle_r upper_l hand_l upper_r hand_r thigh_l foot_l thigh_r foot_r'.split()
        source = 'Hips Spine Spine2 Neck Head LeftShoulder RightShoulder LeftArm LeftHand RightArm RightHand LeftUpLeg LeftFoot RightUpLeg RightFoot'.split()
        root, chains = resolve(target, False)
        self.assertEqual(root, 'pelvis')
        for prefix in ('mixamorig:', 'mixamorig_', 'mixamorig', ''):
            hips, mapping = resolve([prefix+n for n in source], True)
            self.assertEqual(hips, prefix+'Hips')
            self.assertEqual([x[0] for x in mapping], [x[0] for x in chains])
            self.assertIn(('RightArm',prefix+'RightArm',prefix+'RightHand'), mapping)
        with self.assertRaises(ValueError):
            resolve(source[:-1], True)

    def test_export_uses_only_supported_arguments(self):
        from footman_mapping import export_clip

        class Batch:
            @staticmethod
            def duplicate_and_retarget(items, source, target, rig, search, replace, prefix, suffix, target_path):
                return items, source, target, rig, search, replace, prefix, suffix, target_path

        result = export_clip(Batch, "clip", "bot", "footman", "rig", "/Game/MixamoLocal/Footman2")
        self.assertEqual(result, (["clip"], "bot", "footman", "rig", "Src_", "FM_", "", "",
                                  "/Game/MixamoLocal/Footman2/Clips"))

    def test_modular_shoulders(self):
        from footman_mapping import chains
        for side, suffix in [('Left', '_l'), ('Right', '_r')]:
            self.assertIn((side+'Shoulder', 'clavicle'+suffix, 'clavicle'+suffix), chains(False))
            self.assertIn((side+'Shoulder', side+'Shoulder', side+'Shoulder'), chains(True))
        self.assertIn(('Head', 'neck', 'head'), chains(False))

    def test_gameplay_selection(self):
        from footman_actions import actions
        labels = ['idle', 'walk', 'run', 'impact', 'block', 'attack', 'attack__2_',
                  'slash', 'crouch_idle', 'block_idle', 'slash__2_', 'impact__2_']
        clips = [f'FM_V2_FK_{i:03}_{name}' for i, name in enumerate(labels, 1)]
        selected = actions(reversed(clips + ['FM_Grip_001_idle']))
        self.assertNotIn(clips[5], selected.values())
        self.assertEqual(selected['Counter'], clips[6])
        self.assertEqual(selected['Kneel'], clips[8])
        self.assertEqual(selected['Rebound'], clips[11])
        self.assertEqual(selected['Strike2'], clips[6])
        with self.assertRaises(ValueError):
            actions(clips[1:])
