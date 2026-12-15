#include "Blackthorn/VillageLedger.h"

#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageHUD.h"
#include "Blackthorn/VillageGuard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

UVillageLedger::UVillageLedger()
{
	SetIsReplicatedByDefault(true);
}

void UVillageLedger::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UVillageLedger, Roster, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UVillageLedger, Recruits, COND_OwnerOnly);
}

void UVillageLedger::EndPlay(const EEndPlayReason::Type Reason)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		for (AVillageGuard* Guard : Recruits)
		{
			if (IsValid(Guard)) Guard->Destroy();
		}
	}
	ArmRig.Clear();
	for (UStaticMeshComponent* Part : Hands) if (IsValid(Part)) Part->DestroyComponent();
	Super::EndPlay(Reason);
}

const TCHAR* UVillageLedger::ActivityFor(int32 Slot) const
{
	if (Slot == 0) return TEXT("Garrison leader");
	const AVillageGuard* Guard = Recruits.IsValidIndex(Slot) ? Recruits[Slot].Get() : nullptr;
	return IsValid(Guard) ? Guard->Status() : TEXT("Awaiting report");
}

const TCHAR* UVillageLedger::Title(EVillageSite Site)
{
	switch (Site)
	{
	case EVillageSite::Castle: return TEXT("Castle");
	case EVillageSite::Barracks: return TEXT("Barracks");
	case EVillageSite::Food: return TEXT("Food shop");
	case EVillageSite::Chapel: return TEXT("Chapel");
	case EVillageSite::Smith: return TEXT("Blacksmith");
	default: return TEXT("");
	}
}

ABlackthornSurvey* UVillageLedger::GetSurvey()
{
	if (!Survey.IsValid())
	{
		for (TActorIterator<ABlackthornSurvey> It(GetWorld()); It; ++It)
		{
			if (!It->ServicePoints.IsEmpty())
			{
				Survey = *It;
				break;
			}
		}
	}
	return Survey.Get();
}

EVillageSite UVillageLedger::Nearby()
{
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const ABlackthornSurvey* Map = GetSurvey();
	if (!Pawn || !Map)
	{
		return EVillageSite::None;
	}

	const FVector Origin = Pawn->GetActorLocation();
	for (uint8 Id = 0; Id < static_cast<uint8>(EVillageSite::None); ++Id)
	{
		const EVillageSite Site = static_cast<EVillageSite>(Id);
		const FVector* Point = Map->ServicePoints.Find(FName(Title(Site)));
		if (Point && FVector::DistSquared(Origin, *Point) <= FMath::Square(280.0))
		{
			FCollisionQueryParams Query;
			Query.AddIgnoredActor(Pawn);
			if (!GetWorld()->LineTraceTestByChannel(Origin, *Point, ECC_Visibility, Query))
			{
				return Site;
			}
		}
	}
	return EVillageSite::None;
}

void UVillageLedger::ServerOrder_Implementation(uint8 Site, int32 Choice, int32 Slot, int32 Revision)
{
	if (!Roster.Defenders[0].Health ||
		(Roster.Defenders.IsValidIndex(Slot) && !Roster.Defenders[Slot].Health && Site != uint8(EVillageSite::Barracks)))
	{
		ClientReceipt(TEXT("Wait for the defender to recover."), false, TEXT("Denied"));
		return;
	}
	const EVillageSite Requested = static_cast<EVillageSite>(Site);
	const FVillageOffer Item = Roster.Quote(Requested, Choice, Slot);
	// Validate against a copy so a blocked yard never spends money or consumes a slot.
	FVillageRoster Pending = Roster;
	const TCHAR* Error = Pending.Purchase(Nearby(), Requested, Choice, Slot, Revision);
	if (Error)
	{
		ClientReceipt(Error, false, TEXT("Denied"));
		return;
	}

	const bool bRecruit = Requested == EVillageSite::Barracks;
	const int32 Recipient = bRecruit ? Pending.Defenders.Num() - 1 : Slot;
	if (bRecruit)
	{
		ABlackthornSurvey* Map = GetSurvey();
		if (!Map || Map->MusterPoints.IsEmpty() || Map->WalkCells.IsEmpty())
		{
			ClientReceipt(TEXT("Open BlackthornHollow_Living to recruit."), false, TEXT("Denied"));
			return;
		}
		AVillageGuard* Guard = AVillageGuard::Muster(Cast<APlayerController>(GetOwner()), Map,
			Recipient, Pending.Defenders[Recipient]);
		if (!Guard)
		{
			ClientReceipt(TEXT("Barracks yard blocked. Try again shortly."), false, TEXT("Denied"));
			return;
		}
		Recruits.SetNum(Recipient + 1);
		Recruits[Recipient] = Guard;
	}
	else if (Recruits.IsValidIndex(Slot) && IsValid(Recruits[Slot].Get()))
	{
		Recruits[Slot]->UpdateOutfit(Pending.Defenders[Slot]);
	}
	Roster = MoveTemp(Pending);
	GetOwner()->ForceNetUpdate();
	static const FName Sounds[] = {TEXT("Page"), TEXT("Hire"), TEXT("Heal"), TEXT("Bless"), TEXT("Forge")};
	ClientReceipt(FString::Printf(TEXT("%s   /   %s   /   -%d Crowns"),
		FVillageRoster::Name(Recipient), Item.Label, Item.Price), bRecruit, Sounds[Site]);
}

void UVillageLedger::ClientReceipt_Implementation(const FString& Text, bool bRecruited, FName Sound)
{
	if (auto* PC = Cast<APlayerController>(GetOwner()))
		if (auto* UI = Cast<AVillageHUD>(PC->GetHUD())) UI->Cue(Sound);
	Receipt = Text;
	bAwaitingReply = false;
	bShowRecruit = bRecruited;
	MusterUntil = bRecruited ? GetWorld()->GetTimeSeconds() + 3.5 : 0.;
}
