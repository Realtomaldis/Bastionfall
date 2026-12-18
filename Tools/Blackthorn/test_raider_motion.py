from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from footman_actions import enemy_actions


class RaiderMotionTests(unittest.TestCase):
    def test_attacks_and_falls(self):
        names = ['idle', 'walk', 'run', 'impact', 'block', 'attack', 'attack__2_', 'slash',
                 'crouch_block', 'death', 'death__2_', 'slash__2_', 'attack__3_', 'block__2_']
        clips = [f'FM_V2_FK_{i:03}_{label}' for i, label in enumerate(names, 1)]
        clips.extend(['FM_V2_FK_035_slash__2_', 'FM_V2_FK_036_slash__3_',
                      'FM_V2_FK_039_slash', 'FM_V2_FK_005_attack__4_'])
        fast = enemy_actions('Waxbound', clips)
        heavy = enemy_actions('Warden', clips)
        for table in (fast, heavy):
            self.assertNotIn(clips[5], table.values())
        self.assertNotEqual(fast['Fall'], heavy['Fall'])
        self.assertEqual(fast['Cut'], heavy['Cut'])
        self.assertNotEqual(fast['Guard'], heavy['Guard'])
        with self.assertRaises(ValueError):
            enemy_actions('Warden', clips[:6])

    def test_wisp(self):
        names = ['idle_01', 'aim_walk_forward', 'run_forward', 'aim_overdraw', 'aim_recoil',
                 'death_backward_01', 'react_small_from_headshot']
        clips = [f'FM_V2_FK_{i:03}_standing_{label}' for i, label in enumerate(names)]
        table = enemy_actions('Wisp', clips)
        self.assertEqual(table['Walk'], clips[1])
        self.assertEqual(table['Fall'], clips[5])
        self.assertNotIn('Cut', table)

    @unittest.skipUnless(shutil.which('g++'), 'requires C++ compiler')
    def test_curves(self):
        header = Path(__file__).resolve().parents[2]/'Source/Bastionfall/Blackthorn'
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory)/'raiders'
            subprocess.run(['g++','-std=c++20','-Wall','-Werror','-I',str(header),'-x','c++','-','-o',str(exe)],
                           check=True, text=True, input=r'''
#include "RaiderMotion.h"
#include "RaiderStride.h"
#include <cassert>
#include <initializer_list>
using namespace RaiderMotion;
int main() {
    RaiderStride::Cycle idle;
    for(int i=0; i<=60; ++i) idle.Observe(i,0,0);
    assert(!idle.Backwards() && idle.Rate(61,1.,200.)==1.);
    for(int direction : {-1,1}) for(int phase : {0,17,38}) {
        RaiderStride::Cycle measured, corrected;
        double lead[61], height[61];
        for(int i=0; i<=60; ++i) {
            double t = (i+phase)*6.283185307179586/60;
            lead[i] = 60*std::cos(t);
            height[i] = -direction*20*std::sin(t);
            measured.Observe(i,lead[i],height[i]);
        }
        assert(measured.Backwards()==(direction<0));
        assert(measured.Source(0,61)==measured.Source(60,61));
        assert(lead[measured.Source(0,61)]>59.);
        assert(measured.Rate(61,1.,232.)>measured.Rate(61,1.,100.));
        for(int i=0; i<=60; ++i) {
            int j = measured.Source(i,61);
            assert(j>=0 && j<60);
            corrected.Observe(i,lead[j],height[j]);
        }
        assert(corrected.SignedTravel>0 && !corrected.Backwards());
    }
    for (auto kind : {Kind::Waxbound,Kind::Warden,Kind::Wisp}) {
        for (auto cue : {Move::Idle,Move::Travel,Move::Strike,Move::Flinch,Move::Fall,Move::Aim,Move::Release,Move::Guard}) {
            auto first = Sample(kind,cue,0,1);
            auto last = Sample(kind,cue,1,1);
            if (cue==Move::Fall) assert(last.Lean==0 && last.Knees==0);
            else assert(std::abs(last.Lean-first.Lean)<1e-6 && std::abs(last.Sway-first.Sway)<1e-6);
            for (int i=0;i<=100;++i) {
                auto p = Sample(kind,cue,i*.01,1);
                assert(std::abs(p.Lean)<40 && std::abs(p.Twist)<30 && p.Knees>=0 && p.Knees<=14);
            }
        }
    }
    assert(Sample(Kind::Warden,Move::Strike,.5,1).Shoulder > Sample(Kind::Waxbound,Move::Strike,.5,1).Shoulder);
    assert(Sample(Kind::Wisp,Move::Aim,.5,1).Elbows == 0);
}''')
            subprocess.run([str(exe)], check=True)
