#include "Blackthorn/VillagePose.h"
#include "Blackthorn/VillageLedger.h"
#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageHUD.h"
#include "BastionfallCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

void UVillageLedger::ServerCut_Implementation()
{
	const auto* Map = GetSurvey();
	if (Map && Map->Wave && Map->BastionHP && Roster.Defenders[0].Health &&
		Duel.Press(GetWorld()->GetTimeSeconds())) ClientMelee(Duel.Beat);
}

void UVillageLedger::ServerGuard_Implementation(bool bHeld)
{
	const auto* Map = GetSurvey();
	Duel.Block(bHeld && Map && Map->Wave && Map->BastionHP && Roster.Defenders[0].Health,
		GetWorld()->GetTimeSeconds());
}

void UVillageLedger::ClientMelee_Implementation(int32 EventId)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (EventId <= 3)
	{
		VisualBeat = EventId;
		VisualStart = Now;
	}
	else ImpactTime = Now;
	if (auto* UI = Cast<AVillageHUD>(CastChecked<APlayerController>(GetOwner())->GetHUD()))
		UI->Cue(EventId <= 3 ? TEXT("Loose") : EventId == 6 ? TEXT("Forge") :
			EventId == 5 ? TEXT("Salute") : TEXT("Strike"), EventId <= 3 ? .22f : .55f);
}

void UVillageLedger::PoseHands(bool bVisible, bool bHeld, float DeltaSeconds)
{
	const bool bBlock = bVisible && bHeld;
	if (bRequestedGuard != bBlock)
	{
		bRequestedGuard = bBlock;
		ServerGuard(bBlock);
	}
	auto* PC = CastChecked<APlayerController>(GetOwner());
	auto* Walker = Cast<ABastionfallCharacter>(PC->GetPawn());
	auto* Map = GetSurvey();
	if (!bVisible || Roster.Defenders.IsEmpty() || !Walker || !Map || Map->TroopShapes.Num()<4 || Map->TroopMaterials.Num()<13)
	{
		for (UStaticMeshComponent* Part : Hands) if (Part) Part->SetVisibility(false);
		GuardBlend = 0;
		return;
	}
	auto* Eye = Walker->GetFollowCamera();
	const bool bKit = Map->HarnessMaterial && Map->TroopShapes.Num() == HollowPose::ShapeCount;
	const auto& Leader = Roster.Defenders[0];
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
	const double Age = Time-VisualStart;
	const auto Pose = HollowMelee::Sample(VisualBeat,Age);
	const bool bReady = Age >= HollowMelee::Spec(VisualBeat).Duration;
	GuardBlend = FMath::FInterpConstantTo(GuardBlend,bBlock && bReady ? 1.f : 0.f,DeltaSeconds,7.f);
	const double Guard = HollowMelee::Ease(GuardBlend);
	const double Hit = 1-HollowMelee::Ease((Time-ImpactTime)/.19);
	const double Pace = FMath::Min(1., Walker->GetVelocity().Size2D()/500.);
	StridePhase = FMath::Fmod(StridePhase + DeltaSeconds*Walker->GetVelocity().Size2D()*.056, 12.566370614);
	const double Bob = .43*FMath::Sin(Time*2.6)+1.12*Pace*FMath::Sin(StridePhase);
	const auto Grip = HollowMelee::Blend(Pose,HollowMelee::HighGuard,Guard);
	const FVector Hand(Grip.X-4*Hit, Grip.Y+1.2*Pace*FMath::Sin(StridePhase*.5), Grip.Z+Bob-2*Hit);
	const FRotator Wrist(Grip.Pitch+Hit*6,Grip.Yaw,0.);
	const FVector Axis = Wrist.Vector();
	const FVector Across = FRotationMatrix(Wrist).GetUnitAxis(EAxis::Y);
	const FVector Hilt = Hand+Axis*8;
	const FVector Point = Hilt+Axis*58;
	const FVector Elbow(13,34-11*Guard,-34+Guard*36+Grip.Z*.42);
	const FVector Cuff = FMath::Lerp(Elbow,Hand,.69);
	Piece(1,6,Elbow,Cuff,12,13);
	Piece(bKit ? int32(Leader.Gear ? HollowPose::KitVambrace : HollowPose::KitWrap) : 1,
		3,Cuff,Hand,11+Leader.Gear*.6,12+Leader.Gear*.6);
	Piece(1,Leader.Gear >= 2 ? 5 : 0,Cuff,FMath::Lerp(Cuff,Hand,.13),12,13);
	Piece(0,1,Hand-FVector(0,0,4),Hand+FVector(0,0,5),12,12);
	Piece(1,0,Hand-Axis*11,Hilt,4,4);
	Piece(0,5,Hand-Axis*14,Hand-Axis*8,7,7);
	Piece(0,2,Hand-Axis*6,Hand+Axis*5,11,11);
	for (int I=0; I<4; ++I)
	{
		const FVector Finger = Hand+Axis*(I*2.2-4.)-FVector(3,0,0);
		Piece(0,0,Finger-Axis,Finger+Axis,9,6);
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
	const FVector Shield(37+5*Guard-5*Hit,-32+13*Guard,-33+Bob+7*Guard);
	const FVector Normal = FVector(1,-.34+.34*Guard,.2).GetSafeNormal();
	Piece(1,3,{11,-29,-36},Shield,12,12);
	if (bKit)
		Piece(HollowPose::KitShield,1,Shield-Normal*2,Shield+Normal*7,37+Leader.Gear,37+Leader.Gear);
	else
	{
		Piece(1,5,Shield,Shield+Normal*4,37,37);
		Piece(1,6,Shield-Normal,Shield,34,34);
	}
	Piece(0,0,Shield-Normal*5,Shield,13,13);
}
