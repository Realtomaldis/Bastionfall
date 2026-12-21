#include "Blackthorn/BlackthornSurvey.h"
#include "BastionfallCharacter.h"
#include "Blackthorn/VillageExchange.h"
#include "Blackthorn/EndlessRules.h"
#include "Blackthorn/VillageTactics.h"
#include "Blackthorn/VillageGuard.h"
#include "Blackthorn/VillageLedger.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

void ABlackthornSurvey::StartEndless()
{
	if (!HasAuthority() || !bEndlessReady || Wave) return;
	Wave = 1;
	Remaining = Endless::Count(Wave);
	bPreparingWave = true;
	ForceNetUpdate();
}

void ABlackthornSurvey::StartWave()
{
	if (!Endless::ReleaseWave(bPreparingWave, HasAuthority(), Wave, BastionHP)) return;
	NextWaveAt = 0.;
	SpawnDelay = 0.f;
	ForceNetUpdate();
}

void ABlackthornSurvey::AdvanceSiege(float DeltaSeconds)
{
	if (bPreparingWave && NextWaveAt>0. && Clock()>=NextWaveAt) StartWave();
	// Resolve combat on the host. A lane runs from its thicket to the facing wall.
	const float Step = Endless::SiegeStep(SiegeClock, DeltaSeconds);
	if (Step <= 0.f) return;
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Roads[] = {FVector::ForwardVector, FVector::RightVector,
		-FVector::ForwardVector, -FVector::RightVector};
	if (SpawnRoads.IsEmpty())
	{
		UE_LOG(LogTemp,Display,TEXT("BHCombat v3 host wave=%d guards=%d map=%s"),Wave,Patrol.Num(),*GetWorld()->GetMapName());
		for (int32& Last : LastArrival) Last = -1;
		Endless::Schedule(Wave, [](int Limit) { return FMath::RandHelper(Limit); },
			[this](int Road) { SpawnRoads.Add(Road); });
		// Keep the random draws and advertised fronts. In late waves use one
		// isolated arrival as a diversion, then bunch two rolls on another road.
		if (Wave >= 7) HollowTactics::GroupAssaults(SpawnRoads.GetData(),SpawnRoads.Num());
		for (int32 I=0; I<SpawnRoads.Num(); ++I) LastArrival[SpawnRoads[I]] = I;
		IncomingRoads.Reset();
		for (int32 I=0; I<Endless::Fronts(Wave); ++I) IncomingRoads.Add(SpawnRoads[I]);
		ForceNetUpdate();
	}
	// Keep formation and recovery updates running throughout preparation.
	if (!bPreparingWave) SpawnDelay -= Step;
	// Random draws can select the same road twice. Leave room at its entrance.
	if (!bPreparingWave && SpawnDelay <= 0 && Spawned < SpawnRoads.Num())
	{
		for (const auto& Entry : Raiders)
			if (Entry.IsValid() && Entry->Lane == SpawnRoads[Spawned] && Entry->DistanceLeft > 7230.)
				SpawnDelay = .1f;
	}
	if (!bPreparingWave && SpawnDelay <= 0 && Spawned < SpawnRoads.Num() && Raiders.Num() < 32)
	{
		const int32 Lane = SpawnRoads[Spawned];
		const int32 Type = Endless::Role(Wave, Spawned);
		const FVector Start = Roads[Lane]*7380 + FVector(0,0,106+Endless::Height(Lane,7380));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* Mob = GetWorld()->SpawnActor<AVillageGuard>(AVillageGuard::StaticClass(), Start,
			(-Roads[Lane]).Rotation(), Params);
		if (Mob)
		{
			Mob->SetActorEnableCollision(false);
			Mob->Survey = this;
			Mob->AddTickPrerequisiteActor(this);
			Mob->RosterSlot = 1 + Spawned % 5;
			Mob->EnemyKind = Type;
			Mob->Temper = FMath::RandHelper(5);
			Mob->MarchSlot = Spawned;
			Mob->Lane = Lane;
			Mob->DistanceLeft = 7380;
			Mob->WeavePhase = FMath::FRandRange(0.f, 2.f*PI);
			Mob->Life = Endless::Enemy(Type,Wave).Health;
			Mob->bArcher = Type == Endless::Wisp;
			Mob->GearTier = Type == Endless::Warden ? 3 : 0;
			Mob->Activity = uint8(HollowPose::Duty::Walk);
			Raiders.Add(Mob);
			++Spawned;
		}
		SpawnDelay = float(HollowTactics::Delay(Wave,Spawned));
	}

	struct Fighter
	{
		AActor* Body;
		FVillageDefender* Stats;
		UVillageLedger* Ledger;
		AVillageGuard* Guard;
		int32 Nearby = 0;
		int32 Threats = 0;
	};
	TArray<Fighter> Allies;
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		auto* PC = It->Get();
		auto* Book = PC ? PC->FindComponentByClass<UVillageLedger>() : nullptr;
		if (!Book || !PC->GetPawn()) continue;
		if (!Book->bCommanding && Book->Duel.Guard)
		{
			if (auto* Leader = Cast<ABastionfallCharacter>(PC->GetPawn()))
				Leader->ShowGuard(true,PC->GetControlRotation().Yaw);
		}
		for (int32 I=0; I<Book->Roster.Defenders.Num(); ++I)
		{
			auto& Member = Book->Roster.Defenders[I];
			auto* Guard = I && Book->Recruits.IsValidIndex(I) ? Book->Recruits[I].Get() : nullptr;
			if (I && !IsValid(Guard)) continue;
			Allies.Add(Fighter{I ? static_cast<AActor*>(Guard) : PC->GetPawn(), &Member, Book, Guard});
		}
	}
	TMap<AActor*,HollowTactics::Pair<AVillageGuard>> Pairs;
	TMap<AActor*,int32> Commitments;
	TMap<AActor*,int32> IncomingDamage;
	auto Refresh = [&](AVillageGuard* Unit, int32 Power)
	{
		Unit->Stamina = HollowTactics::Recover(Unit->Stamina,Step,Unit->HoldUntil > Now);
		if (Unit->ContactAt && Unit->Intended.IsValid())
		{
			if (!Unit->bArcher) Pairs.FindOrAdd(Unit->Intended.Get()).Claim(Unit);
			++Commitments.FindOrAdd(Unit->Intended.Get());
			IncomingDamage.FindOrAdd(Unit->Intended.Get()) += Power;
		}
	};
	// Sort a separate view so the combat resolution order stays unchanged.
	// Count each nearby pair once, stopping at the edge of the X window.
	TArray<Fighter*, TInlineAllocator<64>> Active;
	TSet<AVillageGuard*> ThreateningSupport;
	for (Fighter& Ally : Allies)
	{
		if (!Ally.Stats->Health) continue;
		if (Ally.Guard) Refresh(Ally.Guard,Ally.Stats->Power());
		Active.Add(&Ally);
	}
	Active.Sort([](const Fighter& A, const Fighter& B)
	{
		return A.Body->GetActorLocation().X < B.Body->GetActorLocation().X;
	});
	for (int32 I=0; I<Active.Num(); ++I)
	{
		Fighter& Ally = *Active[I];
		const FVector Here = Ally.Body->GetActorLocation();
		for (int32 J=I+1; J<Active.Num(); ++J)
		{
			const FVector There = Active[J]->Body->GetActorLocation();
			if (There.X-Here.X >= 350.) break;
			if (FVector::DistSquared2D(Here,There) >= 350.*350.) continue;
			++Ally.Nearby;
			++Active[J]->Nearby;
		}
		for (const auto& Entry : Raiders)
		{
			auto* Raider = Entry.Get();
			if (!Raider || Raider->Life<=0) continue;
			const double D2 = FVector::DistSquared2D(Raider->GetActorLocation(),Here);
			if (D2 < 360.*360.) ++Ally.Threats;
			if (D2 < 320.*320. && (!Ally.Guard || Ally.Guard->bArcher))
				ThreateningSupport.Add(Raider);
		}
	}
	Endless::Front Lines[4];
	for (int32 I=0; I<4; ++I) Lines[I].Pending = LastArrival[I] >= Spawned;
	for (const auto& Entry : Raiders)
	{
		AVillageGuard* Mob = Entry.Get();
		if (!Mob || Mob->Life <= 0) continue;
		Refresh(Mob,Endless::Enemy(Mob->EnemyKind,Wave).Damage);
		auto& Line = Lines[Mob->Lane];
		++Line.Living;
		Line.Nearest = FMath::Min(Line.Nearest,Mob->DistanceLeft);
		if (Mob->bArcher && Mob->Activity == uint8(HollowPose::Duty::Wait))
			Line.Caster = FMath::Min(Line.Caster,Mob->DistanceLeft);
	}

	// Keep nearby partners through recovery, but release dead, retreating or distant units.
	auto ReserveDuel = [&](AVillageGuard* Unit)
	{
		AActor* Rival = Unit->Opponent.Get();
		if (!Rival || Rival == this || Unit->bArcher || Unit->ContactAt || Unit->EngageUntil <= Now ||
			Unit->RetreatUntil > Now || FVector::DistSquared2D(Unit->GetActorLocation(),Rival->GetActorLocation()) > 360.*360.) return;
		Pairs.FindOrAdd(Rival).Claim(Unit);
	};
	for (const Fighter& Ally : Allies)
		if (Ally.Guard && Ally.Stats->Health) ReserveDuel(Ally.Guard);
	for (const auto& Entry : Raiders)
		if (Entry.IsValid() && Entry->Life > 0) ReserveDuel(Entry.Get());

	// Reserve home positions before assigning relief. Keep each squad's
	// original road through the wave even when a member goes down.
	int32 Infantry = 0, Archers = 0;
	for (const auto& Entry : Patrol)
		if (Entry.IsValid() && !Entry->bArcher) ++Archers;

	for (const auto& Entry : Patrol)
	{
		AVillageGuard* Soldier = Entry.Get();
		if (!Soldier) continue;
		const int32 Index = Soldier->bArcher ? Archers++ : Infantry++;
		const int32 Home = IncomingRoads[Endless::HomeIndex(Index,IncomingRoads.Num())];
		Soldier->HomeRoad = Home;
		if (!Soldier->bDown && (Lines[Home].Pending || Lines[Home].Living)) ++Lines[Home].Assigned;
	}
	for (const auto& Entry : Patrol)
	{
		AVillageGuard* Soldier = Entry.Get();
		if (!Soldier || Soldier->bDown || Soldier->bDirected) continue;
		const int32 Home = Soldier->HomeRoad;
		const bool Reinforcing = Soldier->Lane != Home && Lines[Soldier->Lane].Living &&
			Soldier->ReliefUntil > Now && Lines[Home].Nearest > 1950.;
		const int32 Road = (Soldier->ContactAt || Soldier->EngageUntil > Now || Reinforcing) ?
			Soldier->Lane : HollowTactics::Relief(Lines,Home,Soldier->Lane);
		if (Road != Soldier->Lane) Soldier->ReliefUntil = Now+2.5;
		if (Road != Home && (Lines[Home].Pending || Lines[Home].Living)) --Lines[Home].Assigned;
		if (Road != Home) ++Lines[Road].Assigned;
		Soldier->Lane = Road;
	}
	// Relief scoring uses projected strength. Count actual occupants for
	// placement, including fighters still engaged on a cleared road.
	for (auto& Line : Lines) Line.Assigned = 0;
	TArray<AVillageGuard*, TInlineAllocator<48>> Candidates[4];
	for (const auto& Entry : Patrol)
	{
		if (!Entry.IsValid() || Entry->bDown || Entry->bDirected) continue;
		const int32 Road = Entry->Lane;
		++Lines[Road].Assigned;
		Candidates[Road].Add(Entry.Get());
	}

	// Stage surplus troops near their current position. Use a common grid
	// across the village so two roads cannot claim the same reserve post.
	TSet<FIntPoint> Staging;
	auto NextReserve = [&](const AVillageGuard& Unit, FVector& Result)
	{
		const FVector Here = Unit.GetActorLocation();
		auto Claim = [&](int32 X, int32 Y)
		{
			const FIntPoint Key(X,Y);
			if (Staging.Contains(Key)) return false;
			const FVector Spot(X*150.,Y*150.,0.);
			if (Streets.HeightAt({Spot.X,Spot.Y}) < 0.) return false;
			for (int32 I=0; I<4; ++I)
			{
				if (!Lines[I].Assigned && !Lines[I].Living && !Lines[I].Pending) continue;
				const double Depth = FVector::DotProduct(Spot,Roads[I]);
				const double Offset = FMath::Abs(Spot.X*Roads[I].Y-Spot.Y*Roads[I].X);
				// Continue both files behind a full line, keeping the aisle open.
				if (Lines[I].Assigned > Endless::LineCapacity && Depth <= 1050. && Offset == 150.) continue;
				if (Depth>800. && Offset<450.) return false;
			}
			if (MusterPoints.ContainsByPredicate([&](const FVector& Pad)
				{ return FVector::DistSquared2D(Pad,Spot)<300.*300.; })) return false;
			Staging.Add(Key);
			Result = Spot;
			return true;
		};
		if (Unit.bForming && Claim(FMath::RoundToInt(Unit.LinePost.X/150.),FMath::RoundToInt(Unit.LinePost.Y/150.)))
			return true;
		const int32 X = FMath::RoundToInt(Here.X/150.), Y = FMath::RoundToInt(Here.Y/150.);
		if (Claim(X,Y)) return true;
		for (int32 Ring=1; Ring<=12; ++Ring)
			for (int32 I=-Ring; I<Ring; ++I)
				if (Claim(X+I,Y-Ring) || Claim(X+Ring,Y+I) ||
					Claim(X-I,Y+Ring) || Claim(X-Ring,Y-I)) return true;
		return false;
	};
	HollowTactics::Seats Reserved[4];
	for (const auto& Entry : Patrol)
	{
		AVillageGuard* Soldier = Entry.Get();
		if (!Soldier || Soldier->bDown || Soldier->bDirected) continue;
		const int32 Road = Soldier->Lane;
		auto& Line = Lines[Road];
		const auto Post = Endless::Formation(Line,Road,Soldier->bArcher);
		const FVector Out = Roads[Road];
		const FVector AcrossRoad(-Out.Y,Out.X,0);
		FVector Goal = Out*Post.Depth + AcrossRoad*Post.Across;
		if (!Post.Depth)
		{
			// The nearest fighter may have come from the back of the roster.
			// Only unassigned members of this road can become reserves.
			Soldier = Candidates[Road].Pop(EAllowShrinking::No);
		}
		else if (Line.Assigned > 10)
		{
			// Match like roles from the front for infantry and the rear for bows.
			// Retain existing posts through engagements, including short detours.
			auto& Pool = Candidates[Road];
			int32 BestIndex = INDEX_NONE;
			double BestCost = TNumericLimits<double>::Max();
			for (int32 J=0; J<Pool.Num(); ++J)
			{
				const auto* Candidate = Pool[J];
				if (Candidate->bArcher != Soldier->bArcher) continue;
				const FVector Gap = Candidate->GetActorLocation()-Goal;
				const double Cost = Candidate->bForming && Candidate->LinePost.Equals(Goal) ? -1. :
					Gap.SizeSquared2D()+3.*FMath::Square(FVector::DotProduct(Gap,AcrossRoad));
				if (Cost < BestCost) { BestIndex = J; BestCost = Cost; }
				if (Cost < 0.) break;
			}
			check(BestIndex != INDEX_NONE);
			Soldier = Pool[BestIndex];
			Pool.RemoveAtSwap(BestIndex,1,EAllowShrinking::No);
		}
		const FVector Here = Soldier->GetActorLocation();
		const double Pressure = Line.Nearest;
		if (!Post.Depth && !NextReserve(*Soldier,Goal))
		{
			// No free staging cell. Leave surplus soldiers on village patrol.
			if (Soldier->bForming)
			{
				Soldier->bForming = Soldier->bBraced = false;
				Soldier->Route.clear();
			}
			continue;
		}

		// Preserve the full formation grid during muster and in crowded co-op lanes.
		if (Spawned && Line.Assigned <= 10 && Line.Living)
		{
			int32 Depth = Post.Depth;
			for (const Fighter& Ally : Allies)
			{
				if (!Ally.Stats->Health) continue;
				if (Soldier == Ally.Guard && Ally.Stats->Health*4 <= Ally.Stats->MaxHealth() &&
					Ally.Threats && Ally.Nearby && Now-Soldier->LastAid > 7.)
				{
					Soldier->LastAid = Now;
					Soldier->RetreatUntil = Now+2.6;
				}
				if (Soldier->bArcher || !Ally.Threats || (Ally.Guard ? !Ally.Guard->bArcher : Ally.Threats < 2)) continue;
				const FVector FriendAt = Ally.Body->GetActorLocation();
				if (FMath::Abs(FVector::DotProduct(FriendAt,AcrossRoad)) > 390.) continue;
				const double Along = FVector::DotProduct(FriendAt,Out);
				if (Along > 800. && Along < 2200. && Post.Across == 0)
					Depth = FMath::RoundToInt((Along+150.)/50.)*50;
			}
			if (Soldier->bArcher) Depth = Endless::BowPost(Line,Post.Depth);
			if (!Soldier->bArcher && Pressure < 1450.)
				Depth = FMath::Clamp(FMath::RoundToInt(Pressure/100.)*100+100,950,1600);
			if (Soldier->RetreatUntil > Now) Depth = 950;
			// Side seats close around an isolated caster without stacking on the centre seat.
			if (!Soldier->bArcher && Line.Caster <= 2600. && Pressure >= Line.Caster-100. && Post.Across && Soldier->RetreatUntil <= Now)
				Depth = FMath::Min(2600,Depth+100);
			Depth = Reserved[Road].Claim(Post.Across,Depth,[&](int D)
			{
				const FVector Candidate = Out*D+AcrossRoad*Post.Across;
				return Streets.HeightAt({Candidate.X,Candidate.Y}) >= 0;
			}, !Soldier->bArcher && Pressure < 1450.);
			Goal = Out*Depth+AcrossRoad*Post.Across;
		}
		Soldier->bBraced = Post.Depth && Soldier->EngageUntil <= Now && !Soldier->bArcher && Pressure < 2650. && Pressure > 1250. &&
			Soldier->Stamina > 15.f && FVector::DistSquared2D(Here,Goal) < 75.*75. && Soldier->HoldUntil <= Now;
		if (Soldier->RetreatUntil > Now && Soldier->HoldUntil <= Now) Soldier->EngageUntil = 0.;
		if (Soldier->EngageUntil > Now || (Soldier->bForming && Soldier->LinePost.Equals(Goal))) continue;
		if (Soldier->bForming && Spawned && Soldier->RetreatUntil <= Now &&
			FVector::DistSquared2D(Soldier->LinePost,Goal) <= 55.*55. &&
			FVector::DistSquared2D(Here,Goal) <= 70.*70.) continue;
		if (Soldier->bForming && Soldier->ReconsiderAt > Now && Spawned) continue;
		Soldier->ReconsiderAt = Now + .32 + .035*Soldier->Temper;
		if (Soldier->bForming && Soldier->ContactAt) continue;
		if (!Soldier->bForming)
		{
			Soldier->Activity = uint8(HollowPose::Duty::Wait);
			Soldier->Stamina = 100.f;
		}
		Soldier->bForming = true;
		Soldier->LinePost = Goal;
		Soldier->LineYaw = float(Out.Rotation().Yaw);
		Soldier->Route.clear();
		Soldier->Destination = INDEX_NONE;
		Soldier->PauseLeft = 0.f;
	}
	auto Visible = [&](AActor* A, AActor* B)
	{
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(A);
		Query.AddIgnoredActor(B);
		return !GetWorld()->LineTraceTestByChannel(A->GetActorLocation(), B->GetActorLocation(), ECC_Visibility, Query);
	};
	using namespace HollowExchange;
	using EHit = HollowCombat::Impact;
	auto ContactFX = [this](const AActor* Source, FVector Point, EHit Kind, AVillageGuard* Recipient)
	{
		const FVector Direction = (Point-Source->GetActorLocation()).GetSafeNormal2D();
		// Move shield and blade contacts forward of the torso, into view.
		const bool bGuardContact = Kind == EHit::Block || Kind == EHit::Parry;
		const FVector ContactPoint = bGuardContact ? Point-Direction*49.+FVector(0,0,32) : Point-Direction*18.;
		MulticastContact(FVector_NetQuantize(ContactPoint),FVector_NetQuantizeNormal(Direction),
			uint8(Kind),Recipient);
	};
	auto Face = [&](AVillageGuard* Unit, FVector Aim)
	{
		const FVector To = (Aim-Unit->GetActorLocation()).GetSafeNormal2D();
		if (To.IsNearlyZero()) return true;
		if (Unit->FacingAt != Now)
		{
			const double Yaw = HollowTactics::Turn(Unit->GetActorRotation().Yaw,To.Rotation().Yaw,Step);
			Unit->SetActorRotation(FRotator(0,Yaw,0));
			Unit->FacingAt = Now;
		}
		return FVector::DotProduct(Unit->GetActorForwardVector(),To) >= .94;
	};
	auto Engage = [&](AVillageGuard* Unit, AActor* Other, double Until)
	{
		if (Unit->Opponent.Get()!=Other || Unit->EngageUntil <= Now)
		{
			Unit->Route.clear();
			Unit->PauseLeft = Unit->WalkSpeed = 0.f;
			Unit->Footwork = {};
		}
		Unit->Opponent = Other;
		Unit->EngageUntil = FMath::Max(Unit->EngageUntil,Until);
		Unit->Activity = uint8(HollowPose::Duty::Wait);
		Unit->TravelSpeed = 0.f;
	};
	auto PoseUnit = [Now,&Face](AVillageGuard* Unit, FVector Target, Action Act, double Recovery)
	{
		const FVector Approach = Target-Unit->GetActorLocation();
		Unit->StrikeLine = Line(FVector::DotProduct(Approach.GetSafeNormal2D(),Unit->GetActorRightVector()),
			Approach.GetSafeNormal().Z,Approach.Size());
		Unit->Impact = Target;
		Unit->FocusTarget = Act == Shot || Act == Cut || Act == ReturnCut ? Unit->Intended.Get() : nullptr;
		Face(Unit,Target);
		Unit->Footwork = {};
		Unit->TravelSpeed = 0.f;
		Unit->Activity = uint8(HollowPose::Duty::Wait);
		Unit->AttackAt = Now + Recovery;
		Unit->HoldUntil = Now + .76;
		Unit->ExchangeStart = Now;
		Unit->Exchange = Act;
		++Unit->Swing;
		Unit->ForceNetUpdate();
	};
	// Short combat steps never teleport through props, troops or the lane edge.
	auto Manoeuvre = [&](AVillageGuard* Unit, FVector Delta, FVector Aim, double Speed, bool AllowDetour = true)
	{
		const FVector Here = Unit->GetActorLocation();
		if (!Face(Unit,Aim)) return true;
		const double Travel = Unit->Footwork.Advance(Delta.Size2D(),Speed,Now,Step);
		const FVector Road = Roads[Unit->Lane];
		const FVector Forward = Delta.GetSafeNormal2D();
		auto ClearStep = [&](const FVector& Candidate)
		{
			const double Along = FVector::DotProduct(Candidate,Road);
			if (Along < (Unit->Lane == 0 ? 300. : 800.) || Along > 2600. ||
				FMath::Abs(Road.X*Candidate.Y-Road.Y*Candidate.X) >
					FMath::Max(195.,FMath::Abs(Road.X*Here.Y-Road.Y*Here.X)) ||
				!Streets.Clear({Here.X,Here.Y},{Candidate.X,Candidate.Y},{})) return false;
			auto Closer = [&](const AActor* Body, bool Large)
			{
				const FVector At = Body->GetActorLocation();
				return Body != Unit && HollowTactics::Crowding(FVector::DistSquared2D(At,Here),
					FVector::DistSquared2D(At,Candidate),
					HollowCombat::Spacing(Unit->EnemyKind == Endless::Warden,Large));
			};
			for (const Fighter& Other : Allies)
				if (Other.Stats->Health && Closer(Other.Body,false)) return false;
			for (const auto& Other : Raiders)
				if (Other.IsValid() && Other->Life>0 && Closer(Other.Get(),Other->EnemyKind == Endless::Warden)) return false;
			return true;
		};
		const int Preferred = Unit->Temper%2 ? 1 : -1;
		const int Angle = HollowTactics::Steering(Preferred,[&](int Degrees)
		{
			const FVector Heading2D = Forward.RotateAngleAxis(double(Degrees),FVector::UpVector);
			return ClearStep(Here+Heading2D*Travel) &&
				ClearStep(Here+Heading2D*FMath::Min(Delta.Size2D(),38.));
		}, AllowDetour);
		if (Angle == 180) { Unit->Footwork = {}; return false; }
		FVector Next = Here+Forward.RotateAngleAxis(double(Angle),FVector::UpVector)*Travel;
		const double Depth = FVector::DotProduct(Next,Road);
		Next.Z = 106.+(Unit->EnemyKind ? Endless::Height(Unit->Lane,Depth) : Endless::Height(2,-Next.X));
		Unit->SetActorLocation(Next,true);
		if (Unit->EnemyKind) Unit->DistanceLeft = FVector::DotProduct(Unit->GetActorLocation(),Road);
		if (Unit->GetActorLocation().Equals(Here,.01)) { Unit->Footwork = {}; return false; }
		Unit->Activity = uint8(HollowPose::Duty::Walk);
		return true;
	};
	auto ApproachVector = [&](AVillageGuard* Unit, AActor* Rival, double Ideal)
	{
		const FVector Gap = Rival->GetActorLocation()-Unit->GetActorLocation();
		FVector MoveBy = Gap.GetSafeNormal2D()*FMath::Max(0.,Gap.Size2D()-Ideal);
		auto& Pair = Pairs.FindOrAdd(Rival);
		if (Pair.Lead && Pair.Lead != Unit)
		{
			const FVector Road = Roads[Unit->Lane];
			const FVector Cross(-Road.Y,Road.X,0.);
			const double LeadSide = FVector::DotProduct(Pair.Lead->GetActorLocation()-Rival->GetActorLocation(),Cross);
			const double Offset = HollowTactics::Flank(LeadSide,-FVector::DotProduct(Gap,Cross),Gap.Size2D());
			const double GoalSide = FMath::Clamp(FVector::DotProduct(Rival->GetActorLocation(),Cross)+Offset,-180.,180.);
			MoveBy += Cross*(GoalSide-FVector::DotProduct(Unit->GetActorLocation()+MoveBy,Cross));
		}
		return MoveBy;
	};
	auto Begin = [&](AVillageGuard* Unit, AActor* Intended, FVector Aim, AVillageGuard* Rival)
	{
		const bool Fire = Unit->bArcher;
		const bool Heavy = Unit->EnemyKind == Endless::Warden;
		const float Cost = HollowTactics::Cost(Fire,Heavy);
		if (Unit->HoldUntil > Now) return;
		if (!Fire && Intended != this && !Pairs.FindOrAdd(Intended).Claim(Unit)) return;
		Engage(Unit,Intended,Now+.38);
		if (!Face(Unit,Aim) || Unit->Stamina < Cost) return;
		if (!Fire && Rival)
		{
			// Never start a second wind-up through a blow already on its way.
			if (Rival->ContactAt && Rival->Intended.Get()==Unit && Rival->Exchange != Shot) return;
			const FVector Gap = Aim-Unit->GetActorLocation();
			const double Extra = HollowTactics::ClosingStep(Gap.Size2D(),Measure(Heavy));
			// Already inside weapon reach. If closing is blocked, plant and strike
			// instead of spending the attack window sliding sideways.
			if (Extra > 4. && Manoeuvre(Unit,Gap.GetSafeNormal2D()*Extra,Aim,145.,false)) return;
		}
		if ((!Fire && Rival && Rival->NextOpening > Now) ||
			(Intended != this && Commitments.FindRef(Intended) >= (Fire ? 2 : 1)))
		{
			// Wait for a real opening instead of orbiting the occupied target.
			Unit->AttackAt = Now+.18+.035*Unit->Temper;
			return;
		}
		if (Heavy && !Rival && Now > Unit->FeintAt)
		{
			// Telegraph the maul before committing to a target. A sidestep can still escape.
			Unit->FeintAt = Now+1.4;
			PoseUnit(Unit,Aim,Block,.38);
			Unit->HoldUntil = Now+.38;
			return;
		}
		if (!Rival && Unit->EnemyKind == Endless::Waxbound && Now > Unit->FeintAt && FMath::RandHelper(8)==0)
		{
			Unit->FeintAt = Now+5.;
			PoseUnit(Unit,Aim,Block,.4);
			Unit->HoldUntil = Now+.4;
			return;
		}
		// Separate successive melee contacts without changing clip timing.
		if (!Fire && Rival) Rival->NextOpening = Now+Contact+.25;
		Unit->Stamina -= Cost;
		Unit->bBraced = false;
		++Commitments.FindOrAdd(Intended);
		Unit->Intended = Intended;
		Unit->ContactAt = Now + (Fire ? HollowCombat::Arrival : Contact);
		const double Period = HollowTactics::Interval(Unit->EnemyKind != 0,Fire,Heavy,Unit->Temper);
		const double Side = FVector::DotProduct((Aim-Unit->GetActorLocation()).GetSafeNormal2D(),Unit->GetActorRightVector());
		const bool bReturn = FMath::Abs(Side) > .24 ? Side < 0 : Unit->Swing%2 != 0;
		Unit->EngageUntil = Now+Period+.2;
		if (!Unit->EnemyKind && !Unit->bReportedFight)
		{
			Unit->bReportedFight = true;
			UE_LOG(LogTemp,Display,TEXT("BHCombat v3 engaged %s -> %s distance=%.0f cm"),
				*Unit->GetName(),*Intended->GetName(),FVector::Dist2D(Unit->GetActorLocation(),Aim));
		}
		PoseUnit(Unit,Aim,Fire ? Shot : (bReturn ? ReturnCut : Cut),Period);
		if (!Rival || Rival->bDirected || Fire || Rival->ContactAt || Rival->HoldUntil > Now) return;
		const FVector Incoming = (Unit->GetActorLocation()-Aim).GetSafeNormal2D();
		const double Facing = FVector::DotProduct(Incoming,Rival->GetActorForwardVector());
		if (Facing < .5) return;
		if (Rival->EngageUntil > Now && Rival->Opponent.IsValid() && Rival->Opponent.Get()!=Unit &&
			FVector::DistSquared2D(Rival->Opponent->GetActorLocation(),Aim)<210.*210.) return;
		// A missed defence still has a receiving beat. Keep both fighters
		// planted through impact rather than starting a mirrored attack.
		Engage(Rival,Unit,Now+1.06);
		Rival->HoldUntil = Now+ReceiveUntil;
		Rival->AttackAt = FMath::Max(Rival->AttackAt,Rival->HoldUntil);
		Face(Rival,Unit->GetActorLocation());
		if (!CanAnswer(Facing,Rival->DefenceAt > Now,Rival->ExposedUntil > Now) || Rival->Stamina < 12.f) return;
		const int32 Roll = FMath::RandHelper(100) + 3*(Rival->Temper-2) - (Rival->bBraced ? 22 : 0);
		Action Reaction = Response(Roll,Rival->EnemyKind==3,Rival->bArcher,Facing);
		// A bow has no sword riposte. Use a short brace instead.
		if (Rival->bArcher && Reaction == Parry) Reaction = Block;
		if (Reaction == Rest) return;
		Rival->Stamina -= Reaction == Parry ? 12.f : 8.f;
		Rival->bBraced = false;
		Rival->ChallengedBy = Unit;
		Rival->DefenceAt = Now + 1.36 + .09*Rival->Temper;
		PoseUnit(Rival,Unit->GetActorLocation(),Reaction,.81);
	};
	auto Resolve = [Now,&ContactFX](AVillageGuard* Unit, AVillageGuard* Rival, int32 Base)
	{
		const Action Act = Action(Unit->Exchange);
		const bool bDuel = Act != Shot && Act != Counter && Rival->ChallengedBy.Get() == Unit &&
			Rival->ExchangeStart == Unit->ExchangeStart;
		const bool ManualBlock = Rival->bDirected && Rival->bBraced && Rival->Stamina >= 8.f &&
			FVector::DotProduct(Rival->GetActorForwardVector(),
				(Unit->GetActorLocation()-Rival->GetActorLocation()).GetSafeNormal2D()) > .35;
		if (ManualBlock) Rival->Stamina -= 8.f;
		const Action Defence = ManualBlock ? Block : bDuel ? Action(Rival->Exchange) : Rest;
		if (bDuel) Rival->ChallengedBy.Reset();
		const EHit Kind = Defence == Parry ? EHit::Parry : Defence == Block ? EHit::Block :
			Act == Shot ? (Unit->EnemyKind ? EHit::Hex : EHit::Arrow) :
			Act == Counter ? EHit::Counter : Unit->EnemyKind == 3 ? EHit::Heavy :
			Rival->GearTier ? EHit::Armour : EHit::Cut;
		ContactFX(Unit,Rival->GetActorLocation(),Kind,Rival);
		if (Defence == Parry)
		{
			// Continue the same timeline. The return stroke cannot trigger another parry.
			Unit->Exchange = Act == ReturnCut ? DeflectedReturn : Deflected;
			Unit->AttackAt = Now + 1.2;
			Unit->HoldUntil = Now + .8;
			Rival->Exchange = Counter;
			Rival->ContactAt = Rival->ExchangeStart + Reply;
			Rival->Intended = Unit;
			Rival->HoldUntil = Rival->ExchangeStart + 1.14;
			Rival->AttackAt = Now + 1.03;
			Unit->ForceNetUpdate();
			Rival->ForceNetUpdate();
		}
		if (Unit->EnemyKind == Endless::Warden && Defence != Parry && !Rival->ContactAt)
		{
			Rival->HoldUntil = FMath::Max(Rival->HoldUntil,Now+.44);
			Rival->AttackAt = FMath::Max(Rival->AttackAt,Now+.54);
			Rival->Stamina = FMath::Max(0.f,Rival->Stamina-18.f);
		}
		return Damage(Base,Act,Defence);
	};
	auto SetDown = [](Fighter& Ally, bool bOut)
	{
		if (Ally.Guard)
		{
			Ally.Guard->ContactAt = 0.;
			Ally.Guard->EngageUntil = 0.;
			Ally.Guard->Opponent.Reset();
			Ally.Guard->ChallengedBy.Reset();
			Ally.Guard->Exchange = Rest;
			Ally.Guard->bDown = bOut;
			if (bOut && Ally.Guard->bDirected) Ally.Ledger->ReleaseGuard();
			Ally.Guard->SetActorEnableCollision(!bOut);
		}
		else if (auto* Leader = Cast<ACharacter>(Ally.Body))
		{
			if (bOut) Ally.Ledger->LeaderMove = FVector::ZeroVector;
			if (bOut) Leader->GetCharacterMovement()->DisableMovement();
			else Leader->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	};

	for (Fighter& Ally : Allies)
	{
		auto& Member = *Ally.Stats;
		if (!Member.Health)
		{
			if (Ally.Guard || Now < Ally.Ledger->RecoverAt) continue;
			Member.Health = Member.MaxHealth()/2;
			++Ally.Ledger->Roster.Revision;
			SetDown(Ally,false);
		}
		if (Ally.Guard && Ally.Guard->bDown) SetDown(Ally,false);
		if (Ally.Guard && !Ally.Guard->bDirected && !Ally.Guard->bArcher && !Ally.Guard->ContactAt && Ally.Guard->EngageUntil > Now &&
			Ally.Guard->HoldUntil <= Now && Ally.Guard->AttackAt > Now)
		{
			const auto* Rival = Cast<AVillageGuard>(Ally.Guard->Opponent.Get());
			if (Rival && Rival->Life > 0 && FVector::DistSquared2D(Ally.Body->GetActorLocation(),Rival->GetActorLocation()) < 260.*260.)
				Face(Ally.Guard,Rival->GetActorLocation());
		}
		if (Ally.Guard && !Ally.Guard->bDirected && Ally.Guard->bArcher && !Ally.Guard->ContactAt &&
			Ally.Guard->HoldUntil<=Now && Ally.Guard->RetreatUntil<=Now && Ally.Threats &&
			(Ally.Guard->NextShift<=Now || Ally.Guard->WithdrawUntil>Now))
		{
			// Make space once, facing the threat. Don't chase a shifting
			// formation post or change opponents halfway through a backstep.
			auto* Bow = Ally.Guard;
			const bool MovingBack = Bow->WithdrawUntil>Now;
			AVillageGuard* Danger = nullptr;
			double NearDistance = MovingBack ? 335. : 255.;
			for (const auto& Entry : Raiders)
			{
				auto* Enemy = Entry.Get();
				if (!Enemy || Enemy->Life<=0 || (MovingBack && Enemy!=Bow->Opponent.Get())) continue;
				const double D = FVector::Dist2D(Bow->GetActorLocation(),Enemy->GetActorLocation());
				if (D<NearDistance && Visible(Bow,Enemy)) { Danger = Enemy; NearDistance = D; }
			}
			if (Danger)
			{
				if (!MovingBack) { Bow->WithdrawUntil = Now+.54; Bow->NextShift = Now+2.8; }
				const FVector Aim = Danger->GetActorLocation();
				Engage(Bow,Danger,Bow->WithdrawUntil);
				const FVector Away = (Bow->GetActorLocation()-Aim).GetSafeNormal2D();
				if (Manoeuvre(Bow,Away*(335.-NearDistance),Aim,120.)) continue;
				Bow->WithdrawUntil = 0.;
			}
			else Bow->WithdrawUntil = 0.;
		}
		auto& Duel = Ally.Ledger->Duel;
		if (!Ally.Guard)
		{
			auto* Book = Ally.Ledger;
			if (Book->bCommanding)
			{
				// Hold the point where the player left. Pursue visible attackers locally,
				// then return without taking the whole garrison away from the post.
				const FVector Here = Ally.Body->GetActorLocation();
				AVillageGuard* Danger = nullptr;
				double BestRange = 850.;
				for (const auto& Entry : Raiders)
				{
					auto* Enemy = Entry.Get();
					if (!Enemy || Enemy->Life<=0 ||
						FVector::Dist2D(Enemy->GetActorLocation(),Book->Rally)>900.) continue;
					const double Range = FVector::Dist2D(Here,Enemy->GetActorLocation());
					if (Range<BestRange && Visible(Ally.Body,Enemy)) { BestRange=Range; Danger=Enemy; }
				}
				const FVector Goal = Danger ? Danger->GetActorLocation() : Book->Rally;
				const FVector To = (Goal-Here).GetSafeNormal2D();
				if (!Duel.Pending && Danger) Book->GuardFacing = To;
				const bool bIncoming = Danger && Danger->Intended.Get()==Ally.Body &&
					Danger->ContactAt>Now && Danger->ContactAt-Now<.38;
				Duel.Block(bIncoming && !Duel.Pending,Now);
				if (auto* Leader = Cast<ABastionfallCharacter>(Ally.Body))
					Leader->ShowGuard(Duel.Guard,Book->GuardFacing.Rotation().Yaw);
				if (Danger && BestRange<205. && !Duel.Busy(Now) && Duel.Press(Now))
					Book->AnnounceStrike();
				const bool bAdvance = !Duel.Busy(Now) && !Duel.Guard &&
					FVector::Dist2D(Goal,Here)>(Danger ? 165. : 48.);
				const FVector Next = Here+To*70.;
				Book->LeaderMove = bAdvance && Streets.HeightAt({Next.X,Next.Y})>=0 ? To : FVector::ZeroVector;
			}
			if (!Duel.Busy(Now) && Duel.Buffered)
			{
				Duel.Buffered = false;
				if (Duel.Press(Now)) Ally.Ledger->AnnounceStrike();
			}
			if (!Duel.Contact(Now)) continue;
		}
		else if (Ally.Guard->ContactAt ? Now < Ally.Guard->ContactAt : Now < Ally.Guard->AttackAt) continue;
		const bool Landing = Ally.Guard && Ally.Guard->ContactAt > 0.;
		if (Landing) Ally.Guard->ContactAt = 0.;
		const bool Manual = Ally.Guard && Ally.Guard->bDirected && !Landing;
		if (Manual)
		{
			auto* Unit = Ally.Guard;
			if (Unit->StrikeUntil <= Now || Unit->bBraced || Unit->HoldUntil > Now ||
				Unit->Stamina < HollowTactics::Cost(Unit->bArcher,false)) continue;
			Unit->StrikeUntil = 0.;
			Unit->SetActorRotation(FRotator(0,Unit->AimView.Yaw,0));
			Unit->FacingAt = Now;
		}
		const auto Move = HollowMelee::Spec(Duel.Beat);
		const FVector Facing = Ally.Ledger->bCommanding ? Ally.Ledger->GuardFacing : CastChecked<APlayerController>(Ally.Ledger->GetOwner())->GetControlRotation().Vector().GetSafeNormal2D();
		double Best = 1.e9;
		const double Limit = !Ally.Guard ? Move.Reach : Member.ClassId && (!Landing || Ally.Guard->Exchange == Shot) ? Endless::BowReach : Reach+1;
		AVillageGuard* Victim = nullptr;
		AVillageGuard* Pursuit = nullptr;
		double ChaseScore = 1.e9;
		for (auto& Entry : Raiders)
		{
			auto* Mob = Entry.Get();
			if (!Mob || Mob->Life <= 0 || Mob->DistanceLeft > 7070) continue;
			if (Landing && Ally.Guard->Intended.Get()!=Mob) continue;
			const double D2 = FVector::DistSquared(Ally.Body->GetActorLocation(), Mob->GetActorLocation());
			if (D2 > Limit*Limit && (Landing || !Ally.Guard || Ally.Guard->bArcher ||
				D2 > FMath::Square(HollowTactics::Pursuit(Mob->bArcher,true)))) continue;
			const double D = FMath::Sqrt(D2);
			const bool Locked = Ally.Guard && Ally.Guard->EngageUntil > Now && Ally.Guard->Opponent.Get()==Mob;
			const int Partners = Ally.Guard && !Ally.Guard->bArcher ? Pairs.FindRef(Mob).Others(Ally.Guard) : 0;
			if (!Landing && Partners >= 2) continue;
			if (Manual && D > Limit) continue;
			if (D > Limit)
			{
				if (!Ally.Guard || Landing || Ally.Guard->bArcher || Ally.Guard->Lane!=Mob->Lane ||
					Ally.Guard->BypassUntil>Now || Ally.Guard->RetreatUntil>Now || D>HollowTactics::Pursuit(Mob->bArcher,Locked) ||
					Mob->DistanceLeft>2550.) continue;
				const double Score = D + 245.*Partners + (IncomingDamage.FindRef(Mob)>=Mob->Life ? 900. : 0.) - (Locked ? 220. : 0.) -
					(Mob->bArcher ? 125. : 0.);
				if (Score<ChaseScore && Visible(Ally.Body,Mob)) { ChaseScore = Score; Pursuit = Mob; }
				continue;
			}
			const FVector ToMob = (Mob->GetActorLocation()-Ally.Body->GetActorLocation()).GetSafeNormal2D();
			const double Alignment = FVector::DotProduct(Facing,ToMob);
			if (!Ally.Guard && !HollowMelee::BladeContact(Move,D,Alignment)) continue;
			if (Landing && Ally.Guard->Exchange != Shot &&
				FVector::DotProduct(Ally.Guard->GetActorForwardVector(),ToMob) < 0.) continue;
			double Rank = Ally.Guard ? D : HollowMelee::AimRank(D,Alignment);
			if (Manual)
			{
				const FVector Aim = Ally.Guard->AimView.Vector();
				const FVector Ray = Mob->GetActorLocation()-Ally.Body->GetActorLocation()-FVector(0,0,36);
				const double Dot = FVector::DotProduct(Aim,Ray.GetSafeNormal());
				if (Ally.Guard->bArcher ? Dot < .95 || Ray.SizeSquared()*(1.-Dot*Dot)>4900. :
					FVector::DotProduct(Aim.GetSafeNormal2D(),ToMob)<.68) continue;
				Rank = D + (1.-Dot)*850.;
			}
			else if (Ally.Guard && !Landing)
			{
				const bool Rescue = ThreateningSupport.Contains(Mob);
				Rank = HollowTactics::Defence(D,Ally.Guard->bArcher,Mob->bArcher,Mob->DistanceLeft<1150.,
					Rescue,Locked,Mob->Life,IncomingDamage.FindRef(Mob),Member.Power());
				Rank = HollowTactics::Priority(Rank,Locked,Commitments.FindRef(Mob),
					FVector::DotProduct(Ally.Body->GetActorForwardVector(),ToMob));
			}
			Rank += 215.*Partners;
			if (Rank < Best && Visible(Ally.Body,Mob)) { Best = Rank; Victim = Mob; }
		}
		if (Manual)
		{
			auto* Unit = Ally.Guard;
			const bool Bow = Unit->bArcher;
			Unit->Stamina -= HollowTactics::Cost(Bow,false);
			Unit->Intended = Victim;
			Unit->ContactAt = Victim ? Now + (Bow ? HollowCombat::Arrival : Contact) : 0.;
			const FVector Aim = Unit->GetActorLocation()+Unit->GetActorForwardVector()*Limit;
			PoseUnit(Unit,Victim ? Victim->GetActorLocation() : Aim,Bow ? Shot : Cut,Bow ? 1.32 : .82);
			if (Victim) IncomingDamage.FindOrAdd(Victim) += Member.Power();
			continue;
		}
		if (!Victim)
		{
			if (!Ally.Guard) Duel.Miss(Now);
			else if (Landing) Ally.Guard->ExposedUntil = Now+.55;
			else if (Pursuit && Now>=Ally.Guard->HoldUntil)
			{
				const FVector Aim = Pursuit->GetActorLocation();
				Pairs.FindOrAdd(Pursuit).Claim(Ally.Guard);
				Engage(Ally.Guard,Pursuit,Now+.25);
				if (!Manoeuvre(Ally.Guard,ApproachVector(Ally.Guard,Pursuit,146.),Aim,195.))
				{
					// Give the street planner a chance to get around the obstruction.
					Ally.Guard->EngageUntil = 0.;
					Ally.Guard->BypassUntil = Now+.75;
				}
			}
			continue;
		}
		if (Ally.Guard)
		{
			if (Landing) Victim->Life -= Resolve(Ally.Guard,Victim,Member.Power());
			else if (Ally.Guard->RetreatUntil <= Now)
			{
				Begin(Ally.Guard,Victim,Victim->GetActorLocation(),Victim);
				if (Ally.Guard->ContactAt) IncomingDamage.FindOrAdd(Victim) += Member.Power();
			}
		}
		else
		{
			Victim->Life -= Member.Power() * Move.Power;
			ContactFX(Ally.Body,Victim->GetActorLocation(),Duel.Beat == 3 ? EHit::Heavy :
				Victim->GearTier ? EHit::Armour : EHit::Cut,Victim);
			Ally.Ledger->ClientMelee(4,0);
			if (Duel.Beat == 3)
			{
				Victim->ContactAt = 0.;
				Victim->Exchange = Rest;
				Victim->FocusTarget = nullptr;
				Victim->HoldUntil = FMath::Max(Victim->HoldUntil, Now+(Victim->EnemyKind == 3 ? .12 : .26));
				Victim->ForceNetUpdate();
				Victim->AttackAt = FMath::Max(Victim->AttackAt, Now+.65);
			}
		}
	}

	for (int32 I=Raiders.Num()-1; I>=0; --I)
	{
		auto* Mob = Raiders[I].Get();
		if (!Mob || Mob->Life <= 0)
		{
			if (Mob)
			{
				// Remove from combat immediately. Keep only the visual recovery time.
				Mob->SetActorEnableCollision(false);
				Mob->ExchangeStart = Now;
				Mob->Exchange = HollowExchange::Rest;
				Mob->FocusTarget = nullptr;
				Mob->SetLifeSpan(HollowCombat::BodySeconds);
				FallenRaiders.RemoveAll([](const TWeakObjectPtr<AVillageGuard>& Body){ return !Body.IsValid(); });
				if (FallenRaiders.Num() >= HollowCombat::BodyLimit)
				{
					FallenRaiders[0]->Destroy();
					FallenRaiders.RemoveAt(0);
				}
				FallenRaiders.Add(Mob);
				Mob->ForceNetUpdate();
			}
			Raiders.RemoveAtSwap(I);
			--Remaining;
			continue;
		}
		const auto Stats = Endless::Enemy(Mob->EnemyKind,Wave);
		const FVector Direction = Roads[Mob->Lane];
		const double Wall = Mob->Lane == 0 ? 280. : 780.;
		Fighter* Target = nullptr;
		const bool AtWall = Mob->DistanceLeft <= Wall + Stats.Reach;
		const bool WallStrike = Mob->ContactAt && Mob->Intended.Get() == this;
		double Intercept = 0., Nearest = 1501.;
		double Best = 1.e9;
		double Closest = 1.e9;
		Fighter* Screen = nullptr;
		double ApproachRank = 1.e9;
		bool Covered = false;
		const double Limit = Mob->ContactAt && Mob->Exchange != Shot && Mob->Intended.Get()!=this ?
			Reach : Stats.Reach;
		for (Fighter& Ally : Allies)
		{
			if (!Ally.Stats->Health || Mob->DistanceLeft > 7070) continue;
			const FVector Position = Ally.Body->GetActorLocation();
			const double D2 = FVector::DistSquared(Position,Mob->GetActorLocation());
			if (D2 > FMath::Square(Limit+175.) &&
				(!Ally.Guard || Mob->DistanceLeft>1900. || D2 >= Nearest*Nearest)) continue;
			const double D = FMath::Sqrt(D2);
			const int Partners = Mob->bArcher ? 0 : Pairs.FindRef(Ally.Body).Others(Mob);
			if ((!Mob->ContactAt || WallStrike) && Partners >= 2)
			{
				if (D < 250. && Visible(Mob,Ally.Body)) Covered = true;
				continue;
			}
			if (Ally.Guard && (!Mob->ContactAt || WallStrike) && D < Nearest && Mob->DistanceLeft <= 1900.)
			{
				const double Depth = FVector::DotProduct(Position,Direction);
				const double Across = Direction.X*Position.Y-Direction.Y*Position.X;
				if (Depth > Mob->DistanceLeft && Endless::CanIntercept(Depth,Across,Wall,D) && Visible(Mob,Ally.Body))
				{
					Intercept = Depth;
					Nearest = D;
				}
			}
			if (WallStrike && (!Ally.Guard || D > Limit)) continue;
			if (Mob->ContactAt && !WallStrike && (Mob->Intended.Get() != Ally.Body || Now < Mob->ContactAt)) continue;
			if (Mob->ContactAt && !WallStrike && Mob->Exchange != Shot &&
				FVector::DotProduct(Mob->GetActorForwardVector(),Ally.Body->GetActorLocation()-Mob->GetActorLocation()) < 0.) continue;
			if (D > Limit + 175.) continue;
			const bool Locked = Mob->EngageUntil > Now && Mob->Opponent.Get()==Ally.Body;
			double Rank = HollowTactics::Assault(Mob->EnemyKind,D,Ally.Guard && Ally.Guard->bArcher,
				Ally.Stats->Health*3 < Ally.Stats->MaxHealth(),Ally.Nearby,Commitments.FindRef(Ally.Body),
				Locked);
			const FVector Towards = (Position-Mob->GetActorLocation()).GetSafeNormal2D();
			Rank = HollowTactics::Priority(Rank,Locked,0,FVector::DotProduct(Mob->GetActorForwardVector(),Towards));
			Rank += 210.*Partners;
			if (IncomingDamage.FindRef(Ally.Body) >= Ally.Stats->Health) Rank += 900.;
			const bool CheckScreen = !Mob->bArcher && Rank < ApproachRank;
			const bool CheckTarget = D <= Limit && Rank < Best;
			const bool HasSight = (CheckScreen || CheckTarget) && Visible(Mob,Ally.Body);
			if (Mob->bArcher ? D < Closest : (CheckScreen && HasSight))
			{
				ApproachRank = Rank;
				Closest = D;
				Screen = &Ally;
			}
			if (CheckTarget && HasSight) { Best = Rank; Target = &Ally; }
		}
		// Cancel the wall attack. Start a fresh wind-up before damaging a troop.
		if (WallStrike && (Target || Intercept > 0.))
		{
			Mob->ContactAt = 0.;
			Mob->Intended.Reset();
			Mob->AttackAt = Mob->HoldUntil;
		}
		if (!Mob->ContactAt && Now >= Mob->HoldUntil && Screen && Mob->DistanceLeft <= 2550.)
		{
			const FVector Aim = Screen->Body->GetActorLocation();
			const FVector To = (Aim-Mob->GetActorLocation()).GetSafeNormal2D();
			const FVector Side(-To.Y,To.X,0);
			const double Sign = Mob->Temper%2 ? 1. : -1.;
			if (Mob->bArcher && Now < Mob->AttackAt && (!Target || Target==Screen))
			{
				// One short withdrawal per volley, then plant before drawing again.
				if (Closest < 270. && Mob->Opponent.Get()==Screen->Body && Now >= Mob->NextShift)
				{
					Mob->WithdrawUntil = Now+.55;
					Mob->NextShift = Now+2.4;
				}
				if (Now < Mob->WithdrawUntil && Mob->Opponent.Get()==Screen->Body && Closest < 360. &&
					Manoeuvre(Mob,-To*(360.-Closest),Aim,118.)) continue;
			}
			if (!Target && Mob->bArcher && Closest <= Limit && Now >= Mob->ReconsiderAt)
			{
				Mob->ReconsiderAt = Now+1.5;
				Mob->RetreatUntil = Now+.52;
			}
			if (!Target && Mob->bArcher && Now < Mob->RetreatUntil && Manoeuvre(Mob,Side*Sign*20.,Aim,115.)) continue;
			if (!Target && !Mob->bArcher && Closest < 340. && Mob->DistanceLeft > 950. &&
				Now >= Mob->BypassUntil)
			{
				Pairs.FindOrAdd(Screen->Body).Claim(Mob);
				Engage(Mob,Screen->Body,Now+.32);
				if (Manoeuvre(Mob,ApproachVector(Mob,Screen->Body,Limit-18.),Aim,FMath::Min(180.,double(Stats.Speed))))
				{
					Mob->StuckTime = 0.f;
					continue;
				}
				Mob->StuckTime += Step;
				if (Mob->StuckTime > .8f)
				{
					Mob->BypassUntil = Now+.85;
					Mob->StuckTime = 0.f;
				}
				// Do not revert to marching through a defender if another fighter blocks the way.
				if (Now >= Mob->NextShift)
				{
					Mob->NextShift = Now+1.35;
					Mob->WithdrawUntil = Now+.48;
				}
				if (Now < Mob->WithdrawUntil && Manoeuvre(Mob,Side*Sign*20.,Aim,110.)) continue;
				Mob->Activity = uint8(HollowPose::Duty::Wait);
				Mob->TravelSpeed = 0.f;
				continue;
			}
		}
		if (!Target && !Mob->ContactAt && Covered && !Screen && !AtWall)
		{
			Mob->TravelSpeed = 0.f;
			Mob->Activity = uint8(HollowPose::Duty::Wait);
			continue;
		}
		if (!Target && !Mob->ContactAt && Intercept > 0.)
		{
			if (Mob->HoldUntil > Now) continue;
			double Advance = FMath::Min(Intercept-Mob->DistanceLeft,double(Stats.Speed)*Step);
			for (const auto& Other : Raiders)
			{
				if (Other.IsValid() && Other->Life > 0 && Other->Lane == Mob->Lane &&
					Other->DistanceLeft > Mob->DistanceLeft && Other->DistanceLeft < Intercept)
					Advance = FMath::Min(Advance,Other->DistanceLeft-Mob->DistanceLeft-
						HollowCombat::Spacing(Mob->EnemyKind == 3,Other->EnemyKind == 3));
			}
			if (Advance <= 0.) { Mob->Activity = uint8(HollowPose::Duty::Wait); continue; }
			const FVector Backstep = Mob->GetActorLocation()+Direction*Advance;
			const FVector Origin = Mob->GetActorLocation();
			if (Streets.HeightAt({Origin.X,Origin.Y}) >= 0 &&
				!Streets.Clear({Origin.X,Origin.Y},{Backstep.X,Backstep.Y},{}))
			{
				Mob->Activity = uint8(HollowPose::Duty::Wait);
				Mob->TravelSpeed = 0.f;
				continue;
			}
			for (const Fighter& Ally : Allies)
			{
				if (!Ally.Stats->Health) continue;
				const FVector Person = Ally.Body->GetActorLocation();
				if (HollowTactics::Crowding(FVector::DistSquared2D(Mob->GetActorLocation(),Person),
					FVector::DistSquared2D(Backstep,Person),HollowCombat::Spacing(Mob->EnemyKind==3,false))) { Advance = 0.; break; }
			}
			if (Advance <= 0.) { Mob->Activity = uint8(HollowPose::Duty::Wait); continue; }
			Mob->DistanceLeft += Advance;
			Mob->Activity = uint8(HollowPose::Duty::Walk);
			const FVector AcrossRoad(-Direction.Y,Direction.X,0);
			const double Side = FVector::DotProduct(Mob->GetActorLocation(),AcrossRoad);
			Mob->SetActorLocationAndRotation(Direction*Mob->DistanceLeft+AcrossRoad*Side+
				FVector(0,0,106+Endless::Height(Mob->Lane,Mob->DistanceLeft)),
				FMath::RInterpConstantTo(Mob->GetActorRotation(),Direction.Rotation(),Step,245.f));
			continue;
		}
		if (Mob->ContactAt || Target || AtWall)
		{
			if (!Mob->ContactAt)
			{
				if (Now < Mob->AttackAt)
				{
					if (Target && Now>=Mob->HoldUntil)
					{
						Mob->Activity = uint8(HollowPose::Duty::Wait);
						if (Mob->Opponent.Get()==Target->Body) Face(Mob,Target->Body->GetActorLocation());
					}
					continue;
				}
				Begin(Mob,Target ? Target->Body : static_cast<AActor*>(this),
					Target ? Target->Body->GetActorLocation() : Direction*Wall + FVector(0,0,110),
					Target ? Target->Guard : nullptr);
				continue;
			}
			if (Now < Mob->ContactAt) continue;
			Mob->ContactAt = 0.;
			// A dodged attack cannot transfer to another defender or the keep.
			if (!Target && Mob->Intended.Get() != this) { Mob->ExposedUntil = Now+.55; continue; }
			if (Target)
			{
				auto& Member = *Target->Stats;
				int32 Damage = FMath::Max(1, Stats.Damage - Member.Armour()/2);
				if (!Target->Guard)
				{
					const auto* PC = CastChecked<APlayerController>(Target->Ledger->GetOwner());
					const double Dot = FVector::DotProduct(Target->Ledger->bCommanding ? Target->Ledger->GuardFacing : PC->GetControlRotation().Vector().GetSafeNormal2D(),
						(Mob->GetActorLocation()-Target->Body->GetActorLocation()).GetSafeNormal2D());
					const int32 Defence = Target->Ledger->Duel.Defend(Now, Dot, Mob->bArcher);
					ContactFX(Mob,Target->Body->GetActorLocation(),Defence == 2 ? EHit::Parry :
						Defence ? EHit::Block : Mob->Exchange == Shot ? EHit::Hex :
						Mob->EnemyKind == 3 ? EHit::Heavy : Member.Gear ? EHit::Armour : EHit::Cut,nullptr);
					// Events 5–7 carry the world bearing of the attacker in the existing direction byte.
					const double SourceYaw = (Mob->GetActorLocation()-Target->Body->GetActorLocation()).Rotation().Yaw;
					Target->Ledger->ClientMelee(Defence ? 4 + Defence : 7,FRotator::CompressAxisToByte(SourceYaw));
					if (Defence == 2)
					{
						Mob->Exchange = Mob->Exchange == ReturnCut ? DeflectedReturn : Deflected;
						Mob->ForceNetUpdate();
						Mob->AttackAt = Now + 2.3;
						continue;
					}
					if (Defence) Damage = FMath::Max(1,Damage/4);
				}
				else
				{
					Damage = Resolve(Mob,Target->Guard,Damage);
					if (!Damage) continue;
				}
				Member.Health = FMath::Max(0, Member.Health - Damage);
				++Target->Ledger->Roster.Revision;
				if (!Member.Health)
				{
					SetDown(*Target,true);
					if (!Target->Guard)
					{
						Target->Ledger->Duel = {};
						if (auto* Leader = Cast<ABastionfallCharacter>(Target->Body))
							Leader->ShowGuard(false,0.);
						Target->Ledger->RecoverAt = Now + 7.;
					}
				}
			}
			else
			{
				ContactFX(Mob,Mob->Impact,EHit::Masonry,nullptr);
				BastionHP = FMath::Max(0,BastionHP - Stats.Damage);
				if (!BastionHP) break;
			}
		}
		else
		{
			if (Mob->HoldUntil > Now) continue;
			// Spread into files near the line. Pass a stopped caster only with full clearance.
			const FVector CrossRoad(-Direction.Y,Direction.X,0);
			const FVector Here = Mob->GetActorLocation();
			const double CurrentSide = FVector::DotProduct(Here,CrossRoad);
			const double Depth = Mob->DistanceLeft;
			const double File = HollowTactics::Lateral(Mob->MarchSlot,Depth);
			double Desired = FMath::Lerp(Endless::Weave(Depth,Mob->WeavePhase),File,
				FMath::Clamp((3000.-Depth)/650.,0.,1.));
			for (const auto& Other : Raiders)
			{
				if (!Other.IsValid() || Other->Lane != Mob->Lane || Other->Life <= 0 ||
					Other->DistanceLeft >= Depth || Depth-Other->DistanceLeft > 370.) continue;
				const double Side = FVector::DotProduct(Other->GetActorLocation(),CrossRoad);
				if (FMath::Abs(Desired-Side)<125. && Other->TravelSpeed < 20. && Depth > 1050.)
					Desired = Side >= 0 ? -155. : 155.;
			}
			// Look ahead within the baked streets. Outside them the thicket
			// and wall approaches use their authored corridors.
			if (Depth >= 1150. && Depth <= 2600. && Streets.HeightAt({Here.X,Here.Y}) >= 0)
			{
				for (double Offset : {Desired, CurrentSide, 0., -135., 135.})
				{
					const FVector Probe = Direction*(Depth-120.)+CrossRoad*Offset;
					if (!Streets.Clear({Here.X,Here.Y},{Probe.X,Probe.Y},{})) continue;
					Desired = Offset;
					break;
				}
			}
			const float Terrain = (Mob->Lane==2 && Depth>1800.) || Endless::Height(Mob->Lane,Depth)>0. ? .88f : 1.f;
			Mob->TravelSpeed = FMath::Min(Stats.Speed*Terrain,Mob->TravelSpeed +
				(Mob->EnemyKind == 3 ? 380.f : 950.f)*Step);
			const double Budget = Mob->TravelSpeed*Step;
			const double Lateral = FMath::Clamp(Desired-CurrentSide,-Budget*.68,Budget*.68);
			double Travel = FMath::Sqrt(FMath::Max(0.,Budget*Budget-Lateral*Lateral));
			double Side = CurrentSide+Lateral;
			for (const auto& Other : Raiders)
			{
				if (!Other.IsValid() || Other.Get()==Mob || Other->Life<=0 || Other->Lane!=Mob->Lane) continue;
				const double Gap = Depth-Other->DistanceLeft;
				if (FMath::Abs(Gap)>200.) continue;
				const double Spacing = HollowCombat::Spacing(Mob->EnemyKind==3,Other->EnemyKind==3);
				const double OtherSide = FVector::DotProduct(Other->GetActorLocation(),CrossRoad);
				if (FMath::Abs(Side-OtherSide) < FMath::Abs(CurrentSide-OtherSide) &&
					std::hypot(Gap,Side-OtherSide) < Spacing) Side = CurrentSide;
				const double Across = FMath::Abs(OtherSide-Side);
				if (Gap >= 0. && Across < Spacing)
					Travel = FMath::Min(Travel,FMath::Max(0.,Gap-std::sqrt(Spacing*Spacing-Across*Across)));
			}
			const double NextDepth = Depth-Travel;
			FVector Next = Direction*NextDepth+CrossRoad*Side+FVector(0,0,106+Endless::Height(Mob->Lane,NextDepth));
			// Enemy capsules do not block pawns. Check the advance itself as
			// well as short combat steps, especially while bypassing a blocker.
			for (const Fighter& Ally : Allies)
			{
				if (!Ally.Stats->Health) continue;
				const FVector Person = Ally.Body->GetActorLocation();
				if (HollowTactics::Crowding(FVector::DistSquared2D(Here,Person),FVector::DistSquared2D(Next,Person),HollowCombat::Spacing(Mob->EnemyKind==3,false)))
				{
					Next = Here;
					break;
				}
			}
			if (Depth >= 1050. && Depth <= 2600. && Streets.HeightAt({Here.X,Here.Y}) >= 0 &&
				!Streets.Clear({Here.X,Here.Y},{Next.X,Next.Y},{}))
			{
				if (Manoeuvre(Mob,-Direction*70.,Here-Direction*100.,Stats.Speed)) continue;
				Next = Here;
			}
			if (Next.Equals(Here,.05))
			{
				Mob->TravelSpeed = 0.f;
				Mob->Activity = uint8(HollowPose::Duty::Wait);
				continue;
			}
			Mob->DistanceLeft = NextDepth;
			Mob->Activity = uint8(HollowPose::Duty::Walk);
			Mob->SetActorLocationAndRotation(Next,FMath::RInterpConstantTo(Mob->GetActorRotation(),
				(Next-Here).GetSafeNormal2D().Rotation(),Step,320.f));
		}
	}
	if (!Remaining || !BastionHP)
	{
		if (!BastionHP)
			for (Fighter& Ally : Allies) if (Ally.Guard && Ally.Guard->bDirected) Ally.Ledger->ReleaseGuard();
		for (Fighter& Ally : Allies)
		{
			if (!Ally.Stats->Health)
			{
				Ally.Stats->Health = Ally.Stats->MaxHealth()/2;
				SetDown(Ally,false);
			}
			if (Ally.Guard)
			{
				// End outstanding wind-ups before the next road draw.
				Ally.Guard->ContactAt = 0.;
				Ally.Guard->Intended.Reset();
				Ally.Guard->ChallengedBy.Reset();
				Ally.Guard->FocusTarget = nullptr;
				Ally.Guard->EngageUntil = Ally.Guard->RetreatUntil = 0.;
				Ally.Guard->Opponent.Reset();
				Ally.Guard->bBraced = false;
				Ally.Guard->Stamina = 100.f;
			}
			else
			{
				Ally.Ledger->LeaderMove = FVector::ZeroVector;
				if (BastionHP) Ally.Ledger->Roster.Crowns += Endless::Reward(Wave);
			}
			++Ally.Ledger->Roster.Revision;
		}
		if (!BastionHP)
		{
			for (auto& Entry : Raiders) if (Entry.IsValid()) Entry->Destroy();
			Raiders.Reset();
			return;
		}
		Remaining = Endless::Count(++Wave);
		Spawned = 0;
		SpawnRoads.Reset();
		IncomingRoads.Reset();
		NextWaveAt = Clock()+60.;
		bPreparingWave = true;
		ForceNetUpdate();
	}
}
