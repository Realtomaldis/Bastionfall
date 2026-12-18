#pragma once
#include <cmath>

namespace HollowPresentation
{
	// Two exponential stages applied to the same stepped position. Integrate
	// both exactly over the frame so a new simulation sample starts at zero
	// extra velocity. Offsets are relative to the latest authoritative root.
	template<typename T>
	void Follow(T& Lead, T& Offset, const T& Correction, double Seconds)
	{
		const double Step = 27. * Seconds;
		const double Decay = std::exp(-Step);
		Lead += Correction;
		Offset = (Offset + Correction + Lead * Step) * Decay;
		Lead = Lead * Decay;
	}

	// Camera coordinates in centimetres. Keep the shield inside the lower
	// left of the view at rest and lift it toward the reticle for guard.
	struct ShieldPoint { double X, Y, Z; };
	inline ShieldPoint ShieldCentre(double Guard)
	{
		return {52.+5.*Guard, -32.+15.*Guard, -17.+12.*Guard};
	}

	inline double Impact(double Age)
	{
		if (Age <= 0. || Age >= .19) return 0.;
		const double T = Age < .04 ? Age / .04 : (.19 - Age) / .15;
		return T*T*(3.-2.*T);
	}
}
