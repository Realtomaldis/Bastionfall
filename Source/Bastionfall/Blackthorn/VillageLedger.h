#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Blackthorn/VillageRoster.h"
#include "VillageLedger.generated.h"

class ABlackthornSurvey;
class AVillageGuard;

/** The host creates one ledger on each controller in a village map. Only its owner receives it. */
UCLASS()
class UVillageLedger : public UActorComponent
{
	GENERATED_BODY()

public:
	UVillageLedger();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static const TCHAR* Title(EVillageSite Site);
	ABlackthornSurvey* GetSurvey();
	EVillageSite Nearby();
	const FVillageRoster& GetRoster() const { return Roster; }
	const TCHAR* ActivityFor(int32 Slot) const;

	// No client-supplied prices, balances, positions or player IDs.
	UFUNCTION(Server, Reliable)
	void ServerOrder(uint8 Site, int32 Choice, int32 Slot, int32 Revision);

	FString Receipt;
	double MusterUntil = 0.;
	bool bShowRecruit = false;
	bool bAwaitingReply = false;

private:
	friend class ABlackthornSurvey;
	double RecoverAt = 0.;
	double StrikeAt = 0.;
	UFUNCTION(Client, Reliable)
	void ClientReceipt(const FString& Text, bool bRecruited, FName Sound);

	UPROPERTY(Replicated)
	FVillageRoster Roster;

	/** Indexed by roster slot. Slot zero is the existing garrison leader. */
	UPROPERTY(Replicated)
	TArray<TObjectPtr<AVillageGuard>> Recruits;

	TWeakObjectPtr<ABlackthornSurvey> Survey;
};
