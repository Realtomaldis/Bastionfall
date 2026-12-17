#include "Blackthorn/BlackthornSurvey.h"
#include "BastionfallCharacter.h"
#include "Blackthorn/VillageExchange.h"
#include "Blackthorn/EndlessRules.h"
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
	SpawnDelay = 25.f;
	Countdown = 25;
}

void ABlackthornSurvey::AdvanceSiege(float DeltaSeconds)
{
	// Resolve combat on the host. A lane runs from its thicket to the facing wall.
	SiegeClock += DeltaSeconds;
	if (SiegeClock < .05f) return;
	const float Step = FMath::Min(.15f, SiegeClock);
	SiegeClock -= Step;
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Roads[] = {FVector::ForwardVector, FVector::RightVector,
		-FVector::ForwardVector, -FVector::RightVector};
	if (SpawnRoads.IsEmpty())
	{
		for (int32& Last : LastArrival) Last = -1;
		Endless::Schedule(Wave, [](int Limit) { return FMath::RandHelper(Limit); },
			[this](int Road) { LastArrival[Road] = SpawnRoads.Add(Road); });
		IncomingRoads.Reset();
		for (int32 I=0; I<Endless::Fronts(Wave); ++I) IncomingRoads.Add(SpawnRoads[I]);
		ForceNetUpdate();
	}
	SpawnDelay -= Step;
	Countdown = Spawned ? 0 : FMath::Max(0, FMath::CeilToInt(SpawnDelay));
	// Random draws can select the same road twice. Leave room at its entrance.
	if (SpawnDelay <= 0 && Spawned < SpawnRoads.Num())
	{
		for (const auto& Entry : Raiders)
			if (Entry.IsValid() && Entry->Lane == SpawnRoads[Spawned] && Entry->DistanceLeft > 7230.)
				SpawnDelay = .1f;
	}
	if (SpawnDelay <= 0 && Spawned < SpawnRoads.Num() && Raiders.Num() < 32)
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
			Mob->RosterSlot = 1 + Spawned % 5;
			Mob->EnemyKind = Type;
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
		SpawnDelay = Spawned < Endless::Fronts(Wave) ? 3.5f : FMath::Max(.65f, 2.2f - Wave*.13f);
	}

	struct Fighter
	{
		AActor* Body;
		FVillageDefender* Stats;
		UVillageLedger* Ledger;
		AVillageGuard* Guard;
	};
	TArray<Fighter> Allies;
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		auto* PC = It->Get();
		auto* Book = PC ? PC->FindComponentByClass<UVillageLedger>() : nullptr;
		if (!Book || !PC->GetPawn()) continue;
		if (Book->Duel.Guard)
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
	Endless::Front Lines[4];
	for (int32 I=0; I<4; ++I) Lines[I].Pending = LastArrival[I] >= Spawned;
	for (const auto& Entry : Raiders)
	{
		const AVillageGuard* Mob = Entry.Get();
		if (!Mob || Mob->Life <= 0) continue;
		auto& Line = Lines[Mob->Lane];
		++Line.Living;
		Line.Nearest = FMath::Min(Line.Nearest,Mob->DistanceLeft);
		if (Mob->bArcher && Mob->Activity == uint8(HollowPose::Duty::Wait))
			Line.Caster = FMath::Min(Line.Caster,Mob->DistanceLeft);
	}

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
		Soldier->Lane = Home;
		if (!Soldier->bDown && (Lines[Home].Pending || Lines[Home].Living)) ++Lines[Home].Assigned;
	}
	for (const auto& Entry : Patrol)
	{
		AVillageGuard* Soldier = Entry.Get();
		if (!Soldier || Soldier->bDown) continue;
		const int32 Home = Soldier->Lane;
		const int32 Road = Endless::Support(Lines,Home);
		if (Road != Home) ++Lines[Road].Assigned;
		Soldier->Lane = Road;
	}
	for (const auto& Entry : Patrol)
	{
		AVillageGuard* Soldier = Entry.Get();
		if (!Soldier || Soldier->bDown) continue;
		const int32 Road = Soldier->Lane;
		auto& Line = Lines[Road];
		const auto Post = Endless::Formation(Line,Road,Soldier->bArcher);
		const FVector Out = Roads[Road];
		const FVector Goal = Out*Post.Depth + FVector(-Out.Y,Out.X,0)*Post.Across;
		if (Soldier->bForming && Soldier->LinePost.Equals(Goal)) continue;
		Soldier->bForming = true;
		Soldier->LinePost = Goal;
		Soldier->LineYaw = float(Out.Rotation().Yaw);
		Soldier->Route.clear();
		Soldier->Destination = INDEX_NONE;
		Soldier->PauseLeft = Soldier->Activity == uint8(HollowPose::Duty::Muster) ?
			FMath::Min(Soldier->PauseLeft,.55f) : 0.f;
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
		MulticastContact(FVector_NetQuantize(Point-Direction*18.),FVector_NetQuantizeNormal(Direction),
			uint8(Kind),Recipient);
	};
	auto PoseUnit = [Now](AVillageGuard* Unit, FVector Target, Action Act, double Recovery)
	{
		const FVector Approach = Target-Unit->GetActorLocation();
		Unit->StrikeLine = Line(FVector::DotProduct(Approach.GetSafeNormal2D(),Unit->GetActorRightVector()),
			Approach.GetSafeNormal().Z,Approach.Size());
		Unit->Impact = Target;
		Unit->FocusTarget = Act == Shot || Act == Cut || Act == ReturnCut ? Unit->Intended.Get() : nullptr;
		Unit->SetActorRotation(FRotator(0,(Target-Unit->GetActorLocation()).Rotation().Yaw,0));
		Unit->TravelSpeed = 0.f;
		Unit->Activity = uint8(HollowPose::Duty::Wait);
		Unit->AttackAt = Now + Recovery;
		Unit->HoldUntil = Now + .76;
		Unit->ExchangeStart = Now;
		Unit->Exchange = Act;
		++Unit->Swing;
		Unit->ForceNetUpdate();
	};
	auto Begin = [&](AVillageGuard* Unit, AActor* Intended, FVector Aim, AVillageGuard* Rival)
	{
		const bool Fire = Unit->bArcher && (!Rival || FVector::Dist(Unit->GetActorLocation(),Aim)>Reach);
		Unit->Intended = Intended;
		Unit->ContactAt = Now + (Fire ? HollowCombat::Arrival : Contact);
		const double Period = Unit->EnemyKind ? (Fire ? 1.8 : 1.35) : (Fire ? 1.12 : .98);
		const double Side = FVector::DotProduct((Aim-Unit->GetActorLocation()).GetSafeNormal2D(),Unit->GetActorRightVector());
		const bool bReturn = FMath::Abs(Side) > .24 ? Side < 0 : Unit->Swing%2 != 0;
		PoseUnit(Unit,Aim,Fire ? Shot : (bReturn ? ReturnCut : Cut),Period);
		if (!Rival || Fire || Rival->ContactAt || Rival->HoldUntil > Now || Rival->DefenceAt > Now) return;
		const FVector Incoming = (Unit->GetActorLocation()-Aim).GetSafeNormal2D();
		const double Facing = FVector::DotProduct(Incoming,Rival->GetActorForwardVector());
		const Action Reaction = Response(FMath::RandHelper(100),Rival->EnemyKind==3,Rival->bArcher,Facing);
		if (Reaction == Rest) return;
		Rival->ChallengedBy = Unit;
		Rival->DefenceAt = Now + 1.55;
		PoseUnit(Rival,Unit->GetActorLocation(),Reaction,.81);
	};
	auto Resolve = [Now,&ContactFX](AVillageGuard* Unit, AVillageGuard* Rival, int32 Base)
	{
		const Action Act = Action(Unit->Exchange);
		const bool bDuel = Act != Shot && Act != Counter && Rival->ChallengedBy.Get() == Unit &&
			Rival->ExchangeStart == Unit->ExchangeStart;
		const Action Defence = bDuel ? Action(Rival->Exchange) : Rest;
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
		return Damage(Base,Act,Defence);
	};
	auto SetDown = [](Fighter& Ally, bool bOut)
	{
		if (Ally.Guard)
		{
			Ally.Guard->ContactAt = 0.;
			Ally.Guard->ChallengedBy.Reset();
			Ally.Guard->Exchange = Rest;
			Ally.Guard->bDown = bOut;
			Ally.Guard->SetActorEnableCollision(!bOut);
		}
		else if (auto* Leader = Cast<ACharacter>(Ally.Body))
		{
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
		auto& Duel = Ally.Ledger->Duel;
		if (!Ally.Guard)
		{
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
		const auto Move = HollowMelee::Spec(Duel.Beat);
		const FVector Facing = CastChecked<APlayerController>(Ally.Ledger->GetOwner())->GetControlRotation().Vector().GetSafeNormal2D();
		double Best = !Ally.Guard ? Move.Reach : Member.ClassId && (!Landing || Ally.Guard->Exchange == Shot) ? 1250 : Reach+1;
		AVillageGuard* Victim = nullptr;
		for (auto& Entry : Raiders)
		{
			auto* Mob = Entry.Get();
			if (!Mob || Mob->Life <= 0 || Mob->DistanceLeft > 7070) continue;
			if (Landing && Ally.Guard->Intended.Get()!=Mob) continue;
			const double D = FVector::Dist(Ally.Body->GetActorLocation(), Mob->GetActorLocation());
			if (D > Best) continue;
			const FVector ToMob = (Mob->GetActorLocation()-Ally.Body->GetActorLocation()).GetSafeNormal2D();
			if (!Ally.Guard && !HollowCombat::InArc(D,FVector::DotProduct(Facing,ToMob),Move.Reach,Move.Cosine)) continue;
			if (Landing && Ally.Guard->Exchange != Shot &&
				FVector::DotProduct(Ally.Guard->GetActorForwardVector(),ToMob) < 0.) continue;
			if (Visible(Ally.Body,Mob)) { Best = D; Victim = Mob; }
		}
		if (!Victim)
		{
			if (!Ally.Guard) Duel.Miss(Now);
			continue;
		}
		if (Ally.Guard)
		{
			if (Landing) Victim->Life -= Resolve(Ally.Guard,Victim,Member.Power());
			else Begin(Ally.Guard,Victim,Victim->GetActorLocation(),Victim);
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
				Mob->SetLifeSpan(1.35f);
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
		double Best = Mob->ContactAt && Mob->Exchange != Shot && Mob->Intended.Get()!=this ?
			Reach : Stats.Reach;
		for (Fighter& Ally : Allies)
		{
			if (!Ally.Stats->Health || Mob->DistanceLeft > 7070) continue;
			const FVector Position = Ally.Body->GetActorLocation();
			const double D = FVector::Dist(Position, Mob->GetActorLocation());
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
			if (WallStrike && (!Ally.Guard || D > Best)) continue;
			if (Mob->ContactAt && !WallStrike && (Mob->Intended.Get() != Ally.Body || Now < Mob->ContactAt)) continue;
			if (Mob->ContactAt && !WallStrike && Mob->Exchange != Shot &&
				FVector::DotProduct(Mob->GetActorForwardVector(),Ally.Body->GetActorLocation()-Mob->GetActorLocation()) < 0.) continue;
			if (D <= Best && Visible(Mob,Ally.Body)) { Best = D; Target = &Ally; }
		}
		// Cancel the wall attack. Start a fresh wind-up before damaging a troop.
		if (WallStrike && (Target || Intercept > 0.))
		{
			Mob->ContactAt = 0.;
			Mob->Intended.Reset();
			Mob->AttackAt = Mob->HoldUntil;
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
			Mob->DistanceLeft += Advance;
			Mob->Activity = uint8(HollowPose::Duty::Walk);
			Mob->SetActorLocationAndRotation(Direction*Mob->DistanceLeft+FVector(0,0,106),Direction.Rotation());
			continue;
		}
		if (Mob->ContactAt || Target || AtWall)
		{
			if (!Mob->ContactAt)
			{
				if (Now < Mob->AttackAt) continue;
				Begin(Mob,Target ? Target->Body : static_cast<AActor*>(this),
					Target ? Target->Body->GetActorLocation() : Direction*Wall + FVector(0,0,110),
					Target ? Target->Guard : nullptr);
				continue;
			}
			if (Now < Mob->ContactAt) continue;
			Mob->ContactAt = 0.;
			// A dodged attack cannot transfer to another defender or the keep.
			if (!Target && Mob->Intended.Get() != this) continue;
			if (Target)
			{
				auto& Member = *Target->Stats;
				int32 Damage = FMath::Max(1, Stats.Damage - Member.Armour()/2);
				if (!Target->Guard)
				{
					const auto* PC = CastChecked<APlayerController>(Target->Ledger->GetOwner());
					const double Dot = FVector::DotProduct(PC->GetControlRotation().Vector().GetSafeNormal2D(),
						(Mob->GetActorLocation()-Target->Body->GetActorLocation()).GetSafeNormal2D());
					const int32 Defence = Target->Ledger->Duel.Defend(Now, Dot, Mob->bArcher);
					ContactFX(Mob,Target->Body->GetActorLocation(),Defence == 2 ? EHit::Parry :
						Defence ? EHit::Block : Mob->Exchange == Shot ? EHit::Hex :
						Mob->EnemyKind == 3 ? EHit::Heavy : Member.Gear ? EHit::Armour : EHit::Cut,nullptr);
					Target->Ledger->ClientMelee(Defence ? 4 + Defence : 7,0);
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
			// Queue behind the next enemy on this road, including stopped casters.
			Mob->TravelSpeed = FMath::Min(float(Stats.Speed), Mob->TravelSpeed +
				(Mob->EnemyKind == 3 ? 380.f : 950.f)*Step);
			double Travel = Mob->TravelSpeed * Step;
			for (auto& Other : Raiders)
				if (Other.IsValid() && Other->Lane == Mob->Lane && Other->DistanceLeft < Mob->DistanceLeft)
					Travel = FMath::Min(Travel, Mob->DistanceLeft - Other->DistanceLeft -
						HollowCombat::Spacing(Mob->EnemyKind == 3, Other->EnemyKind == 3));
			if (Travel <= 0) { Mob->TravelSpeed = 0.f; Mob->Activity = uint8(HollowPose::Duty::Wait); continue; }
			const double Previous = Mob->DistanceLeft;
			const double Drift = Endless::Weave(Previous-Travel,Mob->WeavePhase) -
				Endless::Weave(Previous,Mob->WeavePhase);
			Mob->DistanceLeft -= Travel*Travel/std::hypot(Travel,Drift);
			Mob->Activity = uint8(HollowPose::Duty::Walk);
			const FVector Next = Direction*Mob->DistanceLeft +
				FVector(-Direction.Y,Direction.X,0)*Endless::Weave(Mob->DistanceLeft,Mob->WeavePhase) +
				FVector(0,0,106+Endless::Height(Mob->Lane,Mob->DistanceLeft));
			Mob->SetActorLocationAndRotation(Next,(Next-Mob->GetActorLocation()).GetSafeNormal2D().Rotation());
		}
	}
	if (!Remaining || !BastionHP)
	{
		for (Fighter& Ally : Allies)
		{
			if (!Ally.Stats->Health)
			{
				Ally.Stats->Health = Ally.Stats->MaxHealth()/2;
				SetDown(Ally,false);
			}
			if (!Ally.Guard && BastionHP) Ally.Ledger->Roster.Crowns += Endless::Reward(Wave);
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
		SpawnDelay = 20.f;
	}
}
