#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "WatchMesh.generated.h"

// A visual offset on the terminal head joint, after animation blending.
// Does not alter aim, the attack arc, or the skeleton shared with the player.
UCLASS()
class BASTIONFALL_API UWatchMesh : public USkeletalMeshComponent
{
	GENERATED_BODY()
public:
	double LookYaw = 0.;
	double Nod = 0.;
	virtual void FinalizeBoneTransform() override;
};
