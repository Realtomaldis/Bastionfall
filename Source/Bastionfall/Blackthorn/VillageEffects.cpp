#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageGuard.h"
#include "Blackthorn/VillageHUD.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"

namespace HollowCombat
{
	static TAutoConsoleVariable<int32> Quality(TEXT("bf.CombatFX"),2,
		TEXT("Local combat fragments and trails. 0 off, 1 reduced, 2 full."));

	static FName Sound(Impact Kind)
	{
		switch (Kind)
		{
		case Impact::Block: return TEXT("Buckler");
		case Impact::Counter:
		case Impact::Parry: return TEXT("Ring");
		case Impact::Armour: return TEXT("Rivet");
		case Impact::Heavy: return TEXT("Crush");
		case Impact::Arrow: return TEXT("Fletch");
		case Impact::Hex: return TEXT("Cinder");
		case Impact::Cut: return TEXT("Strike");
		default: return NAME_None; // The HUD already plays masonry and defeat cues.
		}
	}
}

void ABlackthornSurvey::Streak(FVector A, FVector B, float Width, FLinearColor Colour, float Seconds)
{
	const int32 Limit = HollowCombat::Budget(HollowCombat::Quality.GetValueOnGameThread());
	if (Marks.Num() >= Limit/2 || FVector::DistSquared(A,ViewLocation()) > 1700.*1700.) return;
	const FVector D = B-A;
	if (D.SizeSquared() < 1. || D.SizeSquared() > 150.*150.) return;
	Marks.Add(FMark{(A+B)*.5,FVector::ZeroVector,D.GetSafeNormal(),Colour,Width,float(D.Size()),0.f,Seconds,0.f});
}

void ABlackthornSurvey::MulticastContact_Implementation(FVector_NetQuantize Point,
	FVector_NetQuantizeNormal Direction, uint8 Kind, AVillageGuard* Recipient)
{
	if (GetNetMode() == NM_DedicatedServer) return;
	using EHit = HollowCombat::Impact;
	const EHit Hit = EHit(Kind);
	if (IsValid(Recipient))
	{
		Recipient->HitTime = GetWorld()->GetTimeSeconds();
		Recipient->HitDirection = FVector(Direction)*(Hit == EHit::Parry ? .1 : Hit == EHit::Block ? .34 : 1.);
	}
	Scatter(Point,Direction,Hit);
	if (Hit == EHit::Heavy)
		Scatter(FVector(Point)-FVector(0,0,98),Direction,EHit::GroundDust);
}

void ABlackthornSurvey::Scatter(FVector Point, FVector Direction, HollowCombat::Impact Hit)
{
	using EHit = HollowCombat::Impact;
	const double Range = FVector::Dist(Point,ViewLocation());
	if (Range > 4200. || ShowingTitle()) return;
	auto* PC = GetWorld()->GetFirstPlayerController();
	auto* UI = PC ? Cast<AVillageHUD>(PC->GetHUD()) : nullptr;
	const FName Sound = HollowCombat::Sound(Hit);
	if (UI && !Sound.IsNone()) UI->TroopCue(Sound,Point);

	const int32 Quality = HollowCombat::Quality.GetValueOnGameThread();
	const int32 Count = HollowCombat::Available(Hit,Range,Quality,Marks.Num());
	if (!Count) return;
	const bool bStep = Hit == EHit::StepDust;
	const bool bGround = bStep || Hit == EHit::GroundDust || Hit == EHit::Ash;
	const bool bClash = Hit == EHit::Parry || Hit == EHit::Counter || Hit == EHit::Armour;
	const bool bDust = Hit == EHit::Masonry || Hit == EHit::Arrow;
	const bool bRing = Hit == EHit::Heavy || Hit == EHit::Parry || Hit == EHit::Counter;
	const bool bMagic = Hit == EHit::Hex;
	const FVector Side = FVector::CrossProduct(FVector::UpVector,Direction);
	// The uniform shader is lit. Add a short projected highlight on visible
	// bursts so metal and wood still read in shadow. Trace once per burst.
	const int32 FirstMark = Marks.Num();
	bool bVisibleBurst = false;
	if (PC && Range < 1500. && (bClash || Hit == EHit::Block || Hit == EHit::Heavy))
	{
		FVector EyeLocation;
		FRotator EyeRotation;
		PC->GetPlayerViewPoint(EyeLocation,EyeRotation);
		FCollisionQueryParams Sight;
		if (PC->GetPawn()) Sight.AddIgnoredActor(PC->GetPawn());
		bVisibleBurst = !GetWorld()->LineTraceTestByChannel(EyeLocation,Point,ECC_Visibility,Sight);
	}
	for (int32 I=0; I<Count; ++I)
	{
		const float Angle = 2.f*PI*(I+FragmentRandom.FRandRange(-.28f,.28f))/Count;
		if (bGround)
		{
			const FVector Radial = Side*FMath::Cos(Angle)+Direction*FMath::Sin(Angle);
			const FVector Drift = bStep ? (Radial-Direction)*28. : Radial*FragmentRandom.FRandRange(65.f,155.f);
			const float Size = FragmentRandom.FRandRange(4.f,8.f)*(bStep ? 1.f : 1.55f);
			Marks.Add(FMark{Point,Drift+FVector(0,0,FragmentRandom.FRandRange(28.f,60.f)),Radial,
				FLinearColor(.22f,.16f,.105f),Size,Size*1.6f,0.f,bStep ? .35f : .48f,135.f,false,true});
			continue;
		}
		const FVector Fan = Side*FMath::Cos(Angle)+FVector::UpVector*FMath::Sin(Angle);
		const FVector Axis = (Fan - Direction*FragmentRandom.FRandRange(.1f,.84f)).GetSafeNormal();
		const float Speed = FragmentRandom.FRandRange(115.f, bRing ? 415.f : 250.f);
		if (Hit == EHit::Block)
		{
			const FLinearColor Wood = I%2 ? FLinearColor(.54f,.25f,.08f) : FLinearColor(.88f,.55f,.21f);
			Marks.Add(FMark{Point,Axis*Speed+FVector(0,0,76),Axis,Wood,
				static_cast<float>(FragmentRandom.FRandRange(1.1f,2.1f)),
				static_cast<float>(FragmentRandom.FRandRange(7.f,16.f)),0.f,.34f,950.f});
			continue;
		}
		if (bClash)
		{
			const FLinearColor Spark = I%3 ? FLinearColor(4.f,1.45f,.16f) : FLinearColor(5.f,4.f,2.f);
			Marks.Add(FMark{Point,Axis*Speed+FVector(0,0,42),Axis,Spark,1.4f,
				static_cast<float>(FragmentRandom.FRandRange(5.f,17.f)),0.f,
				static_cast<float>(FragmentRandom.FRandRange(.16f,.31f)),710.f});
			continue;
		}
		const bool bArc = bRing && I%2 == 0;
		const FLinearColor Ink = bMagic ? FLinearColor(.17f,.85f,.62f) :
			bDust ? FLinearColor(.42f,.29f,.18f) :
			I%3 ? FLinearColor(1.6f,.65f,.12f) : FLinearColor(1.4f,1.27f,.91f);
		Marks.Add(FMark{Point,Axis*Speed + FVector(0,0,bDust ? 88. : 0.),
			bArc ? Side*-FMath::Sin(Angle)+FVector::UpVector*FMath::Cos(Angle) : Axis, Ink,
			bDust ? 4.f : 1.25f, bArc ? 18.f : bDust ? 6.f : 10.f,0.f,
			static_cast<float>(FragmentRandom.FRandRange(.13f,bDust ? .39f : .25f)), bMagic ? -190.f : bArc ? 0.f : 920.f});
	}
	if (bVisibleBurst)
		for (int32 Index=FirstMark; Index<Marks.Num(); ++Index) Marks[Index].bHighlight = true;
}

void ABlackthornSurvey::UpdateMarks(float DeltaSeconds)
{
	if (!UniformMaterial || !TroopShapes.IsValidIndex(2) || !TroopShapes[2])
	{
		Marks.Reset();
		return;
	}
	const int32 Limit = HollowCombat::Budget(HollowCombat::Quality.GetValueOnGameThread());
	if (Marks.Num() > Limit) Marks.SetNum(Limit,EAllowShrinking::No);
	// Ground dust uses a flattened sphere in world lighting, with no HUD stroke.
	// Both batches draw from the same budget and expire together.
	auto MakeBatch = [this](UStaticMesh* Shape)
	{
		auto* Batch = NewObject<UInstancedStaticMeshComponent>(this);
		Batch->SetMobility(EComponentMobility::Movable);
		Batch->SetStaticMesh(Shape);
		Batch->SetMaterial(0,UniformMaterial);
		Batch->SetNumCustomDataFloats(5);
		Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Batch->SetCanEverAffectNavigation(false);
		Batch->SetCastShadow(false);
		Batch->RegisterComponent();
		return Batch;
	};
	if (!Fragments)
	{
		Fragments = MakeBatch(TroopShapes[2]);
		Marks.Reserve(HollowCombat::Capacity);
	}
	const FVector Bounds = TroopShapes[2]->GetBoundingBox().GetSize();
	const FVector DustBounds = TroopShapes[0] ? TroopShapes[0]->GetBoundingBox().GetSize() : Bounds;
	int32 SolidCount = 0, DustCount = 0;
	for (int32 I=Marks.Num()-1; I>=0; --I)
	{
		if (!HollowCombat::Advance(Marks[I].Age,Marks[I].Duration,DeltaSeconds))
			Marks.RemoveAtSwap(I,1,EAllowShrinking::No);
	}
	for (const FMark& M : Marks)
	{
		if (M.bGroundDust && !DustPuffs)
		{
			if (!TroopShapes[0]) continue;
			DustPuffs = MakeBatch(TroopShapes[0]);
		}
		auto* Batch = M.bGroundDust ? DustPuffs.Get() : Fragments.Get();
		const int32 I = M.bGroundDust ? DustCount++ : SolidCount++;
		const float T = M.Age, Fade = 1.f-T/M.Duration;
		const FVector P = M.Position+M.Velocity*T-FVector(0,0,.5*M.Gravity*T*T);
		const FVector Scale = M.bGroundDust
			? FVector(M.Length,M.Width,.55*M.Width)*(1.5-.8*Fade)/DustBounds
			: FVector(M.Length,M.Width,M.Width)*FMath::Sqrt(Fade)/Bounds;
		const FTransform X(M.Axis.Rotation(),P,Scale);
		if (I == Batch->GetInstanceCount()) Batch->AddInstance(X,true);
		else Batch->UpdateInstanceTransform(I,X,true,false,true);
		Batch->SetCustomDataValue(I,0,M.Colour.R,false);
		Batch->SetCustomDataValue(I,1,M.Colour.G,false);
		Batch->SetCustomDataValue(I,2,M.Colour.B,false);
		Batch->SetCustomDataValue(I,3,M.bGroundDust ? 1.f : .5f,false);
		Batch->SetCustomDataValue(I,4,M.bGroundDust ? .48f*Fade : FMath::Min(1.f,Fade*2.f),false);
	}
	auto FinishBatch = [](UInstancedStaticMeshComponent* Batch, int32 Count, int32& Previous)
	{
		if (!Batch || (!Count && !Previous)) return;
		for (int32 I=Count; I<Previous; ++I)
			Batch->UpdateInstanceTransform(I,FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),false,false,true);
		Previous = Count;
		Batch->MarkRenderStateDirty();
	};
	FinishBatch(Fragments.Get(),SolidCount,UploadedMarks);
	FinishBatch(DustPuffs.Get(),DustCount,UploadedDust);
}
