#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Blackthorn/VillagePaths.h"
#include "Blackthorn/VillageTactics.h"
#include "Blackthorn/BlackthornSkin.h"
#include "VillageGuard.generated.h"

class ABlackthornSurvey;
class APlayerController;
class USkeletalMeshComponent;
class UMaterialInstanceDynamic;
class UInstancedStaticMeshComponent;
struct FVillageDefender;

/** One physical recruit per controller and append-only roster slot. The host alone chooses routes. */
UCLASS()
class AVillageGuard : public AActor
{
	GENERATED_BODY()

public:
	AVillageGuard();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static AVillageGuard* Muster(APlayerController* Player, ABlackthornSurvey* Map,
		int32 Slot, const FVillageDefender& Member);
	void UpdateOutfit(const FVillageDefender& Member);
	int32 GetRosterSlot() const { return RosterSlot; }
	const TCHAR* Status() const;
	bool LiveRaider() const { return EnemyKind!=0 && Life>0; }

private:
	friend class ABlackthornSurvey;
	friend class UVillageLedger;
	friend class FBindingTransferTest;
	bool bDirected = false;
	bool bResumePatrol = false;
	FVector2D Steering = FVector2D::ZeroVector;
	FRotator AimView = FRotator::ZeroRotator;
	double InputUntil = 0.;
	double StrikeUntil = 0.;
	bool bSprintHeld = false;
	void Drive(float Seconds);
	bool AnimateCompany(float DeltaSeconds, float Pace, const FTransform& Placement);
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> CompanyMesh;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RaiderFinish;
	float LastVeil = -1.f;
	bool bPlayingFall = false;
	bool bModularBow = false;
	bool bBowReleased = false;
	FVector BowGrip = FVector::ZeroVector;
	FVector BowCentre = FVector::ZeroVector;
	FVector BowLimb = FVector::ZeroVector;
	FVector ArrowOrigin = FVector::ZeroVector;
	FVector CompanyTip = FVector::ZeroVector;
	FQuat CompanyAlign = FQuat::Identity;
	uint8 CompanySwing = 0;
	uint8 CompanyExchange = 0;
	bool bCompanyFailed = false;
	bool bWasKneeling = false;
	bool bWasGreeting = false;
	UPROPERTY(Replicated)
	uint8 EnemyKind = 0;
	UPROPERTY(Replicated)
	bool bDown = false;
	UPROPERTY(Replicated)
	uint8 Exchange = 0;
	UPROPERTY(Replicated)
	double ExchangeStart = -10.;
	UPROPERTY(Replicated)
	uint8 Swing = 0;
	UPROPERTY(Replicated)
	uint8 StrikeLine = 0;
	UPROPERTY(Transient)
	FBlackthornSkin BodySkin;
	UPROPERTY(Replicated)
	FVector Impact = FVector::ZeroVector;
	uint8 SeenSwing = 0;
	float AttackAge = 1.f;
	float Fade = 0.f;
	int32 Lane = 0;
	UPROPERTY(Replicated)
	int32 Life = 0;
	int32 SeenLife = 0;
	int32 WetBand = -1;
	float Flash = 0.f;
	double DistanceLeft = 0.;
	double WeavePhase = 0.;
	FVector LinePost = FVector::ZeroVector;
	float LineYaw = 0.f;
	UPROPERTY(Replicated)
	bool bForming = false;
	float Stamina = 100.f;
	double RetreatUntil = 0.;
	double ReconsiderAt = 0.;
	// Separate steering focus from Intended, which is immutable during a hit.
	TWeakObjectPtr<AActor> Opponent;
	HollowTactics::Footwork Footwork;
	double EngageUntil = 0.;
	double FacingAt = -1.;
	double NextShift = 0.;
	// Host-only timing for a second attacker and relief assignments.
	double NextOpening = 0.;
	double ReliefUntil = 0.;
	double BypassUntil = 0.;
	bool bReportedFight = false;
	double WithdrawUntil = 0.;
	double LastFlinch = -1.;
	double FeintAt = 0.;
	int32 HomeRoad = 0;
	int32 MarchSlot = 0;
	double LastAid = -10.;
	double ExposedUntil = 0.;
	int32 Temper = 0;
	UPROPERTY(Replicated)
	bool bBraced = false;
	bool bWasBraced = false;
	bool bWasForming = false;
	double PracticeAt = -1.;
	uint8 LastDuty = 255;
	int32 Blockages = 0;
	float StuckTime = 0.f;
	double AttackAt = 0.;
	double DefenceAt = 0.;
	double HoldUntil = 0.;
	double DisplayYaw = 0.;
	bool bReleased = false;
	double HitTime = -10.;
	double LastReactionTime = -10.;
	FVector HitDirection = FVector::ZeroVector;
	FVector BladeEnd = FVector::ZeroVector;
	bool bHadTip = false;
	bool bAsh = false;
	float TravelSpeed = 0.f;
	FVector RenderLead = FVector::ZeroVector;
	FVector RenderOffset = FVector::ZeroVector;
	FVector LastRoot = FVector::ZeroVector;
	UPROPERTY(Replicated)
	TObjectPtr<AActor> FocusTarget;
	TWeakObjectPtr<AVillageGuard> Partner;
	TWeakObjectPtr<AVillageGuard> ChallengedBy;
	double ContactAt = 0.;
	TWeakObjectPtr<AActor> Intended;
	void PlanRoute();
	std::vector<HollowPaths::Point> PathTo(FVector Goal, const std::vector<HollowPaths::Point>& People) const;
	void Patrol(float DeltaSeconds);
	void Pause(HollowPose::Duty Task, float Duration, double Facing);
	void Animate(float DeltaSeconds);

	UPROPERTY(Replicated)
	int32 RosterSlot = -1;
	UPROPERTY(Replicated)
	bool bArcher = false;
	UPROPERTY(Replicated)
	uint8 GearTier = 0;
	UPROPERTY(Replicated)
	uint8 WeaponTier = 0;
	UPROPERTY(Replicated)
	bool bLocket = false;
	UPROPERTY(Replicated)
	uint8 Activity = 0;

	TWeakObjectPtr<ABlackthornSurvey> Survey;
	FRandomStream Decisions;
	std::vector<HollowPaths::Point> Route;
	int32 Destination = INDEX_NONE;
	float PauseLeft = 0.f;
	float GreetingDelay = 0.f;
	float Speed = 0.f;
	float WalkSpeed = 0.f;
	double TargetYaw = 0.;

	// Local pose, never replicated. Keep buffers and instances between frames.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Groups;
	TArray<TArray<FTransform>> Poses;
	TArray<TArray<uint8>> Tints;
	TArray<TArray<uint8>> Uploaded;
	double PoseAge = 0.;
	double UntilPose = 0.;
	bool bPalette = false;
	FVector LastPosition = FVector::ZeroVector;
	HollowPose::Duty Pose = HollowPose::Duty::Muster;
	bool bFirstPose = true;
	float Motion = 0.f;
	float Gesture = 0.f;
	bool bWasDown = false;
	int32 StepNumber = 0;
	double Phase = 0.;
	double Ground = 0.;
};
