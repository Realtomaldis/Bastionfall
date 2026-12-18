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

    def test_exact_melee_pack(self):
        from footman_actions import actions, player_actions, enemy_actions
        labels = ['idle', 'walk', 'run', 'impact', 'block', 'attack', 'attack__2_',
                  'slash', 'crouch_idle', 'block_idle', 'slash__2_', 'impact__2_',
                  'jump__2_', 'crouch_block', 'death', 'slash__4_']
        clips = [f'FM_V2_FK_{i:03}_{name}' for i, name in enumerate(labels, 1)]
        expected = dict(Cut='FM_V2_FK_039_slash', Reverse='FM_V2_FK_035_slash__2_',
                        StrikeAlternate='FM_V2_FK_036_slash__3_', Counter='FM_V2_FK_005_attack__4_')
        clips.extend(expected.values())
        footman = actions(reversed(clips))
        player = player_actions(clips)
        fast = enemy_actions('Waxbound', clips)
        heavy = enemy_actions('Warden', clips)
        for kit in (footman, player, fast, heavy):
            self.assertEqual({k:v for k,v in kit.items() if 'slash' in v or 'attack' in v}, expected)
        self.assertEqual(footman['Kneel'], clips[8])
        self.assertEqual(footman['Rebound'], clips[11])
        self.assertEqual(player['Hold'], clips[9])
        self.assertEqual(player['Jump'], clips[12])
        self.assertNotIn('Jump', player_actions([n for n in clips if 'jump' not in n]))
        self.assertEqual(fast['Guard'], clips[13])
        self.assertEqual(heavy['Guard'], clips[4])
        with self.assertRaises(ValueError):
            actions(clips[1:])

    def test_no_attack_substitution(self):
        from footman_actions import pinned_attacks
        names = ['FM V2 FK 035 SLASH 2', 'FM V2 FK 035 SLASH 3', 'FM V2 FK 039 SLASH',
                 'FM V2 FK 005 ATTACK 4']
        self.assertEqual(set(pinned_attacks(names).values()), set(names))
        for missing in names:
            with self.assertRaisesRegex(ValueError, 'Missing'):
                pinned_attacks([n for n in names if n != missing] +
                               ['FM_V2_FK_037_slash__4_', 'FM_V2_FK_006_attack__4_'])
        with self.assertRaisesRegex(ValueError, 'Ambiguous'):
            pinned_attacks(names + ['FM_V2_FK_035_slash__2_'])

    def test_archer_pack(self):
        from footman_actions import archer_actions, archer_label
        labels = ['idle_01', 'walk_forward', 'run_forward', 'aim_overdraw', 'aim_recoil',
                  'react_small_from_front', 'block', 'idle_02_looking']
        clips = []
        for i, label in enumerate(labels):
            path = f'/Game/MixamoLocal/Batch1/Clip{i}_standing_{label}/Take.Take'
            clips.append(f'FM_V2_FK_{i:03}_{archer_label(path)}')
        self.assertIsNone(archer_label('/Clip46_sword_and_shield_block/Take.Take'))
        table = archer_actions(clips)
        self.assertEqual(table['Aim'], clips[3])
        self.assertEqual(table['Loose'], clips[4])
        self.assertEqual(table['Kneel'], clips[6])
        with self.assertRaises(ValueError):
            archer_actions(clips[:4])
