#pragma once

#include <algorithm>
#include <cmath>

// Shared clock and presentation rules. No client-provided hit positions.
namespace HollowCombat
{
	enum class Impact : unsigned char { Cut, Armour, Block, Parry, Heavy, Counter, Arrow, Hex, Masonry, Ash, StepDust, GroundDust };
	constexpr int BodyLimit = 16;
	constexpr float BodySeconds = 5.f;
	inline float BodyOpacity(float Age)
	{
		const float T = std::clamp((BodySeconds-Age)/1.5f,0.f,1.f);
		return T*T*(3.f-2.f*T);
	}
	inline double DamageAlpha(double Age)
	{
		const double T = std::clamp(Age/1.2,0.,1.);
		return (1.-T)*(1.-T);
	}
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
		if (Kind == Impact::StepDust) return Distance > 1400. ? 0 : Quality == 1 ? 1 : 3;
		if (Kind == Impact::GroundDust) return Distance > 1800. ? 0 : Quality == 1 ? 4 : 9;
		const int Full = Kind == Impact::Parry || Kind == Impact::Masonry || Kind == Impact::Heavy ? 14 :
			Kind == Impact::Arrow ? 5 : 9;
		return Distance > 2250. ? 3 : Quality == 1 || Distance > 1100. ? Full/2 : Full;
	}
	inline int Available(Impact Kind, double Distance, int Quality, int Used)
	{
		if (Kind == Impact::StepDust && Used >= Budget(Quality)*2/3) return 0;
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
