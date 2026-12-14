#pragma once

#include <algorithm>
#include <cmath>

// Pure timing and threshold rules. All clients evaluate the same event timestamps.
namespace HollowCycle
{
	enum Sky : unsigned char { Clear, Cloud, Fog, Shower, Squall, Count };
	struct Weather
	{
		float CloudCover, FogDensity, Rain, Wind;
	};
	constexpr Weather Events[] = {
		{0.f, .009f, 0.f, .23f}, {.62f, .023f, 0.f, .64f},
		{.46f, .068f, 0.f, .12f}, {.73f, .032f, .46f, .5f}, {1.f, .046f, 1.f, 1.f}
	};

	inline float Ease(float Fraction)
	{
		const float T = std::clamp(Fraction, 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	inline Weather Blend(Weather A, Weather B, float Amount)
	{
		const float T = Ease(Amount);
		return {A.CloudCover + T*(B.CloudCover - A.CloudCover),
			A.FogDensity + T*(B.FogDensity - A.FogDensity),
			A.Rain + T*(B.Rain - A.Rain), A.Wind + T*(B.Wind - A.Wind)};
	}

	// Avoid immediate repeats. A hard squall normally breaks into showers or cloud.
	inline unsigned char Next(unsigned char Current, int Roll)
	{
		if (Current == Squall) return Roll < 50 ? Shower : Cloud;
		if (Current == Clear) return Roll < 24 ? Fog : Roll < 52 ? Cloud : Roll < 86 ? Shower : Squall;
		if (Current == Shower) return Roll < 33 ? Squall : Roll < 60 ? Cloud : Clear;
		return Roll < 38 ? Clear : Roll < 75 ? Shower : Roll < 90 ? Squall : Current == Fog ? Cloud : Fog;
	}

	struct Day
	{
		float Brightness, Horizon, Pitch, Yaw;
	};

	inline Day Light(double Seconds, float DayMinutes, float Hour)
	{
		const double Phase = Seconds / (60. * std::max(1.f, DayMinutes)) + Hour / 24.;
		const float Arc = static_cast<float>(-std::cos(6.283185307179586 * Phase));
		// One soft directional source traverses the sky, dimming to blue moonlight.
		return {Ease(.5f + .79f*Arc), 1.f - Ease(std::abs(Arc)*2.6f),
			-14.f - 35.f*std::abs(Arc), static_cast<float>(360.*(Phase-std::floor(Phase)) - 119.)};
	}

	// Measured from the threshold in cm. Keep the leaf open until the last
	// visitor leaves the hall. The narrower inner region triggers the menu.
	inline bool Approach(double Depth, double Across, double Height)
	{
		return Depth >= -360 && Depth <= 260 && std::abs(Across) < 156 && std::abs(Height) < 178;
	}

	inline bool Inside(double Depth, double Across, double Height, bool AlreadyInside)
	{
		return Depth >= (AlreadyInside ? -12 : 18) && Depth < 236
			&& std::abs(Across) < 112 && std::abs(Height) < 145;
	}

	inline unsigned int PoseRate(double Metres)
	{
		return Metres < 13 ? 48 : Metres < 28 ? 30 : Metres < 55 ? 18 : 9;
	}
}
