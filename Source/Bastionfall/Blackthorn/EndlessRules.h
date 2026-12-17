#pragma once
#include <algorithm>
#include <cmath>

namespace Endless
{
	enum Kind { Waxbound = 1, Wisp, Warden };
	struct Stats { int Health, Damage, Reach, Speed; };
	inline Stats Enemy(int Type, int Wave)
	{
		Stats S = Type == Warden ? Stats{130, 22, 185, 128} :
			Type == Wisp ? Stats{25, 8, 820, 205} : Stats{52, 12, 165, 232};
		S.Health += (Wave - 1) * S.Health / 7;
		S.Damage += (Wave - 1) / 2;
		return S;
	}
	inline int Count(int Wave) { return 4 + 2 * (Wave - 1); }
	inline int Role(int Wave, int Index)
	{
		if (Wave >= 3 && Index % (Wave >= 7 ? 4 : 6) == 3) return Warden;
		return Wave >= 2 && Index % 3 == 1 ? Wisp : Waxbound;
	}
	struct Post { int Lane, Depth, Across; };
	inline Post Formation(int Wave, int ClassIndex, bool Archer)
	{
		// Assign each class in wave order. Fill the centre, then both flanks.
		const int Road = ClassIndex < 8 ? ClassIndex / 2 : ClassIndex % 4;
		const int Seat = ClassIndex < 8 ? ClassIndex % 2 : ClassIndex / 4;
		const int Row = Seat / 3;
		const int Columns[] = {0,-150,150};
		return {(Wave-1+Road)%4, Archer ? 1100+150*Row : 1700-150*Row, Columns[Seat%3]};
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
