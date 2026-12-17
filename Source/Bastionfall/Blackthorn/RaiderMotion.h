#pragma once
#include <cmath>

// Editor bake only. Angles are in anatomical space, independent of FBX bone roll.
namespace RaiderMotion
{
	enum class Kind { Waxbound, Warden, Wisp };
	enum class Move { Idle, Travel, Strike, Guard, Flinch, Aim, Release, Fall };
	struct Shape
	{
		double Lean, Sway, Twist, Neck, Elbows, Knees, Shoulder;
	};

	inline Shape Sample(Kind Body, Move Cue, double Phase, double Side)
	{
		const bool Heavy = Body == Kind::Warden;
		const bool Scout = Body == Kind::Wisp;
		const double Cycle = Phase * 6.283185307179586;
		const double Step = std::sin(Cycle);
		const double Pulse = std::sin(Phase * 3.141592653589793);
		const double Weight = Cue == Move::Fall ? (1.+std::cos(Phase*3.141592653589793))*.5 : 1.;
		Shape Pose = Heavy ? Shape{10, -2, 4, -6, 11, 4, 5} :
			Scout ? Shape{16, 3, -6, -9, 4, 6, -2} : Shape{19, 2, -3, -11, 8, 8, 3};
		switch (Cue)
		{
		case Move::Idle:
			Pose.Lean += Step*(Heavy ? 2.8 : 1.6);
			Pose.Neck += Scout ? 4.*std::sin(3.*Cycle) : -Step;
			Pose.Shoulder += 2.*Step;
			break;
		case Move::Travel:
			Pose.Sway += Step*(Heavy ? 6. : Scout ? 2. : 4.);
			Pose.Twist += Step*(Heavy ? 4. : Scout ? 6. : 9.);
			Pose.Lean += (1.-std::cos(2.*Cycle))*(Heavy ? 1.8 : 1.);
			Pose.Shoulder += Step*(Heavy ? 5. : 2.);
			break;
		case Move::Strike:
			// Weight back on the wind-up, then shoulder through the cut.
			Pose.Lean += Pulse*((Heavy ? 14. : 9.) - 17.*Step);
			Pose.Twist += Side*Pulse*(Heavy ? 17. : 24.)*Step;
			Pose.Shoulder += Side*Pulse*(Heavy ? 12. : 7.);
			Pose.Elbows += Pulse*4.;
			break;
		case Move::Guard:
			Pose.Knees += 5.*Pulse;
			Pose.Lean += 6.*Pulse;
			Pose.Sway -= 5.*Pulse;
			break;
		case Move::Flinch:
			Pose.Lean -= Pulse*(Heavy ? 5. : 13.);
			Pose.Sway += Side*Pulse*(Heavy ? 3. : 9.);
			Pose.Neck -= Pulse*6.;
			break;
		case Move::Aim:
			Pose.Lean = 5.;
			Pose.Twist = -2.;
			Pose.Neck = -4.;
			Pose.Elbows = 0.;
			break;
		case Move::Release:
			Pose.Lean = 5. - 6.*Step*Pulse;
			Pose.Twist = -2. + 9.*Pulse;
			Pose.Neck = -4.;
			Pose.Elbows = 0.;
			break;
		case Move::Fall:
			Pose.Sway += Side*Pulse*(Heavy ? 8. : 15.);
			break;
		}
		return {Pose.Lean*Weight, Pose.Sway*Weight, Pose.Twist*Weight, Pose.Neck*Weight,
			Pose.Elbows*Weight, Pose.Knees*Weight, Pose.Shoulder*Weight};
	}
}
