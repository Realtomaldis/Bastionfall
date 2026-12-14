#pragma once
#include <algorithm>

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
	inline double Height(int Lane, double Distance)
	{
		if (Lane == 2) return std::clamp((Distance - 1800.) * .1, 0., 400.);
		return Lane == 1 && Distance >= 2400 && Distance <= 3400 ? 9. : 0.;
	}
}
