#pragma once
#include <algorithm>
#include <cmath>

namespace Endless
{
	// Keep fractional frames but discard hitch debt so movement cannot burst afterwards.
	inline float SiegeStep(float& Clock, float Delta)
	{
		Clock += Delta;
		if (Clock < .05f) return 0.f;
		const float Step = std::min(.10f, Clock);
		Clock = 0.f;
		return Step;
	}
	enum Kind { Waxbound = 1, Wisp, Warden };
	struct Stats { int Health, Damage, Reach, Speed; };
	inline Stats Enemy(int Type, int Wave)
	{
		Stats S = Type == Warden ? Stats{130, 22, 185, 102} :
			Type == Wisp ? Stats{25, 8, 820, 160} : Stats{52, 12, 165, 180};
		S.Health += (Wave - 1) * S.Health / 7;
		S.Damage += (Wave - 1) / 2;
		return S;
	}
	// Only the host releases a prepared wave. Repeated presses cannot
	// reset the delay between individual arrivals.
	inline bool ReleaseWave(bool& Preparing, bool Host, int Wave, int Health)
	{
		if (!Host || !Preparing || Wave <= 0 || Health <= 0) return false;
		Preparing = false;
		return true;
	}

	inline int Count(int Wave) { return 4 + 2 * (Wave - 1); }
	inline int Reward(int Wave) { return 150 + 10*(Wave-1); }
	inline int HomeIndex(int Index, int Roads) { return Index % Roads; }
	inline int Fronts(int Wave) { return Wave <= 2 ? 1 : Wave <= 4 ? 2 : Wave <= 6 ? 3 : 4; }

	// Shuffle the road order once. Open each selected front on a separate
	// spawn tick, then draw reinforcements independently from those roads.
	template<class Roll, class Emit>
	void Schedule(int Wave, Roll Pick, Emit Add)
	{
		int Order[] = {0,1,2,3};
		for (int I=3; I>0; --I) std::swap(Order[I],Order[Pick(I+1)]);
		const int Active = Fronts(Wave);
		for (int I=0; I<Count(Wave); ++I)
			Add(Order[I<Active ? I : Pick(Active)]);
	}

	constexpr int LineCapacity = 19;
	struct Front
	{
		bool Pending = false;
		int Living = 0, Assigned = 0, Feet = 0, Bows = 0;
		double Nearest = 1.e6, Caster = 1.e6;
	};

	inline int Support(const Front (&Lines)[4], int Home)
	{
		if (Lines[Home].Pending || Lines[Home].Living) return Home;
		int Best = Home;
		double Score = -1.;
		for (int I=0; I<4; ++I)
		{
			const auto& F = Lines[I];
			if (!F.Living || F.Assigned >= LineCapacity) continue;
			const double Need = (F.Living + (F.Nearest < 2700. ? 4. : 0.))/(1.+F.Assigned);
			if (Need > Score) { Best = I; Score = Need; }
		}
		return Best;
	}

	constexpr int BowReach = 1250;

	inline bool ExposedCaster(const Front& F)
	{
		// Include a shooter standing just beyond the last walkable formation row.
		return F.Caster <= 2600 + Enemy(Wisp,1).Reach && F.Nearest >= F.Caster-185.;
	}

	inline int FrontDepth(const Front& F)
	{
		if (!ExposedCaster(F)) return 1700;
		return std::clamp(int(std::round((F.Caster-100.)/50.))*50,1700,2600);
	}

	inline int BowPost(const Front& F, int Home)
	{
		if (F.Nearest < Home+340.) return std::max(950,Home-150);
		if (!ExposedCaster(F)) return Home;
		// Leave room for lateral separation and a short fallback by the shooter.
		const int SupportDepth = int(std::ceil((F.Caster-BowReach+200.)/50.))*50;
		return std::max(Home,std::min(FrontDepth(F)-300,SupportDepth));
	}

	inline int Role(int Wave, int Index)
	{
		if (Wave >= 3 && Index % (Wave >= 7 ? 4 : 6) == 3) return Warden;
		return Wave >= 2 && Index % 3 == 1 ? Wisp : Waxbound;
	}
	struct Post { int Lane, Depth, Across; };
	inline Post Formation(Front& Line, int Road, bool Archer)
	{
		// Excess troops wait off the road until a place opens up.
		if (Line.Bows + Line.Feet >= LineCapacity) return {Road,0,0};
		const int Seat = Archer ? Line.Bows++ : Line.Feet++;
		// Leave a centre aisle behind the shield front. Late arrivals
		// can reach their posts without pushing through stationary ranks.
		if (Line.Assigned > 10)
		{
			const int File = Archer ? std::min(LineCapacity,Line.Assigned)-1-Seat : Seat;
			if (!File) return {Road,2500,0};
			return {Road,2500-150*((File-1)/2),File%2 ? -150 : 150};
		}
		const int Row = Seat / 3;
		const int Columns[] = {0,-150,150};
		return {Road, Archer ? 1100+150*Row : FrontDepth(Line)-150*Row, Columns[Seat%3]};
	}

	// A late reinforcement on this road can draw attackers back from the wall.
	inline bool CanIntercept(double Depth, double Across, double Wall, double Distance)
	{
		return Depth >= Wall+100. && Depth <= 1800. && std::abs(Across) <= 155. && Distance <= 1500.;
	}

	inline double Weave(double Distance, double Phase)
	{
		// Ease into the road from the thicket and straighten before the line.
		const double T = std::clamp(std::min(7380.-Distance,Distance-1900.)/600.,0.,1.);
		return T*T*(3.-2.*T)*(96.*std::sin(Distance*.005+Phase)
			+ 35.*std::sin(Distance*.0083+2.7*Phase));
	}

	inline double SlopeOffset(double ActorX, double RenderX)
	{
		auto Rise = [](double X) { return std::clamp((-X-1800.)*.1,0.,400.); };
		return Rise(RenderX)-Rise(ActorX);
	}

	inline double Height(int Lane, double Distance)
	{
		if (Lane == 2) return std::clamp((Distance - 1800.) * .1, 0., 400.);
		return Lane == 1 && Distance >= 2400 && Distance <= 3400 ? 9. : 0.;
	}
}
