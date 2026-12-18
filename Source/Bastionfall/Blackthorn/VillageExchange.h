#pragma once
#include <algorithm>
#include <cmath>

namespace HollowExchange
{
	enum Action : unsigned char { Rest, Cut, ReturnCut, Block, Parry, Counter, Shot, Deflected, DeflectedReturn };
	constexpr double Contact = .32;
	constexpr double Reply = .71;
	constexpr double Reach = 185.;

	// Close for blade contact before committing. The larger damage radius
	// still allows a small step away during an already committed swing.
	inline double Measure(bool Heavy) { return Heavy ? 160. : 142.; }
	inline bool CanAnswer(double Facing, bool Busy, bool Exposed)
	{
		return !Busy && !Exposed && Facing >= .86;
	}
	constexpr double ReceiveUntil = Contact + .39;

	// Only interrupt recovery. The host still owns the action and its hit window.
	inline bool CanFlinch(Action Act, double Age)
	{
		switch (Act)
		{
		case Rest: return true;
		case Counter: return Age >= Reply + .12;
		case Shot: return Age >= .46;
		case Deflected: case DeflectedReturn: return Age >= Contact + .20;
		default: return Age >= Contact + .28;
		}
	}

	// Capture approach before turning to face the target. The low two bits
	// select the approach, the next two the elevation, bit 4 a compact swing.
	inline unsigned char Line(double Side, double Height, double Range)
	{
		return (Side < -.24 ? 1 : Side > .24 ? 2 : 0) |
			(Height < -.16 ? 4 : Height > .16 ? 8 : 0) | (Range < 119. ? 16 : 0);
	}
	inline int Flank(unsigned char Code) { return (Code&2) ? 1 : (Code&1) ? -1 : 0; }
	inline int Elevation(unsigned char Code) { return Flank(Code>>2); }

	inline Action Response(int Roll, bool Heavy, bool Ranged, double Facing)
	{
		if (Facing < -.15) return Rest;
		if (Roll < (Ranged ? 14 : Heavy ? 18 : 27)) return Parry;
		if (Roll < (Heavy ? 70 : Ranged ? 39 : 56)) return Block;
		return Rest;
	}

	inline int Damage(int Base, Action Swing, Action Defence)
	{
		if (Swing == Counter) return Base + (Base+1)/2;
		if (Defence == Parry) return 0;
		return Defence == Block ? std::max(1,Base/4) : Base;
	}

	inline double Ease(double T)
	{
		T = std::clamp(T,0.,1.);
		return T*T*T*(10.+T*(6.*T-15.));
	}

	struct Frame { double Ready, Brace, Twist, ReachOut, Drop, Recoil; };
	inline Frame Sample(Action A, double T)
	{
		if (A == Rest || A == Shot) return {};
		const bool Riposte = A == Counter;
		const bool Cover = A == Parry || A == Block || Riposte;
		const double Hit = Riposte ? Reply : Contact;
		const double Ready = Ease(T/.18)*(1-Ease((T-Hit-.16)/.26));
		const double Brace = Cover ? Ease((T-.035)/.20)*(1-Ease((T-.35)/.22)) : 0.;
		const double Strike = Cover && !Riposte ? 0. : Ease((T-Hit+.16)/.16)*(1-Ease((T-Hit-.025)/.22));
		const double Turn = Ease((T-Hit+.13)/.26);
		const double Twist = (A == ReturnCut || A == DeflectedReturn || Riposte ? -1. : 1.) *
			(1.-2.*Turn)*Ready*(1.-Brace);
		const double Recoil = (A == Deflected || A == DeflectedReturn || Cover) ?
			Ease((T-Contact)/.09)*(1.-Ease((T-Contact-.09)/.18)) : 0.;
		return {Ready,Brace,Twist,Strike,Ready*5+Brace*4,Recoil};
	}
}
