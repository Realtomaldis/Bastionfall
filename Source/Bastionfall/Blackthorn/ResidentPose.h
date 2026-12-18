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
}
