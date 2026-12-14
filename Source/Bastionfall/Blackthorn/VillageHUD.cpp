#include "Blackthorn/VillageHUD.h"

#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageLedger.h"
#include "Blackthorn/VillageCycle.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor Ink(.006f, .012f, .021f, .95f);
	const FLinearColor SlateBlue(.028f, .051f, .068f, .97f);
	const FLinearColor Gold(.88f, .59f, .23f);
	const FLinearColor Linen(.97f, .9f, .72f);
	const FLinearColor MistBlue(.53f, .73f, .83f);
	const FLinearColor WaxRed(1.f, .43f, .29f);

	FString KeyLabel(const ABlackthornSurvey& Map, FName Action)
	{
		const FKey* Key = Map.ReviewKeys.Find(Action);
		return Key ? Key->GetDisplayName().ToString() : TEXT("Unbound");
	}

	const TCHAR* Purpose(EVillageSite Site)
	{
		switch (Site)
		{
		case EVillageSite::Castle: return TEXT("Review progression");
		case EVillageSite::Barracks: return TEXT("Recruit a defender");
		case EVillageSite::Food: return TEXT("Buy a meal to heal");
		case EVillageSite::Chapel: return TEXT("Equip charms");
		case EVillageSite::Smith: return TEXT("Upgrade weapons and gear");
		default: return TEXT("");
		}
	}

	FString Benefit(EVillageSite Site, int32 Choice, const FVillageDefender& Member)
	{
		switch (Site)
		{
		case EVillageSite::Barracks:
			return Choice == 0 ? TEXT("Front line") : TEXT("Ranged");
		case EVillageSite::Food:
			return FString::Printf(TEXT("+%d HP"), FMath::Min(Member.Healing(Choice), Member.MaxHealth() - Member.Health));
		case EVillageSite::Chapel:
			return Choice == 0 ? TEXT("+20 max HP") : TEXT("+15 HP per meal");
		case EVillageSite::Smith:
			return Choice == 0 ? TEXT("+2 power") : TEXT("+3 armour");
		default:
			return FString();
		}
	}
}

void AVillageHUD::HandleKey(FName Action)
{
	UVillageLedger* Ledger = PlayerOwner->FindComponentByClass<UVillageLedger>();
	if (!Ledger)
	{
		return;
	}
	const EVillageSite Nearby = Ledger->Nearby();
	if (Action == TEXT("Interact"))
	{
		OpenSite = OpenSite == EVillageSite::None ? Nearby : EVillageSite::None;
		Ledger->Receipt.Reset();
		return;
	}
	if (OpenSite == EVillageSite::None)
	{
		if (Action == TEXT("GuideSite"))
		{
			const uint8 Next = static_cast<uint8>(Destination) + 1;
			Destination = Next > static_cast<uint8>(EVillageSite::None) ? EVillageSite::Castle : static_cast<EVillageSite>(Next);
		}
		return;
	}
	if (Nearby != OpenSite)
	{
		OpenSite = EVillageSite::None;
		return;
	}
	const FVillageRoster& Roster = Ledger->GetRoster();
	const int32 Count = Roster.Defenders.Num();
	if (!Roster.Defenders.IsValidIndex(Slot))
	{
		return;
	}
	if (Action == TEXT("TurnLeft") || Action == TEXT("TurnRight"))
	{
		Slot = (Slot + Count + (Action == TEXT("TurnRight") ? 1 : -1)) % Count;
		Ledger->Receipt.Reset();
	}
	else if (OpenSite != EVillageSite::Castle && (Action == TEXT("BuyFirst") || Action == TEXT("BuySecond")))
	{
		Ledger->ServerOrder(static_cast<uint8>(OpenSite), Action == TEXT("BuyFirst") ? 0 : 1, Slot, Roster.Revision);
	}
}

void AVillageHUD::Panel(float X, float Y, float W, float H, FLinearColor Colour)
{
	DrawRect(Colour, Left + X * Unit, Top + Y * Unit, W * Unit, H * Unit);
}

void AVillageHUD::Label(const FString& Text, float X, float Y, float Size, FLinearColor Colour, float MaxWidth)
{
	UFont* Font = GEngine->GetLargeFont();
	float Width = 0.f;
	float Height = 0.f;
	GetTextSize(Text, Width, Height, Font, 1.f);
	if (Width > 0.f && Height > 0.f)
	{
		const float Factor = FMath::Min(Size / Height, MaxWidth / Width);
		DrawText(Text, Colour, Left + X * Unit, Top + (Y - Height * Factor * .5f) * Unit, Font, Factor * Unit);
	}
}

void AVillageHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !PlayerOwner || !PlayerOwner->GetPawn() || PlayerOwner->GetViewTarget() != PlayerOwner->GetPawn())
	{
		OpenSite = EVillageSite::None;
		return;
	}
	UVillageLedger* Ledger = PlayerOwner->FindComponentByClass<UVillageLedger>();
	const ABlackthornSurvey* Map = Ledger ? Ledger->GetSurvey() : nullptr;
	if (!Map || !Ledger->GetRoster().Defenders.IsValidIndex(Slot))
	{
		return;
	}
	Unit = FMath::Min(Canvas->SizeX / 1440.f, Canvas->SizeY / 810.f);
	Left = (Canvas->SizeX - 1440.f * Unit) * .5f;
	Top = (Canvas->SizeY - 810.f * Unit) * .5f;
	const EVillageSite Nearby = Ledger->Nearby();
	// Crossing is edge-triggered. Dismissing the panel or buying a recruit
	// while standing inside must not reopen it on the following frame.
	EVillageSite Entered = EVillageSite::None;
	if (Nearby != EVillageSite::None)
	{
		const FName Site(UVillageLedger::Title(Nearby));
		const FVector* Door = Map->ServicePoints.Find(Site);
		const FVector* In = Map->DoorInwards.Find(Site);
		if (Door && In)
		{
			const FVector Delta = PlayerOwner->GetPawn()->GetActorLocation() - *Door;
			if (HollowCycle::Inside(FVector::DotProduct(Delta, *In), Delta.X * In->Y - Delta.Y * In->X,
				Delta.Z, InsideSite == Nearby))
			{
				Entered = Nearby;
			}
		}
	}
	if (InsideSite != Entered)
	{
		InsideSite = Entered;
		OpenSite = Entered;
		Ledger->Receipt.Reset();
	}
	if (OpenSite != Nearby || Ledger->bShowRecruit)
	{
		OpenSite = EVillageSite::None;
		Ledger->bShowRecruit = false;
	}
	if (OpenSite == EVillageSite::None)
	{
		DrawGuide(*Map, Nearby);
		if (GetWorld()->GetTimeSeconds() < Ledger->MusterUntil && !Ledger->Receipt.IsEmpty())
		{
			Panel(454, 634, 532, 50, Ink);
			Label(Ledger->Receipt, 484, 659, 23, Gold, 472);
		}
	}
	else
	{
		DrawPanel(*Map, *Ledger);
	}
}

void AVillageHUD::DrawGuide(const ABlackthornSurvey& Map, EVillageSite Nearby)
{
	const FString GuideKey = KeyLabel(Map, TEXT("GuideSite"));
	const FVector* Target = Map.ServicePoints.Find(FName(UVillageLedger::Title(Destination)));
	if (Target)
	{
		const FVector Offset = *Target - PlayerOwner->GetPawn()->GetActorLocation();
		const double Angle = FMath::DegreesToRadians(Offset.Rotation().Yaw - PlayerOwner->GetControlRotation().Yaw);
		const float DX = static_cast<float>(FMath::Sin(Angle));
		const float DY = -static_cast<float>(FMath::Cos(Angle));
		Panel(513, 28, 414, 53, Ink);
		Panel(513, 79, 414, 2, Gold);
		for (float Side : {-1.f, 1.f})
		{
			DrawLine(Left + (546 + DX * 11) * Unit, Top + (54 + DY * 11) * Unit,
				Left + (546 - DX * 8 + Side * DY * 9) * Unit, Top + (54 - DY * 8 - Side * DX * 9) * Unit, Gold, 3 * Unit);
		}
		Label(FString::Printf(TEXT("%s   /   %.0f m"), UVillageLedger::Title(Destination), Offset.Size2D() / 100.),
			578, 54, 24, Linen, 202);
		Label(FString::Printf(TEXT("[%s] Next"), *GuideKey), 804, 54, 20, Gold, 105);
	}
	else
	{
		Panel(38, 727, 207, 44, Ink);
		Label(FString::Printf(TEXT("[%s] Village guide"), *GuideKey), 54, 749, 21, Gold, 177);
	}
	if (Nearby != EVillageSite::None)
	{
		Panel(454, 699, 532, 74, Ink);
		Panel(454, 699, 4, 74, Gold);
		Label(FString::Printf(TEXT("[%s]   %s"), *KeyLabel(Map, TEXT("Interact")), UVillageLedger::Title(Nearby)),
			484, 736, 25, Gold, 200);
		Label(Purpose(Nearby), 698, 736, 22, Linen, 268);
	}
}

void AVillageHUD::DrawPanel(const ABlackthornSurvey& Map, const UVillageLedger& Ledger)
{
	const FVillageRoster& Roster = Ledger.GetRoster();
	const FVillageDefender& Member = Roster.Defenders[Slot];
	const bool bCastle = OpenSite == EVillageSite::Castle;
	const int32 Count = Roster.Defenders.Num();
	Panel(49, 115, 560, 580, Ink);
	Panel(49, 115, 560, 4, Gold);
	Label(TEXT("BLACKTHORN HOLLOW    /    THIS SESSION"), 79, 154, 18, Gold, 360);
	Label(FString::Printf(TEXT("%d Crowns"), Roster.Crowns), 453, 154, 23, Gold, 132);
	Label(UVillageLedger::Title(OpenSite), 79, 202, 42, Linen, 500);
	Label(Purpose(OpenSite), 79, 242, 23, MistBlue, 500);

	Panel(76, 271, 505, 126, SlateBlue);
	Label(FString::Printf(TEXT("%s    /    %s"), FVillageRoster::Name(Slot), Member.Definition().Name),
		92, 295, 26, Linen, 316);
	Label(FString::Printf(TEXT("%d / %d HP"), Member.Health, Member.MaxHealth()), 420, 295, 21, Linen, 141);
	Panel(92, 316, 471, 5, Ink);
	Panel(92, 316, 471.f * Member.Health / Member.MaxHealth(), 5, WaxRed);
	Label(FString::Printf(TEXT("Power %d    Armour %d    Weapon +%d    Gear +%d"),
		Member.Power(), Member.Armour(), Member.Weapon, Member.Gear), 92, 342, 20, Linen, 468);
	const FString Charms = Member.bLocket && Member.bHearthstone ? TEXT("Iron locket  /  Hearthstone")
		: Member.bLocket ? TEXT("Iron locket") : Member.bHearthstone ? TEXT("Hearthstone") : TEXT("None");
	Label(FString::Printf(TEXT("Charms    %s"), *Charms), 92, 373, 20, MistBlue, 468);

	if (bCastle)
	{
		int32 Upgrades = 0;
		int32 Equipped = 0;
		int32 Healthy = 0;
		for (const FVillageDefender& Defender : Roster.Defenders)
		{
			Upgrades += Defender.Weapon + Defender.Gear;
			Equipped += int32(Defender.bLocket) + int32(Defender.bHearthstone);
			Healthy += Defender.Health == Defender.MaxHealth() ? 1 : 0;
		}
		Label(TEXT("GARRISON READINESS"), 79, 426, 19, Gold, 480);
		Label(FString::Printf(TEXT("%d / %d troops     %d at full health"), Count, FVillageRoster::Capacity, Healthy),
			79, 463, 24, Linen, 497);
		for (int32 Index = 0; Index < FVillageRoster::Capacity; ++Index)
		{
			Panel(79 + Index * 84, 485, 78, 7, Index < Count ? Gold : SlateBlue);
		}
		Label(FString::Printf(TEXT("Upgrades  %d     Charms  %d     Spent  %d Crowns"),
			Upgrades, Equipped, FVillageRoster::StartingCrowns - Roster.Crowns), 79, 524, 22, Linen, 497);
		Label(FString::Printf(TEXT("%s    /    %s"), FVillageRoster::Name(Slot), Ledger.ActivityFor(Slot)),
			79, 581, 20, MistBlue, 497);
	}
	else
	{
		for (int32 Choice = 0; Choice < 2; ++Choice)
		{
			const FVillageOffer Offer = Roster.Quote(OpenSite, Choice, Slot);
			const float Y = 444.f + 64.f * Choice;
			Panel(76, Y - 27, 505, 54, SlateBlue);
			const FString Key = KeyLabel(Map, Choice == 0 ? TEXT("BuyFirst") : TEXT("BuySecond"));
			Label(FString::Printf(TEXT("[%s]  %s"), *Key, Offer.Label), 92, Y, 22, Linen, 165);
			Label(Benefit(OpenSite, Choice, Member), 268, Y, 19, MistBlue, 145);
			FString Price = FString::Printf(TEXT("%d Crowns"), Offer.Price);
			if (Offer.Blocked)
			{
				Price = Offer.Blocked;
			}
			Label(Price, 427, Y, 20, Offer.Blocked ? WaxRed : Gold, 135);
		}
		Label(Ledger.Receipt.IsEmpty() ? TEXT("Press the listed key to purchase.") : Ledger.Receipt,
			79, 581, 21, Gold, 497);
	}
	Panel(79, 618, 500, 2, SlateBlue);
	Label(FString::Printf(TEXT("[%s / %s]   Defender %d of %d"), *KeyLabel(Map, TEXT("TurnLeft")),
		*KeyLabel(Map, TEXT("TurnRight")), Slot + 1, Count), 79, 656, 21, Linen, 320);
	Label(FString::Printf(TEXT("[%s] Close"), *KeyLabel(Map, TEXT("Interact"))), 453, 656, 21, Linen, 127);
}
