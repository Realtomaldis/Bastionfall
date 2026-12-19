#pragma once
#include "EndlessRules.h"

namespace HollowTactics
{
	// Host steering uses seconds and centimetres. Use the shortest arc, even
	// when the target crosses the -180/180 seam during a turn.
	inline double Turn(double Facing, double Desired, double Step, double Rate = 245.)
	{
		const double Limit = Rate*std::min(Step,.08);
		return Facing+std::clamp(std::remainder(Desired-Facing,360.),-Limit,Limit);
	}

	inline bool Crowding(double CurrentSquared, double NextSquared, double Clearance = 106.)
	{
		return NextSquared < Clearance*Clearance && NextSquared < CurrentSquared;
	}

	// Rebuilt each siege step. A sword already in motion keeps its place.
	template<class Unit>
	struct Pair
	{
		Unit* Lead = nullptr;
		Unit* Wing = nullptr;
		int Others(Unit* Self) const
		{
			return int(Lead && Lead != Self) + int(Wing && Wing != Self);
		}
		bool Claim(Unit* Self)
		{
			if (Self == Lead || Self == Wing) return true;
			if (Wing) return false;
			(Lead ? Wing : Lead) = Self;
			return true;
		}
	};

	// The second fighter takes the open shoulder. Fade the offset near
	// contact so a stationary opponent never induces continuous circling.
	inline double Flank(double LeadAcross, double Across, double Distance)
	{
		const double Sign = std::abs(LeadAcross) > 35. ? (LeadAcross > 0 ? -1. : 1.) :
			(Across < 0 ? -1. : 1.);
		return Sign*125.*std::clamp((Distance-160.)/95.,0.,1.);
	}

	inline double ClosingStep(double Gap, double Ideal)
	{
		return Gap > Ideal+16. ? Gap-Ideal : 0.;
	}

	// Try shallow corrections first. A blocked fighter can slide along a
	// wall but cannot reverse course or alternate sides at random.
	template<class Clear>
	int Steering(int Preferred, Clear CanStep, bool AllowDetour = true)
	{
		for (int Angle : {0, 32, 62, 86})
		{
			if (CanStep(Preferred*Angle)) return Preferred*Angle;
			if (!AllowDetour) break;
			if (Angle && CanStep(-Preferred*Angle)) return -Preferred*Angle;
		}
		return 180;
	}

	struct Footwork
	{
		double Speed = 0., LastStep = -1.;
		double Advance(double Gap, double TopSpeed, double Now, double Delta)
		{
			if (Now-LastStep > .14) Speed = 0.;
			LastStep = Now;
			const double Dt = std::min(.08,Delta);
			const double Desired = std::min(TopSpeed,std::sqrt(2.*520.*std::max(0.,Gap)));
			Speed += std::clamp(Desired-Speed,-520.*Dt,520.*Dt);
			return std::min(std::max(0.,Gap),Speed*Dt);
		}
	};

	// Acquire outside weapon range. Release only after the opponent has
	// opened a real gap, so a single step cannot restart a formation march.
	inline double Pursuit(bool Caster, bool Locked)
	{
		return (Caster ? Endless::Enemy(Endless::Wisp,1).Reach + 40. : 435.) + (Locked ? 110. : 0.);
	}

	inline double Priority(double Rank, bool Locked, int Committed, double Facing)
	{
		return Rank - (Locked ? 215. : 0.) + (1.-Facing)*85. + 340.*Committed;
	}

	// Distances and bonuses in centimetres. Lower scores win. Treat incoming
	// damage as a reservation, never as a guaranteed kill.
	inline double Defence(double Distance, bool Bow, bool Caster, bool Breach, bool Rescue,
		bool Current, int HP, int Reserved, int Power)
	{
		return Distance - (Current ? 48 : 0) - (Breach ? 360 : 0) - (Rescue ? 315 : 0)
			- (Caster && Bow ? 245 : 0) - (HP <= Power ? 105 : 0)
			+ (Reserved >= HP ? 2400 : Reserved > 0 ? 100 : 0);
	}

	inline double Assault(int Kind, double Distance, bool Archer, bool Wounded,
		int Nearby, int Committed, bool Current)
	{
		double Score = Distance + 185*Committed - (Current ? 35 : 0);
		if (Kind == Endless::Wisp) return Score - (Archer ? 215 : 0) - (Wounded ? 180 : 0) + 55*Nearby;
		if (Kind == Endless::Warden) return Score - 78*Nearby;
		return Score + 32*Nearby - (Wounded ? 60 : 0);
	}

	inline int Relief(const Endless::Front (&Lines)[4], int Home, int Previous)
	{
		const auto& Own = Lines[Home];
		if (!Own.Pending && !Own.Living)
		{
			int Choice = Home;
			double Peak = 0.;
			for (int I=0; I<4; ++I)
			{
				const auto& F = Lines[I];
				if (!F.Living || F.Assigned >= Endless::LineCapacity) continue;
				const double Danger = std::clamp((2700.-F.Nearest)/300.,0.,6.);
				const double Need = (F.Living+Danger+(F.Assigned ? 0. : 2.))/(1.+F.Assigned)
					+ (I==Previous ? .85 : 0.);
				if (Need > Peak) { Choice = I; Peak = Need; }
			}
			return Choice;
		}
		if (Own.Assigned < 2 || Own.Living >= Own.Assigned || Own.Nearest < 2100.) return Home;
		int Best = Home;
		double Peak = 0.;
		for (int I=0; I<4; ++I)
		{
			const auto& F = Lines[I];
			if (I==Home || F.Nearest > 1950. || F.Living <= F.Assigned || F.Assigned >= Endless::LineCapacity) continue;
			const double Need = (F.Living-F.Assigned)*150. + (1950.-F.Nearest) + (Previous==I ? 160. : 0.);
			if (Need > Peak) { Peak = Need; Best = I; }
		}
		return Best;
	}

	// Seats in a column can compress when the front retreats. Keep their
	// centres separated even when several units request the same cover.
	struct Seats
	{
		int Depths[3][10] = {};
		int Counts[3] = {};
		template<class Valid>
		int Claim(int Across, int Desired, Valid Walkable, bool RearFirst = false)
		{
			const int Column = Across < 0 ? 0 : Across > 0 ? 2 : 1;
			int& Count = Counts[Column];
			if (Count >= 10) return Desired;
			// Under pressure exhaust rear positions before using forward overflow.
			for (int Trial=0; Trial<=68; ++Trial)
			{
				const int Offset = RearFirst ? (Trial<=34 ? -Trial : Trial-34) :
					(Trial%2 ? (Trial+1)/2 : -Trial/2);
				const int Depth = Desired + Offset*50;
				if (Depth<950 || Depth>2600 || !Walkable(Depth)) continue;
				bool Free = true;
				for (int I=0; I<Count; ++I)
					if (std::abs(Depths[Column][I]-Depth)<150) Free = false;
				if (Free) { Depths[Column][Count++] = Depth; return Depth; }
			}
			return Desired;
		}
	};

	inline float Cost(bool Bow, bool Heavy) { return Heavy ? 36.f : Bow ? 18.f : 25.f; }
	inline float Recover(float Energy, float Step, bool Busy)
	{
		return std::min(100.f,Energy + Step*(Busy ? 5.f : 22.f));
	}
	inline double Interval(bool Enemy, bool Fire, bool Heavy, int Temper)
	{
		return (Fire ? (Enemy ? 1.8 : 1.12) : Heavy ? 1.72 : Enemy ? 1.35 : 1.02) + .055*(2-Temper);
	}
	template<class Road>
	void GroupAssaults(Road* Roads, int Count)
	{
		for (int I=5; I+2<Count; I+=5)
		{
			for (int J=I+1; J<Count; ++J)
				if (Roads[J]!=Roads[I]) { std::swap(Roads[J],Roads[I+1]); break; }
			for (int J=I+2; J<Count; ++J)
				if (Roads[J]==Roads[I+1]) { std::swap(Roads[J],Roads[I+2]); break; }
		}
	}

	// Open each advertised road first. Later waves send a diversion, pause,
	// then two close arrivals. Spawn clearance is still enforced by the host.
	inline double Delay(int Wave, int Spawned)
	{
		if (Spawned < Endless::Fronts(Wave)) return 3.5;
		if (Wave >= 7 && Spawned%5 == 1) return 2.8;
		if (Wave >= 5 && Spawned%5 == 2) return .48;
		return std::max(.65,2.2-Wave*.13);
	}

	inline double Lateral(int Slot, double Depth)
	{
		const double Side = Slot%3 == 0 ? 0. : Slot%3 == 1 ? -1. : 1.;
		return Side*std::clamp((Depth-780.)*.6,0.,135.);
	}
}
