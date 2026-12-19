// Exercise the game's actual routing and procedural pose code on the generated streets.
#include "VillagePaths.h"
#include "EndlessRules.h"
#include "VillageCycle.h"
#include "VillagePose.h"
#include <cassert>
#include <iostream>

using HollowPaths::Point;

static double Distance(Point A, Point B)
{
	return std::hypot(A.X - B.X, A.Y - B.Y);
}

static void CheckRoutes()
{
	HollowPaths::Streets Grid;
	int Cells, Pads, Stops;
	std::cin >> Cells >> Pads >> Stops;
	assert(Cells > 0 && Pads >= 5 && Stops >= 20);
	for (int I = 0; I < Cells; ++I)
	{
		Point P;
		float Z;
		std::cin >> P.X >> P.Y >> Z;
		Grid.Add(P, Z);
		assert(Grid.HeightAt(P) == Z);
	}
	std::vector<Point> Places(Pads + Stops);
	for (Point& P : Places) std::cin >> P.X >> P.Y;
	assert(std::cin);
	Grid.AddSouthRise();
	assert(Grid.ReserveFire({-1650,850}));
	assert(Grid.HeightAt({-1650,850})<0);
	for (int Active=1; Active<=4; ++Active)
	for (int StartRoad=0; StartRoad<4; ++StartRoad)
	for (int Melee=0; Melee<=40; ++Melee)
	{
		Endless::Front Lines[4];
		for (int I=0; I<4; ++I)
		{
			Lines[I].Living=1;
			Lines[I].Caster=Lines[I].Nearest=2700.;
		}
		for (int N=0;N<40;++N)
		{
			int Home=(StartRoad+Endless::HomeIndex(N,Active))%4;
			++Lines[Home].Assigned;
		}
		std::vector<Point> Posts;
		for (int N=0; N<40; ++N)
		{
			int Home=(StartRoad+Endless::HomeIndex(N,Active))%4;
			int Road=Endless::Support(Lines,Home);
			assert(Road==Home && (Road-StartRoad+4)%4<Active);
			const auto Seat = Endless::Formation(Lines[Road],Road,N>=Melee);
			if (N/Active >= Endless::LineCapacity)
			{
				assert(Seat.Depth==0);
				continue;
			}
			Point Goal{double(Seat.Depth),double(Seat.Across)};
			for (int Turn=0; Turn<Seat.Lane; ++Turn) Goal = {-Goal.Y,Goal.X};
			assert(Grid.HeightAt(Goal)>=0);
			for (Point Other : Posts) assert(Distance(Other,Goal)>=150.);
			if ((Active==1 || Active==4) && (Melee==0 || Melee==40))
				assert(!Grid.Find(Places.front(),Goal,{}).empty());
			Posts.push_back(Goal);
		}
	}
	for (Point Start : Places)
	{
		for (int I = Pads; I < Pads + Stops; ++I)
		{
			const Point Goal = Places[I];
			if (Distance(Start, Goal) == 0) continue;
			const auto Path = Grid.Find(Start, Goal, {});
			assert(!Path.empty() && Distance(Path.front(), Goal) == 0);
			Point Last = Start;
			for (auto It = Path.rbegin(); It != Path.rend(); ++It)
			{
				assert(Grid.HeightAt(*It) >= 0);
				assert(Grid.HeightAt({It->X, Last.Y}) >= 0 && Grid.HeightAt({Last.X, It->Y}) >= 0);
				assert(Distance(Last, *It) <= 71);
				Last = *It;
			}
		}
	}

	HollowPaths::Streets Test;
	Test.Add({0, 0}, 0);
	Test.Add({50, 50}, 0);
	assert(Test.Find({0, 0}, {50, 50}, {}).empty()); // Can't clip the corner.
	for (int X = 0; X <= 500; X += 50)
		for (int Y = -200; Y <= 200; Y += 50)
			Test.Add({double(X), double(Y)}, 0);
	const auto Detour = Test.Find({0, 0}, {500, 0}, {{250, 0}});
	assert(!Detour.empty());
	for (Point Step : Detour) assert(Distance(Step, {250, 0}) >= 120);
	assert(Test.Find({0, 0}, {500, 0}, {{500, 0}}).empty());
	assert(Test.Find({0, 0}, {8000, 0}, {}).empty());

	const auto Gap = Test.StepAside({250, 0}, {{100, 0}, {400, 0}});
	assert(!Gap.empty() && std::abs(Gap.front().Y) == 200);
	for (Point Step : Gap)
	{
		assert(Step.X == 250 && Test.HeightAt(Step) >= 0);
	}
	assert(Test.StepAside({250, 0}, {{100, 0}, {400, 0}, {250, 150}, {250, -150}}).empty());
}

static void CheckPoses()
{
	using namespace HollowPose;
	for (int ClassId : {0, 1})
	{
		for (int Task = 0; Task <= int(Duty::Shelter); ++Task)
		{
			for (int I = 0; I < 120; ++I)
			{
				int Count = 0;
				auto Validate = [&](const Part& P)
				{
					++Count;
					assert(P.Form <= Peak && P.Tint < MaterialCount);
					assert(P.Size.X > 0 && P.Size.Y > 0 && P.Size.Z > 0);
					assert(std::isfinite(P.Roll + P.Yaw + P.Pitch));
					// The closest cell centre may be 25 cm away on either axis.
					const double Radius = .5 * (P.Form == Ball
						? std::max({P.Size.X, P.Size.Y, P.Size.Z}) : P.Size.Length());
					assert(std::hypot(P.Centre.X, P.Centre.Y) + Radius < 71);
					assert(P.Centre.Z + Radius < 204);
				};
				Draw(Validate, ClassId == 1, 1 + I % 5, Duty(Task), I / 20., I / 120.,
					Duty(Task) == Duty::Walk ? 1. : 0., std::min(I / 20., 1.), I % 2, I % 3 == 0);
				assert(Count >= 40);
			}
		}
	}
}

static void CheckVillage()
{
	using namespace HollowCycle;
	assert(Light(0., 12.f, 0.f).Brightness == 0);
	assert(Light(360., 12.f, 0.f).Brightness == 1);
	assert(Light(720., 12.f, 0.f).Brightness == 0);
	assert(Light(0., 12.f, 18.f).Horizon > .99f);
	for (int Time = 0; Time < 720; ++Time)
	{
		const auto Frame = Light(Time, 12.f, 17.f);
		const auto Repeat = Light(Time + 720., 12.f, 17.f);
		assert(std::abs(Repeat.Brightness - Frame.Brightness) < .001f);
		assert(std::isfinite(Frame.Pitch + Frame.Yaw) && Frame.Pitch < 0);
	}
	bool Seen[Count] = {};
	for (unsigned char Id = 0; Id < Count; ++Id)
	{
		for (int I = 0; I < 100; ++I)
		{
			const auto Event = Next(Id, I);
			assert(Event != Id && Event < Count);
			Seen[Event] = true;
			for (float T : {-.1f, 0.f, .4f, 1.f, 1.2f})
			{
				const Weather W = Blend(Events[Id], Events[Event], T);
				assert(W.Rain >= 0.f && W.Rain <= 1.f && W.Wind >= 0.f && W.Wind <= 1.f);
				if (T <= 0.f) assert(W.Rain == Events[Id].Rain);
				if (T >= 1.f) assert(std::abs(W.Rain - Events[Event].Rain) < .0001f);
			}
		}
	}
	for (bool Hit : Seen) assert(Hit);
	assert(Approach(-340, 20, 0) && !Inside(-340, 20, 0, false));
	assert(Inside(20, 0, 0, false) && Inside(-3, 0, 0, true));
	assert(!Inside(-18, 0, 0, true) && !Inside(50, 140, 0, false));
	assert(!Approach(410, 0, 0) && !Approach(0, 0, 300));
	assert(PoseRate(5.) > PoseRate(25.) && PoseRate(25.) > PoseRate(95.));
}

int main()
{
	CheckRoutes();
	CheckPoses();
	using namespace HollowPose;
	for (int Role = 0; Role < 5; ++Role)
	for (int Tier = 0; Tier <= 3; ++Tier)
	for (int Frame = 0; Frame < 60; ++Frame)
	{
		const double Age = Frame / 60.;
		bool Head = false, Body = false;
		Draw([&](Part P)
		{
			assert(P.Form >= Ball && P.Form < ShapeCount);
			assert(std::isfinite(P.Centre.Length()+P.Size.Length()+P.Pitch+P.Roll+P.Yaw));
			Head |= P.Form >= KitHelm && P.Form <= KitWarden;
			Body |= P.Form >= KitCoat && P.Form <= KitMail;
		}, Role == 1 || Role == 3, Role+1, Duty::Walk, Age, Age, 1., 0., Tier,
			false, std::max(0,Role-1), Age, HollowExchange::Counter, true, Tier);
		assert(Head && Body);
	}
	CheckVillage();
}
