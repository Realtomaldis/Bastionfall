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

    def test_export_uses_only_supported_arguments(self):
        from footman_mapping import export_clip

        class Batch:
            @staticmethod
            def duplicate_and_retarget(items, source, target, rig, search, replace, prefix, suffix, target_path):
                return items, source, target, rig, search, replace, prefix, suffix, target_path

        result = export_clip(Batch, "clip", "bot", "footman", "rig", "/Game/MixamoLocal/Footman2")
        self.assertEqual(result, (["clip"], "bot", "footman", "rig", "Src_", "FM_", "", "",
                                  "/Game/MixamoLocal/Footman2/Clips"))

    def test_mirrored_t_pose_and_upright_grips(self):
        from footman_mapping import local_offset, rotate
        for sign in (-1, 1):
            down = (0, 0, -1)
            out = (0, sign, 0)
            for frame in [(0, 0, 0, 1), (0.5, 0.5, 0.5, 0.5)]:
                inverse = tuple(-x for x in frame[:3]) + (frame[3],)
                arm = local_offset(frame, down, out)
                grip = local_offset(frame, out, down)
                lifted = rotate(arm, rotate(inverse, down))
                upright = rotate(arm, rotate(grip, rotate(inverse, (0, 0, 1))))
                for result, expected in [(lifted, out), (upright, (0, 0, 1))]:
                    for actual, wanted in zip(rotate(frame, result), expected):
                        self.assertAlmostEqual(actual, wanted)

    def test_grip_follows_knuckles_with_rotated_import(self):
        from footman_mapping import compose, grip_axis, rotate, rotation_between, transfer_axis
        for sign in (-1, 1):
            arm = transfer_axis((sign, 0, 0), (1, 0, 0), (0, 1, 0))
            grip = grip_axis((4, 1, 0), arm)
            shoulder = rotation_between((0, 0, -1), arm)
            wrist = rotation_between(rotate(shoulder, (0, 0, 1)), grip)
            blade = rotate(compose(wrist, shoulder), (0, 0, 1))
            self.assertAlmostEqual(blade[0], 1)
            self.assertAlmostEqual(blade[1], 0)
        with self.assertRaises(ValueError):
            grip_axis((0, 2, 0), (0, 1, 0))
