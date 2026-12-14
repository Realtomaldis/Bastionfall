#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Blackthorn/VillagePaths.h"
#include "Blackthorn/VillagePose.h"
#include "VillageGuard.generated.h"

class ABlackthornSurvey;
class APlayerController;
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

private:
	void PlanRoute();
	void Patrol(float DeltaSeconds);
	void Pause(HollowPose::Duty Task, float Duration, double Facing);
	void Animate(float DeltaSeconds);

	UPROPERTY(Replicated)
	int32 RosterSlot = -1;
	UPROPERTY(Replicated)
	bool bArcher = false;
	UPROPERTY(Replicated)
	bool bArmoured = false;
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
	double Phase = 0.;
	double Ground = 0.;
};
