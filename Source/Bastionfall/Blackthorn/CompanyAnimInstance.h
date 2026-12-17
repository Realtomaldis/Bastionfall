#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Engine/DataAsset.h"
#include "CompanyAnimInstance.generated.h"

class UAnimSequence;
class USkeletalMesh;

UCLASS(Transient, Blueprintable)
class BASTIONFALL_API UCompanyAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	/** 0 idle, 50 marching, 100 sprinting. Updated by the guard on the game thread. */
	UPROPERTY(BlueprintReadOnly, Transient, Category="Company")
	float GroundPace = 0.f;
};

USTRUCT()
struct FCompanyAppearance
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category="Company")
	TObjectPtr<USkeletalMesh> Model;
	UPROPERTY()
	TObjectPtr<USkeletalMesh> Arms;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Sword;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Shield;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Bow;

	UPROPERTY()
	int32 StrikeCount = 0;

	UPROPERTY(VisibleAnywhere, Category="Company")
	TSubclassOf<UCompanyAnimInstance> Graph;

	UPROPERTY(VisibleAnywhere, Category="Company")
	TMap<FName, TObjectPtr<UAnimSequence>> Actions;
};

UCLASS()
class BASTIONFALL_API UFootmanLoadout : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY()
	FCompanyAppearance Appearance;
};
