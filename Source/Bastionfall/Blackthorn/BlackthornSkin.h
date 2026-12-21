#pragma once

#include "CoreMinimal.h"
#include "Blackthorn/VillagePose.h"
#include "BlackthornSkin.generated.h"

class UPoseableMeshComponent;
class USkeletalMesh;
class UMaterialInterface;
class USceneComponent;

// Runtime skeletal animation, local to the renderer. No bone data travels over the network.
USTRUCT()
struct FBlackthornSkin
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UPoseableMeshComponent> Mesh;

	bool Bind(USceneComponent* Parent, USkeletalMesh* Asset, UMaterialInterface* Finish, bool bFirstPerson = false);
	void Show(bool bVisible);
	void Pose(const HollowPose::Bones& Joints, const FTransform& Root, bool bArmsOnly = false, bool bCivilian = false);
	void Clear();

private:
	bool bInvalid = false;
	int32 Samples = 0;
	FVector FirstWrist = FVector::ZeroVector;
	TArray<FQuat> Rest;
	void Set(int32 Index, FVector Point, FQuat Rotation);
};
