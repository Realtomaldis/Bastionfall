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
		case 3: return {.32,.76,275,.83,5};
		default: return {.21,.52,226,.48,3};
		}
	}

	constexpr double ChainGrace = .42;
	constexpr double ParryWindow = .20;
	inline double GuardReady(int Beat)
	{
		return Spec(Beat).Contact + (Beat == 3 ? .16 : .14);
	}

	// Give the edge of a torso a small angular allowance, capped at close range.
	// Keep the original reach and reject bodies behind the player.
	inline bool BladeContact(Move Attack, double Distance, double Dot)
	{
		if (Distance > Attack.Reach || Dot <= 0.) return false;
		const double Rim = std::min(.12, 18./std::max(1.,Distance));
		return Dot >= Attack.Cosine*std::sqrt(1.-Rim*Rim) -
			Rim*std::sqrt(1.-Attack.Cosine*Attack.Cosine);
	}
	inline double AimRank(double Distance, double Dot)
	{
		return Distance + 115.*(1.-Dot);
	}

	struct State
	{
		double Start = -10, Raised = -10, NextParry = 0;
		int Beat = 0;
		bool Pending = false, Buffered = false, Guard = false, Perfect = false, Sampled = false;

		bool Busy(double Now) const { return Beat && Now < Start + Spec(Beat).Duration; }
		void Block(bool Held, double Now)
		{
			if (Held && !Guard)
			{
				const double ReadyAt = Start + GuardReady(Beat);
				Raised = std::max(Now,ReadyAt);
				// An early hold becomes an ordinary block. Only a deliberate
				// press near recovery can earn a timed parry.
				Perfect = Now >= NextParry && Raised-Now <= .085;
				if (Perfect) NextParry = Raised + .72;
			}
			// Guard cancels a queued follow-up, never an already committed hit.
			if (Held) Buffered = false;
			Guard = Held;
		}
		bool Press(double Now)
		{
			if (Guard) return false;
			if (Busy(Now) || Pending)
			{
				if (Beat < 3 && Now >= Start + .08) Buffered = true;
				return false;
			}
			Beat = Beat < 3 && Now < Start + Spec(Beat).Duration + ChainGrace ? Beat+1 : 1;
			Start = Now;
			Sampled = false;
			Buffered = false;
			Pending = true;
			return true;
		}
		// Retry only an empty trace during the active window. A landed blow consumes it.
		double ActiveEnd() const
		{
			return Start + Spec(Beat).Contact + (Beat == 3 ? .075 : .095);
		}
		void Miss(double Now)
		{
			Pending = Now < ActiveEnd();
		}
		bool Contact(double Now)
		{
			if (!Pending || Now < Start + Spec(Beat).Contact) return false;
			Pending = false;
			// A 100 ms siege step can straddle the entire thrust window.
			const bool LateFirst = !Sampled && Now <= Start + Spec(Beat).Contact + .105;
			Sampled = true;
			return Now <= ActiveEnd() || LateFirst;
		}
		int Defend(double Now, double Facing, bool Ranged)
		{
			if (!Guard || Now < Raised || Facing < .36) return 0;
			if (!Ranged && Perfect && Now-Raised <= ParryWindow)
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
	// Scale local movement input before CharacterMovement packages the move.
	inline double Footing(int Beat, double Age, bool Shield)
	{
		if (Age < 0. || Age >= Spec(Beat).Duration) return Shield ? .68 : 1.;
		const double Contact = Spec(Beat).Contact;
		const double Plant = Ease(Age/Contact)*(1.-Ease((Age-Contact)/.23));
		const double Scale = 1.-(Beat == 3 ? .32 : .23)*Plant;
		return Shield ? std::min(Scale,.68) : Scale;
	}
	// Camera-local wrist (cm) and blade angles (degrees). Interpolate the
	// orientation separately so the blade keeps its length through a reversal.
	struct Grip
	{
		double X, Y, Z, Pitch, Yaw;
	};
	inline Grip Blend(Grip A, Grip B, double T)
	{
		return {A.X+(B.X-A.X)*T, A.Y+(B.Y-A.Y)*T, A.Z+(B.Z-A.Z)*T,
			A.Pitch+(B.Pitch-A.Pitch)*T, A.Yaw+(B.Yaw-A.Yaw)*T};
	}
	inline constexpr Grip Ready{42,24,-17,74,-48};
	inline constexpr Grip HighGuard{43,27,13,-33,-67};
	inline Grip Sample(int Beat, double Age, int Flank = 0, int Height = 0)
	{
		const Move M = Spec(Beat);
		if (Age <= 0 || Age >= M.Duration) return Ready;
		const bool Thrust = Beat == 3;
		const bool FromRight = Flank ? Flank > 0 : Beat == 1;
		Grip Wind = Thrust ? Grip{32,24,-12,10,-17} :
			FromRight ? Grip{34,34,6,28,39} : Grip{39,-25,9,24,-64};
		Grip Finish = Thrust ? Grip{71,4,-4,4,-4} :
			FromRight ? Grip{43,-29,-8,-21,-70} : Grip{46,31,-6,-17,60};
		// Opposing offsets preserve the reticle crossing while changing the path.
		Wind.Z += Height*8.;
		Wind.Pitch += Height*12.;
		Wind.Y += Thrust ? Flank*7. : 0.;
		if (!Thrust)
		{
			Finish.Z -= Height*8.;
			Finish.Pitch -= Height*12.;
		}
		const double Span = Thrust ? .156 : .115;
		const double Begin = M.Contact-Span;
		const double End = M.Contact+(Thrust ? .045 : Span);
		if (Age < Begin) return Blend(Ready,Wind,Ease(Age/Begin));
		if (Age < End)
		{
			if (Thrust) return Blend(Wind,Finish,Ease((Age-Begin)/Span));
			const double U = Ease((Age-Begin)/(2*Span));
			Grip Mid = Blend(Wind,Finish,U);
			const double Arc = 4*U*(1-U);
			Mid.X += 17*Arc;
			Mid.Y += (FromRight ? 6 : -3)*Arc;
			Mid.Z -= 2*Arc;
			return Mid;
		}
		// Drop the wrist during recovery to avoid a second sweep across the reticle.
		const double T = Ease((Age-End)/(M.Duration-End));
		Grip Out = Blend(Finish,Ready,T);
		Out.Z -= (Thrust ? 4 : 12)*4*T*(1-T);
		return Out;
	}
}
