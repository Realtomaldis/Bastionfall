"""Native tests for siege priorities and walkable route validation."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class TacticsTest(unittest.TestCase):
    def test_host_decisions(self):
        include = Path(__file__).resolve().parents[2] / 'Source/Bastionfall/Blackthorn'
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / 'tactics'
            subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-Wshadow','-I',str(include),
                            '-x','c++','-','-o',str(exe)], text=True, check=True, input=r"""
#include "VillageTactics.h"
#include "VillagePaths.h"
#include <cassert>
using namespace HollowTactics;
int main(){
    Endless::Front f[4];
    f[0].Assigned=2; f[0].Pending=true;
    f[1].Assigned=1; f[1].Living=4; f[1].Nearest=1200.;
    assert(Relief(f,0,0)==1);
    f[0].Assigned=1;
    assert(Relief(f,0,1)==0);
    f[0].Pending=false;
    assert(Relief(f,0,0)==1);
    f[1].Living=0;
    assert(Relief(f,0,1)==0);
    auto idle=Defence(140,true,false,false,false,false,52,0,10);
    assert(Defence(250,true,true,false,false,false,25,0,10)<idle);
    assert(Defence(185,false,false,false,true,false,52,0,10)<idle);
    assert(Defence(100,true,true,true,true,true,5,10,10)>idle);
    assert(Assault(Endless::Wisp,410,true,true,0,0,false)<Assault(Endless::Wisp,300,false,false,1,0,false));
    assert(Assault(Endless::Warden,175,false,false,3,0,false)<Assault(Endless::Warden,100,false,false,0,0,false));
    assert(Assault(Endless::Waxbound,155,false,false,0,0,false)<Assault(Endless::Waxbound,110,false,false,2,1,false));
    assert(Interval(true,false,true,4)>Interval(true,false,false,0));
    assert(Recover(99,.1f,false)==100 && Recover(0,.1f,false)>Recover(0,.1f,true));
    for(int i=0;i<1000;++i) assert(std::abs(Lateral(i,2000))<=135 && Lateral(i,600)==0);
    Seats seats;
    int used[5] = {};
    for (int i=0;i<5;++i){
        used[i]=seats.Claim(0,950,[](int d){return d!=1100;});
        assert(used[i]>=950 && used[i]!=1100);
        for(int j=0;j<i;++j) assert(std::abs(used[i]-used[j])>=150);
    }
    assert(Delay(7,1)==3.5 && Delay(7,6)>Delay(7,7));
    int roads[] = {2,1,0,3,2,1,1,3,2,3};
    GroupAssaults(roads,10);
    assert(roads[0]==2 && roads[1]==1 && roads[2]==0 && roads[3]==3);
    assert(roads[5]!=roads[6] && roads[6]==roads[7]);
    HollowPaths::Streets streets;
    streets.Add({0,0},0); streets.Add({50,50},0);
    assert(!streets.Clear({0,0},{50,50},{}));
    streets.Add({0,50},0); streets.Add({50,0},0);
    assert(streets.Clear({0,0},{50,50},{}));
    assert(!streets.Clear({0,0},{50,50},{{100,100}}));
    assert(!streets.Clear({0,0},{500,500},{}));
}
""")
            subprocess.run([exe],check=True)
