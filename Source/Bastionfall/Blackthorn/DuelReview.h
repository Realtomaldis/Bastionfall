#pragma once
#include <algorithm>
#include <cmath>

namespace HollowDuel
{
	// Measure anatomical axes, not the roll of a particular imported bone.
	// Unwrap the heading so a full turn ending in the starting stance counts.
	struct HeadingRange
	{
		double Last = 0., Yaw = 0., Low = 0., High = 0., Travel = 0.;
		bool Started = false;
		void Add(double Angle)
		{
			if (Started)
			{
				const double Step = std::remainder(Angle-Last,360.);
				Yaw += Step;
				Travel += std::abs(Step);
			}
			Last = Angle;
			Started = true;
			Low = std::min(Low,Yaw);
			High = std::max(High,Yaw);
		}
		double Span() const { return High-Low; }
	};

	struct Review
	{
		HeadingRange Hips, Shoulders;
		double CoverScore = -1.e6, CoverPhase = .45;
	double Upright = 1., Reach = -1.e6, Phase = 0., Sweep = 0.;
		void Body(double HipYaw, double ShoulderYaw, double Up)
		{
			Hips.Add(HipYaw);
			Shoulders.Add(ShoulderYaw);
			Upright = std::min(Upright,Up);
		}
		void Blade(double Time, double Forward, double Side, double Height, double Across)
		{
			// Prefer the pass through the opponent's centre over a wide flourish.
			const double Score = Forward-.55*std::abs(Side)-.5*std::abs(Height-116.);
			if (Score > Reach) { Reach = Score; Phase = Time; Sweep = Across; }
		}
		void Cover(double Time, double Forward, double Side, double Height)
		{
			// Look for a raised grip across the chest. Prefer the middle of
			// a held block to avoid accelerating into either end of the take.
			if (Time < .25 || Time > .62) return;
			const double Score = Forward-.55*std::abs(Side)-.7*std::abs(Height-121.)-22.*std::abs(Time-.45);
			if (Score > CoverScore) { CoverScore = Score; CoverPhase = Time; }
		}
		bool Safe(bool Fall) const
		{
			return Hips.Started && Hips.Span() <= 105. && Shoulders.Span() <= 142. &&
				Upright >= (Fall ? -.42 : .30);
		}
		// A preferred take may use fixed hit timing, but must still pass
		// the entire turn check, including wind-up and recovery.
		bool Compact() const
		{
			return Safe(false) && Hips.Travel <= 180. && Shoulders.Travel <= 260.;
		}
		bool Strike() const { return Compact() && Reach > 35. && Phase >= .16 && Phase <= .75; }
		bool AllowAttack(bool Pinned, bool ReturnCut) const
		{
			// The four-take installer maps Reverse to 035 Slash 2.
			return Pinned ? (!ReturnCut && Compact()) : Strike();
		}
		double Cost(bool Reverse) const
		{
			return Hips.Span()*.45 + Shoulders.Span()*.22 + 110.*std::abs(Phase-.4)
				- Reach*.32 + ((Sweep>0.) != Reverse ? 23. : 0.);
		}
	};

	// Clip seconds per real second on either side of the measured crossing.
	struct Timing
	{
		double Peak, Before, After;
		Timing(double Length, double Phase, double Hit, double Duration)
			: Peak(Length*Phase), Before(Peak/Hit), After((Length-Peak)/(Duration-Hit)) {}
		double Position(double Age, double Hit) const
		{
			return Age < Hit ? Age*Before : Peak+(Age-Hit)*After;
		}
	};
}
