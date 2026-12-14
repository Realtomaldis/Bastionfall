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
int main() {
    using namespace Endless;
    for (int w=1; w<=500; ++w) {
        assert(Count(w)>Count(w-1));
        int lanes=0, types=0;
        for(int i=0;i<Count(w);++i) {
            lanes |= 1<<((w-1+i)%4);
            types |= 1<<Role(w,i);
        }
        assert(lanes==15 && types==(w==1 ? 2 : w==2 ? 6 : 14));
        assert(Enemy(Wisp,w).Health<Enemy(Waxbound,w).Health);
        assert(Enemy(Warden,w).Health>Enemy(Waxbound,w).Health);
    }
    assert(Height(2,5800)==400 && Height(2,1800)==0 && Height(1,2900)==9);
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
