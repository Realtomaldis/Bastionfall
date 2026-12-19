#include "ResidentLife.h"
#include "ResidentPose.h"
#include <cassert>
#include <iostream>

using namespace HollowResidents;

int main()
{
	Village V;
	int N;
	std::cin>>N;
	Point P;
	float Height;
	while (N--)
	{
		std::cin>>P.X>>P.Y>>Height;
		V.Paths.Add(P,Height);
		V.Places.push_back(P);
	}
	Citizen C;
	while (std::cin>>C.Position.X>>C.Position.Y>>C.Threshold.X>>C.Threshold.Y
		>>C.Porch.X>>C.Porch.Y>>C.Home.X>>C.Home.Y)
	{
		C.Shop=C.Inside=V.People.size()<4;
		if (C.Shop) C.Home=C.Position;
		Point Porch=V.Nearest(C.Porch);
		assert(Gap(Porch,C.Porch)<40.);
		C.Porch=Porch;
		C.Work=V.Nearest(C.Position);
		if (!C.Shop) C.Position=C.Work;
		C.Wait=.4+V.People.size()*.35;
		V.People.push_back(C);
	}
	assert(V.People.size()==16);
	// Interrupt a return just inside a shared doorway.
	{
		Village Early=V;
		auto& A=Early.People[6];
		A.Position=Offset(A.Threshold,Towards(A.Threshold,A.Home),90.);
		A.Alarm=true;
		Early.Step(.025,720,false,{});
		assert(A.Route.size()>=2 && Gap(A.Route.back(),A.Threshold)<1.);
	}
	double Travel[16]{};
	for (int Frame=0; Frame<16000; ++Frame)
	{
		const int Time=Frame%4000;
		const bool Siege=Time>=1800 && Time<3000;
		// Intercept a morning trip, an afternoon trip and a night at home.
		const int Minute=Frame>=12000 ? 1400 : 540+Frame/4000*260;
		Point Before[16];
		for (int I=0; I<16; ++I) Before[I]=V.People[I].Position;
		V.Step(.025,Minute,Siege,{{580.,-940.}});
		for (int I=0; I<16; ++I)
		{
			const auto& A=V.People[I];
			const double Step=Gap(A.Position,Before[I]);
			Travel[I]+=Step;
			assert(Step<=10.26);
			if (Time==2999 || (Frame==15999 && !A.Shop)) assert(A.Inside);
			if (A.Shop) assert(Gap(A.Position,A.Threshold)<550.);
			const auto B=Animate(I,Frame*.025,Travel[I]/170.,A.Speed,0.);
			for (auto& L:B.LegsAndArms)
				assert(L.Ankle.Z>=10. && std::isfinite(L.Elbow.Length()+L.Knee.Length()));
		}
	}
	for (double D:Travel) assert(D>600.);
}
