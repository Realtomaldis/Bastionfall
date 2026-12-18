"""Host timing, contact, pose and bounded effects rules used by Endless."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class EncounterTest(unittest.TestCase):
    def test_encounter(self):
        include = Path(__file__).resolve().parents[2] / 'Source/Bastionfall/Blackthorn'
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / 'encounter'
            subprocess.run(['c++','-Wall','-Wextra','-Werror','-std=c++20','-I',str(include),
                            '-x','c++','-','-o',str(binary)], check=True, text=True, input=r"""
#include "VillageMelee.h"
#include "VillagePose.h"
#include "EndlessRules.h"
#include <cassert>
#include <vector>
int main()
{
    using namespace HollowCombat;
    for (int step=0; step<50; ++step)
    {
        HollowMelee::State duel;
        for (int i=0; i<3; ++i)
        {
            const double start = .7*i;
            assert(duel.Press(start));
            auto move = HollowMelee::Spec(duel.Beat);
            assert(!InArc(move.Reach+.1,1,move.Reach,move.Cosine));
            assert(!InArc(30,-1,move.Reach,move.Cosine));
            assert(InArc(move.Reach,move.Cosine,move.Reach,move.Cosine));
            int hits=0;
            for (double t=start+step*.001; t<start+.7; t+=.05)
                hits += duel.Contact(t);
            assert(hits==1);
        }
    }
    HollowMelee::State d;
    assert(d.Press(0.) && !d.Press(.16) && d.Buffered);
    d.Block(true,.17);
    assert(!d.Buffered && d.Contact(.22));
    d.Miss(.22);
    assert(d.Contact(.27) && !d.Contact(.28));
    d.Block(false,.54);
    assert(d.Press(.55) && !d.Contact(.98)); // never score during recovery
    assert(Flight(.10)==0 && Flight(Arrival)==1);
    assert(Arc(.5,false)>Arc(.5,true) && Arc(1,false)==0.);
    assert(Spacing(true,true)>Spacing(false,true) && Spacing(false,true)>Spacing(false,false));
    assert(BodySeconds==5.f && BodyOpacity(3.5f)==1.f && BodyOpacity(5.f)==0.f);
    assert(BodyOpacity(4.f)>BodyOpacity(4.5f) && BodyOpacity(4.5f)>0.f);
    assert(BodyLimit>0 && BodyOpacity(1.55f)==1.f && BodyOpacity(BodySeconds)==0.f);
    assert(BodyOpacity(BodySeconds-.75f)==.5f);
    assert(DamageAlpha(0)==1 && DamageAlpha(.6)==.25 && DamageAlpha(1.2)==0);
    for (int q : {0,1,2}) {
        assert(!Available(Impact::StepDust,1500,q,0));
        assert(!Available(Impact::StepDust,200,q,Budget(q)*2/3));
        assert(!Available(Impact::GroundDust,200,q,Budget(q)));
        assert(Available(Impact::GroundDust,200,q,0)>=Available(Impact::StepDust,200,q,0));
    }
    assert(Fall(.36,true)<Fall(.36,false) && Fall(1.2,true)==1.);
    assert(Stagger(.1,true)<Stagger(.1,false));
    for(int type=0;type<5;type++)
    for(auto act:{HollowExchange::Shot,HollowExchange::Cut,HollowExchange::Counter})
    for(int frame=0;frame<=144;frame++)
    {
        const double age=frame/120.;
        HollowPose::V tip{};
        HollowPose::Draw([](HollowPose::Part p){
            assert(p.Form<HollowPose::ShapeCount);
            assert(p.Size.X>0 && p.Size.Y>0 && p.Size.Z>0);
            assert(std::isfinite(p.Centre.Length()+p.Size.Length()+p.Roll+p.Pitch+p.Yaw));
        },type==1||type==3,type+1,HollowPose::Duty::Walk,age,age,1.,0.,3,false,
            std::max(0,type-1),age,act,true,3,-.1,&tip);
        if(frame==38 && act==HollowExchange::Cut) assert(tip.X>100);
    }
    for(int q:{0,1,2})
    {
        assert(!Available(Impact::Heavy,4300,q,0));
        std::vector<float> ages;
        for(int f=0;f<6000;++f)
        {
            for(int i=0;i<32;++i)
                ages.insert(ages.end(),Available(Impact(i%10),150,q,int(ages.size())),0.f);
            assert(int(ages.size())==Budget(q));
            std::erase_if(ages,[](float& t){return !Advance(t,.39f,1.f/60);});
        }
        std::erase_if(ages,[](float& t){return !Advance(t,.39f,.4f);});
        assert(ages.empty());
    }
}
""")
            subprocess.run([str(binary)],check=True)
