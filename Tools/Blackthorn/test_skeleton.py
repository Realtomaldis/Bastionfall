"""Exercise the actual pose solver without loading an Unreal world."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class SkeletonTest(unittest.TestCase):
    def test_motion(self):
        include = Path(__file__).resolve().parents[2] / 'Source/Bastionfall/Blackthorn'
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / 'motion'
            subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror', '-I', str(include),
                            '-x', 'c++', '-', '-o', str(binary)], check=True, text=True, input=r"""
#include "VillageMelee.h"
#include "VillagePose.h"
#include <cassert>

using namespace HollowPose;
using namespace HollowExchange;
Bones pose(int role, Action action, double t, Direction line, double motion=0., double phase=0.)
{
    Bones b;
    Draw([](Part){},role==1 || role==3,0,Duty::Walk,t,phase,motion,0,role==4 ? 3 : 0,
        false,role<2 ? 0 : role-1,t,action,true,0,0,nullptr,&b,line);
    return b;
}

int main()
{
    for (int side : {-1,0,1}) for (int high : {-1,0,1}) for (bool close : {true,false})
    {
        const auto code = Line(side,high,close ? 90. : 155.);
        assert(Flank(code)==side && Elevation(code)==high && bool(code&16)==close);
        Direction d{double(side),double(high),double(close)};
        for (int role=0; role<5; ++role)
        for (Action act : {Cut, ReturnCut, Block, Parry, Counter, Shot, Deflected, DeflectedReturn})
        {
            auto last=pose(role,Rest,0.,d);
            for (int i=0; i<=144; ++i)
            {
                auto b=pose(role,act,i/120.,d);
                assert(std::abs(b.Blade.Length()-1.)<1.e-6);
                assert((b.Blade-last.Blade).Length()<.41);
                assert(std::isfinite(b.Head.Length()+b.Pelvis.Length()+b.Chest.Length()));
                for (int k : {0,1})
                {
                    const auto& a=b.LegsAndArms[k];
                    assert((a.Wrist-last.LegsAndArms[k].Wrist).Length()<9.);
                    assert((a.Elbow-last.LegsAndArms[k].Elbow).Length()<12.);
                    assert((a.Elbow-a.Shoulder).Length()<43.);
                    assert((a.Ankle-a.Knee).Length()<46.);
                }
                last=b;
            }
        }
        for (int beat : {1,2,3})
        {
            const auto t=HollowMelee::Spec(beat).Contact;
            const auto hit=HollowMelee::Sample(beat,t,side,high);
            const auto normal=HollowMelee::Sample(beat,t,side,0);
            assert(std::abs(hit.Z-normal.Z)+std::abs(hit.Pitch-normal.Pitch)<1.e-6);
            assert(HollowMelee::Sample(beat,t*.5,side,1).Z>HollowMelee::Sample(beat,t*.5,side,-1).Z);
        }
    }
    assert(pose(0,Cut,Contact,{0,0,1}).LegsAndArms[1].Wrist.X <
           pose(0,Cut,Contact,{}).LegsAndArms[1].Wrist.X);
    assert(pose(0,Cut,.17,{1}).LegsAndArms[1].Wrist.Y >
           pose(0,ReturnCut,.17,{-1}).LegsAndArms[1].Wrist.Y);
    for (double speed : {150.,500.,800.})
    {
        Direction d;
        d.Run=RunBlend(speed);
        assert(speed/CycleLength(d.Run)<2.5);
        auto plant=[&](double phase) { return pose(0,Rest,0.,d,1.,phase).LegsAndArms[1].Ankle; };
        auto a=plant(0.), b=plant(.2);
        assert(std::abs(a.X-b.X-.2*CycleLength(d.Run))<1.e-6 && a.Z==b.Z);
        assert(plant(.78).Z>a.Z+5.);
    }
}
""")
            subprocess.run([str(binary)], check=True)
