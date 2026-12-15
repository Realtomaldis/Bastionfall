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
	if (!bVisible || !Walker || !Map || Map->TroopShapes.Num()<4 || Map->TroopMaterials.Num()<13)
	{
		for (UStaticMeshComponent* Part : Hands) if (Part) Part->SetVisibility(false);
		GuardBlend = 0;
		return;
	}
	auto* Eye = Walker->GetFollowCamera();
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
			NewPart->SetMaterial(0,Map->TroopMaterials[Tint]);
			NewPart->RegisterComponent();
			Hands.Add(NewPart);
		}
		auto* Part = Hands[Index++].Get();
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
	const double Bob = .52*FMath::Sin(Time*2.6)+1.35*Pace*FMath::Sin(Time*12.);
	const bool bFinish = VisualBeat == 3;
	const double Side = bFinish ? .18*Pose.Draw : Pose.Cut;
	const FVector Hand(41+19*Pose.Extend-4*Hit, 22-16*Pose.Draw+19*Side,
		-16+Bob+19*Pose.Lift+10*Pose.Extend-4*Guard);
	const FVector Axis = FVector(.64+1.3*Pose.Extend, .14+1.52*Side,
		1-.63*Pose.Draw+Pose.Lift).GetSafeNormal();
	const FVector Across = FVector::CrossProduct(Axis,FVector::ForwardVector).GetSafeNormal();
	const FVector Hilt = Hand+Axis*8;
	const FVector Point = Hilt+Axis*58;
	Piece(1,3,{12,29,-33},Hand,12,13);
	Piece(1,0,Hand-Axis*11,Hilt,4,4);
	Piece(0,5,Hand-Axis*14,Hand-Axis*8,7,7);
	Piece(0,2,Hand-Axis*6,Hand+Axis*5,11,11);
	for (int I=0; I<4; ++I)
	{
		const FVector Finger = Hand+Axis*(I*2.2-4.)-FVector(3,0,0);
		Piece(0,0,Finger-Axis,Finger+Axis,9,6);
	}
	Piece(1,5,Hilt-Across*12,Hilt+Across*12,3,3);
	Piece(2,1,Hilt,Point,5,2);
	Piece(3,1,Point,Point+Axis*11,5,2);
	Piece(1,5,Hilt,Point,.92,.92);
	const FVector Shield(38+7*Guard-5*Hit,-26+21*Guard,-25+Bob+19*Guard);
	const FVector Normal = FVector(1,-.34+.34*Guard,.2).GetSafeNormal();
	Piece(1,3,{11,-29,-36},Shield,12,12);
	Piece(1,5,Shield,Shield+Normal*4,37,37);
	Piece(1,6,Shield-Normal,Shield,34,34);
	Piece(0,0,Shield-Normal*5,Shield,13,13);
}
