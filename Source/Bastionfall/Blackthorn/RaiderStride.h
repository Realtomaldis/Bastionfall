#pragma once
#include <cmath>
#include <algorithm>

namespace RaiderStride
{
	// Unscaled mesh-space speeds shared with the gameplay Blend Space.
	inline double Pace(bool Heavy, bool Scout, bool Run)
	{
		if (Run) return Heavy ? 280./1.32 : Scout ? 205./.91 : 232.;
		return Heavy ? 97.5 : Scout ? 132.5 : 117.5;
	}

	// Separation cancels root travel. During forward gait the lower boot
	// sweeps backwards while the higher one swings forward.
	struct Cycle
	{
		double PreviousLead = 0., PreviousHeight = 0.;
		double SignedTravel = 0., TotalTravel = 0., MaxLead = 0.;
		double ContactDistance = 0., ContactWeight = 0.;
		int First = 0;

		void Observe(int Index, double Lead, double Height)
		{
			if (Index > 0)
			{
				const double Weight = (PreviousHeight + Height) * .5;
				const double Travel = (Lead - PreviousLead) * Weight;
				SignedTravel += Travel;
				TotalTravel += std::abs(Travel);
				// Estimate stance speed where the other leg is clearly lifted.
				ContactDistance += Travel * .5;
				ContactWeight += std::abs(Weight);
			}
			if (Lead > MaxLead)
			{
				MaxLead = Lead;
				First = Index;
			}
			PreviousLead = Lead;
			PreviousHeight = Height;
		}

		bool Backwards() const { return TotalTravel > 1. && SignedTravel < -.15 * TotalTravel; }

		double Rate(int Count, double Seconds, double Speed) const
		{
			if (ContactWeight < 1. || Seconds <= 0.) return 1.;
			const double Estimate = std::abs(ContactDistance) * (Count-1) / (Seconds * ContactWeight);
			return Estimate < 20. ? 1. : std::clamp(Speed/Estimate, .7, 1.35);
		}

		// The last sample duplicates the start of a looping take.
		int Source(int Frame, int Count) const
		{
			const int Period = Count - 1;
			return (First + Period + (Backwards() ? -Frame : Frame)) % Period;
		}
	};
}
