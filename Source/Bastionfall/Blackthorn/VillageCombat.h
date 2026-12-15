#pragma once

#include <algorithm>
#include <cmath>

// Shared clock and presentation rules. No client-provided hit positions.
namespace HollowCombat
{
	enum class Impact : unsigned char { Cut, Armour, Block, Parry, Heavy, Counter, Arrow, Hex, Masonry, Ash };
	constexpr double Release = .18;
	constexpr double Arrival = .46;
	constexpr int Capacity = 128;

	inline double Flight(double Age)
	{
		return std::clamp((Age-Release)/(Arrival-Release),0.,1.);
	}
	inline double Arc(double T, bool Spell)
	{
		return (Spell ? 56. : 148.)*T*(1.-T);
	}
	inline bool InArc(double Distance, double Dot, double Reach, double Cosine)
	{
		return Distance <= Reach && Dot >= Cosine;
	}
	inline double Fall(double Age, bool Heavy)
	{
		const double T = std::clamp(Age/(Heavy ? .88 : .64),0.,1.);
		return T*T*(3.-2.*T);
	}
	inline double Stagger(double Age, bool Heavy)
	{
		const double T = std::clamp(Age/(Heavy ? .32 : .24),0.,1.);
		return (Heavy ? 5. : 12.) * std::sin(T*3.14159265)*(1.-T*T);
	}
	inline int Budget(int Quality)
	{
		return Quality <= 0 ? 0 : Quality == 1 ? 48 : Capacity;
	}
	inline int Count(Impact Kind, double Distance, int Quality)
	{
		if (Quality <= 0 || Distance > 4200.) return 0;
		const int Full = Kind == Impact::Parry || Kind == Impact::Masonry || Kind == Impact::Heavy ? 14 :
			Kind == Impact::Arrow ? 5 : 9;
		return Distance > 2250. ? 3 : Quality == 1 || Distance > 1100. ? Full/2 : Full;
	}
	inline int Available(Impact Kind, double Distance, int Quality, int Used)
	{
		return std::max(0,std::min(Count(Kind,Distance,Quality),Budget(Quality)-Used));
	}
	inline bool Advance(float& Age, float Duration, float Step)
	{
		Age += Step;
		return Age < Duration;
	}
	inline double Spacing(bool Heavy, bool OtherHeavy)
	{
		return 112. + (Heavy ? 19. : 0.) + (OtherHeavy ? 19. : 0.);
	}
}
