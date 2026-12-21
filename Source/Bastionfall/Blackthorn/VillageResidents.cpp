#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/ResidentPose.h"
#include "Blackthorn/VillageGuard.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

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
	using namespace HollowResidents;
	static const TCHAR* Homes[] = {
		TEXT("Woodcutters"), TEXT("Cooper"), TEXT("Cooper"), TEXT("Scribe"),
		TEXT("Bakehouse"), TEXT("Scribe"), TEXT("Potter"), TEXT("Spinner"),
		TEXT("Weavers"), TEXT("Croft"), TEXT("Orchard house"), TEXT("Bakehouse")
	};
	static_assert(UE_ARRAY_COUNT(Homes)+4 == UE_ARRAY_COUNT(Stands));
	// Earlier saved maps have neither the new interiors nor their route grid.
	bool Complete = !ResidentCells.IsEmpty();
	for (const TCHAR* Name : Homes) Complete &= HomeEntries.Contains(FName(Name));
	for (const auto& Stand : Stands)
		if (Stand.Shop && (!ServicePoints.Contains(FName(Stand.Shop)) || !DoorInwards.Contains(FName(Stand.Shop))))
			Complete=false;
	if (!Complete) UE_LOG(LogTemp, Warning, TEXT("BHResidents static map. Generate Hearth for routines."));
	if (Complete) for (const FVector& Cell : ResidentCells)
	{
		CivilLife.Paths.Add({Cell.X,Cell.Y},float(Cell.Z));
		CivilLife.Places.push_back({Cell.X,Cell.Y});
	}
	Residents.SetNum(UE_ARRAY_COUNT(Stands));
	CivilMotion.SetNum(Residents.Num());
	int32 BoundCount=0;
	for (int32 I=0; I<Residents.Num(); ++I)
	{
		const auto& Stand=Stands[I];
		FVector Position(Stand.X, Stand.Y, Stand.Z);
		double Facing = Stand.Facing;
		if (Stand.Shop)
		{
			const FName Site(Stand.Shop);
			const FVector* Entry = ServicePoints.Find(Site);
			const FVector* Inward = DoorInwards.Find(Site);
			if (!Entry || !Inward) { ResidentStands.Add(FTransform::Identity); continue; }
			Position = *Entry + *Inward * Stand.Y + FVector(Inward->Y, -Inward->X, 0.) * Stand.X;
			Position.Z = Stand.Z;
			Facing += (-*Inward).Rotation().Yaw;
		}
		ResidentStands.Emplace(FRotator(0.,Facing,0.),Position,FVector(Stand.Scale));
		if (HasAuthority() && !CivilLife.Places.empty())
		{
			Citizen C;
			C.Shop=C.Inside=Stand.Shop!=nullptr;
			const FName Building(C.Shop ? Stand.Shop : Homes[I-4]);
			const FVector Entry=C.Shop ? ServicePoints.FindChecked(Building) : HomeEntries.FindChecked(Building);
			const FVector In=C.Shop ? DoorInwards.FindChecked(Building) : FRotator(0.,Entry.Z+90.,0.).Vector();
			C.Threshold={Entry.X,Entry.Y};
			C.Porch=CivilLife.Nearest({Entry.X-In.X*150.,Entry.Y-In.Y*150.});
			C.Work=CivilLife.Nearest({Position.X,Position.Y});
			C.Position=C.Shop ? Point{Position.X,Position.Y} : C.Work;
			const double Side=(I==6 || I==9 || I==15) ? 53. : -53.;
			C.Home=C.Shop ? C.Position : Point{Entry.X+In.X*205.+Side*In.Y,Entry.Y+In.Y*205.-Side*In.X};
			C.Wait=.4+I*.35;
			CivilLife.People.push_back(C);
			CivilPositions.Add(FVector_NetQuantize10(Position));
		}
		if (GetNetMode()==NM_DedicatedServer) continue;
		const FString Path = FString::Printf(TEXT("/Game/BlackthornResidents/RigV2/BH_%s.BH_%s"), Stand.Model, Stand.Model);
		USkeletalMesh* Model = LoadObject<USkeletalMesh>(nullptr, *Path);
		FBlackthornSkin& Skin = Residents[I];
		if (!Skin.Bind(GetRootComponent(), Model, HarnessMaterial.Get()))
		{
			UE_LOG(LogTemp, Warning, TEXT("BHResidents missing rig or finish for %s. Run Open-Blackthorn.ps1"), *Path);
			continue;
		}
		Skin.Mesh->SetGenerateOverlapEvents(false);
		++BoundCount;
	}
	if (GetNetMode()!=NM_DedicatedServer)
		UE_LOG(LogTemp, Display, TEXT("BHResidents placed %d of %d"), BoundCount, Residents.Num());
}

void ABlackthornSurvey::PoseResidents(double Seconds, float DeltaSeconds)
{
	using namespace HollowResidents;
	const bool Siege=Wave>0 && !bPreparingWave;
	std::vector<Point> Visitors;
	for (auto It=GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const auto* PC=It->Get();
		if (!PC || !PC->GetPawn()) continue;
		const FVector P=PC->GetPawn()->GetActorLocation();
		Visitors.push_back({P.X,P.Y});
	}
	const size_t PlayerCount=Visitors.size();
	if (HasAuthority() && !CivilLife.People.empty())
	{
		auto PassBy=[&](const auto& Units)
		{
			for (const auto& Unit : Units)
				if (Unit.IsValid())
				{
					const FVector P=Unit->GetActorLocation();
					Visitors.push_back({P.X,P.Y});
				}
		};
		PassBy(Patrol);
		PassBy(Raiders);
		const int Minute=MinuteOfDay();
		for (double LeftTime=FMath::Min(DeltaSeconds,.2f); LeftTime>0.; LeftTime-=.025)
			CivilLife.Step(FMath::Min(.025,LeftTime),Minute,Siege,Visitors);
		for (int32 I=0; I<CivilPositions.Num(); ++I)
		{
			const Citizen& C=CivilLife.People[I];
			const double Z=Gap(C.Position,C.Threshold)<112. || C.Inside ||
				Gap(C.Position,C.Home)<130. ? 11. : FMath::Max(0.f,CivilLife.Paths.HeightAt(C.Position));
			CivilPositions[I]=FVector_NetQuantize10(FVector(C.Position.X,C.Position.Y,Z));
		}
	}
	if (GetNetMode()==NM_DedicatedServer) return;
	for (int32 I=0; I<ResidentStands.Num(); ++I)
	{
		if (!Residents[I].Mesh) continue;
		FTransform& Stand=ResidentStands[I];
		FCivilMotion& Motion=CivilMotion[I];
		if (CivilPositions.IsValidIndex(I) && DeltaSeconds>0.f)
		{
			const FVector Old=Stand.GetLocation();
			const FVector Destination=CivilPositions[I];
			const FVector Next=FVector::DistSquared(Old,Destination)>600.*600. ? Destination :
				FMath::VInterpTo(Old,Destination,DeltaSeconds,HasAuthority()?16.f:10.f);
			const FVector D=Next-Old;
			const double Travel=FMath::Min(D.Size2D(),410.*DeltaSeconds);
			Motion.Speed=FMath::FInterpTo(Motion.Speed,Travel/DeltaSeconds,double(DeltaSeconds),10.);
			const double Run=FMath::Clamp((Motion.Speed-155.)/200.,0.,1.);
			Motion.Phase+=Travel/((141.+Run*107.)*Stand.GetScale3D().X);
			Stand.SetLocation(Next);
			double FacingAngle=Stand.Rotator().Yaw;
			double Goal=FacingAngle;
			bool Talk=false;
			if (Motion.Speed>9. && Travel>.01) Goal=D.Rotation().Yaw;
			else if (!Siege)
			{
				double Best=220.;
				auto Greet=[&](double X,double Y)
				{
					const FVector To(X-Next.X,Y-Next.Y,0.);
					if (To.Size()<Best && To.Size()>45. && !GetWorld()->LineTraceTestByChannel(
						Next+FVector(0,0,135),Next+To+FVector(0,0,135),ECC_Visibility))
					{
						Best=To.Size();
						Goal=To.Rotation().Yaw;
						Talk=true;
					}
				};
				for (size_t J=0; J<PlayerCount; ++J) Greet(Visitors[J].X,Visitors[J].Y);
				for (const auto& P: CivilPositions) Greet(P.X,P.Y);
			}
			Motion.Greeting=FMath::FInterpTo(Motion.Greeting,Talk?1.:0.,double(DeltaSeconds),5.);
			FacingAngle=FMath::FixedTurn(FacingAngle,Goal,(Siege?360.:205.)*DeltaSeconds);
			Stand.SetRotation(FRotator(0.,FacingAngle,0.).Quaternion());
		}
		Residents[I].Pose(Animate(I,Seconds,Motion.Phase,Motion.Speed,Motion.Greeting),
			Stand.GetRelativeTransform(GetActorTransform()),false,true);
	}
}
