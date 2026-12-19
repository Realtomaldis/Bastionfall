"""Exercise the wave schedule and articulated figures without Unreal."""
import pathlib
import subprocess
import tempfile
import unittest


class SiegeTest(unittest.TestCase):
    def test_waves_and_poses(self):
        root = pathlib.Path(__file__).resolve().parents[2]
        with tempfile.TemporaryDirectory() as tmp:
            binary = pathlib.Path(tmp) / "waves"
            subprocess.run(["c++", "-std=c++20", "-I", str(root / "Source/Bastionfall/Blackthorn"),
                            "-x", "c++", "-", "-o", str(binary)], input=r"""
#include "EndlessRules.h"
#include "VillagePose.h"
#include <cassert>
#include <random>
#include <bit>
int main() {
    using namespace Endless;
    float clock=0;
    assert(SiegeStep(clock,1.f)==.10f && SiegeStep(clock,.01f)==0.f);
    for(int fps : {30,60,120}) {
        clock=0; float elapsed=0;
        for(int i=0;i<fps*10;i++) elapsed+=SiegeStep(clock,1.f/fps);
        assert(std::abs(elapsed-10)<.08);
    }
    for(int wave : {1,100}) {
        assert(Enemy(Waxbound,wave).Speed==180);
        assert(Enemy(Wisp,wave).Speed==160);
        assert(Enemy(Warden,wave).Speed==102);
    }
    bool preparing=true;
    assert(!ReleaseWave(preparing,false,1,500) && preparing);
    assert(!ReleaseWave(preparing,true,0,500) && preparing);
    assert(!ReleaseWave(preparing,true,1,0) && preparing);
    for(int wave=1;wave<=100;++wave){
        assert(ReleaseWave(preparing,true,wave,500) && !preparing);
        assert(!ReleaseWave(preparing,true,wave,500));
        preparing=true;
    }
    std::mt19937 rng(123);
    assert(Reward(1)==150 && Reward(2)==160 && Reward(10)==240);
    // Every mix, including an all-archer line beyond the old 42nd slot.
    for(int size=1;size<=96;++size) for(int feet=0;feet<=size;++feet) {
        Front line{};
        line.Assigned=size;
        Post occupied[LineCapacity]{};
        for(int i=0;i<size;++i) {
            Post p=Formation(line,0,i>=feet);
            if(i>=LineCapacity) { assert(!p.Depth); continue; }
            assert(p.Depth>=950 && p.Depth<=2600);
            if(size==16 && i>=feet) assert(2500-p.Depth<BowReach);
            for(int j=0;j<i;++j)
                assert(std::hypot(p.Depth-occupied[j].Depth,p.Across-occupied[j].Across)>=150.);
            occupied[i]=p;
        }
    }
    Front lines[4];
    lines[1].Pending=true;
    lines[2].Living=2;
    assert(Support(lines,1)==1 && Support(lines,0)==2);
    lines[1].Pending=false;
    assert(Support(lines,1)==2);
    lines[2].Living=0;
    assert(Support(lines,1)==1);
    lines[2].Caster=lines[2].Nearest=2510;
    assert(FrontDepth(lines[2])==2400);
    for (int depth : {2510,2701,3000,3420}) {
        lines[2].Caster=lines[2].Nearest=depth;
        int bow=BowPost(lines[2],1100);
        assert(bow<=FrontDepth(lines[2])-300);
        assert(std::hypot(depth-bow,345.)<BowReach);
    }
    lines[2].Nearest=1300;
    assert(BowPost(lines[2],1100)==950);
    lines[2].Nearest=1600;
    assert(BowPost(lines[2],1100)==1100);
    assert(FrontDepth(lines[2])==1700);
    for (int w=1; w<=500; ++w) {
        assert(Count(w)>Count(w-1));
        assert(Reward(w)-Reward(w-1)==10);
        int lanes=0, types=0;
        int total=0;
        Schedule(w,[&](int n){return rng()%n;},[&](int road){
            assert(road>=0 && road<4);
            if(total<Fronts(w)) assert(!(lanes & (1<<road)));
            lanes |= 1<<road;
            ++total;
        });
        assert(total==Count(w) && std::popcount(unsigned(lanes))==std::min(4,(w+1)/2));
        for(int i=0;i<Count(w);++i) {
            types |= 1<<Role(w,i);
        }
        assert(types==(w==1 ? 2 : w==2 ? 6 : 14));
        assert(Enemy(Wisp,w).Health<Enemy(Waxbound,w).Health);
        assert(Enemy(Warden,w).Health>Enemy(Waxbound,w).Health);
    }
    assert(Height(2,5800)==400 && Height(2,1800)==0 && Height(1,2900)==9);
    assert(CanIntercept(1700,150,280,1290));
    assert(CanIntercept(1100,-150,780,220));
    assert(!CanIntercept(1700,800,780,920));
    assert(!CanIntercept(600,0,780,420));
    assert(!CanIntercept(1700,0,280,1600));
    for(int i=0;i<32;++i) {
        double phase=i*.19;
        assert(Weave(7380,phase)==0 && Weave(1900,phase)==0);
        double lo=0,hi=0;
        for(double d=7380;d>500;d-=5) {
            double x=Weave(d,phase);
            lo=std::min(lo,x); hi=std::max(hi,x);
            assert(std::abs(x)<=131 && std::abs(x-Weave(d-5,phase))<6);
            assert(std::abs(Height(2,d)+SlopeOffset(-d,-d-21)-Height(2,d+21))<.001);
        }
        assert(lo<-70 && hi>70);
    }
    for(int type=1;type<=3;++type) for(int frame=0;frame<120;++frame) {
        double t=frame/120.;
        int parts=0;
        HollowPose::Draw([&](HollowPose::Part p){
            assert(std::isfinite(p.Centre.Length()+p.Size.Length()+p.Pitch+p.Yaw+p.Roll));
            assert(p.Size.X>0 && p.Size.Y>0 && p.Size.Z>0);
            ++parts;
        },type==Wisp,2,HollowPose::Duty::Walk,t,t,1.,0.,type==Warden,false,type,t);
        assert(parts>50);
    }
}
""", text=True, check=True)
            subprocess.run([str(binary)], check=True)
