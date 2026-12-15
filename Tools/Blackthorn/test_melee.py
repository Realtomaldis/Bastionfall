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
#include <cassert>
int main() {
    using namespace HollowMelee;
    State d;
    double t=0.;
    for(int i=1;i<=3;++i){
        auto m=Spec(i);
        assert(d.Press(t) && d.Beat==i);
        assert(!d.Press(t+.02) && !d.Buffered);
        assert(!d.Press(t+.15) && d.Buffered==(i<3));
        assert(!d.Contact(t+.16));
        assert(d.Contact(t+m.Contact) && !d.Contact(t+m.Contact+.01));
        assert(Sample(i,m.Contact).Extend>.999);
        assert(Sample(i,m.Duration+.001).Draw==0.);
        for(int f=0;f<120;++f){
            auto p=Sample(i,f/120.);
            assert(std::isfinite(p.Cut+p.Lift+p.Draw+p.Extend));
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
