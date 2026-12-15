#include "Blackthorn/VillageGuard.h"

#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageHUD.h"
#include "Blackthorn/VillageRoster.h"
#include "Blackthorn/VillageCycle.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

namespace HollowPatrol
{
	using HollowPose::Duty;
	constexpr double CentreHeight = 106.;
	constexpr float HalfHeight = 92.f;
	struct Stop
	{
		const TCHAR* Name;
		Duty Action;
		double Yaw;
	};

	constexpr Stop Stops[] = {
		{TEXT("Board"), Duty::Read, 180}, {TEXT("Yard"), Duty::Stretch, 90},
		{TEXT("Chapel"), Duty::Pray, -40}, {TEXT("Well"), Duty::Drink, 0},
		{TEXT("Gate"), Duty::Salute, 180}, {TEXT("Colours"), Duty::Watch, 0},
		{TEXT("Bakery"), Duty::Eat, 90}, {TEXT("Cottage"), Duty::Greet, -90},
		{TEXT("North"), Duty::Watch, 0}, {TEXT("Bridge"), Duty::Watch, 0},
		{TEXT("FarBank"), Duty::Stretch, 90}, {TEXT("Forge"), Duty::Warm, 110},
		{TEXT("South"), Duty::Watch, 180}, {TEXT("Lantern"), Duty::Shelter, -90},
		{TEXT("Crossing"), Duty::Greet, 90}, {TEXT("WestYard"), Duty::Greet, 180},
		{TEXT("Orchard"), Duty::Stretch, 90}, {TEXT("Corner"), Duty::Read, 140},
		{TEXT("WestWall"), Duty::Watch, -90}, {TEXT("EastWall"), Duty::Read, -45},
		{TEXT("SouthWall"), Duty::Stretch, 0}, {TEXT("Riverbank"), Duty::Watch, 90},
		{TEXT("Green"), Duty::Eat, 90}, {TEXT("Carters"), Duty::Greet, -90}
	};

	HollowPaths::Point XY(const FVector& Location) { return {Location.X, Location.Y}; }

	bool Ready(const ABlackthornSurvey* Map)
	{
		return Map && !Map->WalkCells.IsEmpty() && !Map->PatrolPosts.IsEmpty()
			&& Map->TroopMaterials.Num() == HollowPose::MaterialCount && Map->TroopShapes.Num() >= 4
			&& !Map->TroopShapes.Contains(nullptr) && !Map->TroopMaterials.Contains(nullptr);
	}
}

AVillageGuard::AVillageGuard()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	UCapsuleComponent* Body = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Body"));
	SetRootComponent(Body);
	// Clear cobbles and bridge planks. Never block the camera or a shop's line of sight.
	Body->InitCapsuleSize(48.f, HollowPatrol::HalfHeight);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionObjectType(ECC_Pawn);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Body->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Body->SetCanEverAffectNavigation(false);
	Body->SetGenerateOverlapEvents(false);
	Body->CanCharacterStepUpOn = ECB_No;
}

void AVillageGuard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AVillageGuard, Life);
	DOREPLIFETIME(AVillageGuard, EnemyKind);
	DOREPLIFETIME(AVillageGuard, bDown);
	DOREPLIFETIME(AVillageGuard, Exchange);
	DOREPLIFETIME(AVillageGuard, ExchangeStart);
	DOREPLIFETIME(AVillageGuard, Swing);
	DOREPLIFETIME(AVillageGuard, Impact);
	DOREPLIFETIME(AVillageGuard, RosterSlot);
	DOREPLIFETIME(AVillageGuard, bArcher);
	DOREPLIFETIME(AVillageGuard, GearTier);
	DOREPLIFETIME(AVillageGuard, WeaponTier);
	DOREPLIFETIME(AVillageGuard, bLocket);
	DOREPLIFETIME(AVillageGuard, Activity);
}

AVillageGuard* AVillageGuard::Muster(APlayerController* Player, ABlackthornSurvey* Map,
	int32 Slot, const FVillageDefender& Member)
{
	if (!Player || !Player->HasAuthority() || !Player->GetPawn() || !HollowPatrol::Ready(Map))
	{
		return nullptr;
	}
	UWorld* World = Player->GetWorld();
	FActorSpawnParameters Params;
	Params.Owner = Player;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
	for (const FVector& Pad : Map->MusterPoints)
	{
		const FVector Spot(Pad.X, Pad.Y, HollowPatrol::CentreHeight);
		if (Map->GetStreets().HeightAt(HollowPatrol::XY(Spot)) < 0 ||
			World->OverlapBlockingTestByChannel(Spot, FQuat::Identity, ECC_Pawn,
				FCollisionShape::MakeCapsule(74.f, HollowPatrol::HalfHeight)))
		{
			continue;
		}
		const double Yaw = (Player->GetPawn()->GetActorLocation() - Spot).Rotation().Yaw;
		AVillageGuard* Guard = World->SpawnActor<AVillageGuard>(StaticClass(), Spot, FRotator(0, Yaw, 0), Params);
		if (Guard)
		{
			Guard->Survey = Map;
			Map->Patrol.RemoveAllSwap([](const TWeakObjectPtr<AVillageGuard>& Other) { return !Other.IsValid(); });
			Map->Patrol.Add(Guard);
			Guard->RosterSlot = Slot;
			Guard->bArcher = Member.ClassId == 1;
			Guard->UpdateOutfit(Member);
			Guard->Decisions.Initialize(Guard->GetUniqueID() ^ (Slot * 7919));
			Guard->GreetingDelay = 8.f;
			Guard->Pause(HollowPose::Duty::Muster, 2.6f, Yaw);
			return Guard;
		}
	}
	return nullptr;
}

void AVillageGuard::UpdateOutfit(const FVillageDefender& Member)
{
	GearTier = uint8(Member.Gear);
	WeaponTier = uint8(Member.Weapon);
	bLocket = Member.bLocket;
	ForceNetUpdate();
}

const TCHAR* AVillageGuard::Status() const
{
	if (bDown) return TEXT("Down until next wave");
	using HollowPose::Duty;
	switch (static_cast<Duty>(Activity))
	{
	case Duty::Muster: return TEXT("Reporting at the barracks");
	case Duty::Walk: return TEXT("Patrolling the village");
	case Duty::Watch: return TEXT("Keeping watch");
	case Duty::Salute: return TEXT("Saluting at the gate");
	case Duty::Pray: return TEXT("Praying by the chapel");
	case Duty::Drink: return TEXT("Drinking at the well");
	case Duty::Eat: return TEXT("Taking a meal break");
	case Duty::Warm: return TEXT("Warming up at the forge");
	case Duty::Read: return TEXT("Reading orders");
	case Duty::Stretch: return TEXT("Stretching");
	case Duty::Greet: return TEXT("Greeting a passer-by");
	case Duty::Shelter: return TEXT("Sheltering from the rain");
	default: return TEXT("Making way");
	}
}

void AVillageGuard::Pause(HollowPose::Duty Task, float Duration, double Facing)
{
	Activity = static_cast<uint8>(Task);
	PauseLeft = Duration;
	TargetYaw = Facing;
}

void AVillageGuard::PlanRoute()
{
	using HollowPose::Duty;
	using HollowPatrol::Stops;
	const FVector Here = GetActorLocation();
	const bool bFirst = Activity == static_cast<uint8>(Duty::Muster);
	const bool bRain = Survey->IsRaining();
	constexpr int32 Count = UE_ARRAY_COUNT(Stops);
	bool Reserved[Count] = {};
	std::vector<HollowPaths::Point> People;
	for (const auto& It : Survey->Patrol)
	{
		if (It.IsValid() && It.Get() != this)
		{
			People.push_back(HollowPatrol::XY(It->GetActorLocation()));
			if (It->Destination != INDEX_NONE)
			{
				Reserved[It->Destination] = true;
			}
		}
	}
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Player = It->Get();
		if (const APawn* Visitor = Player ? Player->GetPawn() : nullptr)
		{
			People.push_back(HollowPatrol::XY(Visitor->GetActorLocation()));
		}
	}

	// Differentiate routes without a fixed parade loop. Prefer a short first trip,
	// lookouts for archers and warm/dry stops in the host's rain.
	struct Option
	{
		int32 Index;
		FVector Goal;
		float Score;
	};
	TArray<Option> Choices;
	for (int32 I = 0; I < Count; ++I)
	{
		const auto& Stop = Stops[I];
		const FVector* Goal = Survey->PatrolPosts.Find(FName(Stop.Name));
		if (!Goal || I == Destination || Reserved[I] || FVector::DistSquared2D(Here, *Goal) < 250. * 250.)
		{
			continue;
		}
		float Score = Decisions.FRand();
		if (bFirst && FVector::DistSquared2D(Here, *Goal) < 1400. * 1400.) Score += 1.f;
		if (bArcher && Stop.Action == Duty::Watch) Score += .12f;
		if (!bArcher && (Stop.Action == Duty::Salute || Stop.Action == Duty::Read)) Score += .2f;
		if (bRain && (Stop.Action == Duty::Shelter || Stop.Action == Duty::Warm)) Score += .28f;
		Choices.Add(Option{I, *Goal, Score});
	}
	Choices.Sort([](const Option& A, const Option& B) { return A.Score > B.Score; });
	for (const Option& Choice : Choices)
	{
		Route = Survey->GetStreets().Find(HollowPatrol::XY(Here), HollowPatrol::XY(Choice.Goal), People);
		if (!Route.empty())
		{
			Destination = Choice.Index;
			Speed = Decisions.FRandRange(116.f, 148.f) + (bArcher ? 13.f : 0.f);
			return;
		}
	}
	// A moving queue can temporarily divide the street. Release our reservation
	// and step into a gap instead of blocking another recruit's way back out.
	Destination = INDEX_NONE;
	Route = Survey->GetStreets().StepAside(HollowPatrol::XY(Here), People);
	Speed = 112.f;
	if (Route.empty())
	{
		Pause(Duty::Wait, Decisions.FRandRange(.8f, 1.6f), GetActorRotation().Yaw);
	}
}

void AVillageGuard::Patrol(float DeltaSeconds)
{
	using HollowPose::Duty;
	const FVector Here = GetActorLocation();
	const FRotator Facing = GetActorRotation();
	GreetingDelay -= DeltaSeconds;
	if (PauseLeft > 0.f)
	{
		PauseLeft -= DeltaSeconds;
		SetActorRotation(FMath::RInterpConstantTo(Facing, FRotator(0, TargetYaw, 0), DeltaSeconds, 185.f));
		return;
	}
	if (Route.empty())
	{
		PlanRoute();
		if (Route.empty()) return;
	}

	const auto Step = Route.back();
	const FVector Offset = FVector(Step.X, Step.Y, Here.Z) - Here;
	const FRotator Heading = Offset.Rotation();
	const FRotator Turn = FMath::RInterpConstantTo(Facing, Heading, DeltaSeconds, 265.f);
	SetActorRotation(Turn);
	if (FMath::Abs((Heading - Turn).GetNormalized().Yaw) > 40.)
	{
		Activity = static_cast<uint8>(Duty::Wait);
		return;
	}

	// If someone steps into the route, stop short, stagger retries and replan
	// around their new position. Allow walking away from someone already close.
	const FVector Next = Here + Offset.GetClampedToMaxSize(Speed * FMath::Min(DeltaSeconds, .08f));
	auto Approaching = [&](const FVector& Other)
	{
		const double Distance = FVector::DistSquared2D(Next, Other);
		return Distance < 115. * 115. && Distance < FVector::DistSquared2D(Here, Other);
	};
	auto MakeWay = [&]()
	{
		Route.clear();
		Destination = INDEX_NONE;
		Pause(Duty::Wait, Decisions.FRandRange(.4f, 1.1f), Facing.Yaw);
	};
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Player = It->Get();
		const APawn* Visitor = Player ? Player->GetPawn() : nullptr;
		if (!Visitor) continue;
		const FVector Person = Visitor->GetActorLocation();
		if (Approaching(Person))
		{
			MakeWay();
			return;
		}
		if (GreetingDelay <= 0.f && FVector::DistSquared2D(Here, Person) < 330. * 330.)
		{
			GreetingDelay = Decisions.FRandRange(21.f, 38.f);
			if (Decisions.FRand() < .5f && !GetWorld()->LineTraceTestByChannel(Here, Person, ECC_Visibility))
			{
				Pause(Duty::Greet, 1.9f, (Person - Here).Rotation().Yaw);
				return;
			}
		}
	}
	for (const auto& It : Survey->Patrol)
	{
		if (It.IsValid() && It.Get() != this && Approaching(It->GetActorLocation()))
		{
			MakeWay();
			return;
		}
	}

	Activity = static_cast<uint8>(Duty::Walk);
	FHitResult Hit;
	SetActorLocation(Next, true, &Hit);
	if (Hit.bBlockingHit)
	{
		MakeWay();
		return;
	}
	if (Offset.SizeSquared() <= (Next - Here).SizeSquared() + .001)
	{
		Route.pop_back();
		if (Route.empty() && Destination != INDEX_NONE)
		{
			const auto& Stop = HollowPatrol::Stops[Destination];
			const Duty Action = Stop.Action == Duty::Shelter && !Survey->IsRaining() ? Duty::Watch : Stop.Action;
			Pause(Action, Decisions.FRandRange(4.f, 8.f), Stop.Yaw);
		}
	}
}

void AVillageGuard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (RosterSlot < 1) return;
	if (!Survey.IsValid())
	{
		for (TActorIterator<ABlackthornSurvey> It(GetWorld()); It; ++It)
		{
			if (HollowPatrol::Ready(*It))
			{
				Survey = *It;
				break;
			}
		}
		if (!Survey.IsValid()) return;
	}
	if (HasAuthority() && !EnemyKind && !bDown && GetWorld()->GetTimeSeconds() >= FMath::Max(HoldUntil,AttackAt - .22))
	{
		Patrol(DeltaSeconds);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		PoseAge += DeltaSeconds;
		UntilPose -= DeltaSeconds;
		if (UntilPose <= 0.)
		{
			const double Metres = std::sqrt(FVector::DistSquared(Survey->ViewLocation(), GetActorLocation())) * .01;
			const bool bDuel = SeenSwing != Swing || AttackAge < 1.14f;
			const double Interval = bDuel && Metres < 28 ? 1./60. : 1. / HollowCycle::PoseRate(Metres);
			Animate(static_cast<float>(PoseAge));
			PoseAge = 0.;
			UntilPose = std::max(0., UntilPose + Interval);
		}
	}
}

void AVillageGuard::Animate(float DeltaSeconds)
{
	using HollowPose::Duty;
	const FVector Here = GetActorLocation();
	const double Floor = EnemyKind ? Here.Z - HollowPatrol::CentreHeight : FMath::Max(0.f, Survey->GetStreets().HeightAt(HollowPatrol::XY(Here)));
	if (bFirstPose)
	{
		DisplayYaw = GetActorRotation().Yaw;
		LastPosition = Here;
		Ground = Floor;
		bPalette = Survey->UniformMaterial && Survey->UniformColours.Num() == HollowPose::MaterialCount;
		Groups.SetNum(bPalette ? Survey->TroopShapes.Num() : 4 * HollowPose::MaterialCount);
		Tints.SetNum(Groups.Num());
		Uploaded.SetNum(Groups.Num());
		Poses.SetNum(Groups.Num());
		bFirstPose = false;
	}
	const double Travel = FVector::Dist2D(Here, LastPosition);
	LastPosition = Here;
	if (!EnemyKind)
	{
		auto* PC = GetWorld()->GetFirstPlayerController();
		auto* UI = PC ? Cast<AVillageHUD>(PC->GetHUD()) : nullptr;
		if (UI && !UI->ShowingTitle())
		{
			if (bWasDown != bDown) UI->TroopCue(bDown ? TEXT("Down") : TEXT("Rally"), Here);
			else if (SeenSwing != Swing && Exchange == HollowExchange::Shot) UI->TroopCue(TEXT("Loose"), Here);
			else if (Pose == Duty::Muster && StepNumber == 0)
			{
				UI->TroopCue(TEXT("Salute"), Here);
				++StepNumber;
			}
			else if (!bDown && Travel > 0 && int32(Phase*2) != int32(Phase*2 + Travel/60.))
			{
				static const FName Steps[] = {TEXT("Step0"), TEXT("Step1"), TEXT("Step2")};
				UI->TroopCue(Steps[(++StepNumber)%3], Here);
			}
		}
		bWasDown = bDown;
	}
	Phase = std::fmod(Phase + Travel / 120., 1.);
	Ground = FMath::FInterpTo(Ground, Floor, DeltaSeconds, 18.);
	const auto* State = GetWorld()->GetGameState();
	const double Clock = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	if (SeenSwing != Swing) { SeenSwing = Swing; bClashPlayed = false; }
	AttackAge = float(FMath::Max(0.,Clock - ExchangeStart));
	const auto Act = bDown ? HollowExchange::Rest : HollowExchange::Action(Exchange);
	if (!bClashPlayed && AttackAge >= HollowExchange::Contact && AttackAge < .56f &&
		(Act == HollowExchange::Block || Act == HollowExchange::Counter || Act == HollowExchange::Cut ||
		 Act == HollowExchange::ReturnCut))
	{
		bClashPlayed = true;
		auto* PC = GetWorld()->GetFirstPlayerController();
		auto* UI = PC ? Cast<AVillageHUD>(PC->GetHUD()) : nullptr;
		if (UI && !UI->ShowingTitle())
			UI->TroopCue(Act == HollowExchange::Block ? TEXT("Salute") :
				Act == HollowExchange::Counter ? TEXT("Forge") : TEXT("Strike"),Here);
	}
	const double Yaw = GetActorRotation().Yaw;
	DisplayYaw += FMath::FindDeltaAngleDegrees(DisplayYaw,Yaw)*(1. - FMath::Exp(-19. * DeltaSeconds));
	const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(DisplayYaw-Yaw));
	const int32 Wet = FMath::RoundToInt(Survey->KitWetness()*12.f);
	const bool bRefreshHit = Wet != WetBand || Flash > 0 || Life < SeenLife;
	WetBand = Wet;
	Flash = Life < SeenLife ? .18f : FMath::Max(0.f, Flash - DeltaSeconds);
	SeenLife = Life;
	const bool bFallen = EnemyKind && Life <= 0;
	const bool bFading = EnemyKind && (Fade < 1.f || bFallen);
	Fade = EnemyKind ? FMath::Min(1.f, Fade + DeltaSeconds / 1.6f) : 1.f;
	const double Fall = bFallen ? FMath::SmoothStep(0., EnemyKind == 3 ? .84 : .64, double(AttackAge)) : 0.;
	if (bFallen) Fade = FMath::Min(Fade,1.f-FMath::SmoothStep(.85f,1.3f,AttackAge));
	const Duty Task = (bDown || bFallen) ? Duty::Pray : static_cast<Duty>(Activity);
	Motion = FMath::FInterpConstantTo(Motion, Task == Duty::Walk ? 1.f : 0.f, DeltaSeconds, 6.f);
	Gesture = FMath::FInterpConstantTo(Gesture, Pose == Task && Task != Duty::Walk ? 1.f : 0.f, DeltaSeconds, 4.f);
	if (Gesture <= 0.f) Pose = Task;

	for (auto& Batch : Poses) Batch.Reset();
	for (auto& Colours : Tints) Colours.Reset();
	const double Flinch = FMath::Sin(Flash * (3.14159265/.18)) * (EnemyKind == 3 ? 4. : 10.);
	const double Range2 = FVector::DistSquared(Survey->ViewLocation(), Here);
	const FQuat Tumble = FRotator(90.*Fall,0.,0.).Quaternion();
	auto Emit = [&](const HollowPose::Part& Part)
	{
		// Below a few screen pixels skip fasteners and facial detail, never the silhouette.
		const double Extent = std::max({Part.Size.X, Part.Size.Y, Part.Size.Z});
		if ((Range2 > 2800.*2800. && Extent < 9.) || (Range2 > 6000.*6000. && Extent < 16.)) return;
		const int32 Id = bPalette ? int32(Part.Form) : int32(Part.Form) * HollowPose::MaterialCount + Part.Tint;
		if (bPalette) Tints[Id].Add(static_cast<uint8>(Part.Tint));
		const FBox Bounds = Survey->TroopShapes[Part.Form]->GetBoundingBox();
		const double Size = EnemyKind == 3 ? 1.32 : EnemyKind == 2 ? .91 : 1.;
		const FVector Scale = Size * FVector(Part.Size.X, Part.Size.Y, Part.Size.Z) / Bounds.GetSize();
		const FQuat Rotation = Turn * Tumble * FRotator(Part.Pitch, Part.Yaw, Part.Roll).Quaternion();
		FVector Centre((Part.Centre.X - Flinch*FMath::Clamp((Part.Centre.Z-70.)/90.,0.,1.)) * Size, Part.Centre.Y * Size, Part.Centre.Z * Size + Ground - HollowPatrol::CentreHeight);
		if (bFallen)
		{
			const FVector Foot(0,0,Ground-HollowPatrol::CentreHeight);
			Centre = Foot + Tumble.RotateVector(Centre-Foot) + FVector(0,0,22.*Size*Fall);
		}
		Poses[Id].Emplace(Rotation, Turn.RotateVector(Centre) - Rotation.RotateVector(Bounds.GetCenter() * Scale), Scale);
	};
	HollowPose::Draw(Emit, bArcher, RosterSlot, Pose, GetWorld()->GetTimeSeconds(), Phase, Motion,
		Gesture, GearTier, bLocket, EnemyKind, AttackAge, Act,
		bPalette && Survey->TroopShapes.Num() == HollowPose::ShapeCount && Range2 < 4800.*4800., WeaponTier);
	if (Act == HollowExchange::Shot && AttackAge < .46f)
	{
		const double T = AttackAge / .46;
		const FVector End = GetActorTransform().InverseTransformPosition(Impact);
		const FVector P = (FMath::Lerp(FVector(54,0,30), End, T) + FVector(0,0,180*T*(1-T)))
			/ (EnemyKind ? .91 : 1.);
		Emit({HollowPose::Ball, HollowPose::Gold, {P.X, P.Y, P.Z+106}, {19,19,19}});
	}

	for (int32 Id = 0; Id < Groups.Num(); ++Id)
	{
		const auto& Batch = Poses[Id];
		UInstancedStaticMeshComponent* Pieces = Groups[Id];
		if (!Pieces)
		{
			if (Batch.IsEmpty()) continue;
			Pieces = NewObject<UInstancedStaticMeshComponent>(this);
			Groups[Id] = Pieces;
			Pieces->SetupAttachment(GetRootComponent());
			Pieces->SetMobility(EComponentMobility::Movable);
			Pieces->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Pieces->SetCanEverAffectNavigation(false);
			Pieces->SetStaticMesh(Survey->TroopShapes[bPalette ? Id : Id / HollowPose::MaterialCount]);
			if (bPalette)
			{
				Pieces->SetNumCustomDataFloats(5);
				Pieces->SetMaterial(0, Survey->UniformMaterial);
			}
			else
			{
				Pieces->SetMaterial(0, Survey->TroopMaterials[Id % HollowPose::MaterialCount]);
			}
			Pieces->RegisterComponent();
		}
		const bool bRebuild = Pieces->GetInstanceCount() != Batch.Num();
		if (bRebuild)
		{
			Pieces->ClearInstances();
			if (!Batch.IsEmpty()) Pieces->AddInstances(Batch, false, false, false);
		}
		else if (!Batch.IsEmpty())
		{
			Pieces->BatchUpdateInstancesTransforms(0, Batch, false, true, true);
		}
		// Pose transforms change continuously. Colour streams only change when a
		// prop, outfit or distance band changes the parts in this draw group.
		if (bPalette && (bRefreshHit || bFading || bRebuild || Tints[Id] != Uploaded[Id]))
		{
			for (int32 I = 0; I < Batch.Num(); ++I)
			{
				const uint8 Dye = Tints[Id][I];
				FLinearColor C = Survey->UniformColours[Dye];
				if (EnemyKind)
				{
					if (Dye == HollowPose::Red || Dye == HollowPose::Green)
						C = EnemyKind == 2 ? FLinearColor(.02f,.21f,.19f) : FLinearColor(.16f,.035f,.18f);
					if (Dye == HollowPose::Gold) C = FLinearColor(.32f,1.f,.58f);
					if (Dye == HollowPose::Skin || Dye == HollowPose::Umber) C = FLinearColor(.75f,.58f,.33f);
				}
				if (Id > HollowPose::Peak)
				{
					const float Wear = .92f + .04f*(RosterSlot%4);
					C = FLinearColor(Wear,Wear,Wear,.81f);
				}
				C.A *= 1.f - .027f*Wet;
				if (Flash > 0) C = FLinearColor(1.f,.25f,.09f,C.A);
				Pieces->SetCustomDataValue(I, 0, C.R, false);
				Pieces->SetCustomDataValue(I, 1, C.G, false);
				Pieces->SetCustomDataValue(I, 2, C.B, false);
				Pieces->SetCustomDataValue(I, 3, C.A, false);
				Pieces->SetCustomDataValue(I, 4, Fade, I + 1 == Batch.Num());
			}
			Uploaded[Id] = Tints[Id];
		}
	}
}
