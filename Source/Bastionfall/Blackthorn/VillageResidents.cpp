#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/ResidentPose.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace HollowResidents
{
	struct FStand
	{
		const TCHAR* Model;
		double X, Y, Z, Facing, Scale;
		const TCHAR* Shop = nullptr;
	};

	// Centimetres. Shop coordinates are lateral and inward offsets from the
	// threshold, with the same local frame as Tools/Blackthorn/entrances.py.
	static constexpr FStand Stands[] = {
		{TEXT("Priest"), -55, 168, 11, 18, 1.01, TEXT("Chapel")},
		{TEXT("Smith"), -55, 168, 11, 18, 1.03, TEXT("Blacksmith")},
		{TEXT("Merchant"), -55, 168, 11, 18, .96, TEXT("Food shop")},
		{TEXT("Armorer"), -55, 168, 11, 18, .98, TEXT("Barracks")},
		{TEXT("LaborerA"), -2800, 1160, 6.6, -69, 1.00}, // Woodcutters
		{TEXT("LaborerB"), 2570, -500, 0, -26, .97},     // Carter's yard
		{TEXT("LaborerC"), 2465, 440, 6, -114, .94},      // Cooper
		{TEXT("VillagerA"), 580, -950, 5.4, -45, .97},    // Well
		{TEXT("VillagerB"), 2220, 1330, 6.5, -125, .91},  // Bakehouse
		{TEXT("VillagerC"), 900, -2700, 6.6, -111, 1.00}, // Scribe
		{TEXT("VillagerA"), -400, 1700, 6.6, 16, .93},    // Potter
		{TEXT("VillagerB"), -1480, -598, 6.6, 70, .96},   // Spinner
		{TEXT("VillagerC"), 3680, -540, 6.6, 105, .94},   // Weavers
		{TEXT("FarmerA"), 3650, 600, 6.6, -101, .94},     // Croft
		{TEXT("FarmerB"), 1550, -2300, 6.6, 154, .98},    // Orchard
		{TEXT("FarmerA"), 1390, 325, 5, 109, .90},        // Market
	};
}

void ABlackthornSurvey::PlaceResidents()
{
	for (const auto& Stand : HollowResidents::Stands)
	{
		FVector Position(Stand.X, Stand.Y, Stand.Z);
		double Facing = Stand.Facing;
		if (Stand.Shop)
		{
			const FName Site(Stand.Shop);
			const FVector* Entry = ServicePoints.Find(Site);
			const FVector* Inward = DoorInwards.Find(Site);
			if (!Entry || !Inward) continue;
			Position = *Entry + *Inward * Stand.Y + FVector(Inward->Y, -Inward->X, 0.) * Stand.X;
			Position.Z = Stand.Z;
			Facing += (-*Inward).Rotation().Yaw;
		}
		const FString Path = FString::Printf(TEXT("/Game/BlackthornResidents/RigV2/BH_%s.BH_%s"), Stand.Model, Stand.Model);
		USkeletalMesh* Model = LoadObject<USkeletalMesh>(nullptr, *Path);
		FBlackthornSkin& Skin = Residents.AddDefaulted_GetRef();
		if (!Skin.Bind(GetRootComponent(), Model, HarnessMaterial.Get()))
		{
			Residents.Pop();
			UE_LOG(LogTemp, Warning, TEXT("BHResidents missing rig or finish for %s. Run Open-Blackthorn.ps1"), *Path);
			continue;
		}
		Skin.Mesh->SetGenerateOverlapEvents(false);
		const FTransform WorldStand(FRotator(0., Facing, 0.), Position, FVector(Stand.Scale));
		ResidentStands.Add(WorldStand.GetRelativeTransform(GetActorTransform()));
	}
	UE_LOG(LogTemp, Display, TEXT("BHResidents placed %d of %d"), Residents.Num(), int32(UE_ARRAY_COUNT(HollowResidents::Stands)));
	PoseResidents(Clock());
}

void ABlackthornSurvey::PoseResidents(double Seconds)
{
	for (int32 Index = 0; Index < Residents.Num(); ++Index)
	{
		Residents[Index].Pose(HollowResidents::Idle(Index, Seconds), ResidentStands[Index]);
	}
}
