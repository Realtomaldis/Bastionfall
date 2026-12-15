#pragma once
#include <algorithm>
#include <cmath>

namespace HollowMelee
{
	struct Move { double Contact, Duration, Reach, Cosine; int Power; };
	inline Move Spec(int Beat)
	{
		switch (Beat)
		{
		case 2: return {.235,.57,236,.44,3};
		case 3: return {.39,.85,258,.72,5};
		default: return {.21,.52,226,.48,3};
		}
	}

	struct State
	{
		double Start = -10, Raised = -10, NextParry = 0;
		int Beat = 0;
		bool Pending = false, Buffered = false, Guard = false, Perfect = false;

		bool Busy(double Now) const { return Beat && Now < Start + Spec(Beat).Duration; }
		void Block(bool Held, double Now)
		{
			if (Held && !Guard && !Busy(Now))
			{
				Raised = Now;
				Perfect = Now >= NextParry;
				NextParry = Now + .72;
			}
			Guard = Held;
		}
		bool Press(double Now)
		{
			if (Guard) return false;
			if (Busy(Now) || Pending)
			{
				if (Beat < 3 && Now >= Start + .11) Buffered = true;
				return false;
			}
			Beat = Beat < 3 && Now < Start + Spec(Beat).Duration + .34 ? Beat+1 : 1;
			Start = Now;
			Buffered = false;
			Pending = true;
			return true;
		}
		bool Contact(double Now)
		{
			if (!Pending || Now < Start + Spec(Beat).Contact) return false;
			Pending = false;
			return Now <= Start + Spec(Beat).Duration;
		}
		int Defend(double Now, double Facing, bool Ranged)
		{
			if (!Guard || Busy(Now) || Facing < .36) return 0;
			if (!Ranged && Perfect && Now-Raised <= .20)
			{
				Perfect = false;
				return 2;
			}
			return 1;
		}
	};
	inline double Ease(double X)
	{
		X = std::clamp(X,0.,1.);
		return X*X*(3.-2.*X);
	}
	// Time the middle of the sweep to the authoritative contact frame.
	struct Pose { double Draw, Cut, Extend, Lift; };
	inline Pose Sample(int Beat, double Age)
	{
		const auto M = Spec(Beat);
		const double Width = Beat == 3 ? .15 : .105;
		const double Sweep = Ease(.5+.5*(Age-M.Contact)/Width);
		const double Return = 1-Ease((Age-M.Contact-Width)/(M.Duration-M.Contact-Width));
		const double Draw = Ease(Age/(M.Contact-Width));
		const double Punch = std::sin(3.14159265*Sweep);
		return {Draw*Return, (Draw-2*Sweep)*Return*(Beat==2 ? -1 : 1),
			Punch, (Beat==3 ? 1. : .35)*(Draw-1.5*Sweep)*Return};
	}
}
