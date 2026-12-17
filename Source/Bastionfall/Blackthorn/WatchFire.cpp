#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillagePose.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void ABlackthornSurvey::BuildWatchFire()
{
	using namespace HollowPose;
	const FVector* ForgePost = PatrolPosts.Find(TEXT("Forge"));
	if (!ForgePost || TroopShapes.Num()<4 || TroopMaterials.Num()<MaterialCount) return;
	const FVector Centre(ForgePost->X-150.,ForgePost->Y,10.);
	if (!Streets.ReserveFire({Centre.X,Centre.Y})) return;
	if (GetNetMode()==NM_DedicatedServer) return;
	// Use the village flame shader and the same low-poly shapes as patrol equipment.
	UMaterialInterface* Flame = TroopMaterials[Gold].Get();
	if (const auto* Glow = Animated.Find(TEXT("Glow")))
		for (const auto& Entry : *Glow)
			if (Entry.IsValid()) { Flame = Entry.Get(); break; }
	auto Batch = [&](int32 Form, UMaterialInterface* Surface)
	{
		auto* Group = NewObject<UInstancedStaticMeshComponent>(this);
		Group->SetupAttachment(GetRootComponent());
		Group->SetStaticMesh(TroopShapes[Form].Get());
		Group->SetMaterial(0,Surface);
		Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Group->SetCanEverAffectNavigation(false);
		Group->SetCastShadow(Form!=Peak);
		Group->RegisterComponent();
		return Group;
	};
	auto Add = [&](UInstancedStaticMeshComponent* Group, FVector Local, FVector Size, FRotator Rotation)
	{
		const FBox Bounds = Group->GetStaticMesh()->GetBoundingBox();
		const FVector Scale = Size/Bounds.GetSize();
		Group->AddInstance(FTransform(Rotation,Centre+Local-Rotation.RotateVector(Bounds.GetCenter()*Scale),Scale),true);
	};
	auto* Stones = Batch(Ball,TroopMaterials[Iron].Get());
	auto* Logs = Batch(Round,TroopMaterials[Umber].Get());
	auto* Flames = Batch(Peak,Flame);
	for (int32 I=0; I<12; ++I)
	{
		const FRotator Turn(0,I*30.,0);
		Add(Stones,Turn.Vector()*45.,FVector(20,25,18+I%3),Turn);
		if (I<3) Add(Logs,FVector(0,0,7+I*5),FVector(13,13,71),FRotator(82,I*60.,0));
		if (I%2==0)
		{
			const double H = 29.+(I*13)%26;
			Add(Flames,Turn.Vector()*14.+FVector(0,0,10+H*.5),FVector(21,24,H),FRotator(9,Turn.Yaw,0));
		}
	}
	auto* Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(GetRootComponent());
	Light->SetWorldLocation(Centre+FVector(0,0,63));
	Light->SetLightColor(FLinearColor(1.f,.33f,.07f));
	Light->SetAttenuationRadius(410.f);
	Light->SetIntensity(850.f);
	Light->SetCastShadows(false);
	Light->RegisterComponent();
	Lanterns.Add(Light);
	LampPower.Add(Light->Intensity);
}
