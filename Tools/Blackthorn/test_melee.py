"""Exercise the same timing and pose curves used by the host and the local camera."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class MeleeTest(unittest.TestCase):
    def test_combat(self):
        include = Path(__file__).resolve().parents[2] / "Source/Bastionfall/Blackthorn"
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "duel"
            subprocess.run(["c++", "-std=c++20", "-I", str(include), "-x", "c++", "-", "-o", str(binary)],
                           check=True, text=True, input=r"""
#include "VillageMelee.h"
#include "CombatPresentation.h"
#include <cassert>
int main() {
    using namespace HollowMelee;
    using namespace HollowPresentation;
    assert(Impact(-1.) == 0. && Impact(0.) == 0. && Impact(.19) == 0.);
    assert(Impact(.04) == 1. && Impact(.001) < .003);
    // A 20 Hz approach followed by a planted strike. Each render step
    // must advance smoothly, then settle without reversing or overshoot.
    for(int fps : {30,60,90,120,144,240}){
        double root=0., lead=0., offset=0., previous=0.;
        for(int frame=1;frame<=fps*2;++frame){
            double next=10.*std::min(20,frame*20/fps);
            Follow(lead,offset,root-next,1./fps);
            root=next;
            double feet=root+offset;
            assert(feet>=previous-1.e-9 && feet<=root);
            if(frame>fps/2 && frame<=fps){
                double speed=(feet-previous)*fps;
                assert(speed>120. && speed<280.);
            }
            previous=feet;
        }
        assert(std::abs(previous-200.)<1.e-6);
    }
    // Project the shield rim and lower blade into a 78-degree, 16:9 view.
    const double halfWidth=std::tan(39.*3.14159265/180.);
    const double halfHeight=halfWidth*9./16.;
    for(int i=0;i<=100;++i){
        auto shield=ShieldCentre(i*.01);
        assert(shield.Y<0 && -shield.Y+2.<(shield.X-3.)*halfWidth);
        // Only the upper rim should be visible at rest. Guard lifts the centre.
        assert(shield.Z+18.-3.>-(shield.X-3.)*halfHeight);
        if(i==0) assert(shield.Z+20.<-10. && shield.Z<-shield.X*halfHeight);
        if(i==100) assert(shield.Z==-5. && shield.Y==-17.);
        auto grip=Blend(Ready,HighGuard,i*.01);
        double pitch=grip.Pitch*3.14159265/180., yaw=grip.Yaw*3.14159265/180.;
        double x=grip.X+12.*std::cos(pitch)*std::cos(yaw);
        double y=grip.Y+12.*std::cos(pitch)*std::sin(yaw);
        double z=grip.Z+12.*std::sin(pitch);
        assert(y>0 && y<x*halfWidth && std::abs(z)<x*halfHeight);
    }
    for (int beat : {1,2,3}) {
        auto m=Spec(beat);
        assert(BladeContact(m,180,m.Cosine-.03));
        assert(!BladeContact(m,180,m.Cosine-.15));
        assert(!BladeContact(m,m.Reach+1,1) && !BladeContact(m,20,-1));
        assert(Footing(beat,0,false)==1 && Footing(beat,m.Duration,false)==1);
        assert(Footing(beat,m.Contact,false)<.8 && Footing(beat,m.Duration,true)==.68);
        for (int phase=0; phase<100; ++phase) {
            State strike;
            strike.Beat=beat-1;
            strike.Start=-Spec(beat-1).Duration-.1;
            assert(strike.Press(0.) && strike.Beat==beat);
            int hits=0;
            for(double now=phase*.001; now<1.; now+=.1) hits+=strike.Contact(now);
            assert(hits==1);
        }
    }
    assert(AimRank(170,1)<AimRank(145,.5));
    State recovery;
    assert(recovery.Press(0.) && !recovery.Press(.09) && recovery.Buffered);
    assert(recovery.Contact(.22));
    recovery.Block(true,.3);
    assert(!recovery.Buffered && recovery.Defend(.33,1,false)==0);
    assert(recovery.Defend(.36,1,false)==2 && recovery.Defend(.37,1,false)==1);
    recovery.Block(false,.4);
    recovery.Block(true,.41);
    assert(recovery.Defend(.42,1,false)==1);
    State held;
    assert(held.Press(0.));
    held.Block(true,.1);
    assert(held.Contact(.21) && held.Defend(.36,1,false)==1);
    State chain;
    assert(chain.Press(0.) && chain.Contact(.22));
    assert(chain.Press(.91) && chain.Beat==2);
    State d;
    double t=0.;
    for(int i=1;i<=3;++i){
        auto m=Spec(i);
        assert(d.Press(t) && d.Beat==i);
        assert(!d.Press(t+.02) && !d.Buffered);
        assert(!d.Press(t+.15) && d.Buffered==(i<3));
        assert(!d.Contact(t+.16));
        assert(d.Contact(t+m.Contact) && !d.Contact(t+m.Contact+.01));
        const auto mid=Sample(i,m.Contact);
        assert(mid.X > 54);
        const double rad=3.14159265/180;
        assert(std::abs(mid.Y+40*std::cos(mid.Pitch*rad)*std::sin(mid.Yaw*rad))<6);
        assert(std::abs(mid.Z+40*std::sin(mid.Pitch*rad))<6);
        if(i==3) assert(mid.X>70 && m.Cosine>Spec(1).Cosine);
        auto last=Ready;
        for(int f=0;f<=1000;++f){
            const auto current=Sample(i,f*.001);
            assert(std::abs(current.Y-last.Y)<1. && std::abs(current.Yaw-last.Yaw)<2.);
            last=current;
        }
        assert(HighGuard.Z>0 && HighGuard.Pitch<0 && HighGuard.Yaw<0);
        assert(Sample(i,m.Duration+.001).Y == Ready.Y);
        for(int f=0;f<120;++f){
            auto p=Sample(i,f/120.);
            assert(std::isfinite(p.X+p.Y+p.Z+p.Pitch+p.Yaw));
        }
        t+=m.Duration+.001;
    }
    d.Block(true,t);
    assert(!d.Press(t));
    assert(d.Defend(t+.05,-1,false)==0);
    assert(d.Defend(t+.08,1,true)==1);
    assert(d.Defend(t+.1,1,false)==2 && d.Defend(t+.11,1,false)==1);
    d.Block(false,t+.12);
    d.Block(true,t+.13);
    assert(d.Defend(t+.14,1,false)==1);
    d.Block(false,t+.2);
    assert(d.Press(t+1) && d.Beat==1);
}
""")
            subprocess.run([str(binary)], check=True)
