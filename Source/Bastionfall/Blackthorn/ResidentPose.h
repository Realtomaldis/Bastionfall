#pragma once

#include "VillagePose.h"

namespace HollowResidents
{
	// Relaxed unarmed stance for the Hollow bind pose. Keep both soles planted.
	inline HollowPose::Bones Idle(int Index, double Seconds)
	{
		const double Phase = 2.4 * Index;
		const double Breath = std::sin(Seconds * (1.45 + .08 * (Index % 5)) + Phase);
		const double Shift = 1.12 * std::sin(.74 * Seconds + Phase);
		const double Look = std::sin(.91 * Seconds + Phase) * std::cos(.38 * Seconds);
		HollowPose::Bones Body;
		Body.Pelvis = {0., Shift, 88.};
		Body.Chest = {.3 * Breath, Shift, 122. + .54 * Breath};
		Body.Head = {3. + .45 * Breath, Shift, 163. + .54 * Breath};
		Body.Yaw = 11. * Look;
		Body.Pitch = -2. + 2.6 * std::sin(.84 * Seconds + Phase);
		Body.Blade = {0., 0., 1.}; // neutral wrist
		for (int I = 0; I < 2; ++I)
		{
			const double S = I ? 1. : -1.;
			auto& L = Body.LegsAndArms[I];
			L.Hip = {0., Shift + S * 10., 88.};
			L.Knee = {1.5, Shift * .45 + S * 11., 49.};
			L.Ankle = {0., S * 12., 10.};
			L.Shoulder = {0., Shift + S * 23., 135. + .55 * Breath};
			L.Elbow = {-.9, Shift + S * 31., 106. + .55 * Breath};
			L.Wrist = {6. + S * Shift, Shift + S * (37. + .45 * Breath), 78.5 + .55 * Breath};
		}
		return Body;
	}

	// Phase is distance travelled in strides. The planted foot travels backwards
	// relative to the pelvis, while the other leg swings through with a bent knee.
	inline HollowPose::Bones Animate(int Index, double Seconds, double Phase, double Speed, double Greeting)
	{
		using namespace HollowPose;
		auto B=Idle(Index,Seconds);
		const double Move=std::clamp(Speed/95.,0.,1.);
		const double Run=std::clamp((Speed-155.)/200.,0.,1.);
		const double Beat=6.28318530718*Phase;
		const double Sway=Move*std::sin(Beat);
		const double Bob=Move*(-3.-Run*4.+(1.3+2.*Run)*std::cos(2.*Beat));
		// A brief acknowledgement, then let the arm settle during conversation.
		const double Pulse=std::max(0.,std::cos(Seconds*.84+Index*2.4));
		const double Gesture=Greeting*(1.-Move)*Pulse*Pulse*Pulse*Pulse;
		const V Rise{0,1.8*Sway,Bob};
		const V Lean{Move*(2.+7.*Run),0,0};
		B.Pelvis=B.Pelvis+Rise;
		B.Chest=B.Chest+Rise+Lean;
		B.Head=B.Head+Rise+Lean*1.35;
		B.Yaw*=1.-Move*.85;
		B.Pitch-=6.*Gesture;
		B.Twist=5.*Move*std::cos(Beat);
		for (int I=0; I<2; ++I)
		{
			auto& L=B.LegsAndArms[I];
			const double S=I?1.:-1.;
			const double Swing=S*Move*std::cos(Beat);
			const double Lift=std::max(0.,-S*Sway);
			L.Hip=L.Hip+Rise;
			L.Ankle=L.Ankle+V{Swing*(21.+9.*Run),0,Lift*(8.+17.*Run)};
			L.FootPitch=Lift*(-12.-20.*Run);
			L.Knee=Joint(L.Hip,L.Ankle,{1,0,0},39.,39.);
			L.Shoulder=L.Shoulder+Rise+Lean;
			const double Hand=I ? Gesture : 0.;
			L.Wrist=L.Wrist+Rise+Lean+V{Run*13.-Swing*(17.+9.*Run)+Hand*22.,
				-S*(4.*Move+Hand*8.),Move*5.+Run*15.+Hand*24.};
			L.Elbow=Joint(L.Shoulder,L.Wrist,{-1.,S*.39,0},30.,29.);
		}
		return B;
	}
}
