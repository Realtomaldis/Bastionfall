// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "BastionfallCharacter.h"
#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageMelee.h"
#include "Blackthorn/VillageLedger.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Bastionfall.h"

ABastionfallCharacter::ABastionfallCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void ABastionfallCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ABastionfallCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ABastionfallCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ABastionfallCharacter::Look);
	}
	else
	{
		UE_LOG(LogBastionfall, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ABastionfallCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void ABastionfallCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ABastionfallCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		if (const auto* Book = GetController()->FindComponentByClass<UVillageLedger>())
		{
			const double Scale = Book->MovementScale(GetWorld()->GetTimeSeconds());
			if (Scale < 1.)
			{
				const float Weight = float(Scale)/FMath::Max(1.f,FMath::Sqrt(Forward*Forward+Right*Right));
				Forward *= Weight;
				Right *= Weight;
			}
		}
		// add movement
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ABastionfallCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ABastionfallCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void ABastionfallCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void ABastionfallCharacter::SetVillageRun(bool bHeld)
{
	if (bVillageRunning == bHeld) return;
	bVillageRunning = bHeld;
	auto* Movement = GetCharacterMovement();
	if (bHeld) SavedWalkSpeed = Movement->MaxWalkSpeed;
	Movement->MaxWalkSpeed = bHeld ? SavedWalkSpeed * 1.6f : SavedWalkSpeed;
	if (!HasAuthority()) ServerVillageRun(bHeld);
}

void ABastionfallCharacter::ServerVillageRun_Implementation(bool bHeld)
{
	SetVillageRun(bHeld);
}

void ABastionfallCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABastionfallCharacter, StrikeAt);
	DOREPLIFETIME(ABastionfallCharacter, StrikeBeat);
	DOREPLIFETIME(ABastionfallCharacter, StrikeDirection);
	DOREPLIFETIME(ABastionfallCharacter, FacingByte);
	DOREPLIFETIME(ABastionfallCharacter, bRaised);
}

void ABastionfallCharacter::CommitVillageStrike(int32 Beat, double Start, uint8 Line, double Facing)
{
	StrikeBeat = uint8(Beat);
	StrikeAt = Start;
	StrikeDirection = Line;
	FacingByte = FRotator::CompressAxisToByte(Facing);
	ForceNetUpdate();
}

void ABastionfallCharacter::ShowGuard(bool bHeld, double Facing)
{
	const uint8 NewFacing = FRotator::CompressAxisToByte(Facing);
	if (bRaised == bHeld && (!bHeld || FacingByte == NewFacing)) return;
	bRaised = bHeld;
	if (bHeld) FacingByte = NewFacing;
	ForceNetUpdate();
}

void ABastionfallCharacter::PresentVillageBody(ABlackthornSurvey& Map, double Time, bool bVisible)
{
	if (!bVisible)
	{
		WorldMotion.Hide();
		VillageBody.Show(false);
		return;
	}
	if (GetMesh()->IsVisible()) GetMesh()->SetVisibility(false,true);
	const bool bStart = LastPose < 0. || Time-LastPose > .25;
	const float Step = bStart ? .03f : FMath::Clamp(float(Time-LastPose),0.f,.1f);
	LastPose = Time;
	const double Age = Time-StrikeAt;
	const auto StrikeMove = HollowMelee::Spec(StrikeBeat);
	const bool bAttacking = GetCharacterMovement()->MovementMode != MOVE_None && StrikeBeat && Age >= 0. && Age < StrikeMove.Duration;
	const double Yaw = bAttacking || bRaised ? FRotator::DecompressAxisFromByte(FacingByte) : GetActorRotation().Yaw;
	if (bStart) BodyHeading = Yaw;
	BodyHeading += FMath::FindDeltaAngleDegrees(BodyHeading,Yaw)*(1.-FMath::Exp(-Step*(bAttacking ? 24. : 14.)));
	const FRotator Heading(0,BodyHeading,0);
	const FVector Travel = Heading.UnrotateVector(GetVelocity());
	const double Speed = Travel.Size2D();
	const bool bFalling = GetCharacterMovement()->IsFalling();
	const bool bDown = GetCharacterMovement()->MovementMode == MOVE_None;
	const FTransform Placement(GetActorQuat().Inverse()*Heading.Quaternion(),FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	if (WorldMotion.Update(Map,GetRootComponent(),Placement,Step,Speed,Time,StrikeBeat,StrikeAt,
		StrikeDirection,bRaised,bFalling,bDown))
	{
		VillageBody.Show(false);
		return;
	}
	if (!VillageBody.Bind(GetRootComponent(),Map.LeaderSkin.Get(),Map.HarnessMaterial.Get())) return;
	Moving = FMath::FInterpTo(Moving,float(FMath::Clamp(Speed/175.,0.,1.)),Step,14.f);
	AirPose = FMath::FInterpConstantTo(AirPose,bFalling ? 1.f : 0.f,Step,7.f);
	GuardPose = FMath::FInterpConstantTo(GuardPose,bRaised && !bAttacking && !bDown ? 1.f : 0.f,Step,6.f);
	HollowPose::Direction Line;
	Line.Guard = HollowExchange::Ease(GuardPose);
	Line.Air = AirPose;
	Line.Run = HollowPose::RunBlend(Speed);
	const FVector Unit = Travel.GetSafeNormal2D();
	Line.Forward = Unit.X;
	Line.Right = Unit.Y;
	Cycle = FMath::Fmod(Cycle + Step*Speed/HollowPose::CycleLength(Line.Run),1.);
	Line.Side = bAttacking ? HollowExchange::Flank(StrikeDirection) : 0;
	Line.High = bAttacking ? HollowExchange::Elevation(StrikeDirection) : 0;
	Line.Thrust = StrikeBeat == 3;
	const bool bLeft = Line.Side ? Line.Side < 0 : StrikeBeat == 2;
	const auto Act = !bAttacking ? HollowExchange::Rest :
		bLeft ? HollowExchange::ReturnCut : HollowExchange::Cut;
	// Map wind-up and recovery separately so each move peaks at its real contact time.
	const double T = Age < StrikeMove.Contact ? HollowExchange::Contact*Age/StrikeMove.Contact :
		HollowExchange::Contact+.42*(Age-StrikeMove.Contact)/(StrikeMove.Duration-StrikeMove.Contact);
	HollowPose::Bones Joints{};
	HollowPose::Draw([](const HollowPose::Part&){},false,0,bDown ? HollowPose::Duty::Pray :
		HollowPose::Duty::Walk,Time,Cycle,Moving,bDown ? 1. : 0.,3,false,0,T,Act,true,0,0.,nullptr,&Joints,Line);
	const FVector Feet(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	VillageBody.Pose(Joints,FTransform(GetActorQuat().Inverse()*Heading.Quaternion(),Feet));
}
