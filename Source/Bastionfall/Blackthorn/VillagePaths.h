#pragma once

// The level generator publishes conservative, half-metre walking cells. Keep
// routing independent of Unreal so the host algorithm can run against the bake in CI.
#include <algorithm>
#include <cmath>
#include <queue>
#include <vector>

namespace HollowPaths
{
	struct Point
	{
		double X, Y;
	};

	class Streets
	{
		static constexpr int Side = 161;
		static constexpr int Count = Side * Side;
		static constexpr int Unit = 50; // Unreal centimetres
		std::vector<float> Floors = std::vector<float>(Count, -1.f);

		static int Index(Point P)
		{
			const int X = int(std::round(P.X / Unit)) + Side / 2;
			const int Y = int(std::round(P.Y / Unit)) + Side / 2;
			return X > 0 && X < Side - 1 && Y > 0 && Y < Side - 1 ? X * Side + Y : -1;
		}

		static Point Centre(int Cell)
		{
			return {double((Cell / Side - Side / 2) * Unit), double((Cell % Side - Side / 2) * Unit)};
		}

	public:
		void Add(Point P, float Height)
		{
			const int Id = Index(P);
			if (Id >= 0)
			{
				Floors[Id] = Height;
			}
		}

		void AddSouthRise()
		{
			for (int D=1750; D<=2600; D+=50)
				for (int Y=-200; Y<=250; Y+=50)
					Add({-double(D),double(Y)},float(std::max(0,D-1800))*.1f);
		}

		float HeightAt(Point P) const
		{
			const int Id = Index(P);
			return Id >= 0 ? Floors[Id] : -1.f;
		}

		bool ReserveFire(Point P)
		{
			for (int I=-1; I<=1; ++I)
				for (int J=-1; J<=1; ++J)
					if (HeightAt({P.X+I*Unit,P.Y+J*Unit}) < 0) return false;
			for (int I=-2; I<=2; ++I)
				for (int J=-2; J<=2; ++J)
					if (I*I+J*J <= 5) Add({P.X+I*Unit,P.Y+J*Unit},-1.f);
			return true;
		}

		// NavMesh paths still need to respect non-colliding props and reserved space.
		bool Clear(Point From, Point To, const std::vector<Point>& People) const
		{
			const int Steps = std::max(1,int(std::ceil(std::hypot(To.X-From.X,To.Y-From.Y)/12.)));
			int Previous = Index(From);
			if (HeightAt(From) < 0) return false;
			for (int I=1; I<=Steps; ++I)
			{
				const Point P{From.X+(To.X-From.X)*I/Steps,From.Y+(To.Y-From.Y)*I/Steps};
				if (HeightAt(P) < 0) return false;
				const int Next = Index(P);
				if (Next/Side != Previous/Side && Next%Side != Previous%Side &&
					(Floors[Next/Side*Side+Previous%Side]<0 || Floors[Previous/Side*Side+Next%Side]<0)) return false;
				for (Point Other : People)
					if (std::hypot(P.X-Other.X,P.Y-Other.Y)<115.) return false;
				Previous = Next;
			}
			return true;
		}

		// Compact the reverse route once, using the same people as the planner.
		// A clear floor alone is not enough to cut across an occupied corner.
		std::vector<Point> Smooth(Point From, std::vector<Point> Path, const std::vector<Point>& People) const
		{
			std::vector<Point> Result;
			while (!Path.empty())
			{
				int Skip = std::min(int(Path.size())-1,4);
				for (; Skip>0; --Skip)
				{
					const Point P = Path[Path.size()-1-Skip];
					if (std::hypot(P.X-From.X,P.Y-From.Y)<=250. && Clear(From,P,People)) break;
				}
				From = Path[Path.size()-1-Skip];
				Result.push_back(From);
				Path.resize(Path.size()-1-Skip);
			}
			std::reverse(Result.begin(),Result.end());
			return Result;
		}

		// A short sidestep into the clearest local gap. Validate the entire
		// segment against both the streets and the same bystander clearance.
		std::vector<Point> StepAside(Point From, const std::vector<Point>& Occupants) const
		{
			const int Start = Index(From);
			if (HeightAt(From) < 0) return {};
			std::vector<Point> Best;
			double Space = 120.;
			for (int Direction : {-Side, Side, -1, 1})
			{
				std::vector<Point> Steps;
				for (int I = 1; I <= 4; ++I)
				{
					const int Next = Start + I * Direction;
					if (Floors[Next] < 0) break;
					const Point P = Centre(Next);
					double Gap = 400.;
					for (Point Other : Occupants)
					{
						Gap = std::min(Gap, std::hypot(P.X - Other.X, P.Y - Other.Y));
					}
					if (Gap < 120.) break;
					Steps.push_back(P);
					if (Gap > Space)
					{
						Space = Gap;
						Best.assign(Steps.rbegin(), Steps.rend());
					}
				}
			}
			return Best;
		}

		// Return in reverse order for pop_back(). Block current players and other
		// patrollers, but always permit a crowded starting cell to clear.
		std::vector<Point> Find(Point From, Point To, const std::vector<Point>& Occupants) const
		{
			const int Start = Index(From), End = Index(To);
			if (HeightAt(From) < 0 || HeightAt(To) < 0)
			{
				return {};
			}
			// Reuse the search buffers on this thread. Each visited parent
			// is written before enqueue, and reconstruction stops at Start.
			static thread_local std::vector<int> Cost, Parent;
			Cost.assign(Count,1000000);
			Parent.resize(Count);
			for (const Point& Person : Occupants)
			{
				const int Id = Index(Person);
				if (Id < 0)
				{
					continue;
				}
				for (int I = -3; I <= 3; ++I)
				{
					for (int J = -3; J <= 3; ++J)
					{
						const int Test = Id + I * Side + J;
						if (Test >= 0 && Test < Count)
						{
							const Point P = Centre(Test);
							const double X = P.X - Person.X, Y = P.Y - Person.Y;
							if (X * X + Y * Y < 120. * 120.)
							{
								Cost[Test] = -1;
							}
						}
					}
				}
			}
			if (Cost[End] == -1)
			{
				return {};
			}
			struct Visit
			{
				int Id, Score, Travel;
				bool operator<(const Visit& Other) const { return Score > Other.Score; }
			};
			std::priority_queue<Visit> Pending;
			Cost[Start] = 0;
			Pending.push({Start, 0, 0});
			auto Open = [&](int Id) { return Floors[Id] >= 0 && Cost[Id] != -1; };
			while (!Pending.empty())
			{
				const Visit Current = Pending.top();
				Pending.pop();
				const int Id = Current.Id;
				if (Current.Travel != Cost[Id]) continue;
				if (Id == End)
				{
					std::vector<Point> Path;
					for (int Cell = End; Cell != Start; Cell = Parent[Cell])
					{
						Path.push_back(Centre(Cell));
					}
					return Path;
				}
				for (int I = -1; I <= 1; ++I)
				{
					for (int J = -1; J <= 1; ++J)
					{
						const int Next = Id + I * Side + J;
						const int Distance = Cost[Id] + (I && J ? 14 : 10);
						if (!Open(Next) || Distance >= Cost[Next])
						{
							continue;
						}
						if (I && J && (!Open(Id + I * Side) || !Open(Id + J)))
						{
							continue; // No diagonal shortcuts through a fence or between two people.
						}
						Parent[Next] = Id;
						Cost[Next] = Distance;
						const int X = std::abs(Next / Side - End / Side);
						const int Y = std::abs(Next % Side - End % Side);
						Pending.push({Next, Distance + 10 * std::max(X,Y) + 4 * std::min(X,Y), Distance});
					}
				}
			}
			return {};
		}
	};
}
