#include "Blackthorn/VillagePose.h"
#include "Blackthorn/CombatPresentation.h"
#include "HAL/IConsoleManager.h"
#include "Blackthorn/VillageLedger.h"
#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageHUD.h"
#include "Blackthorn/VillageGuard.h"
#include "GameFramework/GameStateBase.h"
#include "BastionfallCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"

static TAutoConsoleVariable<float> GBlackthornKick(TEXT("bf.ImpactKick"),.55f,
	TEXT("Local camera impact intensity, 0 to 1. Does not change aim."));

uint8 UVillageLedger::AttackDirection() const
{
	const auto* PC = CastChecked<APlayerController>(GetOwner());
	const APawn* Pawn = PC->GetPawn();
	if (!Pawn) return 0;
	const auto Aim = PC->GetControlRotation();
	const FVector Local = FRotator(0,Aim.Yaw,0).UnrotateVector(Pawn->GetVelocity());
	return HollowExchange::Line(Local.Y/500.,Aim.Vector().Z-FMath::Min(0.,Local.Z)/1500.,200.);
}

void UVillageLedger::AnnounceStrike()
{
	const uint8 Line = AttackDirection();
	auto* PC = CastChecked<APlayerController>(GetOwner());
	if (auto* Pawn = Cast<ABastionfallCharacter>(PC->GetPawn()))
		Pawn->CommitVillageStrike(Duel.Beat,Duel.Start,Line,bCommanding ? GuardFacing.Rotation().Yaw : PC->GetControlRotation().Yaw);
	if (!bCommanding) ClientMelee(Duel.Beat,Line);
}

void UVillageLedger::RequestCut()
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (bRequestedGuard || !Roster.Defenders[0].Health || Time-LastInputAt < .065) return;
	LastInputAt = Time;
	// Predict the wind-up only. Buffered chains still start on the host's cue.
	const double End = VisualStart + HollowMelee::Spec(VisualBeat).Duration;
	if (!GetOwner()->HasAuthority() && Time >= End && PredictedAt < 0.)
	{
		VisualBeat = VisualBeat < 3 && Time < End+HollowMelee::ChainGrace ? VisualBeat+1 : 1;
		VisualLine = AttackDirection();
		VisualStart = PredictedAt = Time;
	}
	ServerCut();
}

void UVillageLedger::ServerCut_Implementation()
{
	const auto* Map = GetSurvey();
	if (!bCommanding && !BoundSlot && Map && Map->Wave && Map->BastionHP && Roster.Defenders[0].Health &&
		Duel.Press(GetWorld()->GetTimeSeconds())) AnnounceStrike();
	else ClientMelee(0,0);
}

void UVillageLedger::ServerGuard_Implementation(bool bHeld)
{
	const auto* Map = GetSurvey();
	if (bCommanding) return;
	Duel.Block(!BoundSlot && bHeld && Map && Map->Wave && Map->BastionHP && Roster.Defenders[0].Health,
		GetWorld()->GetTimeSeconds());
	auto* PC = CastChecked<APlayerController>(GetOwner());
	if (auto* Pawn = Cast<ABastionfallCharacter>(PC->GetPawn()))
		Pawn->ShowGuard(Duel.Guard,PC->GetControlRotation().Yaw);
}

void UVillageLedger::ClientMelee_Implementation(int32 EventId, uint8 Direction)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (EventId <= 3)
	{
		const bool bPredicted = PredictedAt >= 0.;
		PredictedAt = -10.;
		if (!EventId)
		{
			if (bPredicted) VisualStart = -10.;
			return;
		}
		if (!bPredicted || EventId != VisualBeat)
		{
			VisualStart = Now;
			VisualLine = Direction;
		}
		VisualBeat = EventId;
		if (auto* UI = Cast<AVillageHUD>(CastChecked<APlayerController>(GetOwner())->GetHUD()))
			UI->Cue(EventId == 3 ? TEXT("Lunge") : TEXT("Sweep"), .34f);
	}
	else
	{
		LocalImpact(EventId,FRotator::DecompressAxisFromByte(Direction));
	}
}

void UVillageLedger::LocalImpact(int32 EventId, float Bearing)
{
	ImpactTime = GetWorld()->GetTimeSeconds();
	ImpactKind = EventId;
	ImpactBearing = Bearing;
	if (auto* UI = Cast<AVillageHUD>(CastChecked<APlayerController>(GetOwner())->GetHUD()))
		UI->ConfirmContact(EventId,ImpactBearing);
}

void UVillageLedger::PoseHands(bool bVisible, bool bHeld, float DeltaSeconds)
{
	auto* Map = GetSurvey();
	const int32 Slot = Map ? Map->Riding : 0;
	auto* Unit = Slot && Recruits.IsValidIndex(Slot) ? Recruits[Slot].Get() : nullptr;
	const bool Bound = IsValid(Unit) && Roster.Defenders.IsValidIndex(Slot) && Map->Dive >= 1.f;
	if (!Bound && FallenSword.IsValid())
	{
		const APawn* Hero = CastChecked<APlayerController>(GetOwner())->GetPawn();
		if (Hero && !bCommanding && FVector::DistSquared(Hero->GetActorLocation(), FallenSword->GetComponentLocation()) < 155.*155.)
		{
			FallenSword->DestroyComponent();
			FallenSword.Reset();
		}
		else bVisible = false;
	}
	bVisible |= Bound;
	const bool bBlock = bVisible && bHeld && (!Bound || !Unit->bArcher);
	if (!Bound && bRequestedGuard != bBlock)
	{
		bRequestedGuard = bBlock;
		ServerGuard(bBlock);
	}
	auto* PC = CastChecked<APlayerController>(GetOwner());
	auto* Walker = Cast<ABastionfallCharacter>(PC->GetPawn());
	if (!bVisible || Roster.Defenders.IsEmpty() || !Walker || !Map || Map->TroopShapes.Num()<4 || Map->TroopMaterials.Num()<13)
	{
		if (bInView && Walker) Walker->GetFollowCamera()->SetRelativeLocation(FVector::ZeroVector);
		ArmRig.Show(false);
		bInView = bTrail = false;
		for (UStaticMeshComponent* Part : Hands) if (IsValid(Part)) Part->SetVisibility(false);
		GuardBlend = 0;
		JumpSway = Forward = Strafe = TurnLag = 0.f;
		return;
	}
	auto* Eye = Bound ? Map->Lens.Get() : Walker->GetFollowCamera();
	const bool bKit = Map->HarnessMaterial && Map->TroopShapes.Num() == HollowPose::ShapeCount &&
		Map->TroopShapes[HollowPose::KitBlade] && Map->TroopShapes[HollowPose::KitInlay] &&
		Map->TroopShapes[HollowPose::KitShield];
	const auto& Leader = Roster.Defenders[Bound ? Slot : 0];
	int32 Index = 0;
	// Reuse the same local geometry each frame. Endpoints are in camera space.
	auto Piece = [&](int32 Form, int32 Tint, FVector A, FVector B, double Width, double Depth)
	{
		auto* Mesh = Map->TroopShapes[Form].Get();
		if (!Mesh) return;
		if (Index == Hands.Num())
		{
			auto* NewPart = NewObject<UStaticMeshComponent>(Walker);
			NewPart->SetupAttachment(Eye);
			NewPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			NewPart->SetCanEverAffectNavigation(false);
			NewPart->SetCastShadow(false);
			NewPart->SetOnlyOwnerSee(true);
			NewPart->SetStaticMesh(Mesh);
			NewPart->RegisterComponent();
			Hands.Add(NewPart);
		}
		auto* Part = Hands[Index++].Get();
		// Bound view uses the survey lens, so its view target is not the leader.
		// These components only exist on this local controller.
		Part->SetOnlyOwnerSee(!Bound);
		if (Part->GetAttachParent()!=Eye) Part->AttachToComponent(Eye,FAttachmentTransformRules::KeepRelativeTransform);
		auto* Finish = Form > HollowPose::Peak ? Map->HarnessMaterial.Get() : Map->TroopMaterials[Tint].Get();
		if (Part->GetStaticMesh() != Mesh) Part->SetStaticMesh(Mesh);
		if (Part->GetMaterial(0) != Finish) Part->SetMaterial(0,Finish);
		Part->SetVisibility(true);
		const FBox Box = Mesh->GetBoundingBox();
		const FVector Scale = FVector(Depth, Width, (B-A).Size()) / Box.GetSize();
		const FQuat Q = FRotationMatrix::MakeFromZX(B-A,FVector::ForwardVector).ToQuat();
		Part->SetRelativeTransform(FTransform(Q,(A+B)*.5-Q.RotateVector(Box.GetCenter()*Scale),Scale));
	};
	const double Time = GetWorld()->GetTimeSeconds();
	const auto* State = GetWorld()->GetGameState();
	const double Age = Bound ? (State ? State->GetServerWorldTimeSeconds() : Time)-Unit->ExchangeStart : Time-VisualStart;
	if (Bound && Unit->bArcher)
	{
		ArmRig.Show(false);
		const double Draw = FMath::Clamp((Age-.35)*2.,0.,1.);
		const FVector Grip(54,bHeld ? 7 : 20,-10);
		const FVector String = Grip+FVector(-10-24*Draw,0,0);
		for (int Sign : {-1,1})
		{
			const FVector Bend = Grip+FVector(-3,0,Sign*31);
			const FVector End = Grip+FVector(-14,0,Sign*53);
			Piece(1,0,Grip,Bend,3,3);
			Piece(1,0,Bend,End,2,2);
			Piece(1,6,End,String,.28,.28);
		}
		if (Draw>.1) Piece(1,0,String, String+FVector(72,0,0),1,1);
		Piece(1,3,FVector(15,-20,-34),Grip,9,10);
		for (int32 I=Index; I<Hands.Num(); ++I) Hands[I]->SetVisibility(false);
		return;
	}
	const double SinceHit = Time-ImpactTime;
	// A short wrist catch resolves back onto the original clock. No global slow motion.
	const double Catch = ImpactKind == 4 && SinceHit < .11 ? .032*FMath::Sin(PI*SinceHit/.11) : 0.;
	const auto Pose = HollowMelee::Sample(VisualBeat,Age-Catch,HollowExchange::Flank(VisualLine),
		HollowExchange::Elevation(VisualLine));
	const bool bReady = Age >= HollowMelee::GuardReady(VisualBeat);
	GuardBlend = FMath::FInterpConstantTo(GuardBlend,bBlock && bReady ? 1.f : 0.f,DeltaSeconds,10.f);
	const double Guard = HollowMelee::Ease(GuardBlend);
	const double Hit = HollowPresentation::Impact(SinceHit);
	const double Speed = Walker->GetVelocity().Size2D();
	const FRotator Look(0,Bound ? Map->BindingLook.Yaw : PC->GetControlRotation().Yaw,0);
	const FVector Local = Look.UnrotateVector(Walker->GetVelocity());
	const float Blend = 1.f-FMath::Exp(-13.f*DeltaSeconds);
	Forward += (float(Local.X/500.)-Forward)*Blend;
	Strafe += (float(Local.Y/500.)-Strafe)*Blend;
	const double Pace = FMath::Min(1.5, double(FMath::Sqrt(Forward*Forward+Strafe*Strafe)));
	const float Lift = Walker->GetCharacterMovement()->IsFalling() ? FMath::Clamp(float(-Local.Z*.006),-3.f,3.f) : 0.f;
	JumpSway += (Lift-JumpSway)*Blend;
	const double Turn = bInView ? FMath::FindDeltaAngleDegrees(LastLook,Look.Yaw) : 0.;
	TurnLag = FMath::Clamp((TurnLag+float(Turn))*(1.f-Blend),-14.f,14.f);
	LastLook = Look.Yaw;
	const bool bFirstView = !bInView;
	bInView = true;
	const double Kick = FMath::Clamp(GBlackthornKick.GetValueOnGameThread(),0.f,1.f)*Hit*
		(ImpactKind == 7 ? 2. : ImpactKind == 6 ? 1.65 : ImpactKind == 5 ? .85 : VisualBeat == 3 ? 1.5 : .85);
	const double LateralKick = ImpactKind >= 5 ?
		-1.15*Kick*FMath::Sin(FMath::DegreesToRadians(double(ImpactBearing)-Look.Yaw)) : 0.;
	if (!Bound) Eye->SetRelativeLocation(FVector(-1.35*Kick,LateralKick,.52*Kick));
	const int32 FootBefore = int32(StridePhase/PI);
	StridePhase = FMath::Fmod(StridePhase + DeltaSeconds*Speed*6.283185307/HollowPose::CycleLength(HollowPose::RunBlend(Speed)), 12.566370614);
	if (FootBefore != int32(StridePhase/PI) && Walker->GetCharacterMovement()->IsMovingOnGround())
	{
		const FVector Sole = Walker->GetActorLocation()-FVector(0,0,Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-4.)
			+ Look.RotateVector(FVector(0,int32(StridePhase/PI)%2 ? 12. : -12.,0));
		Map->Scatter(Sole,Walker->GetVelocity().GetSafeNormal2D(),HollowCombat::Impact::StepDust);
		if (auto* UI = Cast<AVillageHUD>(PC->GetHUD()))
			UI->TroopCue(int32(StridePhase/PI)%2 ? TEXT("Step0") : TEXT("Step2"), Walker->GetActorLocation());
	}
	const double Bob = JumpSway+.43*FMath::Sin(Time*2.6)+1.12*Pace*FMath::Sin(StridePhase);
	const auto Grip = HollowMelee::Blend(Pose,HollowMelee::HighGuard,Guard);
	const FVector Hand(Grip.X-4*Hit-1.6*Forward, Grip.Y+1.2*Pace*FMath::Sin(StridePhase*.5)-2*Strafe-.16*TurnLag,
		Grip.Z+Bob-2*Hit-3*FMath::Max(0.f,Forward-1.f));
	const FRotator Wrist(Grip.Pitch+Hit*6,Grip.Yaw-TurnLag*.24,Strafe*3.);
	// Render both weapons directly on the camera. Animation instance creation
	// alone cannot guarantee that a follower mesh is in the player's view.
	const FVector Axis = Wrist.Vector();
	const FVector Across = FRotationMatrix(Wrist).GetUnitAxis(EAxis::Y);
	const FVector Hilt = Hand+Axis*8;
	const FVector Point = Hilt+Axis*58;
	const FVector Tip = Eye->GetComponentTransform().TransformPosition(Point);
	const bool bSweeping = FMath::Abs(Age-HollowMelee::Spec(VisualBeat).Contact) < .105;
	if (bTrail && bSweeping)
		Map->Streak(LastTip,Tip,1.35f,FLinearColor(.76f,.82f,.88f),.075f);
	LastTip = Tip;
	bTrail = bSweeping;
	const auto Centre = HollowPresentation::ShieldCentre(Guard);
	const FVector Shield(Centre.X-3*Hit,Centre.Y-Strafe,Centre.Z+Bob*.55);
	if (Bound) ArmRig.Show(false);
	const bool bRig = !Bound && ArmRig.Bind(Eye,Map->ArmSkin.Get(),Map->HarnessMaterial.Get(),true);
	const FVector Elbow = bRig ? Hand-(Hand-FVector(4,36,-34+Guard*28)).GetSafeNormal()*29. :
		FVector(13,34-11*Guard,-34+Guard*36+Grip.Z*.42);
	if (bRig)
	{
		auto V = [](FVector P) { return HollowPose::V{P.X,P.Y,P.Z}; };
		HollowPose::Bones B{};
		B.Blade = V(Axis);
		auto& R = B.LegsAndArms[1];
		R.Wrist = V(Hand);
		R.Elbow = V(Elbow);
		R.Shoulder = V(Elbow-(Elbow-FVector(-14,24,-24)).GetSafeNormal()*30.);
		auto& L = B.LegsAndArms[0];
		L.Wrist = V(Shield-FVector(4,0,0));
		L.Elbow = V(Shield-FVector(32,6,5));
		L.Shoulder = V(Shield-FVector(61,1,-1));
		ArmRig.Pose(B,FTransform::Identity,true);
	}
	const FVector Cuff = FMath::Lerp(Elbow,Hand,bRig ? .2 : .69);
	if (!bRig) Piece(1,6,Elbow,Cuff,12,13);
	Piece(bKit ? int32(Leader.Gear ? HollowPose::KitVambrace : HollowPose::KitWrap) : 1,
		3,Cuff,Hand,11+Leader.Gear*.6,12+Leader.Gear*.6);
	Piece(1,Leader.Gear >= 2 ? 5 : 0,Cuff,FMath::Lerp(Cuff,Hand,.13),12,13);
	Piece(1,0,Hand-Axis*11,Hilt,4,4);
	Piece(0,5,Hand-Axis*14,Hand-Axis*8,7,7);
	if (!bRig)
	{
		Piece(0,1,Hand-FVector(0,0,4),Hand+FVector(0,0,5),12,12);
		Piece(0,2,Hand-Axis*6,Hand+Axis*5,11,11);
		for (int I=0; I<4; ++I)
		{
			const FVector Finger = Hand+Axis*(I*2.2-4.)-FVector(3,0,0);
			Piece(0,0,Finger-Axis,Finger+Axis,9,6);
		}
	}
	Piece(1,5,Hilt-Across*6,Hilt+Across*6,3,3);
	for (double Sign : {-1.,1.})
	{
		const FVector End = Hilt+Across*(Sign*13)+Axis*2;
		Piece(1,5,Hilt+Across*(Sign*5),End,2.7,2.7);
		Piece(0,5,End-Axis*1.7,End+Axis*1.7,3.6,3.6);
	}
	if (bKit)
	{
		Piece(Leader.Weapon >= 2 ? HollowPose::KitInlay : HollowPose::KitBlade,1,
			Hilt,Point+Axis*11,5+Leader.Weapon*.46,2);
	}
	else
	{
		Piece(2,1,Hilt,Point,5,2);
		Piece(3,1,Point,Point+Axis*11,5,2);
		Piece(1,5,Hilt,Point,.92,.92);
	}
	const FVector Normal = FVector(1,-.34+.34*Guard,.2).GetSafeNormal();
	if (!bRig) Piece(1,3,{11,-29,-36},Shield,12,12);
	if (bKit)
		Piece(HollowPose::KitShield,1,Shield-Normal*2,Shield+Normal*7,37+Leader.Gear,37+Leader.Gear);
	else
	{
		Piece(1,5,Shield,Shield+Normal*4,37,37);
		Piece(1,6,Shield-Normal,Shield,34,34);
	}
	Piece(0,0,Shield-Normal*5,Shield,13,13);
	for (int32 I = Index; I < Hands.Num(); ++I) Hands[I]->SetVisibility(false);
	if (bFirstView)
	{
		UE_LOG(LogTemp,Display,TEXT("BHPlayer camera sword and shield parts=%d kit=%d"),Index,int32(bKit));
	}
}
