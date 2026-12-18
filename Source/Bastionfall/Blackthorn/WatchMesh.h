#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "WatchMesh.generated.h"

struct FReferenceSkeleton;

// Post-blend head tracking for troops or camera-local grips for the owner.
// Does not alter aim, the attack arc, or the skeleton shared with the player.
UCLASS()
class BASTIONFALL_API UWatchMesh : public USkeletalMeshComponent
{
	GENERATED_BODY()
	int32 ViewBones[6]{};
	FQuat ViewBind[6];
	void PoseViewArm(int32 First, const FTransform& Grip, double Side);
public:
	bool BindViewArms(const FReferenceSkeleton& Ref, const FQuat& Alignment);
	bool bViewArms = false;
	FTransform SwordGrip = FTransform::Identity;
	FTransform ShieldGrip = FTransform::Identity;
	double LookYaw = 0.;
	double Nod = 0.;
	virtual void FinalizeBoneTransform() override;
};
