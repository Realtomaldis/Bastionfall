// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Blackthorn/BlackthornSkin.h"
#include "Blackthorn/PlayerMotion.h"
#include "BastionfallCharacter.generated.h"

class ABlackthornSurvey;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class ABastionfallCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

private:
	UPROPERTY(Transient)
	FBlackthornSkin VillageBody;
	FPlayerMotion WorldMotion;
	UPROPERTY(Replicated)
	double StrikeAt = -10.;
	UPROPERTY(Replicated)
	uint8 StrikeBeat = 0;
	UPROPERTY(Replicated)
	uint8 StrikeDirection = 0;
	UPROPERTY(Replicated)
	uint8 FacingByte = 0;
	UPROPERTY(Replicated)
	bool bRaised = false;
	float GuardPose = 0.f;
	float Moving = 0.f;
	float AirPose = 0.f;
	double BodyHeading = 0.;
	double Cycle = 0.;
	double LastPose = -1.;
	bool bVillageRunning = false;
	float SavedWalkSpeed = 0.f;

	UFUNCTION(Server, Reliable)
	void ServerVillageRun(bool bHeld);

public:
	FPlayerMotion HandMotion;
	void SetVillageRun(bool bHeld);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void CommitVillageStrike(int32 Beat, double Start, uint8 Line, double Facing);
	void ShowGuard(bool bHeld, double Facing);
	void PresentVillageBody(ABlackthornSurvey& Map, double Time, bool bVisible);


	/** Constructor */
	ABastionfallCharacter();	

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};

