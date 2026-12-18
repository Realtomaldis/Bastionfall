#pragma once
#include "CoreMinimal.h"

class ABlackthornSurvey;
class USkeletalMeshComponent;
class USceneComponent;

// One presenter per view. The owning pawn keeps registered components alive.
struct FPlayerMotion
{
	TWeakObjectPtr<USkeletalMeshComponent> Mesh;
	FTransform SwordGrip = FTransform::Identity;
	FTransform ShieldGrip = FTransform::Identity;
	FQuat Align = FQuat::Identity;
	FName Active;
	double Stamp = -1.;
	bool bFailed = false;
	void Hide();
	bool Update(ABlackthornSurvey& Map, USceneComponent* Parent, const FTransform& Placement,
		bool bFirstPerson, float Delta, double Speed, double Now, int32 Beat, double Start,
		uint8 Line, bool bGuard, bool bAir, bool bDown, int32 Hit = 0, double HitAt = -10.);
};
