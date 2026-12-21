#pragma once
#include "VillagePaths.h"

namespace HollowResidents
{
	using HollowPaths::Point;
	inline double Gap(Point A, Point B) { return std::hypot(A.X-B.X,A.Y-B.Y); }
	inline Point Offset(Point A, Point B, double K) { return {A.X+B.X*K,A.Y+B.Y*K}; }
	inline Point Towards(Point A, Point B)
	{
		const double D = std::max(.01,Gap(A,B));
		return {(B.X-A.X)/D,(B.Y-A.Y)/D};
	}

	struct Citizen
	{
		Point Position{}, Home{}, Porch{}, Threshold{}, Work{};
		std::vector<Point> Route;
		double Speed = 0., Wait = 0., Blocked = 0.;
		int Trip = 0;
		bool Shop = false, Inside = false, Returning = false, Alarm = false;
	};

	struct Village
	{
		HollowPaths::Streets Paths;
		std::vector<Point> Places;
		std::vector<Citizen> People;

		Point Nearest(Point Target) const
		{
			Point Best = Places.front();
			for (Point P : Places)
				if (Gap(P,Target)<Gap(Best,Target)) Best=P;
			return Best;
		}

		void Plan(int I, int Minute, bool Siege)
		{
			Citizen& C = People[I];
			// At night households turn in at staggered hours. Shops keep serving.
			const bool Night = !C.Shop && (Minute >= 1260+I*6 || Minute < 330+I*5);
			C.Alarm = Siege;
			C.Route.clear();
			C.Returning = Siege || Night || (C.Shop && !C.Inside);
			C.Wait = 0.;
			if (C.Returning && C.Inside)
			{
				C.Wait=1.;
				return;
			}
			// A short wave can end between the threshold and the indoor stop.
			// Rejoin the street through the door before following the next route.
			const bool Leaving = C.Inside || (!C.Returning && Paths.HeightAt(C.Position)<0 &&
				Gap(C.Position,C.Threshold)<235.);
			Point Start = Leaving ? C.Porch : C.Position;
			Point Goal = C.Porch;
			if (!C.Returning)
			{
				++C.Trip;
				const int Hour = Minute/60;
				if (C.Shop)
				{
					// Remain within the shop forecourt, including the route itself.
					for (int J=0; J<int(Places.size()); ++J)
					{
						const Point P=Places[(I*79+C.Trip*137+J*307)%Places.size()];
						if (Gap(P,C.Threshold)<540 && Gap(P,C.Porch)>180 && Paths.Clear(Start,P,{}))
						{
							Goal=P;
							break;
						}
					}
				}
				else if (C.Trip%3==0) Goal=C.Work;
				else if (C.Trip%3==1)
				{
					// Morning errands, midday market, evening visits to the well.
					const Point Stop = Hour<11 ? Point{2200,1300} : Hour<16 ? Point{1500,340} : Point{560,-940};
					const double Angle=I*2.4+.71*C.Trip;
					const Point Errand=Offset(Stop,{std::cos(Angle),std::sin(Angle)},160.+55.*(I%4));
					Goal=Nearest(Errand);
					// Avoid stacking at the same accessible corner of the keep.
					for (int Try=1; Try<=8; ++Try)
					{
						bool Taken=false;
						for (const auto& Peer:People)
							if (&Peer!=&C && Gap(Peer.Route.empty()?Peer.Position:Peer.Route.front(),Goal)<105.)
							{ Taken=true; break; }
						if (!Taken) break;
						const double A=Angle+Try*2.4;
						Goal=Nearest(Offset(Stop,{std::cos(A),std::sin(A)},205.+Try*29.));
					}
				}
				else Goal=Places[(I*719+C.Trip*1249+Minute*7)%Places.size()];
			}
			if (C.Shop && !C.Returning) C.Route.push_back(Goal);
			else C.Route=Paths.Smooth(Start,Paths.Find(Start,Goal,{}),{});
			if (C.Returning)
			{
				C.Route.insert(C.Route.begin(),{C.Home,C.Threshold,Goal});
			}
			if (Leaving)
			{
				C.Route.push_back(C.Porch);
				C.Route.push_back(C.Threshold);
				C.Inside=false;
			}
		}

		void Step(double Dt, int Minute, bool Siege, const std::vector<Point>& Visitors)
		{
			for (int I=0; I<int(People.size()); ++I)
			{
				Citizen& C=People[I];
				C.Wait-=Dt;
				if (C.Alarm!=Siege || (C.Route.empty() && C.Wait<=0.)) Plan(I,Minute,Siege);
				if (C.Route.empty()) { C.Speed=0.; continue; }
				auto& R=C.Route;
				const bool Door = Gap(C.Position,C.Threshold)<190 || Gap(R.back(),C.Threshold)<30;
				if (!Door)
					while (R.size()>1 && Gap(C.Position,R[R.size()-2])<315 &&
						Paths.Clear(C.Position,R[R.size()-2],{})) R.pop_back();

				const double Distance=Gap(C.Position,R.back());
				Point Heading=Towards(C.Position,R.back());
				const double Pace=Siege ? 380.+10.*(I%4) : 120.+5.*(I%6);
				double Target=std::min(Pace,std::sqrt(2.*(Siege?800.:330.)*
					(R.size()==1 ? Distance : Distance+200.)));
				// Brake into bends, then blend toward the outgoing segment only
				// where a swept shortcut stays on the walkable grid.
				if (R.size()>1 && Distance<95.)
				{
					const Point Next=R[R.size()-2];
					const Point Out=Towards(R.back(),Next);
					const double Turn=std::clamp(Heading.X*Out.X+Heading.Y*Out.Y,0.,1.);
					Target*=1.-.55*(1.-Turn)*(1.-Distance/95.);
					const Point Ahead=Offset(R.back(),Out,std::min(48.,Gap(R.back(),Next)));
					if (!Door && Distance<55. && Gap(R.back(),Next)>50. && Paths.Clear(C.Position,Ahead,{}))
					{
						R.back()=Ahead;
						Heading=Towards(C.Position,Ahead);
					}
				}
				if (Door) Target=std::min(Target,Siege ? 255. : 115.);
				double Dodge=0.;
				auto Avoid=[&](Point P)
				{
					const double D=Gap(C.Position,P);
					if (D>140 || D<.01) return;
					const Point Other=Towards(C.Position,P);
					const double Ahead=Heading.X*Other.X+Heading.Y*Other.Y;
					if (Ahead<.25) return;
					const double Cross=Heading.X*Other.Y-Heading.Y*Other.X;
					if (std::abs(Cross)*D< 70.)
					{
						Dodge+=(Cross>.08 ? -1. : 1.)*(140.-D)/55.;
						if (D<85 && C.Blocked<1.2) Target*=std::clamp((D- 50.)/35.,.12,1.);
					}
				};
				for (const auto& Peer: People) if (&Peer!=&C) Avoid(Peer.Position);
				for (Point P: Visitors) Avoid(P);
				C.Blocked=Target<Pace*.55 ? C.Blocked+Dt : 0.;
				if (!Door && Distance>65. && C.Blocked<.8 && std::abs(Dodge)>.01)
				{
					const Point Side{-Heading.Y,Heading.X};
					Point Pass=Offset(Offset(C.Position,Heading,45.),Side,std::clamp(Dodge,-1.,1.)*52.);
					if (Paths.Clear(C.Position,Pass,{}) && Paths.Clear(Pass,R.back(),{}))
						Heading=Towards(C.Position,Pass);
				}
				C.Speed+=std::clamp(Target-C.Speed,-900.*Dt,(Siege?720.:260.)*Dt);
				// Recheck the actual step after steering. A diagonal can graze a blocked cell.
				const double Travel=std::min(Gap(C.Position,R.back()),C.Speed*Dt);
				Point StepTo=Offset(C.Position,Heading,Travel);
				if (!Door && Paths.HeightAt(StepTo)<0.)
				{
					const Point Goal=C.Returning ? C.Porch : R.front();
					auto Detour=Paths.Find(C.Position,Goal,{});
					if (!Detour.empty())
					{
						R=std::move(Detour);
						if (C.Returning) R.insert(R.begin(),{C.Home,C.Threshold,Goal});
						continue;
					}
					StepTo=Offset(C.Position,Towards(C.Position,R.back()),Travel);
				}
				C.Position=StepTo;
				if (Gap(C.Position,R.back())<2.)
				{
					R.pop_back();
					if (R.empty())
					{
						C.Inside=C.Returning;
						C.Wait=Siege ? 1. : 4.+(I*7+C.Trip*3)%9;
					}
				}
			}
		}
	};
}
