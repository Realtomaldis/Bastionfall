"""Native tests for siege priorities and walkable route validation."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class TacticsTest(unittest.TestCase):
    def test_combat_steering(self):
        include = Path(__file__).resolve().parents[2] / 'Source/Bastionfall/Blackthorn'
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / 'steering'
            subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-Wshadow','-I',str(include),
                            '-x','c++','-','-o',str(exe)], text=True, check=True, input=r"""
#include "VillageTactics.h"
#include <cassert>
using namespace HollowTactics;
int main(){
    int fighters[4] = {};
    Pair<int> duel;
    assert(duel.Claim(fighters) && duel.Claim(fighters));
    assert(duel.Others(fighters)==0);
    assert(duel.Claim(fighters+1) && !duel.Claim(fighters+2));
    assert(duel.Others(fighters+1)==1 && duel.Others(fighters+2)==2);
    assert(Flank(90,30,350)==-125 && Flank(-90,30,350)==125);
    assert(Flank(0,-60,310)<0 && Flank(0,60,310)>0);
    assert(Flank(70,60,155)==0 && ClosingStep(150,142)==0);
    assert(ClosingStep(180,142)==38);
    assert(Steering(1,[](int){return true;})==0);
    assert(Steering(1,[](int a){return a < -40;})==-62);
    assert(Steering(-1,[](int){return false;})==180);
    assert(Turn(179,-179,.05)==181);
    assert(Turn(-179,179,.05)==-181);
    assert(Turn(0,180,.05)==12.25);
    assert(Priority(151,true,0,1)<Priority(130,false,0,.9));
    assert(Priority(151,true,1,1)>Priority(130,false,0,.9));
    assert(Pursuit(true,false)>Endless::Enemy(Endless::Wisp,2).Reach);
    assert(Pursuit(true,false)>Pursuit(false,false));
    assert(Pursuit(false,true)>Pursuit(false,false));
    assert(Crowding(115*115,100*100));
    assert(Crowding(145*145,129*129,131));
    assert(!Crowding(145*145,129*129,112));
    assert(!Crowding(85*85,95*95));
    assert(!Crowding(115*115,112*112));
    for(double dt : {.016,.033,.05,.08,.12}){
        Footwork feet;
        double yaw=171., gap=415., now=0.;
        for (int tick=0; tick<700; ++tick){
            now+=dt;
            double before=yaw;
            yaw=Turn(yaw,0.,dt);
            assert(std::abs(yaw-before)<=245.*std::min(.08,dt)+1.e-6);
            if(std::abs(yaw)>19.) continue;
            double step=feet.Advance(gap-145.,195.,now,dt);
            assert(step>=0 && step<=std::min(.08,dt)*195.+1.e-6);
            gap-=step;
            assert(gap>=145.-1.e-6);
        }
        assert(std::abs(gap-145.)<1.e-6 && feet.Speed==0.);
        feet.Speed=195.;
        assert(feet.Advance(125.,195.,now+1.,.05)<1.31);
    }
}
""")
            subprocess.run([exe],check=True)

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
    f[2].Living=3; f[2].Nearest=3800;
    f[3].Living=1; f[3].Nearest=950;
    assert(Relief(f,0,2)==3);
    f[3].Assigned=4;
    assert(Relief(f,0,2)==2);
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
    // The second and third ranks must stay behind the first as it falls back.
    Seats retreat;
    for(int depth : {1400,1250,1100})
        assert(retreat.Claim(0,1400,[](int){return true;},true)==depth);
    // At sword range, avoid orbiting a blocked opponent.
    assert(Steering(1,[](int a){return a!=0;},false)==180);
    assert(Steering(-1,[](int a){return a==0;},false)==0);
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
    for (int x=-6;x<=6;++x) for(int y=-6;y<=6;++y) streets.Add({x*50.,y*50.},0);
    HollowPaths::Point from{-250.,0.}, to{250.,0.};
    std::vector<HollowPaths::Point> people{{0.,0.}};
    auto path=streets.Smooth(from,streets.Find(from,to,people),people);
    assert(!path.empty() && path.front().X==to.X && path.front().Y==to.Y);
    while(!path.empty()){
        assert(streets.Clear(from,path.back(),people));
        from=path.back();
        path.pop_back();
    }
}
""")
            subprocess.run([exe],check=True)
