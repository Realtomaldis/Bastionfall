from unittest import TestCase
from footman_mapping import sword_clip, resolve


class FootmanMapping(TestCase):
    def test_packs(self):
        self.assertTrue(sword_clip('/Game/MixamoLocal/Batch2/Clip46_sword_and_shield_slash__3_/Take.Take'))
        self.assertFalse(sword_clip('/Game/MixamoLocal/Batch2/Clip22_standing_draw_arrow/Take.Take'))

    def test_matching_chains(self):
        target = 'base pelvis spine chest head upper_l hand_l upper_r hand_r thigh_l foot_l thigh_r foot_r'.split()
        source = 'Hips Spine Spine2 Head LeftArm LeftHand RightArm RightHand LeftUpLeg LeftFoot RightUpLeg RightFoot'.split()
        root, chains = resolve(target, False)
        self.assertEqual(root, 'pelvis')
        for prefix in ('mixamorig:', 'mixamorig_', 'mixamorig', ''):
            hips, mapping = resolve([prefix+n for n in source], True)
            self.assertEqual(hips, prefix+'Hips')
            self.assertEqual([x[0] for x in mapping], [x[0] for x in chains])
            self.assertIn(('RightArm',prefix+'RightArm',prefix+'RightHand'), mapping)
        with self.assertRaises(ValueError):
            resolve(source[:-1], True)

    def test_export_path_is_separate_from_remap_flag(self):
        from unittest.mock import Mock
        from footman_mapping import export_clip
        operation = Mock()
        export_clip(operation, "clip", "bot", "footman", "rig", "/Game/MixamoLocal/Footman2")
        operation.duplicate_and_retarget.assert_called_once_with(
            ["clip"], "bot", "footman", "rig", "Src_", "FM_", "", "",
            target_path="/Game/MixamoLocal/Footman2/Clips", remap_referenced_assets=False)
