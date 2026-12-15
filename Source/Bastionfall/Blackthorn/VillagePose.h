#pragma once

#include "VillageExchange.h"
#include "VillageCombat.h"
#include <algorithm>
#include <cmath>

// Original articulated village figures. Centimetres, +X forward, +Z up.
// The host and observers pose the same parts locally from travelled distance.
namespace HollowPose
{
	enum class Duty : unsigned char
	{
		Muster, Walk, Watch, Salute, Pray, Drink, Eat, Warm, Read, Stretch, Greet, Wait, Shelter
	};
	enum Shape { Ball, Round, Box, Peak,
		KitHelm, KitCrest, KitHood, KitMask, KitWisp, KitWarden,
		KitCoat, KitCuirass, KitJack, KitRags, KitMail, KitSpaulder,
		KitWrap, KitVambrace, KitBlade, KitInlay, KitShield, KitMantle, ShapeCount };
	enum Cloth { Iron, Steel, Boot, Leather, Linen, Gilt, Red, Green, Shadow, Skin, Umber, Blue, Gold, MaterialCount };

	struct V
	{
		double X, Y, Z;
		V operator+(V B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
		V operator-(V B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
		V operator*(double D) const { return {X*D,Y*D,Z*D}; }
		double Dot(V B) const { return X*B.X + Y*B.Y + Z*B.Z; }
		double Length() const { return std::sqrt(Dot(*this)); }
	};

	struct Part
	{
		Shape Form;
		Cloth Tint;
		V Centre, Size;
		double Roll = 0, Pitch = 0, Yaw = 0;
	};

	// Bend a two-link chain in the plane of the hip, ankle and forward hint.
	inline V Joint(V Root, V Tip, V Hint, double Upper, double Lower)
	{
		const V Axis = Tip - Root;
		const double Length = Axis.Length();
		const V Direction = Axis * (1. / Length);
		const V Pole = Hint - Direction * Direction.Dot(Hint);
		const double Along = (Upper*Upper - Lower*Lower + Length*Length) / (2 * Length);
		const double Offset = std::sqrt(std::max(0., Upper*Upper - Along*Along));
		return Root + Direction * Along + Pole * (Offset / std::max(.001, Pole.Length()));
	}

	template<class Emit>
	void Draw(Emit Add, bool Archer, int Slot, Duty Task, double Seconds, double Phase, double Motion,
		double Gesture, int Gear, bool Locket, int Enemy = 0, double AttackAge = 1., HollowExchange::Action Act = HollowExchange::Rest,
		bool Detailed = false, int WeaponTier = 0, double Slope = 0., V* BladeTip = nullptr)
	{
		constexpr double Tau = 6.283185307179586;
		constexpr double Degrees = 360 / Tau;
		const Cloth Tunic = Archer ? Green : Red;
		const Cloth Face = Slot % 3 == 2 ? Umber : Skin;
		const Cloth Trim = Slot % 2 ? Gold : Linen;
		const double Weight = Enemy == 3 ? 1. : Enemy == 2 ? -.45 : .13*Gear;
		const double Beat = Seconds * (1.9 + Slot * .07 - Weight*.38) + Slot*1.618;
		const double Breath = .82*std::sin(Beat)+.18*std::sin(.68*Beat+Slot);
		const double Bow = Task == Duty::Pray ? Gesture : 0.;
		const double Hunch = (Task == Duty::Warm || Task == Duty::Shelter) ? Gesture : 0.;
		const auto Frame = HollowExchange::Sample(Act,AttackAge);
		const double Drive = Frame.ReachOut;
		const double Cover = Frame.Brace;
		const double Set = Frame.Ready;
		const double Wind = Frame.Ready*(1.-Cover)*(1.-Drive);
		const double Push = (8+2*Weight)*Drive - 7*Frame.Recoil - (3.+3*Weight)*Wind;
		const double Hips = 88.5 - Frame.Drop - 3.*Weight*Wind + Motion * (1.3 - 1.6 * std::cos(2 * Tau * Phase)) - 7 * Bow;
		const double Chest = Hips + 33 + .67 * Breath - 4 * Bow - 1.8 * Hunch;
		const double Lean = (Detailed && Enemy ? (Enemy == 3 ? 4. : 7.) : 0.) + Push + 2.5 * Motion + 9 * Bow + 6 * Hunch;
		// Shift weight over the supporting leg. Opposing hip and shoulder
		// rotation keeps the torso balanced through the step.
		const double Idle = (1.-Motion)*(1.-Gesture);
		const double Sway = 2.25 * Motion * std::sin(Tau * Phase) + Idle * 1.6 * std::sin(.71*Beat);
		const double Stride = Motion * std::cos(Tau*Phase);
		const double ShoulderRoll = (1.35+.74*Weight) * Motion * std::sin(Tau*Phase);
		auto Link = [&](Cloth Colour, V A, V B, double Width, Shape Form = Round)
		{
			const V D = B-A;
			Add(Part{Form, Colour, (A+B)*.5, {Width,Width,D.Length()+1}, 0.,
				-Degrees * std::atan2(std::hypot(D.X,D.Y), D.Z), Degrees * std::atan2(D.Y,D.X)});
		};

		for (double Side : {-1.,1.})
		{
			// One cycle advances 120 cm. The planted foot travels back exactly
			// 60 cm in local space while the other lifts clear and swings past.
			const double T = std::fmod(Phase + (Side < 0 ? .5 : 0.), 1.);
			const double Swing = std::max(0., 2*T-1);
			const double Step = T <= .5 ? 30-120*T : -30*std::cos(Tau*.5*Swing);
			const double Lift = Motion * (15-Weight*3) * std::sin(Tau*.5*Swing);
			const V Hip{Side*2.3*Stride,Side*10+Sway,Hips-Side*ShoulderRoll};
			const double FootX = Motion*Step + (1-Motion)*Side*4-Side*Set*12;
			const V Ankle{FootX,Side*(12+3*Set),10+Lift+Slope*FootX};
			const V Knee = Joint(Hip,Ankle,{1,Side*.1,0},40,39);
			Link(Shadow,Hip,Knee,17);
			Link(Boot,Knee,Ankle,14);
			Link(Leather,Knee,(Knee*.78 + Ankle*.22),16.5);
			Add(Part{Ball,Gear ? Steel : Boot,Knee+V{5,0,0},{13,16,18}});
			Add(Part{Ball,Boot,Ankle+V{6,0,-1},{30,15,16},0,Degrees*std::atan(Slope)-Lift*.85});
			Add(Part{Box,Shadow,Ankle+V{6,0,-7.5},{26,14,4.5},0,Degrees*std::atan(Slope)-Lift*.85});
		}

		if (Detailed)
		{
			const Shape Body = Enemy == 3 ? KitMail : Enemy ? KitRags : Gear >= 2 ? KitCuirass :
				Archer ? KitJack : KitCoat;
			Add(Part{Body,Tunic,{Lean*.65,Sway,Chest-6},{43.,(Enemy==3 ? 65. : Archer ? 48. : 53.)+Slot%3,76.},
				ShoulderRoll,-Lean*.65,Frame.Twist*9});
		}
		else
		{
			Add(Part{Round,Tunic,{0,Sway,Hips+2},{47,55,25}});
			Add(Part{Round,Trim,{0,Sway,Hips-9},{47.5,55.5,3}});
			Add(Part{Ball,Tunic,{Lean,Sway,Chest},{39,53,65},0,-Lean});
		}
		Add(Part{Round,Boot,{Lean*.34,Sway,Hips+14},{45,55,10}});
		Add(Part{Box,Gilt,{22+Lean*.34,Sway,Hips+14},{4,11,9}});
		Add(Part{Box,Leather,{9+Lean*.34,Sway+25,Hips+9},{16,11,17},4*Stride,Motion*9*std::sin(Tau*Phase-.6),-15});
		if (Detailed)
		{
			Add(Part{Ball,Gilt,{18+Lean,Sway-12,Chest+10},{5,7,7}});
			if (Enemy == 3)
			{
				for (double Side : {-1.,1.})
					Add(Part{Peak,Iron,{Lean,Sway+Side*36,Chest+27},{14,13,Side<0 ? 29. : 19.},-Side*27});
			}
		}
		else
		{
			Link(Leather,{14+Lean,Sway-17,Chest+20},{19+Lean,Sway+16,Chest-15},6.2);
			Add(Part{Ball,Gilt,{20+Lean,Sway-9,Chest+10},{4,7,7}});
			Add(Part{Round,Archer ? Green : Steel,{Lean,Sway,Chest+22},{39,47,12}});
			Add(Part{Round,Trim,{Lean,Sway,Chest+25},{40,47.5,3}});
		}
		if (Locket)
		{
			Add(Part{Box,Gilt,{21+Lean,Sway,Chest+15},{4,8,8},45});
		}

		// Different silhouettes from both cameras. A crested cap and round back
		// plate for Footmen, a deep cowl and travelling pack for Archers.
		if (Archer && !(Enemy && Detailed))
		{
			Add(Part{Box,Boot,{-20+Lean,Sway,Chest-1},{16,36,40},0,-Lean});
			Add(Part{Round,Linen,{-21+Lean,Sway,Chest+20},{14,14,46},90});
			for (double Side : {-1.,1.})
			{
				Add(Part{Round,Leather,{-21+Lean,Sway+Side*12,Chest+20},{15,15,4},90});
			}
		}
		else if (Detailed && !Enemy)
		{
			if (Set < .99)
				Add(Part{KitShield,Iron,{-23+Lean,Sway,Chest-2},V{54,54,12}*(1-Set),0,90});
		}
		else if (!Detailed)
		{
			Add(Part{Round,Steel,{-19+Lean,Sway,Chest-2},{56,56,6},0,90});
			Add(Part{Round,Red,{-23+Lean,Sway,Chest-2},{48,48,4},0,90});
			Add(Part{Round,Gilt,{-26+Lean,Sway,Chest-2},{24,24,4},0,90});
			Add(Part{Round,Iron,{-29+Lean,Sway,Chest},{18,18,4},0,90});
		}

		const double Look = (1-Set)*std::sin(Seconds*.95 + Slot) * (Task == Duty::Watch ? 52. : 11.);
		const double Nod = 8*Bow + 4*Hunch + (Task == Duty::Read ? Gesture*4 : 0.);
		const V Head{Lean+3+Nod,Sway,Chest+42-Nod*.73};
		auto Local = [&](double X,double Y,double Z)
		{
			return Head + V{X*std::cos(Look/Degrees)-Y*std::sin(Look/Degrees),
				Y*std::cos(Look/Degrees)+X*std::sin(Look/Degrees),Z-X*Nod*.025};
		};
		if (Detailed)
		{
			const bool Crest = Gear >= 2 || (Gear && Slot%2);
			const Shape Faceplate = Enemy == 3 ? KitWarden : Enemy == 2 ? KitWisp : Enemy ? KitMask :
				Archer ? KitHood : Crest ? KitCrest : KitHelm;
			const double Rise = Enemy == 2 ? 10 : Enemy ? 6 : !Archer && Crest ? 4 : 0;
			Add(Part{Faceplate,Iron,Local(Enemy ? 4 : 0,0,Rise-2),
				{36.,Enemy == 3 ? 57. : Enemy == 2 ? 46. : 34.+Slot%3,39.+Rise*2},0,-Nod,Look});
		}
		else
		{
			Add(Part{Ball,Archer ? Green : Iron,Head,{34,35,39}});
			Add(Part{Ball,Face,Local(10,0,-2),{22,25,26},0,-Nod,Look});
			Add(Part{Ball,Slot%2 ? Boot : Leather,Local(10,0,-10),{22,24,14},0,-Nod,Look});
			if (Archer)
			{
				Add(Part{Ball,Green,Local(-7,0,9),{36,38,34},0,0,Look});
				Add(Part{Ball,Green,Local(5,0,11),{36,36,12},0,0,Look});
			}
			else
			{
				Add(Part{Ball,Steel,Local(0,0,9),{37,38,28}});
				Add(Part{Round,Iron,Local(0,0,5),{44,44,5}});
				Add(Part{Round,Gilt,Local(0,0,9),{38,39,3}});
				Add(Part{Ball,Red,Local(-3,0,23),{22,7,11},0,14,Look});
			}
			const double Blink = std::fmod(Seconds+Slot*.5,4.1) > 3.96 ? .4 : 4.3;
			for (double Side : {-1.,1.})
			{
				Add(Part{Ball,Shadow,Local(20.1,Side*5,-1),{3,3.6,Blink},0,0,Look});
				Add(Part{Box,Boot,Local(19.6,Side*5,2.5),{3,7.4,1.9},Side*8,0,Look});
			}
			Add(Part{Ball,Face,Local(21.1,0,-4),{6,5,6}});

			// Wax death masks, mint eye slits and a crown of blackened votives.
			if (Enemy)
			{
				Add(Part{Ball,Skin,Local(17,0,-5),{21,31,33},0,0,Look});
				for (double Side : {-1.,1.})
				{
					Add(Part{Box,Shadow,Local(27,Side*6,-2),{4,11,8},Side*18,0,Look});
					Add(Part{Ball,Gold,Local(29,Side*6,-2),{4,8,4},0,0,Look});
					Add(Part{Peak,Skin,Local(22,Side*7,-17),{6,6,13},0,180,Look});
					if (Enemy == 3)
					{
						Add(Part{Ball,Iron,{Lean,Sway+Side*31,Chest+13},{49,41,38}});
						Add(Part{Peak,Gilt,{Lean,Sway+Side*37,Chest+37},{18,18,36},-Side*21});
					}
					else if (Enemy == 2)
						Add(Part{Peak,Green,Local(-9,Side*12,25),{23,19,52},-Side*28,24,Look});
				}
				Add(Part{Round,Skin,Local(0,0,29),{12,12,22}});
				Add(Part{Peak,Gold,Local(0,0,46),{11,11,18+3*Breath}});
			}
		}
		if (Task == Duty::Read && Gesture > .8)
		{
			Add(Part{Box,Linen,{42,0,Chest+2},{1,30,23},0,-15});
			Add(Part{Ball,Red,{43,0,Chest-5},{3,6,6}});
		}
		for (double Side : {-1.,1.})
		{
			const V Shoulder{Lean-Side*(3.5*Stride+Frame.Twist*8-Drive*6),Sway+Side*23,Chest+13+Side*ShoulderRoll};
			V Wrist{9+Lean-21*Side*Stride,Sway+Side*29,Chest-37+Motion*5+3.5*Stride*Stride};
			V Goal = Wrist;
			switch (Task)
			{
			case Duty::Salute: case Duty::Muster:
				if (Side > 0) Goal = {26,16,Chest+45};
				break;
			case Duty::Greet:
				if (Side > 0) Goal = {14,39+11*std::sin(Beat*4),Chest+56};
				break;
			case Duty::Watch:
				if (Side > 0) Goal = Local(24,9,4);
				break;
			case Duty::Eat: case Duty::Drink:
				if (Side > 0) Goal = {29,7,Chest+19+12*Breath};
				break;
			case Duty::Pray: Goal = {34,Side*6,Chest+7}; break;
			case Duty::Warm: Goal = {53,Side*15,Chest-7+3*Breath}; break;
			case Duty::Read: Goal = {42,Side*15,Chest-3}; break;
			case Duty::Stretch: Goal = {4,Side*41,Chest+58}; break;
			case Duty::Shelter: Goal = {28,Side*18,Chest+36}; break;
			default: break;
			}
			const double Reach = Gesture*Gesture*(3.-2.*Gesture);
			Wrist = Wrist*(1-Reach)+Goal*Reach;
			if (Act == HollowExchange::Shot && AttackAge < .68)
			{
				const double Raise = HollowExchange::Ease(AttackAge/HollowCombat::Release)*
					(1.-HollowExchange::Ease((AttackAge-.33)/.35));
				const double Loose = HollowExchange::Ease((AttackAge-HollowCombat::Release)/.085);
				const V Aim = Enemy ? V{48+7*Loose,Side*16,Chest+15+Side*6} :
					Side < 0 ? V{53,-12,Chest+18} : V{15-13*Loose,8+9*Loose,Chest+23};
				Wrist = Wrist*(1-Raise) + Aim*Raise;
				if (!Enemy && Side < 0 && Raise > .025)
				{
					const V DrawPoint{15-13*Loose,8+9*Loose,Chest+23};
					const V String = Wrist+(DrawPoint-Wrist)*(Raise*(1-Loose))+V{-9*Loose,0,0};
					for (double Half : {-1.,1.})
					{
						const V Bend = Wrist+V{-5,0,Half*32}*Raise;
						const V Nock = Wrist+V{-14,0,Half*53}*Raise;
						Link(Leather,Wrist,Bend,3.7*Raise);
						Link(Boot,Bend,Nock,2.6*Raise);
						Link(Linen,Nock,String,.74*Raise);
					}
				}
			}
			if (Enemy == 2 && Side > 0 && !Set)
			{
				Link(Gilt,Wrist,Wrist+V{0,0,29},4);
				Add(Part{Ball,Gold,Wrist+V{0,0,35},{16,16,16}});
			}
			// Drive both wrists before solving the elbows. Keep the supporting
			// hand high during the cut and transfer weight across the lead leg.
			if (Set > 0.)
			{
				const V Attack{25+42*Drive-7*Frame.Recoil, 21+17*Frame.Twist-16*Drive,
					Chest+12+13*Frame.Twist+6*Drive+Wind*(8+7*Weight)};
				const V High{39-9*Frame.Recoil,25,Chest+31};
				const V Support{35+7*Cover,-21+10*Cover,Chest+5+9*Cover};
				const V Target = Side > 0 ? Attack*(1-Cover)+High*Cover : Support;
				Wrist = Wrist*(1-Set)+Target*Set;
				if (Side > 0)
				{
					const V Blade{.32+1.25*Drive, .91*Frame.Twist-.15-1.06*Cover,
						.94-.87*Drive-1.49*Cover+.28*Frame.Recoil};
					const V Axis = Blade*(1./Blade.Length());
					const V Cross{0,Axis.Z,-Axis.Y};
					const V Guard = Wrist+Axis*9;
					const V Tip = Guard+Axis*(Set*(Enemy==3 ? 66. : 78.));
					if (BladeTip && Set > .93 && Drive > .08) *BladeTip = Tip;
					Link(Boot,Wrist-Axis*8,Guard,4.8*Set);
					Link(Gilt,Guard-Cross*(Set*13),Guard+Cross*(Set*13),4*Set);
					Link(Steel,Guard,Tip,(Enemy==3 ? 11. : 6.+WeaponTier*.5)*Set,
						Detailed ? (WeaponTier>=2 ? KitInlay : KitBlade) : Round);
					Add(Part{Ball,Gilt,Wrist-Axis*9,V{7,7,7}*Set});
				}
				else if (Detailed && !Enemy)
				{
					Add(Part{KitShield,Iron,Wrist+V{7,0,0},V{46,46,11}*Set,0,-90});
				}
				else
				{
					Add(Part{Round,Iron,Wrist+V{4,0,0},V{37,37,5}*Set,0,90});
					Add(Part{Round,Tunic,Wrist+V{7,0,0},V{32,32,3}*Set,0,90});
					Add(Part{Ball,Gilt,Wrist+V{9,0,0},V{12,12,12}*Set});
				}
			}
			const V Elbow = Joint(Shoulder,Wrist,{-1,Side*.74,-.5},30,29);
			Link(Tunic,Shoulder,Elbow,14);
			Link(Leather,Elbow,Wrist,13,Detailed ? (Gear ? KitVambrace : KitWrap) : Round);
			Link(Gear ? Gilt : Boot,Elbow,Elbow*.78+Wrist*.22,14);
			if (Detailed)
				{
					const double Span = Enemy == 3 ? 38. : Gear >= 3 ? 29. : 23.;
					Add(Part{Gear || (!Archer && Side < 0) ? KitSpaulder : KitMantle,Steel,Shoulder,{Span,Span,Span},-Side*18,ShoulderRoll});
				}
				else Add(Part{Ball,Archer ? Leather : Steel,Shoulder,{23,21,24}});
			Add(Part{Ball,Tunic,Elbow,{15,15,15}});
			Add(Part{Ball,Boot,Wrist,{13,13,15}});
			if (Side > 0 && Task == Duty::Drink)
				Add(Part{Round,Leather,Wrist+V{0,-6,3},{11,11,16}});
			if (Side > 0 && Task == Duty::Eat)
				Add(Part{Ball,Gold,Wrist+V{0,-6,4},{11,16,10}});
		}
	}
}
