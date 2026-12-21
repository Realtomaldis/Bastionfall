#include "Blackthorn/VillageHUD.h"

#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/EndlessRules.h"
#include "Camera/PlayerCameraManager.h"
#include "Blackthorn/VillageLedger.h"
#include "Blackthorn/VillageGuard.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	FLinearColor VillageColour(uint8 R, uint8 G, uint8 B, uint8 A = 255)
	{
		return FLinearColor::FromSRGBColor(FColor(R, G, B, A));
	}

	const FLinearColor Milk = VillageColour(242,239,229);
	const FLinearColor Saffron = VillageColour(245,185,20);
	const FLinearColor Brass = VillageColour(183,143,45);
	const FLinearColor Night = VillageColour(20,21,22);
	const FLinearColor Glass = VillageColour(20,21,22,241);
	const FLinearColor Cloth = VillageColour(57,69,72,235);
	const FLinearColor Pewter = VillageColour(102,122,127);
	const FLinearColor Silver = VillageColour(165,188,194);
	const FLinearColor HealthGreen = VillageColour(22,200,121);
	const FLinearColor Chilli = VillageColour(200,50,50);
	const FLinearColor Coral = VillageColour(255,114,103);
	const FLinearColor Ice = VillageColour(38,157,184);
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
	// Dry paint runs past the box, keeping the text and hit target inside the solid area.
	if (!Brush)
	{
		DrawRect(Fill,Left+X*Unit,Top+Y*Unit,W*Unit,H*Unit);
		return;
	}
	const float Bleed = FMath::Clamp(Radius*.45f,2.f,7.f);
	DrawTexture(Brush,Left+(X-Bleed)*Unit,Top+(Y-2)*Unit,(W+2*Bleed)*Unit,(H+4)*Unit,
		0,0,1,1,Fill);
	if (H>28 && W>75)
	{
		Border.A *= Border==Saffron ? .98f : .52f;
		DrawTexture(Brush,Left+(X+6)*Unit,Top+(Y+H-4)*Unit,(W-12)*Unit,
			(Border.A>.8f ? 4 : 2)*Unit,0,0,1,1,Border);
	}
}

void AVillageHUD::Icon(int32 Index, float X, float Y, float Size)
{
	const auto Tint = Index==7 ? Chilli : Index==6 || Index==15 ? Saffron : Milk;
	if (Icons) DrawTexture(Icons, Left + (X - Size / 2) * Unit, Top + (Y - Size / 2) * Unit,
		Size * Unit, Size * Unit, (Index % 4) * .25f, (Index / 4) * .25f, .25f, .25f,Tint);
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
	Frame(X, Y, W, 52, bGold ? Saffron : bHover ? Cloth : Night, bGold || bHover ? Saffron : Pewter, 10);
	if (bGold || bHover)
	{
		const float AX = Left+(X+21)*Unit, AY = Top+(Y+26)*Unit;
		for (float Side : {-1.f,1.f})
		{
			DrawLine(AX,AY-11*Unit,AX+Side*7*Unit,AY,Colour,2*Unit);
			DrawLine(AX,AY+11*Unit,AX+Side*7*Unit,AY,Colour,2*Unit);
		}
		DrawLine(AX,AY-15*Unit,AX,AY+15*Unit,Colour,1.5f*Unit);
	}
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
		Label(TEXT("Bastionfall"), 296, 167, 123, Saffron, 510, true, true);
		Label(TEXT("THE  SEVENTEENTH  WINTER"), 296, 235, 30, Saffron, 424, true, true);
		Frame(125,266,342,5,Saffron,Saffron);

		if (Map.bEndlessReady && !Map.Wave && !bEntered && GetNetMode() == NM_Standalone)
			Button(TEXT("Story"), TEXT("Story Mode"), 78, 359, 330, MenuIndex == 4);
		Button(TEXT("EnterVillage"), bEntered ? TEXT("Resume") : TEXT("Enter village"), 78, 427, 330, MenuIndex == 0);
		Button(TEXT("GuidePage"), TEXT("Field guide"), 78, 495, 330, MenuIndex == 1);
		Button(TEXT("CreditsPage"), TEXT("Credits"), 78, 563, 330, MenuIndex == 2);
		if (Map.bEndlessReady && Map.HasAuthority() && !Map.Wave)
			Button(TEXT("Endless"), TEXT("Endless"), 78, 631, 330, MenuIndex == 3);
		if (Map.IsFirstLight())
			Button(TEXT("ReturnVillage"), TEXT("Main menu"), 78, 631, 330, MenuIndex == 3);
		Label(Map.IsFirstLight() ? TEXT("First Light") : TEXT("Blackthorn Hollow"), 80, 738, 32, Milk, 386, false, true);
		Frame(974, 726, 432, 52, Glass, Pewter);
		Label(FString::Printf(TEXT("%s / %s   Navigate       %s   Select"), *KeyLabel(Map, TEXT("TurnLeft")),
			*KeyLabel(Map, TEXT("TurnRight")), *KeyLabel(Map, TEXT("Confirm"))), 1190, 752, 24, Milk, 391, true);
		return;
	}

	const bool bGuide = Page == EPage::Guide;
	Frame(304, 129, 832, 548, Glass, Brass, 18);
	Label(bGuide ? TEXT("Field guide") : TEXT("Credits"), 720, 191, 55, Milk, 640, true, true);
	Frame(620,226,200,5,Saffron,Saffron);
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
		Row(1, TEXT("M   /   I   /   R   /   H"), TEXT("Map   /   Equipment   /   Gear wheel   /   Guide"));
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
		Row(3, TEXT("Interface"), TEXT("Blackthorn   /   Painted field guide"));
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
	const float Width = 86.f;
	const bool Timed = Map.NextWaveAt>0.;
	const float Extra = Timed ? 148.f : 0.f;
	const float Half = (244.f + Extra + Width * Map.IncomingRoads.Num()) * .5f;
	const double ForecastYaw = PlayerOwner->PlayerCameraManager ?
		PlayerOwner->PlayerCameraManager->GetCameraRotation().Yaw : PlayerOwner->GetControlRotation().Yaw;
	Frame(720-Half,Y-18,Half*2,36,Glass,Brass);
	Label(TEXT("Incoming"),733-Half,Y,19,Saffron,78,false,true);
	for (int32 I=0; I<Map.IncomingRoads.Num(); ++I)
	{
		const int32 Road = Map.IncomingRoads[I];
		if (Road < 0 || Road >= 4) continue;
		const float X = 822.f-Half + Width*I;
		const double Angle = FMath::DegreesToRadians(90.*Road-ForecastYaw);
		const float DX = float(FMath::Sin(Angle)), DY = -float(FMath::Cos(Angle));
		for (float Side : {-1.f,1.f})
			DrawLine(Left+(X+6*DX)*Unit,Top+(Y+6*DY)*Unit,
				Left+(X-4*DX+Side*DY*5)*Unit,Top+(Y-4*DY-Side*DX*5)*Unit,Chilli,2*Unit);
		Label(FString::Printf(TEXT("%d. %s"),I+1,Names[Road]),X+12,Y,18,Milk,65);
	}
	Label(FString::Printf(TEXT("Clear   +%d crowns"),Endless::Reward(Map.Wave)),720+Half-139-Extra,Y,18,Saffron,126);
	if (Timed)
	{
		const int32 Seconds=FMath::Clamp(FMath::CeilToInt(Map.NextWaveAt-Map.Clock()),0,60);
		FString Countdown=FString::Printf(TEXT("%d:%02d"),Seconds/60,Seconds%60);
		if (Map.HasAuthority()) Countdown+=FString::Printf(TEXT("   [%s] Start"),*KeyLabel(Map,TEXT("Confirm")));
		Label(Countdown,720+Half-147,Y,18,Seconds<=10 ? Coral : Milk,136);
	}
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
		DrawForecast(Map,38);
	}
	const bool Forecast = Map.bPreparingWave && Map.Wave && !Map.IncomingRoads.IsEmpty();
	Frame(26,20,160,36,Glass,Brass);
	Icon(6,47,38,22);
	Label(FString::FromInt(Roster.Crowns),65,38,20,Saffron,54);
	Icon(14,128,38,21);
	Label(FString::FromInt(Roster.Defenders.Num()),146,38,19,Milk,31);
	if (Map.bLivingVillage)
	{
		const int32 Minutes = Map.MinuteOfDay();
		const int32 Sky = Map.CurrentWeather();
		const TCHAR* Weather[] = {TEXT("Clear"), TEXT("Cloudy"), TEXT("Fog"), TEXT("Showers"), TEXT("Storm")};
		Frame(1238,20,176,36,Glass,Brass);
		Icon(Sky ? 9 + Sky : (Minutes < 360 || Minutes >= 1080 ? 9 : 8),1259,38,23);
		Label(Weather[Sky],1279,38,18,Milk,64);
		Label(FString::Printf(TEXT("%02d:%02d"),Minutes/60,Minutes%60),1351,38,19,Saffron,53);
	}
	if (Map.InCommandView())
	{
		if (!Forecast)
		{
			Frame(566,20,308,36,Glass,Brass);
			Label(TEXT("Command view"),582,38,20,Saffron,133,false,true);
			Label(FString::Printf(TEXT("[%s] Return on foot"),*KeyLabel(Map,TEXT("View"))),720,38,18,Milk,141);
		}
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
		const float Y = Forecast ? 80.f : 38.f;
		Frame(550,Y-18,340,36,Glass,Brass);
		for (float Side : {-1.f,1.f})
			DrawLine(Left+(579+DX*8)*Unit,Top+(Y+DY*8)*Unit,
				Left+(579-DX*6+Side*DY*6)*Unit,Top+(Y-DY*6-Side*DX*6)*Unit,Saffron,2*Unit);
		Label(FString::Printf(TEXT("%s    /    %.0f m"),UVillageLedger::Title(Destination),Offset.Size2D()/100.),
			604,Y,20,Milk,174,false,true);
		Label(FString::Printf(TEXT("[%s] Next"),*GuideKey),799,Y,18,Saffron,78);
	}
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
		if (Symbol!=7) Icon(Symbol, X + 12, CY, 25);
		Label(Name, X + 35, CY, 25, Milk, 88);
		if (Symbol==7) Hearts(X+127,CY-11,Value,Limit,23);
		const float Width = 134 * Unit;
		if (Symbol!=7)
		{
			DrawRect(Night, Left + (X + 127) * Unit, Top + (CY - 5) * Unit, Width, 10 * Unit);
			DrawRect(Colour, Left + (X + 127) * Unit, Top + (CY - 5) * Unit, Width * Value / Limit, 10 * Unit);
		}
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
	if (bSelected) Frame(X+12,238,388,6,Saffron,Saffron);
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
	constexpr int32 Rows = 11;
	const int32 FirstRow = Slot / Rows * Rows;
	int32 Healthy = 0, Upgrades = 0, Charms = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVillageDefender& Defender = Roster.Defenders[Index];
		Healthy += Defender.Health == Defender.MaxHealth() ? 1 : 0;
		Upgrades += Defender.Weapon + Defender.Gear;
		Charms += int32(Defender.bLocket) + int32(Defender.bHearthstone);
		if (Index < FirstRow || Index >= FirstRow + Rows) continue;
		const float Y = 251 + (Index - FirstRow) * 33;
		const FString Name = FVillageRoster::Name(Index);
		const bool bHover = Control(FName(*Name), 293, Y - 15, 412, 30);
		const bool bCurrent = Index == Slot;
		Frame(293, Y - 15, 412, 30, bCurrent ? Brass : Cloth, bCurrent || bHover ? Saffron : Pewter);
		Label(Name, 315, Y, 23, Milk, 124, false, true);
		Label(Defender.Definition().Name, 447, Y, 24, Milk, 121);
		Icon(7, 580, Y, 21);
		Label(FString::Printf(TEXT("%d/%d"), Defender.Health, Defender.MaxHealth()), 602, Y, 24, Milk, 86);
	}
	for (int32 Index = Count; Index < FirstRow + Rows; ++Index)
	{
		const float Y = 251 + (Index - FirstRow) * 33;
		Frame(293, Y - 15, 412, 30, Night, Pewter);
		Label(TEXT("Vacant"), 315, Y, 22, Silver, 135, false, true);
		if (Index == Count) Label(TEXT("Recruit at the barracks"), 447, Y, 23, Silver, 236);
	}
	Label(FString::Printf(TEXT("Garrison   %d        Full health   %d        Upgrades   %d        Charms   %d        Spent   %d"),
		Count, Healthy, Upgrades, Charms, Roster.Spent),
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
	DrawRect(VillageColour(20,21,22,138), 0, 0, Canvas->SizeX, Canvas->SizeY);
	Frame(248, 64, 944, 652, Glass, Brass, 20);
	DrawForecast(Map,34);
	Price(Roster.Crowns, 344, 115);
	Label(UVillageLedger::Title(OpenSite), 720, 114, 54, Saffron, 478, true, true);
	Frame(562,141,316,4,Saffron,Saffron);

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
		Label(FString::Printf(TEXT("Garrison     %d"), Count), 364, 185, 26, Milk, 215);
		Label(FString::Printf(TEXT("Next recruit      %s"), *FVillageRoster::Name(Count)), 736, 185, 27, Saffron, 290, true);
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
		Label(FString::Printf(TEXT("%s    /    %s"), *FVillageRoster::Name(Slot), Member.Definition().Name), 444, 185, 31, Milk, 274, false, true);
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

// The chart and equipment screens are local overlays. Combat continues on the host.
void AVillageHUD::SetOverlay(FName Mode, ABlackthornSurvey& Map)
{
	const bool WasOpen = !Overlay.IsNone() || bFreeCursor;
	bFreeCursor = Mode==TEXT("Cursor");
	Overlay = bFreeCursor ? NAME_None : Mode;
	const bool Opened = !Mode.IsNone();
	if (Opened!=WasOpen)
	{
		if (APawn* Pawn=PlayerOwner->GetPawn())
		{
			if (Opened) Pawn->DisableInput(PlayerOwner);
			else if (PlayerOwner->GetViewTarget()==Pawn) Pawn->EnableInput(PlayerOwner);
		}
		Map.CommandCursor(Opened || (Map.InCommandView() && !Map.Riding));
	}
	Controls.Reset();
	Cue(Opened ? TEXT("Page") : TEXT("Close"),.28f);
}

bool AVillageHUD::OverlayInput(FName Key, ABlackthornSurvey& Map)
{
	if (ShowingTitle() || Shopping() || !Map.BastionHP ||
		(!Map.InCommandView() && PlayerOwner->GetViewTarget()!=PlayerOwner->GetPawn())) return false;
	if (Key==TEXT("Chart") || Key==TEXT("Kit") || Key==TEXT("Wheel"))
	{
		SetOverlay(Overlay==Key ? NAME_None : Key,Map);
		return true;
	}
	if (Key==TEXT("Cursor") && Overlay.IsNone() && (!Map.InCommandView() || Map.Riding))
	{
		SetOverlay(bFreeCursor ? NAME_None : Key,Map);
		return true;
	}
	if (Key==TEXT("Select"))
	{
		float X,Y;
		if (Mouse(X,Y))
		{
			if (Overlay.IsNone() && X>=1258 && X<=1414 && Y>=612 && Y<=786)
			{
				SetOverlay(TEXT("Chart"),Map);
				return true;
			}
			if (Overlay==TEXT("Kit"))
			{
				for (int32 I=0; I<8; ++I)
				{
					const float U=512+116*(I%3), V=245+116*(I/3);
					if (X>=U && X<U+106 && Y>=V && Y<V+106)
					{
						GearIndex=I;
						return true;
					}
				}
			}
			if (Overlay==TEXT("Wheel"))
			{
				SetOverlay(TEXT("Kit"),Map);
				return true;
			}
		}
	}
	if (Overlay.IsNone() && !bFreeCursor) return false;
	if (Key==TEXT("Next") || Key==TEXT("Previous"))
		GearIndex=(GearIndex+(Key==TEXT("Next") ? 1 : 7))%8;
	if (Key==TEXT("Menu") || Key==TEXT("Interact") || Key==TEXT("Select") || Key==TEXT("Confirm"))
		SetOverlay(NAME_None,Map);
	return true;
}

void AVillageHUD::Hearts(float X,float Y,int32 HP,int32 Max,float Size)
{
	if (!Icons || Max<=0) return;
	for (int32 I=0; I<5; ++I)
	{
		const float Ratio=FMath::Clamp(5.f*HP/Max-I,0.f,1.f);
		const float U=Left+(X+I*Size*1.1f)*Unit,V=Top+Y*Unit,S=Size*Unit;
		DrawTexture(Icons,U,V,S,S,.75f,.25f,.25f,.25f,VillageColour(112,125,128));
		if (Ratio>0.f) DrawTexture(Icons,U,V,S*Ratio,S,.75f,.25f,.25f*Ratio,.25f,Chilli);
	}
}

void AVillageHUD::DrawField(const ABlackthornSurvey& Map,const UVillageLedger& Ledger)
{
	const auto& Members=Ledger.GetRoster().Defenders;
	const int32 Who=Map.Riding ? Map.Riding : Map.InCommandView() ? Map.Chosen : 0;
	const int32 Index=Members.IsValidIndex(Who) ? Who : 0;
	const auto& Member=Members[Index];
	if (!Overlay.IsNone())
	{
		DrawRect(VillageColour(20,21,22,168),0,0,Canvas->SizeX,Canvas->SizeY);
		if (Overlay==TEXT("Chart")) DrawChart(Map,Ledger,true);
		else DrawEquipment(Member,Index,Ledger.GetRoster().Spent);
		return;
	}
	const bool Above=Map.InCommandView() && !Map.Riding;
	const float X=26, Y=Above ? 654 : 728;
	Frame(X,Y,186,58,Glass,Pewter);
	Label(FVillageRoster::Name(Index),X+12,Y+16,19,Saffron,86,false,true);
	Label(Member.Definition().Name,X+100,Y+16,16,Silver,76);
	Hearts(X+11,Y+29,Member.Health,Member.MaxHealth(),19);
	Label(FString::Printf(TEXT("%d/%d"),Member.Health,Member.MaxHealth()),X+122,Y+39,16,Milk,58);
	DrawChart(Map,Ledger,false);
}

void AVillageHUD::DrawChart(const ABlackthornSurvey& Map,const UVillageLedger& Ledger,bool Large)
{
	const float X=Large ? 563 : 1265, Y=Large ? 90 : 619, S=Large ? 620 : 142;
	static constexpr int Symbols[]={14,4,0,2,5};
	if (Large)
	{
		Frame(241,76,958,658,Glass,Brass);
		Label(TEXT("Blackthorn"),273,147,53,Saffron,266,false,true);
		Label(TEXT("HOLLOW   /   FIELD MAP"),276,197,21,Milk,245);
		Frame(274,222,232,5,Saffron,Saffron);
		Label(TEXT("Your position"),307,276,23,Saffron,197);
		Label(TEXT("Garrison"),307,319,23,Ice,197);
		Label(TEXT("Raiders"),307,362,23,Coral,197);
		Label(TEXT("Locations"),274,428,30,Milk,228,false,true);
		for (int I=0; I<5; ++I)
		{
			if (Map.IsFirstLight() && !Map.ServicePoints.Contains(FName(UVillageLedger::Title(EVillageSite(I))))) continue;
			Icon(Symbols[I],285,471+36*I,24);
			Label(UVillageLedger::Title(EVillageSite(I)),308,471+36*I,21,Silver,210);
		}
		Label(TEXT("[M]   Return to battle"),274,689,23,Saffron,246);
	}
	else Frame(1258,612,156,174,Glass,Brass);
	if (Chart) DrawTexture(Chart,Left+X*Unit,Top+Y*Unit,S*Unit,S*Unit,0,0,1,1);
	auto Plot=[=](FVector P)
	{
		return FVector2D(X+S*(.5+FMath::Clamp(P.Y/16000.,-.48,.48)),
			Y+S*(.5-FMath::Clamp(P.X/16000.,-.48,.48)));
	};
	auto Mark=[this](FVector2D P,float R,FLinearColor Tint)
	{
		const float A=Left+P.X*Unit,B=Top+P.Y*Unit;
		DrawRect(Night,A-(R+2)*Unit,B-(R+2)*Unit,2*(R+2)*Unit,2*(R+2)*Unit);
		DrawRect(Tint,A-R*Unit,B-R*Unit,2*R*Unit,2*R*Unit);
	};
	if (Large)
	{
		Mark({285,276},6,Saffron); Mark({285,319},5,Ice); Mark({285,362},5,Chilli);
	}
	for (int I=0; I<5; ++I)
	{
		const FVector* Door=Map.ServicePoints.Find(FName(UVillageLedger::Title(EVillageSite(I))));
		if (!Door) continue;
		const auto P=Plot(*Door);
		Mark(P,Large ? 13 : 2,Large ? Night : Milk);
		if (Large) Icon(Symbols[I],P.X,P.Y,23);
	}
	FVector Player=PlayerOwner->GetPawn()->GetActorLocation();
	if (Map.Riding) Mark(Plot(Player),Large ? 5 : 2,Ice);
	for (int32 I=1; I<Ledger.Recruits.Num(); ++I)
	{
		const auto* Soldier=Ledger.Recruits[I].Get();
		if (!IsValid(Soldier) || !Ledger.GetRoster().Defenders.IsValidIndex(I) || !Ledger.GetRoster().Defenders[I].Health) continue;
		if (I==Map.Riding) Player=Soldier->GetActorLocation();
		else Mark(Plot(Soldier->GetActorLocation()),Large ? 4 : 2,Ice);
	}
	if (Map.HasAuthority())
	{
		for (const auto& Entry: Map.Raiders)
			if (Entry.IsValid() && Entry->LiveRaider()) Mark(Plot(Entry->GetActorLocation()),Large ? 4 : 2,Chilli);
	}
	else
	{
		for (TActorIterator<AVillageGuard> It(GetWorld()); It; ++It)
			if (It->LiveRaider()) Mark(Plot(It->GetActorLocation()),Large ? 4 : 2,Chilli);
	}
	const auto Point=Plot(Player);
	Mark(Point,Large ? 6 : 3,Saffron);
	const float A=FMath::DegreesToRadians(float(PlayerOwner->PlayerCameraManager->GetCameraRotation().Yaw));
	const FVector2D Ray(FMath::Sin(A),-FMath::Cos(A));
	for (float Side : {-1.f,1.f})
	{
		const FVector2D Tip=Point+(Ray*1.7+FVector2D(-Ray.Y,Ray.X)*Side)*(Large ? 14. : 7.);
		DrawLine(Left+Point.X*Unit,Top+Point.Y*Unit,Left+Tip.X*Unit,Top+Tip.Y*Unit,Saffron,1.6f*Unit);
	}
	Label(TEXT("N"),X+S*.5f,Y+14,Large ? 27 : 17,Milk,32,true,true);
	if (!Large) Label(Map.InCommandView() && !Map.Riding ? TEXT("[M]   Map") : TEXT("M  Map   /   Alt  Cursor"),1336,773,17,Saffron,145,true);
}

void AVillageHUD::DrawEquipment(const FVillageDefender& M,int32 Index,int32 Spent)
{
	const bool Bow=M.ClassId==1;
	const TCHAR* Names[]={Bow ? TEXT("Longbow") : TEXT("Sword"),TEXT("Armour"),TEXT("Iron locket"),
		TEXT("Hearthstone"),TEXT("Rye loaf"),TEXT("Hearth stew"),TEXT("Vitality"),TEXT("Crowns spent")};
	const TCHAR* Descriptions[]={Bow ? TEXT("Aim and loose at range") : TEXT("Strike at close range"),
		TEXT("Protection from attacks"),TEXT("Adds 20 maximum health"),TEXT("Improves food healing"),
		TEXT("Healing at the food shop"),TEXT("Healing at the food shop"),TEXT("Current and maximum health"),
		TEXT("Your garrison investment")};
	const int Symbols[]={4,5,2,3,0,1,7,6};
	const FString Details[]={FString::Printf(TEXT("Tier %d   /   %d power"),M.Weapon,M.Power()),
		FString::Printf(TEXT("Tier %d   /   %d armour"),M.Gear,M.Armour()),
		FString(M.bLocket ? TEXT("Equipped") : TEXT("Available at the chapel")),
		FString(M.bHearthstone ? TEXT("Equipped") : TEXT("Available at the chapel")),
		FString::Printf(TEXT("+%d health"),M.Healing(0)),FString::Printf(TEXT("+%d health"),M.Healing(1)),
		FString::Printf(TEXT("%d / %d"),M.Health,M.MaxHealth()),FString::FromInt(Spent)};
	float MX,MY;
	const bool Hover=Mouse(MX,MY);
	auto Tile = [&](int I,float X,float Y,float Size,bool Selected)
	{
		const auto Tint=Selected ? Night : Milk;
		if (I==0 && Armoury)
			DrawTexture(Armoury,Left+X*Unit,Top+Y*Unit,Size*Unit,Size*Unit,Bow ? .5f : 0.f,.5f,.5f,.5f,Tint);
		else if (Icons)
			DrawTexture(Icons,Left+X*Unit,Top+Y*Unit,Size*Unit,Size*Unit,
				(Symbols[I]%4)*.25f,(Symbols[I]/4)*.25f,.25f,.25f,Tint);
	};
	if (Overlay==TEXT("Wheel"))
	{
		if (Hover)
		{
			const float A=MX-720,B=MY-405;
			const float Radius=FMath::Sqrt(A*A+B*B);
			if (Radius>144 && Radius<287)
				GearIndex=(FMath::RoundToInt(FMath::Atan2(A,-B)*4.f/PI)+8)%8;
		}
		Frame(576,265,288,280,Glass,Pewter);
		for (int I=0; I<8; ++I)
		{
			const float Angle=PI*.25f*I;
			if (Arc) DrawTexture(Arc,Left+440*Unit,Top+125*Unit,560*Unit,560*Unit,0,0,1,1,
				I==GearIndex ? Saffron : Glass,BLEND_Translucent,1,false,45.f*I,FVector2D(.5,.5));
			const float X=720+208*FMath::Sin(Angle),Y=405-208*FMath::Cos(Angle);
			Tile(I,X-26,Y-26,52,I==GearIndex);
			const FVector2D Axis(FMath::Sin(Angle),-FMath::Cos(Angle));
			const FVector2D Rim=FVector2D(720,405)+Axis*252.;
			for (float Sign : {-1.f,1.f})
			{
				const FVector2D Tip=Rim+Axis*7.+FVector2D(Axis.Y,-Axis.X)*Sign*6.;
				DrawLine(Left+Rim.X*Unit,Top+Rim.Y*Unit,Left+Tip.X*Unit,Top+Tip.Y*Unit,
					I==GearIndex ? Night : Brass,2*Unit);
			}
		}
		Label(Names[GearIndex],720,367,36,Saffron,230,true,true);
		Label(Details[GearIndex],720,410,23,Milk,230,true);
		Label(Descriptions[GearIndex],720,448,20,Silver,240,true);
		Label(TEXT("Click to inspect     /     R to close"),720,726,24,Milk,430,true);
		return;
	}
	Frame(144,130,1152,550,Glass,Pewter);
	Label(TEXT("Equipment"),194,186,54,Saffron,460,false,true);
	Frame(188,222,242,5,Saffron,Saffron);
	Portrait(M.ClassId,326,374,229);
	Label(FVillageRoster::Name(Index),326,535,40,Milk,260,true,true);
	Label(M.Definition().Name,326,576,24,Silver,230,true);
	Hearts(232,602,M.Health,M.MaxHealth(),35);
	for (int I=0; I<8; ++I)
	{
		const float X=512+116*(I%3),Y=245+116*(I/3);
		const bool Hot=Hover && MX>=X && MX<X+106 && MY>=Y && MY<Y+106;
		const bool Active=I==GearIndex;
		Frame(X,Y,106,106,Active ? Saffron : Cloth,Hot ? Saffron : Pewter);
		Tile(I,X+23,Y+23,60,Active);
	}
	Frame(884,242,360,348,Cloth,Pewter);
	if (!GearIndex && Armoury)
		DrawTexture(Armoury,Left+982*Unit,Top+247*Unit,164*Unit,164*Unit,Bow ? .5f : 0.f,0,.5f,.5f);
	else Icon(Symbols[GearIndex],1064,331,108);
	Label(Names[GearIndex],1064,424,38,Saffron,320,true,true);
	Label(Details[GearIndex],1064,481,26,HealthGreen,320,true);
	Label(Descriptions[GearIndex],1064,527,22,Milk,316,true);
	Label(TEXT("R   Gear wheel     /     I   Close"),1054,624,23,Silver,352,true);
}

void AVillageHUD::DrawWaveCall(double Age)
{
	const float Alpha = WaveOpacity(Age);
	if (Alpha<=0.f) return;
	const bool Fifth = StartedWave%5==0;
	const FString Text = FString::Printf(TEXT("Wave %d"),StartedWave);
	auto Fade = [Alpha](FLinearColor Colour)
	{
		Colour.A *= Alpha;
		return Colour;
	};
	const auto Ink = Fade(Fifth ? VillageColour(235,46,42) : Saffron);
	const auto Shadow = Fade(VillageColour(9,7,6,218));
	if (Brush)
		DrawTexture(Brush,Left+510*Unit,Top+153*Unit,420*Unit,106*Unit,0,0,1,1,Fade(VillageColour(16,15,14,198)));
	if (Fifth)
	{
		// Keep each spatter fixed as the letters fade.
		FRandomStream Paint(StartedWave*7919);
		for (int32 I=0; I<88; ++I)
		{
			const float Side = I%2 ? 1.f : -1.f;
			const float X = 720+Side*Paint.FRandRange(108,242);
			const float Y = 207+Paint.FRandRange(-54,54);
			const float R = Paint.FRandRange(1,5);
			const auto Blood = Fade(I%3 ? VillageColour(133,11,16) : Chilli);
			DrawLine(Left+X*Unit,Top+Y*Unit,Left+(X+Side*R*1.5f)*Unit,Top+(Y-R)*Unit,Blood,R*Unit);
		}
		for (int32 I=0; I<11; ++I)
		{
			const float X = 720+Paint.FRandRange(-123,123);
			const float End = 243+Paint.FRandRange(5,32);
			const float R = Paint.FRandRange(1,3);
			DrawLine(Left+X*Unit,Top+242*Unit,Left+X*Unit,Top+End*Unit,Ink,R*Unit);
			DrawLine(Left+X*Unit,Top+(End-4)*Unit,Left+X*Unit,Top+End*Unit,Ink,1.6f*R*Unit);
		}
	}
	Frame(585,240,270,5,Ink,Ink);
	Label(Text,722,205,91,Shadow,340,true,true);
	Label(Text,720,202,91,Ink,340,true,true);
}
