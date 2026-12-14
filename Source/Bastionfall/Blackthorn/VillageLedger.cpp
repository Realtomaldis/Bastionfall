#include "Blackthorn/VillageLedger.h"

#include "Blackthorn/BlackthornSurvey.h"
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
	const EVillageSite Requested = static_cast<EVillageSite>(Site);
	const FVillageOffer Item = Roster.Quote(Requested, Choice, Slot);
	const TCHAR* Error = Roster.Purchase(Nearby(), Requested, Choice, Slot, Revision);
	if (Error)
	{
		ClientReceipt(Error);
		return;
	}

	GetOwner()->ForceNetUpdate();
	const int32 Recipient = Requested == EVillageSite::Barracks ? Roster.Defenders.Num() - 1 : Slot;
	ClientReceipt(FString::Printf(TEXT("%s   /   %s   /   -%d Crowns"),
		FVillageRoster::Name(Recipient), Item.Label, Item.Price));
}

void UVillageLedger::ClientReceipt_Implementation(const FString& Text)
{
	Receipt = Text;
}
