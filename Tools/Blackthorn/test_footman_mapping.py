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
        self.assertEqual(selected['Strike0'], clips[6])
        self.assertNotIn('Strike1', selected)
        self.assertNotIn(clips[10], selected.values())
        with self.assertRaises(ValueError):
            actions(clips[1:])

    def test_excluded_slashes(self):
        from footman_actions import actions, player_actions, enemy_actions
        labels = ['idle', 'slash', 'walk', 'slash__3_', 'run', 'impact', 'attack', 'block',
                  'crouch_idle', 'crouch_block', 'death', 'slash__5_', 'block_idle']
        allowed = [f'FM_V2_FK_{i:03}_{name}' for i, name in enumerate(labels, 1)]
        excluded = ['FM_V2_FK_045_slash__2_', 'FM_V2_FK_047_slash__4_',
                    'FM_V2_FK_017_Sword_and_Shield_Slash_02', 'FM_V2_FK_019_slash (4)']
        clips = allowed + excluded
        for table in (actions(clips), player_actions(clips), enemy_actions('Waxbound', clips),
                      enemy_actions('Warden', clips)):
            self.assertTrue(set(excluded).isdisjoint(table.values()))
        self.assertEqual({name for name in player_actions(clips).values() if 'slash' in name},
                         {allowed[1], allowed[3], allowed[11]})

    def test_standing_troop_attacks(self):
        from footman_actions import actions, enemy_actions
        labels = ['idle', 'walk', 'run', 'impact', 'block', 'attack', 'attack__2_', 'attack__3_',
                  'attack__4_', 'crouch_idle', 'crouch_block', 'death', 'slash', 'slash__3_', 'slash__5_']
        clips = [f'FM_V2_FK_{i:03}_{name}' for i, name in enumerate(labels, 1)]
        kits = [actions(reversed(clips)), enemy_actions('Waxbound', clips), enemy_actions('Warden', clips)]
        self.assertEqual(len({kit['Cut'] for kit in kits}), 3)
        for kit in kits:
            self.assertEqual([kit[key] for key in ('Cut', 'Reverse', 'Counter')],
                             [kit[f'Strike{i}'] for i in range(3)])
            self.assertEqual({kit[f'Strike{i}'] for i in range(3)}, set(clips[6:9]))
            self.assertFalse(any('slash' in name for name in kit.values()))
            self.assertEqual(kit['Guard'], clips[4])
        with self.assertRaisesRegex(ValueError, 'Attack'):
            actions(clips[:6] + clips[9:])

    def test_player_pack(self):
        from footman_actions import player_actions
        labels = ['idle', 'walk', 'run', 'impact', 'block', 'attack', 'attack__2_',
                  'slash', 'crouch_idle', 'block_idle', 'slash__2_', 'jump__2_']
        clips = [f'FM_V2_FK_{i:03}_{name}' for i, name in enumerate(labels, 1)]
        table = player_actions(reversed(clips))
        self.assertEqual(table['Hold'], clips[9])
        self.assertEqual(table['Jump'], clips[-1])
        self.assertNotIn(clips[5], table.values())
        self.assertNotIn('Jump', player_actions(clips[:-1]))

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
