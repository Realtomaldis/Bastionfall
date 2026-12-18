#include "Blackthorn/VillageHUD.h"

#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/EndlessRules.h"
#include "Camera/PlayerCameraManager.h"
#include "Blackthorn/VillageLedger.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	FLinearColor VillageColour(uint8 R, uint8 G, uint8 B, uint8 A = 255)
	{
		return FLinearColor::FromSRGBColor(FColor(R, G, B, A));
	}

	const FLinearColor Milk = VillageColour(255, 250, 242);
	const FLinearColor Saffron = VillageColour(255, 191, 74);
	const FLinearColor Brass = VillageColour(153, 115, 59);
	const FLinearColor Night = VillageColour(3, 0, 23);
	const FLinearColor Glass = VillageColour(3, 0, 23, 232);
	const FLinearColor Cloth = VillageColour(25, 24, 46);
	const FLinearColor Pewter = VillageColour(70, 68, 82);
	const FLinearColor Silver = VillageColour(196, 196, 209);
	const FLinearColor HealthGreen = VillageColour(112, 219, 73);
	const FLinearColor Chilli = VillageColour(215, 54, 46);
	const FLinearColor Coral = VillageColour(255, 152, 130);
	const FLinearColor Ice = VillageColour(96, 187, 251);
	const FLinearColor ClearTint(1.f, 1.f, 1.f, 1.f);

	FString KeyLabel(const ABlackthornSurvey& Map, FName Action)
	{
		const FKey* Key = Map.ReviewKeys.Find(Action);
		return Key ? Key->GetDisplayName().ToString() : TEXT("Unbound");
	}

	const TCHAR* Purpose(EVillageSite Site)
	{
		switch (Site)
		{
		case EVillageSite::Castle: return TEXT("Review your garrison");
		case EVillageSite::Barracks: return TEXT("Recruit a defender");
		case EVillageSite::Food: return TEXT("Heal a defender");
		case EVillageSite::Chapel: return TEXT("Equip a charm");
		case EVillageSite::Smith: return TEXT("Improve equipment");
		default: return TEXT("");
		}
	}
}

void AVillageHUD::Label(const FString& Text, float X, float Y, float Size, FLinearColor Colour,
	float MaxWidth, bool bCentre, bool bHeading)
{
	UFont* Face = bHeading ? Heading.Get() : Body.Get();
	float W = 0.f, H = 0.f;
	GetTextSize(Text, W, H, Face, 1.f);
	if (W <= 0 || H <= 0) return;
	const float Factor = FMath::Min(Size / H, MaxWidth / W);
	if (bCentre) X -= W * Factor * .5f;
	DrawText(Text, Colour, Left + X * Unit, Top + (Y - H * Factor * .5f) * Unit, Face, Factor * Unit);
}

void AVillageHUD::Trim(float X, float Y, float W, float H, int32 U, int32 V, int32 Width, int32 Height, FLinearColor Tint)
{
	if (Ornament)
		DrawTexture(Ornament, Left + X * Unit, Top + Y * Unit, W * Unit, H * Unit,
			U / 512.f, V / 512.f, Width / 512.f, Height / 512.f, Tint);
}

void AVillageHUD::Frame(float X, float Y, float W, float H, FLinearColor Fill, FLinearColor Border, float Radius)
{
	// Nine-slice the scalloped corners so long and short panels keep the same trim.
	if (!Ornament)
	{
		DrawRect(Fill, Left + X * Unit, Top + Y * Unit, W * Unit, H * Unit);
		return;
	}
	const int32 UV[] = {4, 40, 88, 124};
	const float PX[] = {X, X + Radius, X + W - Radius, X + W};
	const float PY[] = {Y, Y + Radius, Y + H - Radius, Y + H};
	for (int32 Layer = 0; Layer < 2; ++Layer)
	{
		for (int32 Row = 0; Row < 3; ++Row)
		{
			for (int32 Col = 0; Col < 3; ++Col)
			{
				if (Layer && Row == 1 && Col == 1) continue;
				Trim(PX[Col], PY[Row], PX[Col+1] - PX[Col], PY[Row+1] - PY[Row],
					128 * Layer + UV[Col], 256 + UV[Row], UV[Col+1] - UV[Col], UV[Row+1] - UV[Row],
					Layer ? Border : Fill);
			}
		}
	}
}

void AVillageHUD::Icon(int32 Index, float X, float Y, float Size)
{
	if (Icons) DrawTexture(Icons, Left + (X - Size / 2) * Unit, Top + (Y - Size / 2) * Unit,
		Size * Unit, Size * Unit, (Index % 4) * .25f, (Index / 4) * .25f, .25f, .25f);
}

void AVillageHUD::Portrait(int32 ClassId, float X, float Y, float Size)
{
	const float PX = X - Size / 2, PY = Y - Size / 2;
	Trim(PX, PY, Size, Size, 0, 0, 256, 256, ClearTint);
	UTexture2D* Figure = ClassId == 0 ? Footman.Get() : Archer.Get();
	if (Figure) DrawTexture(Figure, Left + PX * Unit, Top + PY * Unit, Size * Unit, Size * Unit, 0, 0, 1, 1);
	Trim(PX, PY, Size, Size, 257, 1, 254, 254, ClearTint);
}

void AVillageHUD::Price(int32 Amount, float X, float Y)
{
	Icon(6, X - 30, Y, 30);
	Label(FString::FromInt(Amount), X + 13, Y, 32, Saffron, 50, true);
}

void AVillageHUD::Button(FName Action, const FString& Text, float X, float Y, float W, bool bActive, bool bEnabled)
{
	const bool bHover = bEnabled && Control(Action, X, Y, W, 52);
	const bool bGold = bEnabled && bActive;
	const FLinearColor Colour = bGold ? Night : bHover ? Saffron : bEnabled ? Milk : Silver;
	Frame(X, Y, W, 52, bGold ? Saffron : bHover ? Cloth : Night, bEnabled ? Saffron : Pewter, 10);
	if (bGold) Frame(X + 3, Y + 3, W - 6, 46, bHover ? VillageColour(255, 214, 116) : Saffron, Night, 8);
	for (float CX : {X + 18, X + W - 18})
		Trim(CX - 6, Y + 19, 12, 14, 112, 423, 32, 51, Colour);
	Label(Text, X + W / 2, Y + 25, 31, Colour, W - 62, true, true);
}

void AVillageHUD::DrawTitle(const ABlackthornSurvey& Map)
{
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	DrawRect(Night, 0, 0, W, H);
	// Fill extra aspect ratios without changing the proportions of the keep.
	const float Scale = FMath::Max(W / 1440.f, H / 810.f);
	const float UW = W / (1440.f * Scale), VH = H / (810.f * Scale);
	if (Cover) DrawTexture(Cover, 0, 0, W, H, (1-UW)/2, (1-VH)/2, UW, VH);
	Trim(-Left / Unit, -Top / Unit, W / Unit, H / Unit, 257, 257, 254, 254, ClearTint);

	const double Time = GetWorld()->GetTimeSeconds();
	for (int32 I = 0; I < 27; ++I)
	{
		const double T = FMath::Fmod(.027 * Time * (1 + I % 3) + I * .237, 1.);
		const float X = 430 + (I * 257) % 970 + 14 * FMath::Sin(5*T + I);
		const float Y = 765 - T * 480;
		Icon(15, X, Y, (4 + I % 6) * FMath::Sin(3.14159 * T));
	}
	if (Page == EPage::Title)
	{
		Icon(14, 296, 78, 68);
		Label(TEXT("Bastionfall"), 298, 171, 123, Night, 510, true, true);
		Label(TEXT("Bastionfall"), 296, 167, 123, Milk, 510, true, true);
		Label(TEXT("THE  SEVENTEENTH  WINTER"), 296, 235, 30, Saffron, 424, true, true);
		Trim(166, 235, 260, 82, 0, 384, 255, 127, Brass);

		Button(TEXT("EnterVillage"), bEntered ? TEXT("Resume") : TEXT("Enter village"), 78, 427, 330, MenuIndex == 0);
		Button(TEXT("GuidePage"), TEXT("Field guide"), 78, 495, 330, MenuIndex == 1);
		Button(TEXT("CreditsPage"), TEXT("Credits"), 78, 563, 330, MenuIndex == 2);
		if (Map.bEndlessReady && Map.HasAuthority() && !Map.Wave)
			Button(TEXT("Endless"), TEXT("Endless"), 78, 631, 330, MenuIndex == 3);
		Label(TEXT("Blackthorn Hollow"), 80, 738, 32, Milk, 386, false, true);
		Frame(974, 726, 432, 52, Glass, Pewter);
		Label(FString::Printf(TEXT("%s / %s   Navigate       %s   Select"), *KeyLabel(Map, TEXT("TurnLeft")),
			*KeyLabel(Map, TEXT("TurnRight")), *KeyLabel(Map, TEXT("Confirm"))), 1190, 752, 24, Milk, 391, true);
		return;
	}

	const bool bGuide = Page == EPage::Guide;
	Frame(304, 129, 832, 548, Glass, Brass, 18);
	Label(bGuide ? TEXT("Field guide") : TEXT("Credits"), 720, 191, 55, Milk, 640, true, true);
	Trim(626, 203, 188, 66, 0, 384, 255, 127, Saffron);
	auto Row = [this](int32 Index, const FString& Keys, const FString& Meaning)
	{
		const float Y = 276 + Index * 48;
		Frame(355, Y - 22, 730, 44, Cloth, Pewter, 6);
		Label(Keys, 374, Y, 25, Saffron, 198);
		Label(Meaning, 599, Y, 25, Milk, 462);
	};
	if (bGuide)
	{
		auto Key = [&Map](FName Name){ return KeyLabel(Map, Name); };
		Row(0, TEXT("W A S D  /  Mouse"), FString::Printf(TEXT("Walk and look    /    Hold %s to run"), *Key(TEXT("Run"))));
		Row(1, Key(TEXT("GuideSite")), TEXT("Cycle destinations or hide the guide"));
		Row(2, Key(TEXT("Interact")), TEXT("Use a counter or close its panel"));
		Row(3, FString::Printf(TEXT("%s / %s"), *Key(TEXT("TurnLeft")), *Key(TEXT("TurnRight"))), TEXT("Change defender or compare recruits"));
		Row(4, FString::Printf(TEXT("%s / %s    %s"), *Key(TEXT("BuyFirst")), *Key(TEXT("BuySecond")), *Key(TEXT("Confirm"))),
			TEXT("Select an offer, then confirm to pay"));
		Row(5, Key(TEXT("View")), TEXT("Switch between walking and command view"));
		Row(6, Key(TEXT("Menu")), TEXT("Open this menu on foot. Time keeps moving."));
		if (Map.bEndlessReady)
			Row(7, Key(TEXT("Select")) + TEXT(" / ") + Key(TEXT("Guard")), TEXT("Chain three strikes / Hold guard or tap to parry"));
	}
	else
	{
		Row(0, TEXT("World"), TEXT("Bastionfall   /   Blackthorn Hollow"));
		Row(1, TEXT("Engine"), TEXT("Unreal Engine 5   /   Epic Games"));
		Row(2, TEXT("Art"), TEXT("Blackthorn buildings, guards and insignia"));
		Row(3, TEXT("UI reference"), TEXT("Becastled Game UX/UI Design   /   Behance"));
		Row(4, TEXT("Titles"), TEXT("Alegreya SC   /   The Alegreya Project Authors"));
		Row(5, TEXT("Text"), TEXT("Andika   /   SIL International"));
		Row(6, TEXT("Fonts"), TEXT("SIL Open Font License 1.1"));
	}
	Button(TEXT("Confirm"), TEXT("Back"), 572, 651, 296, true);
}

void AVillageHUD::DrawForecast(const ABlackthornSurvey& Map, float Y)
{
	if (!Map.bPreparingWave || !Map.BastionHP || Map.IncomingRoads.IsEmpty()) return;
	const TCHAR* Names[] = {TEXT("North"),TEXT("East"),TEXT("South"),TEXT("West")};
	const float Width = 480.f / Map.IncomingRoads.Num();
	const double ForecastYaw = PlayerOwner->PlayerCameraManager ?
		PlayerOwner->PlayerCameraManager->GetCameraRotation().Yaw : PlayerOwner->GetControlRotation().Yaw;
	Frame(299,Y-23,842,46,Night,Brass);
	Label(TEXT("Incoming"),320,Y,23,Saffron,112,false,true);
	for (int32 I=0; I<Map.IncomingRoads.Num(); ++I)
	{
		const int32 Road = Map.IncomingRoads[I];
		if (Road < 0 || Road >= 4) continue;
		const float X = 449.f + Width*I;
		const double Angle = FMath::DegreesToRadians(90.*Road-ForecastYaw);
		const float DX = float(FMath::Sin(Angle)), DY = -float(FMath::Cos(Angle));
		for (float Side : {-1.f,1.f})
			DrawLine(Left+(X+9*DX)*Unit,Top+(Y+9*DY)*Unit,
				Left+(X-6*DX+Side*DY*7)*Unit,Top+(Y-6*DY-Side*DX*7)*Unit,Chilli,3*Unit);
		Label(FString::Printf(TEXT("%d. %s"),I+1,Names[Road]),X+17,Y,23,Milk,90);
	}
	Label(FString::Printf(TEXT("Clear   +%d crowns"),Endless::Reward(Map.Wave)),927,Y,22,Saffron,197);
}

void AVillageHUD::DrawGuide(const ABlackthornSurvey& Map, const UVillageLedger& Ledger, EVillageSite Nearby)
{
	const FVillageRoster& Roster = Ledger.GetRoster();
	if (Map.Wave)
	{
		if (!Map.BastionHP)
		{
			Frame(405,312,630,182,Night,Brass);
			Label(TEXT("The Bastion has fallen"),720,365,49,Saffron,570,true,true);
			Label(FString::Printf(TEXT("%d waves held    /    Stop Play to retry"),Map.Wave-1),
				720,436,27,Milk,560,true);
			return;
		}
		const int32 HP = Roster.Defenders[0].Health;
		const FString State = !HP ? FString(TEXT("Downed   /   Recovering")) :
			Map.bPreparingWave ? (Map.HasAuthority()
				? FString::Printf(TEXT("[%s] Start wave"), *KeyLabel(Map, TEXT("Confirm")))
				: FString(TEXT("Waiting for host"))) :
			FString::Printf(TEXT("%d enemies   /   %d HP"), Map.Remaining, HP);
		Frame(391,104,658,48,Glass,Brass);
		DrawForecast(Map,181);
		Label(FString::Printf(TEXT("Endless   /   Wave %d     Bastion %d / 500     %s"), Map.Wave, Map.BastionHP, *State),
			720,128,25,Saffron,630,true);
	}
	Frame(35, 30, 254, 60, Glass, Brass);
	Price(Roster.Crowns, 99, 60);
	Icon(14, 183, 59, 31);
	Label(FString::Printf(TEXT("%d / %d"), Roster.Defenders.Num(), FVillageRoster::Capacity), 206, 60, 24, Milk, 76);
	if (Map.bLivingVillage)
	{
		const int32 Minutes = Map.MinuteOfDay();
		const int32 Sky = Map.CurrentWeather();
		const TCHAR* Weather[] = {TEXT("Clear"), TEXT("Cloudy"), TEXT("Fog"), TEXT("Showers"), TEXT("Storm")};
		Frame(1151, 30, 254, 60, Glass, Brass);
		Icon(Sky ? 9 + Sky : (Minutes < 360 || Minutes >= 1080 ? 9 : 8), 1189, 60, 38);
		Label(Weather[Sky], 1221, 60, 26, Milk, 88);
		Label(FString::Printf(TEXT("%02d:%02d"), Minutes / 60, Minutes % 60), 1320, 60, 26, Saffron, 70);
	}
	if (Map.InCommandView())
	{
		Frame(485, 30, 470, 60, Glass, Brass);
		Label(TEXT("Command view"), 526, 60, 33, Saffron, 206, false, true);
		Label(FString::Printf(TEXT("[%s]   Return on foot"), *KeyLabel(Map, TEXT("View"))), 751, 60, 24, Milk, 181);
		Frame(35, 729, 587, 49, Glass, Brass);
		Label(FString::Printf(TEXT("%s %s %s %s   Pan       %s / %s   Rotate       %s / %s   Tilt"),
			*KeyLabel(Map, TEXT("Forward")), *KeyLabel(Map, TEXT("Left")), *KeyLabel(Map, TEXT("Back")),
			*KeyLabel(Map, TEXT("Right")), *KeyLabel(Map, TEXT("TurnLeft")), *KeyLabel(Map, TEXT("TurnRight")),
			*KeyLabel(Map, TEXT("TiltUp")), *KeyLabel(Map, TEXT("TiltDown"))), 328, 753, 23, Milk, 546, true);
		return;
	}
	const FString GuideKey = KeyLabel(Map, TEXT("GuideSite"));
	const FVector* Target = Map.ServicePoints.Find(FName(UVillageLedger::Title(Destination)));
	if (Target)
	{
		const FVector Offset = *Target - PlayerOwner->GetPawn()->GetActorLocation();
		const double Angle = FMath::DegreesToRadians(Offset.Rotation().Yaw - PlayerOwner->GetControlRotation().Yaw);
		const float DX = static_cast<float>(FMath::Sin(Angle));
		const float DY = -static_cast<float>(FMath::Cos(Angle));
		Frame(510, 30, 420, 60, Glass, Brass);
		for (float Side : {-1.f, 1.f})
		{
			DrawLine(Left + (546 + DX * 11) * Unit, Top + (60 + DY * 11) * Unit,
				Left + (546 - DX * 8 + Side * DY * 9) * Unit, Top + (60 - DY * 8 - Side * DX * 9) * Unit, Saffron, 3 * Unit);
		}
		Label(FString::Printf(TEXT("%s    /    %.0f m"), UVillageLedger::Title(Destination), Offset.Size2D() / 100.),
			575, 60, 28, Milk, 211, false, true);
		Label(FString::Printf(TEXT("[%s]  Next"), *GuideKey), 809, 60, 23, Saffron, 105);
	}
	Frame(35, 729, 314, 49, Glass, Brass);
	Label(FString::Printf(TEXT("[%s]  Village guide      [%s]  Menu"), *GuideKey, *KeyLabel(Map, TEXT("Menu"))),
		192, 753, 23, Milk, 276, true);
	if (Nearby != EVillageSite::None)
	{
		Frame(454, 692, 532, 74, Glass, Saffron);
		Label(FString::Printf(TEXT("[%s]   %s"), *KeyLabel(Map, TEXT("Interact")), UVillageLedger::Title(Nearby)),
			484, 729, 31, Saffron, 200, false, true);
		Label(Purpose(Nearby), 699, 729, 25, Milk, 262);
	}
	if (GetWorld()->GetTimeSeconds() < Ledger.MusterUntil && !Ledger.Receipt.IsEmpty())
	{
		Frame(454, 622, 532, 55, Glass, Brass);
		Label(Ledger.Receipt, 720, 649, 27, Saffron, 489, true);
	}
}

void AVillageHUD::Stats(const FVillageDefender& Member, float X, float Y)
{
	auto Row = [this, X](int32 Symbol, const TCHAR* Name, float CY, int32 Value, int32 Limit, FLinearColor Colour)
	{
		Icon(Symbol, X + 12, CY, 25);
		Label(Name, X + 35, CY, 25, Milk, 88);
		const float Width = 134 * Unit;
		DrawRect(Night, Left + (X + 127) * Unit, Top + (CY - 5) * Unit, Width, 10 * Unit);
		DrawRect(Colour, Left + (X + 127) * Unit, Top + (CY - 5) * Unit, Width * Value / Limit, 10 * Unit);
		const FString Amount = Symbol == 7 ? FString::Printf(TEXT("%d/%d"), Value, Limit) : FString::FromInt(Value);
		Label(Amount, X + 308, CY, 25, Milk, 80, true);
	};
	Row(7, TEXT("Health"), Y, Member.Health, Member.MaxHealth(), HealthGreen);
	Row(4, TEXT("Power"), Y + 40, Member.Power(), 20, Saffron);
	Row(5, TEXT("Armour"), Y + 80, Member.Armour(), 15, Ice);
}

void AVillageHUD::DrawOffer(const ABlackthornSurvey& Map, const FVillageRoster& Roster, int32 Index)
{
	const float X = Index == 0 ? 293.f : 735.f;
	const float CX = X + 206;
	const FVillageOffer Offer = Roster.Quote(OpenSite, Index, Slot);
	const FVillageDefender& Before = Roster.Defenders[Slot];
	const FVillageDefender& After = Offer.Preview;
	const FName Key = Index == 0 ? TEXT("BuyFirst") : TEXT("BuySecond");
	const bool bHover = Control(Key, X, 236, 412, 380);
	const bool bSelected = Choice == Index;
	Frame(X, 236, 412, 380, Cloth, bSelected ? Saffron : bHover ? Milk : Pewter, 15);
	if (bSelected) Frame(X + 4, 240, 404, 372, Cloth, Brass, 11);
	Frame(X + 18, 253, 44, 39, bSelected ? Saffron : Night, Brass, 8);
	Label(KeyLabel(Map, Key), X + 40, 272, 28, bSelected ? Night : Milk, 32, true, true);
	if (Offer.Price) Price(Offer.Price, X + 349, 272);
	if (Offer.Blocked)
		Label(Offer.Blocked, X + 349, Offer.Price ? 306 : 272, 22, Coral, 108, true);

	const bool bRecruit = OpenSite == EVillageSite::Barracks;
	if (bRecruit) Portrait(After.ClassId, CX, 320, 145);
	else
	{
		const int32 Item = OpenSite == EVillageSite::Food ? 0 : OpenSite == EVillageSite::Chapel ? 2 : 4;
		Trim(CX - 69, 251, 138, 138, 0, 0, 256, 256, ClearTint);
		Icon(Item + Index, CX, 320, 102);
		Trim(CX - 69, 251, 138, 138, 257, 1, 254, 254, ClearTint);
	}
	Label(Offer.Label, CX, 414, 40, bSelected ? Saffron : Milk, 362, true, true);
	if (bRecruit)
	{
		Label(Index == 0 ? TEXT("Front line   /   Gate duty") : TEXT("Ranged   /   Lookout duty"),
			CX, 450, 24, Silver, 333, true);
		Stats(After, X + 32, 493);
		return;
	}

	const bool bFirst = Index == 0;
	FString Caption, Detail, Extra;
	int32 Value = 0, Result = 0;
	if (OpenSite == EVillageSite::Food)
	{
		Caption = FString::Printf(TEXT("Restores up to %d HP"), Before.Healing(Index));
		Detail = TEXT("Health");
		Value = Before.Health;
		Result = After.Health;
		Extra = FString::Printf(TEXT("+%d HP now     /     %d maximum"), Result - Value, After.MaxHealth());
	}
	else if (OpenSite == EVillageSite::Chapel)
	{
		Caption = bFirst ? TEXT("Raises current and maximum health") : TEXT("Adds healing to every meal");
		Detail = bFirst ? TEXT("Maximum HP") : TEXT("Rye loaf healing");
		Value = bFirst ? Before.MaxHealth() : Before.Healing(0);
		Result = bFirst ? After.MaxHealth() : After.Healing(0);
		Extra = bFirst ? FString::Printf(TEXT("Health    %d   to   %d"), Before.Health, After.Health)
			: FString::Printf(TEXT("Stew    %d   to   %d HP"), Before.Healing(1), After.Healing(1));
	}
	else
	{
		Caption = bFirst ? TEXT("Increase power") : TEXT("Increase armour");
		Detail = bFirst ? TEXT("Power") : TEXT("Armour");
		Value = bFirst ? Before.Power() : Before.Armour();
		Result = bFirst ? After.Power() : After.Armour();
		Extra = FString::Printf(TEXT("Tier    %d   to   %d     /     %d"), bFirst ? Before.Weapon : Before.Gear,
			bFirst ? After.Weapon : After.Gear, FVillageRoster::MaxTier);
	}
	Label(Caption, CX, 450, 24, Silver, 357, true);
	Frame(X + 25, 477, 362, 63, Night, Pewter, 9);
	Label(Detail, X + 44, 508, 26, Milk, 156);
	Label(FString::FromInt(Value), X + 236, 508, 30, Milk, 53, true);
	Label(TEXT(">"), X + 284, 508, 27, Saffron, 21, true);
	Label(FString::FromInt(Result), X + 334, 508, 30, Result > Value ? HealthGreen : Silver, 52, true);
	Label(Extra, CX, 574, 26, Result > Value ? Milk : Silver, 350, true);
}

void AVillageHUD::DrawCastle(const ABlackthornSurvey& Map, const UVillageLedger& Ledger)
{
	const FVillageRoster& Roster = Ledger.GetRoster();
	const FVillageDefender& Member = Roster.Defenders[Slot];
	const int32 Count = Roster.Defenders.Num();
	int32 Healthy = 0, Upgrades = 0, Charms = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVillageDefender& Defender = Roster.Defenders[Index];
		Healthy += Defender.Health == Defender.MaxHealth() ? 1 : 0;
		Upgrades += Defender.Weapon + Defender.Gear;
		Charms += int32(Defender.bLocket) + int32(Defender.bHearthstone);
		const float Y = 251 + Index * 33;
		const TCHAR* Name = FVillageRoster::Name(Index);
		const bool bHover = Control(FName(Name), 293, Y - 15, 412, 30);
		const bool bCurrent = Index == Slot;
		Frame(293, Y - 15, 412, 30, bCurrent ? Brass : Cloth, bCurrent || bHover ? Saffron : Pewter);
		Label(Name, 315, Y, 23, Milk, 124, false, true);
		Label(Defender.Definition().Name, 447, Y, 24, Milk, 121);
		Icon(7, 580, Y, 21);
		Label(FString::Printf(TEXT("%d/%d"), Defender.Health, Defender.MaxHealth()), 602, Y, 24, Milk, 86);
	}
	for (int32 Index = Count; Index < FVillageRoster::Capacity; ++Index)
	{
		const float Y = 251 + Index * 33;
		Frame(293, Y - 15, 412, 30, Night, Pewter);
		Label(TEXT("Vacant"), 315, Y, 22, Silver, 135, false, true);
		if (Index == Count) Label(TEXT("Recruit at the barracks"), 447, Y, 23, Silver, 236);
	}
	Label(FString::Printf(TEXT("Garrison   %d / %d        Full health   %d        Upgrades   %d        Charms   %d        Spent   %d"),
		Count, FVillageRoster::Capacity, Healthy, Upgrades, Charms, Roster.Spent),
		720, 185, 27, Milk, 810, true);
	Frame(735, 236, 412, 380, Cloth, Brass, 15);
	Portrait(Member.ClassId, 820, 314, 114);
	Label(FVillageRoster::Name(Slot), 903, 289, 39, Saffron, 224, false, true);
	Label(Member.Definition().Name, 903, 325, 25, Milk, 215);
	Label(Ledger.ActivityFor(Slot), 903, 355, 23, Silver, 217);
	Stats(Member, 767, 404);
	Label(FString::Printf(TEXT("Weapon tier %d     /     Gear tier %d"), Member.Weapon, Member.Gear), 941, 536, 25, Milk, 346, true);
	const TCHAR* Worn = Member.bLocket && Member.bHearthstone ? TEXT("Iron locket   /   Hearthstone")
		: Member.bLocket ? TEXT("Iron locket") : Member.bHearthstone ? TEXT("Hearthstone") : TEXT("No charms equipped");
	Label(Worn, 941, 575, 25, Silver, 346, true);
	Label(FString::Printf(TEXT("[%s / %s]   Change defender     /     This session only"), *KeyLabel(Map, TEXT("TurnLeft")),
		*KeyLabel(Map, TEXT("TurnRight"))), 720, 651, 25, Milk, 821, true);
	Button(TEXT("Interact"), TEXT("Return to village"), 557, 690, 326, true);
}

void AVillageHUD::DrawPanel(const ABlackthornSurvey& Map, const UVillageLedger& Ledger)
{
	const FVillageRoster& Roster = Ledger.GetRoster();
	const int32 Count = Roster.Defenders.Num();
	DrawRect(VillageColour(3, 0, 23, 113), 0, 0, Canvas->SizeX, Canvas->SizeY);
	Frame(248, 64, 944, 652, Glass, Brass, 20);
	DrawForecast(Map,34);
	Price(Roster.Crowns, 344, 115);
	Label(UVillageLedger::Title(OpenSite), 720, 114, 54, Milk, 478, true, true);
	Trim(407, 86, 118, 58, 0, 384, 255, 127, Brass);
	Trim(915, 86, 118, 58, 0, 384, 255, 127, Brass);
	const bool bClose = Control(TEXT("Interact"), 1044, 93, 104, 44);
	Frame(1044, 93, 104, 44, bClose ? Chilli : Cloth, bClose ? Milk : Pewter, 8);
	Label(FString::Printf(TEXT("%s   Exit"), *KeyLabel(Map, TEXT("Interact"))), 1096, 115, 23, Milk, 84, true);
	Frame(293, 155, 854, 60, Cloth, Pewter);

	if (OpenSite == EVillageSite::Castle)
	{
		DrawCastle(Map, Ledger);
		return;
	}

	const bool bRecruit = OpenSite == EVillageSite::Barracks;
	if (bRecruit)
	{
		Icon(14, 328, 185, 36);
		Label(FString::Printf(TEXT("Garrison     %d / %d"), Count, FVillageRoster::Capacity), 364, 185, 26, Milk, 215);
		Label(Count < FVillageRoster::Capacity ? FString::Printf(TEXT("Next recruit      %s"), FVillageRoster::Name(Count))
			: FString(TEXT("Roster full")), 736, 185, 27, Saffron, 290, true);
		Label(TEXT("Choose a class"), 967, 185, 24, Silver, 157);
	}
	else
	{
		const FVillageDefender& Member = Roster.Defenders[Slot];
		for (int32 I = 0; I < 2; ++I)
		{
			const FName Key = I == 0 ? TEXT("TurnLeft") : TEXT("TurnRight");
			const float X = I == 0 ? 308.f : 1039.f;
			const bool bHover = Count > 1 && Control(Key, X, 164, 93, 42);
			Frame(X, 164, 93, 42, bHover ? Brass : Night, bHover ? Saffron : Pewter, 8);
			Label(I == 0 ? FString::Printf(TEXT("<   %s"), *KeyLabel(Map, Key)) : FString::Printf(TEXT("%s   >"), *KeyLabel(Map, Key)),
				X + 46, 185, 26, Count > 1 ? Milk : Silver, 73, true);
		}
		Label(FString::Printf(TEXT("%s    /    %s"), FVillageRoster::Name(Slot), Member.Definition().Name), 444, 185, 31, Milk, 274, false, true);
		Icon(7, 747, 185, 23);
		Label(FString::Printf(TEXT("%d / %d HP"), Member.Health, Member.MaxHealth()), 776, 185, 25, Milk, 145);
		Label(FString::Printf(TEXT("%d of %d"), Slot + 1, Count), 941, 185, 23, Silver, 84);
	}
	DrawOffer(Map, Roster, 0);
	DrawOffer(Map, Roster, 1);
	const FVillageOffer Offer = Roster.Quote(OpenSite, Choice, Slot);
	const TCHAR* Verb = bRecruit ? TEXT("Recruit") : OpenSite == EVillageSite::Chapel ? TEXT("Equip")
		: OpenSite == EVillageSite::Smith ? TEXT("Upgrade") : TEXT("Buy");
	const bool bAllowed = !Offer.Blocked && !Ledger.bAwaitingReply;
	FString Balance = FString::Printf(TEXT("%d Crowns left after purchase"), Roster.Crowns - Offer.Price);
	if (Offer.Blocked)
	{
		Balance = Offer.Shortfall > 0
			? FString::Printf(TEXT("%d more Crowns needed"), Offer.Shortfall)
			: FString(Offer.Blocked);
	}
	const bool bReceipt = !Ledger.Receipt.IsEmpty();
	if (bReceipt) Label(Ledger.Receipt, 500, 651, 25, Milk, 402, true);
	Label(Balance, bReceipt ? 940 : 720, 651, 26, Offer.Blocked ? Coral : Milk, 408, true);
	const FString Confirm = Ledger.bAwaitingReply ? FString(TEXT("Waiting for host"))
		: !Offer.Price ? FString(TEXT("Fully upgraded"))
		: FString::Printf(TEXT("%s %s    /    %d"), Verb, Offer.Label, Offer.Price);
	Button(TEXT("Confirm"), Confirm, 515, 690, 410, true, bAllowed);
	Frame(525, 756, 390, 38, Glass, Pewter, 7);
	Label(FString::Printf(TEXT("[%s / %s]   Select       [%s]   Confirm"), *KeyLabel(Map, TEXT("BuyFirst")),
		*KeyLabel(Map, TEXT("BuySecond")), *KeyLabel(Map, TEXT("Confirm"))), 720, 775, 24, Milk, 352, true);
}
