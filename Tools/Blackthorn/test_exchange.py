"""Sample the native duel code and articulated figures without an editor."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class ExchangeTest(unittest.TestCase):
    def test_defence_and_motion(self):
        include = Path(__file__).resolve().parents[2] / "Source/Bastionfall/Blackthorn"
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "exchange"
            subprocess.run(["c++", "-std=c++20", "-I", str(include), "-x", "c++", "-", "-o", str(binary)],
                           check=True, text=True, input=r"""
#include "VillagePose.h"
#include <cassert>
int main() {
    using namespace HollowExchange;
    assert(CanFlinch(Rest,0.) && !CanFlinch(Cut,Contact));
    assert(!CanFlinch(Counter,Reply) && CanFlinch(Deflected,Reply));
    assert(!CanFlinch(Shot,HollowCombat::Release) && CanFlinch(Shot,.5));
    for(int role=0; role<5; ++role){
        bool ranged=role==1 || role==3;
        int outcomes=0;
        for(int roll=0; roll<100; ++roll){
            assert(Response(roll,role==4,ranged,-1)==Rest);
            outcomes |= 1<<Response(roll,role==4,ranged,1);
        }
        assert(outcomes==((1<<Rest)|(1<<Block)|(1<<Parry)));
        for(auto act : {Cut,ReturnCut,Block,Parry,Counter,Shot,Deflected,DeflectedReturn}){
            for(int i=0;i<=144;++i){
                double t=i/120.;
                auto frame=Sample(act,t);
                assert(frame.Ready>=-1e-8 && frame.Ready<=1.000001);
                if (i==144) assert(frame.Ready==0.);
                HollowPose::Draw([](HollowPose::Part p){
                    assert(std::isfinite(p.Centre.Length()+p.Size.Length()+p.Pitch+p.Yaw+p.Roll));
                    assert(p.Size.X>0 && p.Size.Y>0 && p.Size.Z>0);
                },ranged,1,HollowPose::Duty::Wait,t,0,0,0,role==4,false,std::max(0,role-1),t,act);
            }
        }
    }
    assert(Damage(12,Cut,Block)==3 && Damage(12,Cut,Parry)==0);
    assert(Damage(12,Counter,Parry)==18 && Damage(12,Cut,Rest)==12);
    assert(Sample(Block,Contact).Brace==1 && Sample(Parry,Contact).Brace==1);
    assert(Sample(Cut,Contact).ReachOut>.999 && Sample(Counter,Reply).ReachOut>.999);
    assert(Sample(Counter,Contact).Twist==Sample(Parry,Contact).Twist);
    assert(Sample(DeflectedReturn,Contact+.04).Twist==Sample(ReturnCut,Contact+.04).Twist);
}
""")
            subprocess.run([str(binary)], check=True)
