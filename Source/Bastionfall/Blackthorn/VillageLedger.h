#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Blackthorn/VillageRoster.h"
#include "Blackthorn/VillageMelee.h"
#include "Blackthorn/BlackthornSkin.h"
#include "VillageLedger.generated.h"

class ABlackthornSurvey;
class UStaticMeshComponent;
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
	TWeakObjectPtr<class UStaticMeshComponent> FallenSword;
	EVillageSite Nearby();
	const FVillageRoster& GetRoster() const { return Roster; }
	const TCHAR* ActivityFor(int32 Slot) const;

	// No client-supplied prices, balances, positions or player IDs.
	UFUNCTION(Server, Reliable)
	void ServerOrder(uint8 Site, int32 Choice, int32 Slot, int32 Revision);

	UFUNCTION(Server, Reliable)
	void ServerCut();
	void RequestCut();
	double MovementScale(double Now) const
	{
		return HollowMelee::Footing(VisualBeat,Now-VisualStart,bRequestedGuard);
	}
	UFUNCTION(Server, Reliable)
	void ServerGuard(bool bHeld);
	void PoseHands(bool bVisible, bool bHeld, float DeltaSeconds);
	FString Receipt;
	double MusterUntil = 0.;
	bool bAwaitingReply = false;

	UFUNCTION(Server, Reliable)
	void ServerBind(int32 Slot);
	UFUNCTION(Server, Reliable)
	void ServerCommand(bool bEnabled);
	UFUNCTION(Server, Unreliable)
	void ServerSteer(int32 Slot, FVector2D Axis, FRotator Look, bool bDefend, bool bSprint);
	UFUNCTION(Server, Reliable)
	void ServerStrike(int32 Slot, FRotator Look);

private:
	friend class AVillageHUD;
	friend class FBindingTransferTest;
	UPROPERTY(Replicated)
	int32 BoundSlot = 0;
	void ReleaseGuard();
	bool bCommanding = false;
	FVector Rally = FVector::ZeroVector;
	FVector GuardFacing = FVector::ForwardVector;
	UPROPERTY(Replicated)
	FVector LeaderMove = FVector::ZeroVector;
	friend class ABlackthornSurvey;
	double RecoverAt = 0.;
	HollowMelee::State Duel;
	bool bRequestedGuard = false;
	double StridePhase = 0.;
	float GuardBlend = 0.f;
	int32 VisualBeat = 1;
	uint8 VisualLine = 0;
	uint8 AttackDirection() const;
	void AnnounceStrike();
	UPROPERTY(Transient)
	FBlackthornSkin ArmRig;
	double VisualStart = -10.;
	void LocalImpact(int32 EventId, float Bearing);
	double ImpactTime = -10.;
	double PredictedAt = -10.;
	double LastInputAt = -10.;
	int32 ImpactKind = 0;
	float ImpactBearing = 0.f;
	float JumpSway = 0.f;
	float Strafe = 0.f;
	float Forward = 0.f;
	float TurnLag = 0.f;
	double LastLook = 0.;
	bool bInView = false;
	bool bTrail = false;
	FVector LastTip = FVector::ZeroVector;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Hands;
	UFUNCTION(Client, Reliable)
	void ClientMelee(int32 EventId, uint8 Direction);
	UFUNCTION(Client, Reliable)
	void ClientReceipt(const FString& Text, bool bRecruited, FName Sound);

	UPROPERTY(Replicated)
	FVillageRoster Roster;

	/** Indexed by roster slot. Slot zero is the existing garrison leader. */
	UPROPERTY(Replicated)
	TArray<TObjectPtr<AVillageGuard>> Recruits;

	TWeakObjectPtr<ABlackthornSurvey> Survey;
};
