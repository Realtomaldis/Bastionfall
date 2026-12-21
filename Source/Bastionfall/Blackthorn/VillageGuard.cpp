#include "Blackthorn/VillageGuard.h"
#include "Blackthorn/CombatPresentation.h"
#include "Blackthorn/WatchMesh.h"
#include "Engine/SkeletalMesh.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Blackthorn/EndlessRules.h"
#include "Blackthorn/RaiderStride.h"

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
#include "Materials/MaterialInstanceDynamic.h"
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
	DOREPLIFETIME(AVillageGuard, FocusTarget);
	DOREPLIFETIME(AVillageGuard, EnemyKind);
	DOREPLIFETIME(AVillageGuard, bDown);
	DOREPLIFETIME(AVillageGuard, Exchange);
	DOREPLIFETIME(AVillageGuard, ExchangeStart);
	DOREPLIFETIME(AVillageGuard, Swing);
	DOREPLIFETIME(AVillageGuard, StrikeLine);
	DOREPLIFETIME(AVillageGuard, bForming);
	DOREPLIFETIME(AVillageGuard, bBraced);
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
			Guard->AddTickPrerequisiteActor(Map);
			Map->Patrol.RemoveAllSwap([](const TWeakObjectPtr<AVillageGuard>& Other) { return !Other.IsValid(); });
			Map->Patrol.Add(Guard);
			Guard->RosterSlot = Slot;
			Guard->bArcher = Member.ClassId == 1;
			Guard->UpdateOutfit(Member);
			Guard->Decisions.Initialize(Guard->GetUniqueID() ^ (Slot * 7919));
			Guard->Temper = Guard->Decisions.RandRange(0,4);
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
	if (bBraced) return TEXT("Shields raised");
	if (FocusTarget && GetWorld() && GetWorld()->GetGameState() &&
		GetWorld()->GetGameState()->GetServerWorldTimeSeconds()-ExchangeStart < .8)
		return bArcher ? TEXT("Shooting") : TEXT("In melee");
	using HollowPose::Duty;
	switch (static_cast<Duty>(Activity))
	{
	case Duty::Muster: return TEXT("Reporting at the barracks");
	case Duty::Walk: return bForming ? TEXT("Taking position") : TEXT("Patrolling the village");
	case Duty::Wait: if (bForming) return TEXT("Holding the line"); return TEXT("Making way");
	case Duty::Watch: return TEXT("Keeping watch");
	case Duty::Salute: return TEXT("Saluting at the gate");
	case Duty::Pray: return TEXT("Praying by the chapel");
	case Duty::Drink: return TEXT("Drinking at the well");
	case Duty::Eat: return TEXT("Taking a meal break");
	case Duty::Warm: return TEXT("Warming up at the forge");
	case Duty::Read: return TEXT("Reading orders");
	case Duty::Stretch: return TEXT("Stretching");
	case Duty::Greet: return TEXT("Greeting a passer-by");
	case Duty::Spar: case Duty::Brace: return TEXT("Sparring with a comrade");
	case Duty::Practice: return TEXT("Practising archery");
	case Duty::Sharpen: return TEXT("Sharpening a blade");
	case Duty::Maintain: return TEXT("Checking armour");
	case Duty::Talk: return TEXT("Talking with the watch");
	case Duty::RestFire: return TEXT("Resting by the fire");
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

std::vector<HollowPaths::Point> AVillageGuard::PathTo(FVector Goal, const std::vector<HollowPaths::Point>& People) const
{
	using HollowPatrol::XY;
	const auto& Streets = Survey->GetStreets();
	const FVector Here = GetActorLocation();
	// Short, clear formation changes do not need a synchronous nav query.
	// Reject occupied destinations before either planner allocates a route.
	if (bForming)
	{
		const auto End = XY(Goal);
		if (Streets.HeightAt(End) < 0.) return {};
		for (const auto& P : People)
			if (FMath::Square(End.X-P.X)+FMath::Square(End.Y-P.Y) < 120.*120.) return {};
		if (FVector::DistSquared2D(Here,Goal) <= 500.*500. && Streets.Clear(XY(Here),End,People))
			return {End};
	}
	auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (Nav && Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate))
	{
		Goal.Z = Endless::Height(2,-Goal.X);
		auto* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),
			Here-FVector(0,0,HollowPatrol::CentreHeight),Goal);
		if (Path && Path->IsValid() && !Path->IsPartial())
		{
			std::vector<HollowPaths::Point> Result;
			auto From = XY(Here);
			for (const FVector& P : Path->PathPoints)
			{
				if (!Streets.Clear(From,XY(P),People)) { Result.clear(); break; }
				From = XY(P);
				Result.push_back(From);
			}
			if (!Result.empty() && Streets.Clear(From,XY(Goal),People))
			{
				Result.push_back(XY(Goal));
				std::reverse(Result.begin(),Result.end());
				return Result;
			}
		}
	}
	return Streets.Smooth(XY(Here),Streets.Find(XY(Here),XY(Goal),People),People);
}

void AVillageGuard::PlanRoute()
{
	using HollowPose::Duty;
	using HollowPatrol::Stops;
	const FVector Here = GetActorLocation();
	if (bForming && FVector::DistSquared2D(Here,LinePost) < 25.*25.)
	{
		Pause(Duty::Wait,.5f,LineYaw);
		return;
	}
	Partner.Reset();
	const bool bFirst = Activity == static_cast<uint8>(Duty::Muster);
	const bool bRain = Survey->IsRaining();
	constexpr int32 Count = UE_ARRAY_COUNT(Stops);
	bool Reserved[Count] = {};
	std::vector<HollowPaths::Point> People;
	for (const auto& It : Survey->Patrol)
	{
		if (It.IsValid() && It.Get() != this && !It->bDown)
		{
			People.push_back(HollowPatrol::XY(It->GetActorLocation()));
			if (It->Activity == uint8(Duty::Walk))
				People.push_back(HollowPatrol::XY(It->GetActorLocation()+It->GetActorForwardVector()*It->WalkSpeed*.24));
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
			People.push_back(HollowPatrol::XY(Visitor->GetActorLocation()+Visitor->GetVelocity()*.2));
		}
	}

	if (bForming)
		for (const auto& Entry : Survey->Raiders)
			if (Entry.IsValid() && Entry->Life>0)
				People.push_back(HollowPatrol::XY(Entry->GetActorLocation()));
	if (bResumePatrol)
	{
		bResumePatrol = false;
		if (!bForming && Destination >= 0 && Destination < Count)
		{
			if (const FVector* Goal = Survey->PatrolPosts.Find(FName(Stops[Destination].Name)))
			{
				Route = PathTo(*Goal,People);
				if (!Route.empty()) { Speed = 150.f; return; }
			}
		}
	}
	if (!bForming && Blockages >= 3)
	{
		Blockages = 0;
		Route = Survey->GetStreets().StepAside(HollowPatrol::XY(Here),People);
		if (!Route.empty()) { Speed = 195.f; Destination = INDEX_NONE; return; }
	}
	if (bForming)
	{
		Route = PathTo(LinePost,People);
		Speed = 430.f;
		if (Route.empty())
		{
			// Opposing files can seal each other's exits without ever
			// starting a route. Stagger short, clearance-checked sidesteps.
			if (++Blockages >= 3 && Survey->Patrol.Num() > 10 &&
				FVector::DistSquared2D(Here,LinePost) > 125.*125.)
			{
				Blockages = 0;
				Route = Survey->GetStreets().StepAside(HollowPatrol::XY(Here),People);
				if (!Route.empty()) { Speed = 195.f; return; }
			}
			// An occupied post may stay occupied for the whole exchange.
			// Stage one rank behind it instead of wandering between retries.
			const FVector Out = FRotator(0,LineYaw,0).Vector();
			const FVector Across(-Out.Y,Out.X,0.);
			const double Sign = RosterSlot%2 ? 1. : -1.;
			for (double Side : {0., Sign*150., -Sign*150.})
			{
				const FVector Reserve = LinePost-Out*150.+Across*Side;
				if (Survey->GetStreets().HeightAt(HollowPatrol::XY(Reserve)) < 0) continue;
				if (FVector::DistSquared2D(Here,Reserve) < 45.*45.) break;
				Route = PathTo(Reserve,People);
				if (!Route.empty()) return;
			}
			Pause(Duty::Wait,.42f+.035f*Temper,LineYaw);
		}
		return;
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
		if (!bRain && (I==1 || I==15)) Score += .33f;
		if (Survey->MinuteOfDay() >= 1200 && (I==11 || I==13)) Score += .36f;
		if (!bArcher && (Stop.Action == Duty::Salute || Stop.Action == Duty::Read)) Score += .2f;
		if (bRain && (Stop.Action == Duty::Shelter || Stop.Action == Duty::Warm)) Score += .75f;
		Choices.Add(Option{I, *Goal, Score});
	}
	Choices.Sort([](const Option& A, const Option& B) { return A.Score > B.Score; });
	// Join a waiting patrol member at a free spot, never on their reserved cell.
	if (!bRain && !bFirst)
	{
		for (const auto& It : Survey->Patrol)
		{
			auto* Peer = It.Get();
			if (!Peer || Peer == this || Peer->bDown || Peer->bDirected || Peer->bForming || Peer->PauseLeft < 2.5f ||
				(Peer->Activity != uint8(Duty::Stretch) && Peer->Activity != uint8(Duty::Greet)) ||
				FVector::DistSquared2D(Here,Peer->GetActorLocation()) > 800.*800.) continue;
			for (const FVector& Axis : {FVector::RightVector,-FVector::RightVector,FVector::ForwardVector,-FVector::ForwardVector})
			{
				const FVector Meet = Peer->GetActorLocation()+Axis*200.;
				if (!Survey->GetStreets().Clear(HollowPatrol::XY(Peer->GetActorLocation()),HollowPatrol::XY(Meet),{})) continue;
				Route = PathTo(Meet,People);
				if (Route.empty()) continue;
				Destination = INDEX_NONE;
				Partner = Peer;
				Peer->PauseLeft = 7.f;
				Peer->Activity = uint8(Duty::Talk);
				Peer->TargetYaw = Axis.Rotation().Yaw;
				Speed = 160.f;
				return;
			}
		}
	}
	for (const Option& Choice : Choices)
	{
		Route = PathTo(Choice.Goal,People);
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
	const FRotator Heading = Offset.IsNearlyZero() ? Facing : Offset.Rotation();
	const FRotator Turn = FMath::RInterpConstantTo(Facing, Heading, DeltaSeconds, bForming ? 325.f : 265.f);
	SetActorRotation(Turn);
	if (Offset.SizeSquared() > .001 && FMath::Abs((Heading - Turn).GetNormalized().Yaw) > 40.)
	{
		Activity = static_cast<uint8>(Duty::Wait);
		return;
	}

	// If someone steps into the route, stop short, stagger retries and replan
	// around their new position. Allow walking away from someone already close.
	const float Terrain = Here.X < -1800. ? .84f : Here.Y > 2400. && Here.Y < 3400. ? .88f : 1.f;
	const float Desired = FMath::Min(Speed*Terrain, Route.size() == 1 ?
		float(FMath::Sqrt((bForming ? 2800. : 1100.)*Offset.Size())) : Speed);
	WalkSpeed = FMath::FInterpConstantTo(WalkSpeed,Desired,DeltaSeconds,bForming ? 1400.f : 600.f);
	FVector Next = Here + Offset.GetClampedToMaxSize(WalkSpeed * FMath::Min(DeltaSeconds, .08f));
	// Move the capsule up the grade too, keeping melee distances in world space.
	Next.Z = HollowPatrol::CentreHeight + Endless::Height(2,-Next.X);
	auto Approaching = [&](const FVector& Other, double Clearance = 115.)
	{
		return HollowTactics::Crowding(FVector::DistSquared2D(Here,Other),
			FVector::DistSquared2D(Next,Other),Clearance);
	};
	auto MakeWay = [&]()
	{
		if (bForming) WalkSpeed = 0.f;
		Route.clear();
		Destination = INDEX_NONE;
		++Blockages;
		StuckTime = 0.f;
		Pause(Duty::Wait, Decisions.FRandRange(.12f, .38f), Facing.Yaw);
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
		if (!bForming && GreetingDelay <= 0.f && FVector::DistSquared2D(Here, Person) < 330. * 330.)
		{
			GreetingDelay = Decisions.FRandRange(21.f, 38.f);
			if (Decisions.FRand() < .5f && !GetWorld()->LineTraceTestByChannel(Here, Person, ECC_Visibility))
			{
				Pause(Duty::Salute, 1.9f, (Person - Here).Rotation().Yaw);
				return;
			}
		}
	}
	for (const auto& It : Survey->Patrol)
	{
		if (It.IsValid() && It.Get() != this && !It->bDown && (Approaching(It->GetActorLocation()) ||
			(It->Activity == uint8(Duty::Walk) && GetUniqueID() > It->GetUniqueID() &&
			Approaching(It->GetActorLocation()+It->GetActorForwardVector()*It->WalkSpeed*.18))))
		{
			MakeWay();
			return;
		}
	}

	Activity = static_cast<uint8>(Duty::Walk);
	if (bForming)
	{
		for (const auto& Entry : Survey->Raiders)
		{
			if (Entry.IsValid() && Entry->Life > 0 && Approaching(Entry->GetActorLocation(),
				FMath::Max(115.,HollowCombat::Spacing(false,Entry->EnemyKind==Endless::Warden))))
			{
				MakeWay();
				return;
			}
		}
	}
	FHitResult Hit;
	SetActorLocation(Next, true, &Hit);
	StuckTime = FVector::Dist2D(Here,GetActorLocation()) < DeltaSeconds*10 && Offset.Size() > 5 ? StuckTime+DeltaSeconds : 0.f;
	if (Hit.bBlockingHit || StuckTime > .45f)
	{
		MakeWay();
		return;
	}
	if (Offset.SizeSquared() <= (Next - Here).SizeSquared2D() + .001)
	{
		Blockages = 0;
		Route.pop_back();
		if (Route.empty() && !bForming && Partner.IsValid())
		{
			auto* Peer = Partner.Get();
			Partner.Reset();
			const FVector Towards = Peer->GetActorLocation()-GetActorLocation();
			if (!Peer->bDown && !Peer->bDirected && !Peer->bForming && Peer->Activity == uint8(Duty::Talk) && Peer->PauseLeft > 0 && Towards.Size2D() < 225.)
			{
				const bool bDuel = !bArcher && !Peer->bArcher && (Peer->Destination == 1 || Peer->Destination == 15);
				Pause(bDuel ? Duty::Spar : Duty::Talk,4.f,Towards.Rotation().Yaw);
				Peer->Pause(bDuel ? Duty::Brace : Duty::Talk,4.f,(-Towards).Rotation().Yaw);
			}
		}
		if (Route.empty() && Destination != INDEX_NONE)
		{
			const auto& Stop = HollowPatrol::Stops[Destination];
			Duty Action = Stop.Action == Duty::Shelter && !Survey->IsRaining() ? Duty::Watch : Stop.Action;
			if (Destination == 1 || Destination == 15) Action = bArcher ? Duty::Practice : Duty::Stretch;
			if (Destination == 11) Action = bArcher ? Duty::Maintain : Duty::Sharpen;
			if (Destination == 17) Action = Duty::Maintain;
			Pause(Action, Decisions.FRandRange(5.f, 9.f), Action == Duty::RestFire ? 180. : Stop.Yaw);
		}
	}
}

void AVillageGuard::Drive(float Seconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now > InputUntil)
	{
		Steering = FVector2D::ZeroVector;
		bBraced = false;
	}
	SetActorRotation(FRotator(0,AimView.Yaw,0));
	const FVector Direction = GetActorRotation().RotateVector(FVector(Steering.X,Steering.Y,0));
	const double ManualSpeed = bBraced ? 125. : bSprintHeld ? 485. : 310.;
	const FVector Start = GetActorLocation();
	if (!Direction.IsNearlyZero() && Now >= HoldUntil)
	{
		FVector To = Start + Direction * ManualSpeed * FMath::Min(Seconds,.05f);
		To.Z = HollowPatrol::CentreHeight + Endless::Height(2,-To.X);
		if (Survey->GetStreets().HeightAt(HollowPatrol::XY(To)) >= 0)
			SetActorLocation(To,true);
	}
	TravelSpeed = FVector::Dist2D(Start,GetActorLocation()) / FMath::Max(Seconds,.001f);
	Activity = uint8(TravelSpeed > 1 ? HollowPose::Duty::Walk :
		bBraced ? HollowPose::Duty::Brace : HollowPose::Duty::Wait);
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
				AddTickPrerequisiteActor(*It);
				break;
			}
		}
		if (!Survey.IsValid()) return;
	}
	if (HasAuthority() && bDirected && !bDown) Drive(DeltaSeconds);
	else if (HasAuthority() && !EnemyKind && !bDown && !ContactAt && GetWorld()->GetTimeSeconds() >= FMath::Max(HoldUntil,EngageUntil))
	{
		if (Activity != uint8(HollowPose::Duty::Walk)) WalkSpeed = 0.f;
		Patrol(DeltaSeconds);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		PoseAge += DeltaSeconds;
		UntilPose -= DeltaSeconds;
		// Actor motion is stepped. Compensate on every nearby render frame,
		// including the approach and recovery on either side of a strike.
		const double Distance2 = FVector::DistSquared(Survey->ViewLocation(), GetActorLocation());
		const bool bNear = Distance2 < 2800.*2800.;
		const bool bReaction = CompanyMesh && (!EnemyKind || Life>0) &&
			((HitTime > LastReactionTime && HitDirection.SizeSquared() > .5) || CompanyExchange != Exchange);
		if (bNear || UntilPose <= 0. || SeenSwing != Swing || bReaction)
		{
			const double Interval = bNear ? 0. : 1. / HollowCycle::PoseRate(std::sqrt(Distance2)*.01);
			Animate(static_cast<float>(PoseAge));
			PoseAge = 0.;
			UntilPose = bNear ? 0. : std::max(0., UntilPose + Interval);
		}
	}
}

bool AVillageGuard::AnimateCompany(float DeltaSeconds, float Pace, const FTransform& Placement)
{
	using namespace HollowExchange;
	using HollowPose::Duty;
	FName CompanyRole = bArcher ? TEXT("Archer") : TEXT("Footman");
	switch (EnemyKind)
	{
	case Endless::Waxbound: CompanyRole = TEXT("Waxbound"); break;
	case Endless::Wisp: CompanyRole = TEXT("Wisp"); break;
	case Endless::Warden: CompanyRole = TEXT("Warden"); break;
	case 0: break;
	default: return false;
	}
	if (EnemyKind && !Survey->RaiderMaterial) return false;
	const FCompanyAppearance* Kit = Survey->Company.Find(CompanyRole);
	if (!Kit || !Kit->Model || !Kit->Graph || bCompanyFailed) return false;
	if (!CompanyMesh)
	{
		const FReferenceSkeleton& Ref = Kit->Model->GetRefSkeleton();
		const int32 L = Ref.FindBoneIndex(TEXT("upper_l"));
		const int32 R = Ref.FindBoneIndex(TEXT("upper_r"));
		if (L == INDEX_NONE || R == INDEX_NONE) return false;
		const auto& Bind = Ref.GetRefBonePose();
		auto Global = [&](int32 Index)
		{
			FTransform Result = Bind[Index];
			for (int32 I = Ref.GetParentIndex(Index); I != INDEX_NONE; I = Ref.GetParentIndex(I))
				Result = Result * Bind[I];
			return Result;
		};
		const FVector Right = Global(R).GetLocation() - Global(L).GetLocation();
		CompanyAlign = FRotationMatrix::MakeFromYZ(Right, FVector::UpVector).ToQuat().Inverse();
		const int32 Wrist = Ref.FindBoneIndex(TEXT("hand_r"));
		if (Wrist == INDEX_NONE) return false;
		CompanyTip = Global(Wrist).InverseTransformVector(FVector(0,0,EnemyKind == Endless::Warden ? 77 : 83));
		CompanyMesh = NewObject<UWatchMesh>(this);
		CompanyMesh->SetupAttachment(GetRootComponent());
		CompanyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CompanyMesh->SetCanEverAffectNavigation(false);
		CompanyMesh->SetBoundsScale(1.55f);
		CompanyMesh->bEnableUpdateRateOptimizations = false;
		CompanyMesh->SetSkinnedAssetAndUpdate(Kit->Model.Get(), true);
		if (EnemyKind)
		{
			RaiderFinish = UMaterialInstanceDynamic::Create(Survey->RaiderMaterial.Get(), this);
			CompanyMesh->SetMaterial(0, RaiderFinish.Get());
		}
		else CompanyMesh->SetMaterial(0, Survey->HarnessMaterial.Get());
		CompanyMesh->SetAnimInstanceClass(Kit->Graph.Get());
		CompanyMesh->RegisterComponent();
		CompanyMesh->AddTickPrerequisiteActor(this);
		if ((Kit->Bow || Kit->Sword) && Cast<UCompanyAnimInstance>(CompanyMesh->GetAnimInstance()))
		{
			if (Kit->Bow)
			{
				const int32 LeftHand = Ref.FindBoneIndex(TEXT("hand_l"));
				if (LeftHand != INDEX_NONE)
				{
					const FTransform BindHand = Global(LeftHand);
					const FQuat ToMesh = CompanyAlign.Inverse();
					BowGrip = BindHand.InverseTransformVector(ToMesh.RotateVector(FVector(0,-6,0)));
					BowCentre = BindHand.InverseTransformVector(ToMesh.RotateVector(FVector(0,11,0)));
					BowLimb = BindHand.InverseTransformVector(ToMesh.RotateVector(FVector(55,0,0)));
					bModularBow = true;
				}
			}
			CompanyTip = Global(Wrist).InverseTransformVector(CompanyAlign.Inverse().RotateVector(FVector(EnemyKind == Endless::Warden ? 77 : 83,6,0)));
			for (USkeletalMesh* Equipment : {Kit->Sword.Get(), Kit->Shield.Get(), Kit->Bow.Get()})
			{
				if (!Equipment) continue;
				auto* Part = NewObject<USkeletalMeshComponent>(this);
				Part->SetupAttachment(CompanyMesh);
				Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Part->SetCanEverAffectNavigation(false);
				Part->SetSkinnedAssetAndUpdate(Equipment, true);
				if (EnemyKind) Part->SetMaterial(0, RaiderFinish.Get());
				else Part->SetMaterial(0, Survey->HarnessMaterial.Get());
				Part->RegisterComponent();
				Part->SetLeaderPoseComponent(CompanyMesh.Get());
			}
		}
		UE_LOG(LogTemp, Display, TEXT("BHCompany %s %s %s"), *GetName(), *Kit->Model->GetName(),
			*GetNameSafe(CompanyMesh->GetAnimInstance()));
	}
	auto* Anim = Cast<UCompanyAnimInstance>(CompanyMesh->GetAnimInstance());
	if (!Anim)
	{
		UE_LOG(LogTemp, Error, TEXT("BHCompany missing animation instance on %s"), *GetName());
		CompanyMesh->DestroyComponent();
		CompanyMesh = nullptr;
		bCompanyFailed = true;
		return false;
	}
	CompanyMesh->SetRelativeTransform(FTransform(CompanyAlign) * Placement);
	if (RaiderFinish && LastVeil != Fade)
	{
		RaiderFinish->SetScalarParameterValue(TEXT("Veil"), Fade);
		LastVeil = Fade;
	}
	// Travel is measured in unscaled mesh space, including on the hill.
	const float March = EnemyKind ? float(RaiderStride::Pace(EnemyKind == Endless::Warden, EnemyKind == Endless::Wisp, false)) : 125.f;
	const float Sprint = EnemyKind ? float(RaiderStride::Pace(EnemyKind == Endless::Warden, EnemyKind == Endless::Wisp, true)) : 430.f;
	const float Goal = Pace <= March ? 50.f * Pace / March : 50.f + 50.f * (Pace - March) / (Sprint - March);
	Anim->GroundPace = FMath::FInterpTo(Anim->GroundPace, FMath::Min(Goal, 100.f), DeltaSeconds, 13.f);

	// A parry becomes a counter without a new swing. Seek on the same host clock,
	// including for clients joining partway through the exchange.
	const Duty Job = Duty(Activity);
	auto* Watch = CastChecked<UWatchMesh>(CompanyMesh.Get());
	const double Time = GetWorld()->GetTimeSeconds();
	const double Lead = FMath::Clamp(FMath::FindDeltaAngleDegrees(DisplayYaw,GetActorRotation().Yaw),-40.,40.);
	const double Scan = Job == Duty::Watch || bBraced ? 22.*FMath::Sin(Time*1.6+RosterSlot) : 0.;
	const double Nod = Job == Duty::Talk ? 6.*FMath::Sin(Time*4.+RosterSlot) :
		Job == Duty::Maintain || Job == Duty::Sharpen || Job == Duty::Read ? -18. : 0.;
	const bool bAlert = !bDown && (!EnemyKind || Life>0);
	Watch->LookYaw = FMath::FInterpTo(Watch->LookYaw,bAlert ? FMath::Clamp(Lead+Scan,-43.,43.) : 0.,DeltaSeconds,26.);
	Watch->Nod = FMath::FInterpTo(Watch->Nod,bAlert ? Nod : 0.,DeltaSeconds,8.);
	const bool bKneel = !EnemyKind && (bDown || ((Job == Duty::Pray || Job == Duty::RestFire || Job == Duty::Maintain) && AttackAge > 1.14f));
	const bool bGreeting = !EnemyKind && (Job == Duty::Muster || Job == Duty::Salute || Job == Duty::Greet);
	const FName Slot(TEXT("DefaultSlot"));
	auto Play = [&](FName Label, float Age, int32 Loops = 1, float BlendIn = .115f)
	{
		float Rate = 1.f;
		if (EnemyKind && Label == TEXT("Fall"))
		{
			const auto* Take = Kit->Actions.Find(Label);
			if (!Take || !*Take) return;
			const float FallSeconds = EnemyKind == Endless::Warden ? 1.55f : 1.32f;
			Rate = (*Take)->GetPlayLength()/FallSeconds;
			if (Rate <= 0.f) return;
			// Seek late arrivals into the same fall. Only the transient montage
			// holds its last frame, leaving the imported sequence untouched.
			const float Seek = FMath::Min(Age,FallSeconds-.02f)*Rate;
			if (auto* FallMontage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(
				Take->Get(),Slot,Age < .1f ? .08f : 0.f,0.f,1.f,1,-1.f))
			{
				FallMontage->bEnableAutoBlendOut = false;
				bPlayingFall = Anim->Montage_Play(FallMontage,Rate,EMontagePlayReturnType::MontageLength,Seek) > 0.f;
			}
			return;
		}
		if (Kit->Bow && (Label == TEXT("Aim") || Label == TEXT("Kneel")) && Loops == 1 && Action(Exchange) == Block && AttackAge < .68f)
		{
			const auto* Take = Kit->Actions.Find(Label);
			if (Take && *Take) Rate = (*Take)->GetPlayLength() / .68f;
			Age *= Rate;
		}
		if (Kit->Bow && (Label == TEXT("Loose") || Label == TEXT("Stagger")))
		{
			const auto* Take = Kit->Actions.Find(Label);
			if (Take && *Take) Rate = (*Take)->GetPlayLength() / (Label == TEXT("Loose") ? .78f : .46f);
			Age *= Rate;
		}
		if (Kit->Sword)
		{
			// Counters and rebounds start at contact on the original exchange clock.
			const bool bReply = Label == TEXT("Counter");
			const bool bBounce = Label == TEXT("Rebound") || Label == TEXT("ReboundBack");
			if (bReply || bBounce) Age = FMath::Max(0.f, Age - float(Contact));
			const bool bStrike = Label == TEXT("Cut") || Label == TEXT("Reverse") || Label == TEXT("StrikeAlternate") || bReply;
			const bool bGuard = Label == TEXT("Guard") || Label == TEXT("Parry");
			if (bStrike || bGuard || bBounce || Label == TEXT("Stagger"))
			{
				const float Window = bStrike ? (bReply ? .80f : .86f) : bGuard ? .68f : .50f;
				const auto* Take = Kit->Actions.Find(Label);
				if ((bStrike || bGuard) && Take && *Take && Loops == 1)
				{
					if (const float* PhaseAtHit = Kit->ContactPhase.Find(Label))
					{
						Anim->PlayTimedAction(Take->Get(),*PhaseAtHit,Age,float(bReply ? Reply-Contact : Contact),Window,BlendIn);
						return;
					}
				}
				if (Take && *Take) Rate = (*Take)->GetPlayLength() / Window;
				Age *= Rate;
			}
		}
		const auto* Found = Kit->Actions.Find(Label);
		if (Found && *Found && Age < (*Found)->GetPlayLength())
			Anim->PlaySlotAnimationAsDynamicMontage(Found->Get(), Slot, BlendIn, .18f, Rate, Loops, -1.f, Age);
	};
	if (EnemyKind && Life <= 0)
	{
		if (!bPlayingFall && Exchange == HollowExchange::Rest) Play(TEXT("Fall"), AttackAge);
		return true;
	}
	// Both sides receive the same contact cue. Consume it once even when
	// the reaction is suppressed, so an old hit cannot interrupt a later pose.
	const bool bFreshHit = HitTime > LastReactionTime && HitDirection.SizeSquared() > .5;
	LastReactionTime = HitTime;
	const float ReactionAge = float(GetWorld()->GetTimeSeconds() - HitTime);
	const bool bFlinch = bFreshHit && !bDown && CompanySwing == Swing && CompanyExchange == Exchange &&
		Time-LastFlinch > .62 && !bKneel && ReactionAge >= 0.f && ReactionAge < .14f &&
		CanFlinch(Action(Exchange), AttackAge) && Kit->Actions.Contains(TEXT("Stagger"));
	if (bFlinch) { LastFlinch = Time; Play(TEXT("Stagger"), ReactionAge, 1, .08f); }
	if (bKneel && !bWasKneeling) Play(TEXT("Kneel"), 0.f, 100000);
	if (!bKneel && !bFlinch)
	{
		if ((bWasBraced && !bBraced && CompanySwing == Swing) ||
			(bForming && !bWasForming && AttackAge > 1.14f))
			Anim->StopSlotAnimation(.12f,Slot);
		if (bWasKneeling || (bWasGreeting && !bGreeting && AttackAge > 1.14f))
			Anim->StopSlotAnimation(.15f, Slot);
		if (CompanySwing != Swing || CompanyExchange != Exchange || bWasKneeling)
		{
			switch (Action(Exchange))
			{
			case Cut:
				Play((Swing & 2) && Kit->Actions.Contains(TEXT("StrikeAlternate")) ?
					TEXT("StrikeAlternate") : TEXT("Cut"), AttackAge);
				break;
			case ReturnCut: Play(TEXT("Reverse"), AttackAge); break;
			case Block:
				if (bModularBow) Play(EnemyKind ? TEXT("Aim") : TEXT("Kneel"), AttackAge);
				else Play(TEXT("Guard"), AttackAge);
				break;
			case Parry: Play(TEXT("Parry"), AttackAge); break;
			case Counter: Play(TEXT("Counter"), AttackAge, 1, .105f); break;
			case Shot:
				if (bModularBow)
				{
					bBowReleased = false;
					if (AttackAge < HollowCombat::Release) Play(TEXT("Aim"), AttackAge, 1, .06f);
				}
				else Play(TEXT("Loose"), AttackAge, 1, .055f);
				break;
			case Deflected: case DeflectedReturn:
			{
				const FName RecoilClip = Exchange == Deflected ? TEXT("Rebound") : TEXT("ReboundBack");
				if (Kit->Actions.Contains(RecoilClip)) Play(RecoilClip, AttackAge, 1, .095f);
				else Anim->StopSlotAnimation(.19f, Slot); // Older Company and Raiders levels.
				break;
			}
			default: break;
			}
		}
		if (bModularBow && Action(Exchange) == Shot && !bBowReleased && AttackAge >= HollowCombat::Release)
		{
			bBowReleased = true;
			Play(TEXT("Loose"), AttackAge - float(HollowCombat::Release), 1, .045f);
		}
		if (bGreeting && !bWasGreeting && AttackAge > 1.14f) Play(TEXT("Salute"), 0.f);
		if (bBraced && !bWasBraced && CompanySwing == Swing && AttackAge > 1.14f) Play(TEXT("Salute"),0.f,100000);
		if (!EnemyKind && !bForming && Activity != LastDuty && AttackAge > 1.14f)
		{
			if (Job == Duty::Spar) Play(TEXT("Cut"),0.f,3);
			else if (Job == Duty::Brace) Play(TEXT("Guard"),0.f,3);
			else if (Job == Duty::Practice)
			{
				PracticeAt = Time;
				Play(TEXT("Aim"),0.f);
			}
			else if (Job == Duty::Sharpen) Play(TEXT("Guard"),0.f,2);
			else if (Job == Duty::Talk) Play(TEXT("Salute"),0.f);
			else if (Job == Duty::Walk && LastDuty != 255) Anim->StopSlotAnimation(.16f,Slot);
		}
	}
	if (Job == Duty::Practice && !bForming && Time-PracticeAt > .7 && PracticeAt > 0.)
	{
		Play(TEXT("Loose"),0.f);
		PracticeAt = -1.;
		if (auto* PC = GetWorld()->GetFirstPlayerController())
			if (auto* UI = Cast<AVillageHUD>(PC->GetHUD())) UI->TroopCue(TEXT("Loose"),GetActorLocation());
	}
	bWasForming = bForming;
	LastDuty = Activity;
	bWasBraced = bBraced;
	CompanySwing = Swing;
	CompanyExchange = Exchange;
	bWasKneeling = bKneel;
	bWasGreeting = bGreeting;
	return true;
}

void AVillageGuard::Animate(float DeltaSeconds)
{
	using HollowPose::Duty;
	const FVector Here = GetActorLocation();
	const double Floor = EnemyKind ? 0. : FMath::Max(0.f, Survey->GetStreets().HeightAt(HollowPatrol::XY(Here)));
	if (bFirstPose)
	{
		DisplayYaw = GetActorRotation().Yaw;
		LastPosition = LastRoot = Here;
		Ground = Floor;
		bPalette = Survey->UniformMaterial && Survey->UniformColours.Num() == HollowPose::MaterialCount;
		Groups.SetNum(bPalette ? Survey->TroopShapes.Num() : 4 * HollowPose::MaterialCount);
		Tints.SetNum(Groups.Num());
		Uploaded.SetNum(Groups.Num());
		Poses.SetNum(Groups.Num());
		bFirstPose = false;
	}
	const bool bFallen = EnemyKind && Life <= 0;
	// Smooth 20 Hz lane motion and remote corrections without moving collision.
	const FVector Correction = LastRoot-Here;
	LastRoot = Here;
	// Freeze the last displayed contact point instead of easing the body
	// back towards the actor during the death montage.
	if (bFallen) RenderOffset += Correction;
	else if (Correction.SizeSquared2D() > 150.*150.)
	{
		RenderLead = RenderOffset = FVector::ZeroVector;
		LastPosition = Here;
	}
	else HollowPresentation::Follow(RenderLead, RenderOffset, Correction, DeltaSeconds);
	RenderLead.Z = 0.;
	RenderOffset.Z = 0.;
	const FVector Feet = Here+RenderOffset;
	const double HeightScale = EnemyKind == 3 ? 1.32 : EnemyKind == 2 ? .91 : 1.;
	const double Travel = FVector::Dist2D(Feet,LastPosition)/HeightScale;
	LastPosition = Feet;
	const double Run = bForming ? HollowPose::RunBlend(HasAuthority() ? double(WalkSpeed) : Travel/FMath::Max(.001f,DeltaSeconds)) : 0.;
	const double CycleAdvance = Travel / HollowPose::CycleLength(Run);
	if (!EnemyKind || Life > 0)
	{
		auto* PC = GetWorld()->GetFirstPlayerController();
		auto* UI = PC ? Cast<AVillageHUD>(PC->GetHUD()) : nullptr;
		if (UI && !UI->ShowingTitle())
		{
			if (bWasDown != bDown) UI->TroopCue(bDown ? TEXT("Down") : TEXT("Rally"), Here);
			else if (!EnemyKind && Pose == Duty::Muster && StepNumber == 0)
			{
				UI->TroopCue(TEXT("Salute"), Here);
				++StepNumber;
			}
			else if (!bDown && Travel > 0 && int32(Phase*2) != int32(Phase*2 + 2.*CycleAdvance))
			{
				static const FName Steps[] = {TEXT("Step0"), TEXT("Step1"), TEXT("Step2")};
				UI->TroopCue(Steps[(++StepNumber)%3], Here);
				const FVector Sole = Feet + FVector(0,0,Ground-HollowPatrol::CentreHeight+4.)
					+ GetActorRightVector()*(StepNumber%2 ? 11. : -11.);
				Survey->Scatter(Sole,GetActorForwardVector(),HollowCombat::Impact::StepDust);
			}
		}
		bWasDown = bDown;
	}
	Phase = std::fmod(Phase + CycleAdvance, 1.);
	// Actor Z already includes the rise. Only compensate for the
	// horizontal smoothing offset on the grade, never add the hill twice.
	Ground = EnemyKind || Here.X <= -1750. ? Endless::SlopeOffset(Here.X, Feet.X) : FMath::FInterpTo(Ground, Floor, DeltaSeconds, 18.);
	const auto* State = GetWorld()->GetGameState();
	const double Clock = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	if (SeenSwing != Swing) { SeenSwing = Swing; ArrowOrigin = FVector::ZeroVector; bReleased = false; bHadTip = false; }
	AttackAge = float(FMath::Max(0.,Clock - ExchangeStart));
	const auto Act = bDown ? HollowExchange::Rest : HollowExchange::Action(Exchange);
	const bool bShot = Act == HollowExchange::Shot;
	if (EnemyKind && Life > 0 && (bShot || Act == HollowExchange::Cut || Act == HollowExchange::ReturnCut))
	{
		const double Due = bShot ? HollowCombat::Arrival : HollowExchange::Contact;
		if (AttackAge < Due)
		{
			auto* PC = GetWorld()->GetFirstPlayerController();
			if (PC && PC->GetPawn() && FocusTarget.Get() == PC->GetPawn())
			{
				if (auto* UI = Cast<AVillageHUD>(PC->GetHUD()))
					UI->Threat(Here,Due-AttackAge,bShot);
			}
		}
	}
	const double ReleaseAt = bShot ? HollowCombat::Release : HollowExchange::Contact-.12;
	if (!bReleased && AttackAge >= ReleaseAt && AttackAge < ReleaseAt+.21 &&
		(bShot || Act == HollowExchange::Cut || Act == HollowExchange::ReturnCut))
	{
		bReleased = true;
		auto* PC = GetWorld()->GetFirstPlayerController();
		auto* UI = PC ? Cast<AVillageHUD>(PC->GetHUD()) : nullptr;
		if (UI && !UI->ShowingTitle())
			UI->TroopCue(bShot ? (EnemyKind ? TEXT("Kindle") : TEXT("Loose")) :
				EnemyKind == 3 ? TEXT("Lunge") : TEXT("Sweep"),Here);
	}
	const double Yaw = GetActorRotation().Yaw;
	if (!bFallen)
	{
		const double Arc = FMath::FindDeltaAngleDegrees(DisplayYaw,Yaw);
		const double GoalYaw = DisplayYaw+Arc*(1.-FMath::Exp(-15.*DeltaSeconds));
		DisplayYaw = FMath::UnwindDegrees(HollowTactics::Turn(DisplayYaw,GoalYaw,DeltaSeconds,330.));
	}
	const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(DisplayYaw-Yaw));
	const int32 Wet = FMath::RoundToInt(Survey->KitWetness()*12.f);
	const bool bRefreshHit = Wet != WetBand || Flash > 0 || Life < SeenLife;
	WetBand = Wet;
	Flash = Life < SeenLife ? .18f : FMath::Max(0.f, Flash - DeltaSeconds);
	const bool bFading = EnemyKind && (Fade < 1.f || bFallen);
	Fade = EnemyKind ? FMath::Min(1.f, Fade + DeltaSeconds / 1.6f) : 1.f;
	const double Fall = bFallen ? HollowCombat::Fall(AttackAge,EnemyKind == 3) : 0.;
	if (bFallen && !bAsh && Fall >= .97 && AttackAge < 1.25f)
	{
		bAsh = true;
		Survey->Scatter(Feet-FVector(0,0,96)-GetActorForwardVector()*85.,
			GetActorForwardVector(),HollowCombat::Impact::Ash);
	}
	if (bFallen) Fade = FMath::Min(Fade,HollowCombat::BodyOpacity(AttackAge));
	const Duty Task = (bDown || bFallen) ? Duty::Pray : static_cast<Duty>(Activity);
	Motion = FMath::FInterpConstantTo(Motion, Task == Duty::Walk ? 1.f : 0.f, DeltaSeconds,
		EnemyKind == 3 ? 5.f : 8.f);
	Gesture = FMath::FInterpConstantTo(Gesture, Pose == Task && Task != Duty::Walk ? 1.f : 0.f, DeltaSeconds, 4.f);
	if (Gesture <= 0.f) Pose = Task;

	for (auto& Batch : Poses) Batch.Reset();
	for (auto& Colours : Tints) Colours.Reset();
	const FVector LocalHit = bFallen ? FVector::ZeroVector : GetActorQuat().UnrotateVector(HitDirection) *
		HollowCombat::Stagger(GetWorld()->GetTimeSeconds()-HitTime,EnemyKind == 3);
	const double Range2 = FVector::DistSquared(Survey->ViewLocation(), Here);
	const FQuat Tumble = FRotator(90.*Fall,0.,0.).Quaternion();
	const FVector LocalOffset = GetActorQuat().UnrotateVector(RenderOffset);
	const double Buckle = bFallen ? FMath::Sin(PI*Fall) : 0.;
	auto Emit = [&](const HollowPose::Part& Part)
	{
		// Below a few screen pixels skip fasteners and facial detail, never the silhouette.
		const double Extent = std::max({Part.Size.X, Part.Size.Y, Part.Size.Z});
		if ((Range2 > 2800.*2800. && Extent < 9.) || (Range2 > 6000.*6000. && Extent < 16.)) return;
		const int32 Id = bPalette ? int32(Part.Form) : int32(Part.Form) * HollowPose::MaterialCount + Part.Tint;
		if (bPalette) Tints[Id].Add(static_cast<uint8>(Part.Tint));
		const FBox Bounds = Survey->TroopShapes[Part.Form]->GetBoundingBox();
		const double Size = HeightScale;
		const FVector Scale = Size * FVector(Part.Size.X, Part.Size.Y, Part.Size.Z) / Bounds.GetSize();
		const FQuat Rotation = Turn * Tumble * FRotator(Part.Pitch, Part.Yaw, Part.Roll).Quaternion();
		FVector Centre(Part.Centre.X*Size,Part.Centre.Y*Size,Part.Centre.Z*Size+Ground-HollowPatrol::CentreHeight);
		Centre += LocalHit*FMath::Clamp((Part.Centre.Z-60.)/80.,0.,1.);
		if (bFallen)
		{
			// Buckle the knees before the back touches down. Keep both heels low.
			const double Bend = Buckle*FMath::Clamp(1.-FMath::Abs(Part.Centre.Z-46.)/46.,0.,1.);
			Centre.X += 17.*Bend;
			Centre.Z -= 13.*Buckle*FMath::Clamp(Part.Centre.Z/84.,0.,1.);
			const FVector Foot(0,0,Ground-HollowPatrol::CentreHeight);
			Centre = Foot + Tumble.RotateVector(Centre-Foot) + FVector(0,0,22.*Size*Fall);
		}
		Poses[Id].Emplace(Rotation, LocalOffset+Turn.RotateVector(Centre)
			- Rotation.RotateVector(Bounds.GetCenter()*Scale),Scale);
	};
	const double Slope = Here.X < -1800. && Here.X > -5800. ?
		-.1*FMath::Cos(FMath::DegreesToRadians(DisplayYaw)) : 0.;
	const bool bDetailed = bPalette && Survey->TroopShapes.Num() == HollowPose::ShapeCount &&
		Range2 < 4800.*4800.;
	HollowPose::V Tip{};
	// Pivot around the soles so the body yields in the impact direction
	// without translating both boots across the ground during a planted hit.
	const FVector LeanAxis(-LocalHit.Y,LocalHit.X,0.);
	const FQuat Recoil = LeanAxis.IsNearlyZero() ? FQuat::Identity :
		FQuat(LeanAxis.GetSafeNormal(),LeanAxis.Size()*.004);
	const bool bCompany = AnimateCompany(DeltaSeconds,
		float(Travel / FMath::Max(.001f, DeltaSeconds)),
		FTransform(Recoil*Turn, LocalOffset + FVector(0,0,Ground-HollowPatrol::CentreHeight),
			FVector(HeightScale)));
	SeenLife = Life;
	if (!bCompany)
	{
		// The original instanced layer carries the dither through spawn, death and distant LOD.
		const bool bSkin = bDetailed && Fade >= .995f && !bFallen &&
			BodySkin.Bind(GetRootComponent(),Survey->TroopSkin.Get(),Survey->HarnessMaterial.Get());
		HollowPose::Bones Joints{};
		HollowPose::Direction Line{};
		Line.Guard = bBraced ? 1. : 0.;
		Line.Run = Run;
		Line.Side = HollowExchange::Flank(StrikeLine);
		Line.High = HollowExchange::Elevation(StrikeLine);
		Line.Close = (StrikeLine & 16) ? 1. : 0.;
		HollowPose::Draw(Emit,bArcher,RosterSlot,Pose,Clock,Phase,Motion,Gesture,GearTier,bLocket,EnemyKind,
			AttackAge,Act,bDetailed,WeaponTier,Slope,&Tip,bSkin ? &Joints : nullptr,Line);
		if (bSkin)
		{
			const FVector ImpactLocal = Turn.UnrotateVector(LocalHit)/HeightScale;
			const HollowPose::V Offset{ImpactLocal.X,ImpactLocal.Y,ImpactLocal.Z};
			Joints.Chest = Joints.Chest+Offset*.78;
			Joints.Head = Joints.Head+Offset;
			for (auto& Arm : Joints.LegsAndArms)
			{
				Arm.Shoulder = Arm.Shoulder+Offset*.94;
				Arm.Elbow = Arm.Elbow+Offset*.58;
				Arm.Wrist = Arm.Wrist+Offset*FMath::Clamp((Arm.Wrist.Z-60.)/80.,0.,1.);
			}
			BodySkin.Pose(Joints,FTransform(Turn,LocalOffset+FVector(0,0,Ground-HollowPatrol::CentreHeight),
				FVector(HeightScale)));
		}
		else BodySkin.Show(false);
	}
	const FVector Base = Feet+FVector(0,0,Ground-HollowPatrol::CentreHeight);
	const FQuat Display = GetActorQuat()*Turn;
	const bool bSwinging = Act == HollowExchange::Cut || Act == HollowExchange::ReturnCut ||
		Act == HollowExchange::Counter;
	const double PeakTime = Act == HollowExchange::Counter ? HollowExchange::Reply : HollowExchange::Contact;
	if (bCompany && !bFallen && !bDown && !bArcher && bSwinging && FMath::Abs(AttackAge-PeakTime) < .17)
	{
		const FVector WorldTip = CompanyMesh->GetSocketTransform(TEXT("hand_r")).TransformPosition(CompanyTip);
		const FVector Trail = Display.UnrotateVector(WorldTip-Base)/HeightScale;
		Tip = {Trail.X, Trail.Y, Trail.Z};
	}
	if (Tip.Z > 0.)
	{
		const FVector End = Base+Display.RotateVector(FVector(Tip.X,Tip.Y,Tip.Z)*HeightScale);
		if (bHadTip && FVector::DistSquared(BladeEnd,End) < 75.*75.) Survey->Streak(BladeEnd,End,EnemyKind == 3 ? 1.6f : .9f,
			EnemyKind ? FLinearColor(.89f,.44f,.15f) : FLinearColor(.8f,.85f,.91f),.06f);
		BladeEnd = End;
	}
	bHadTip = Tip.Z > 0.;
	if (bCompany && bModularBow)
	{
		const FTransform Hand = CompanyMesh->GetSocketTransform(TEXT("hand_l"));
		auto AtHand = [&](FVector Point) { return Display.UnrotateVector(Hand.TransformPosition(Point)-Base)/HeightScale; };
		const FVector Grip = AtHand(BowGrip);
		const FVector RestString = AtHand(BowCentre);
		const FVector DrawHand = Display.UnrotateVector(CompanyMesh->GetSocketLocation(TEXT("hand_r"))-Base)/HeightScale;
		const double Draw = bShot ? FMath::SmoothStep(0.,.12,double(AttackAge)) *
			(1.-FMath::SmoothStep(HollowCombat::Release,HollowCombat::Release+.045,double(AttackAge))) : 0.;
		const FVector Nock = FMath::Lerp(RestString,DrawHand,Draw);
		auto Segment = [&](const FVector& A, const FVector& B, double Width, HollowPose::Cloth Tint)
		{
			const FVector Mid = (A+B)*.5;
			const FRotator Ang = (B-A).Rotation();
			Emit({HollowPose::Round,Tint,{Mid.X,Mid.Y,Mid.Z},{Width,Width,(B-A).Size()},0.,Ang.Pitch-90.,Ang.Yaw});
		};
		Segment(AtHand(BowCentre+BowLimb),Nock,.55,HollowPose::Linen);
		Segment(AtHand(BowCentre-BowLimb),Nock,.55,HollowPose::Linen);
		if (bShot && AttackAge < HollowCombat::Release)
			Segment(Nock,Grip,1.8,HollowPose::Leather);
		if (bShot && ArrowOrigin.IsZero() && AttackAge >= HollowCombat::Release) ArrowOrigin = Base+Display.RotateVector(Grip*HeightScale);
	}
	if (bShot && AttackAge >= HollowCombat::Release && AttackAge < HollowCombat::Arrival)
	{
		// Track the original actor only. The server rechecks sight and range on arrival.
		const double T = HollowCombat::Flight(AttackAge);
		const FVector Target = IsValid(FocusTarget.Get()) && FocusTarget.Get() != Survey.Get() ?
			FocusTarget->GetActorLocation() : Impact;
		const FVector End = Display.UnrotateVector(Target-Base)/HeightScale;
		// Keep the origin at the authored bow hand at release. Following
		// the recovering wrist would pull the projectile back mid-flight.
		const FVector Start = bModularBow && !ArrowOrigin.IsZero() ? Display.UnrotateVector(ArrowOrigin-Base)/HeightScale :
			bCompany ? FVector(57,-10,127) :
			EnemyKind ? FVector(48,16,177) : FVector(53,-12,140);
		const FVector P = FMath::Lerp(Start,End,T)+FVector(0,0,HollowCombat::Arc(T,EnemyKind != 0));
		const FVector Axis = (End-Start+FVector(0,0,(EnemyKind ? 56. : 148.)*(1.-2.*T))).GetSafeNormal();
		const FRotator Angle = Axis.Rotation();
		auto Dart = [&](double Offset,double Length,double Width,HollowPose::Cloth Dye)
		{
			const FVector C = P-Axis*Offset;
			Emit({HollowPose::Round,Dye,{C.X,C.Y,C.Z},{Width,Width,Length},0.,Angle.Pitch-90.,Angle.Yaw});
		};
		if (EnemyKind)
		{
			Dart(7,18,8,HollowPose::Gold);
			Dart(25,23,4,HollowPose::Green);
			Survey->Streak(Base+Display.RotateVector((P-Axis*36)*HeightScale),
				Base+Display.RotateVector(P*HeightScale),3.f,FLinearColor(.16f,.89f,.65f),.125f);
		}
		else
		{
			Dart(31,62,2.2,HollowPose::Leather);
			Dart(4,9,4.5,HollowPose::Steel);
			Dart(56,12,5,HollowPose::Linen);
		}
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
