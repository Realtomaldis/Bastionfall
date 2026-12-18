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
#include "DuelReview.h"
#include <cassert>
int main() {
    using namespace HollowExchange;
    using namespace HollowDuel;
    assert(Measure(false)<Measure(true) && Measure(true)<Reach);
    assert(ReceiveUntil>Contact+.3 && ReceiveUntil<.8);
    assert(CanAnswer(.97,false,false) && !CanAnswer(.35,false,false));
    assert(!CanAnswer(.99,true,false) && !CanAnswer(.99,false,true));
    Review compact, spin, flip, fall, twist, unwind, shoulderSpin;
    for(int i=0;i<=120;++i){
        double t=i/120.;
        // Facing crosses the +/-180 seam but only twists through 50 degrees.
        compact.Body(std::remainder(155.+50.*t,360.),65.-116.*t,.8);
        compact.Blade(t,110.,(.4-t)*250.,116.,-2.);
        compact.Cover(t,45.,0.,121.+120.*std::abs(t-.35));
        spin.Body(std::remainder(360.*t,360.),0.,1.);
        shoulderSpin.Body(0.,std::remainder(-360.*t,360.),1.);
        unwind.Body(50.*std::sin(6.283185*t),0.,1.);
        flip.Body(0.,0.,std::cos(t*6.283185));
        fall.Body(8.*t,3.*t,1.-t);
        twist.Body(0.,170.*t,1.);
    }
    assert(std::abs(compact.CoverPhase-.35)<.001);
    assert(compact.Strike() && std::abs(compact.Phase-.4)<.001);
    assert(compact.AllowAttack(true,false) && !compact.AllowAttack(true,true));
    assert(compact.AllowAttack(false,true));
    assert(unwind.Safe(false) && !unwind.Compact());
    for(auto bad : {spin,shoulderSpin,unwind,flip,twist,Review{}}){
        bad.Blade(.4,110.,0.,116.,-2.);
        for(bool pinned : {true,false})
            for(bool reverse : {true,false})
                assert(!bad.AllowAttack(pinned,reverse));
    }
    assert(compact.Cost(false)<compact.Cost(true));
    assert(!spin.Safe(false) && !spin.Safe(true) && !flip.Safe(true));
    assert(fall.Safe(true) && !fall.Safe(false) && !twist.Safe(false));
    for(double phase : {.16,.3,.42,.56,.75}){
        for(bool counter : {true,false}){
            double hit=counter ? Reply-Contact : Contact, end=counter ? .80 : .86;
            Timing clock(1.4,phase,hit,end);
            assert(std::abs(clock.Position(hit,hit)-1.4*phase)<1.e-6);
            assert(std::abs(clock.Position(end,hit)-1.4)<1.e-6);
            for(int hz : {30,60,90,144}){
                double pos=0.;
                while(pos<clock.Peak) pos+=clock.Before/hz;
                assert(pos-clock.Peak<=clock.Before/hz+1.e-6);
            }
        }
    }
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
