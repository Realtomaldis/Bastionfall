#include "Blackthorn/BlackthornSurvey.h"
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
	SpawnDelay -= Step;
	Countdown = Spawned ? 0 : FMath::Max(0, FMath::CeilToInt(SpawnDelay));
	if (SpawnDelay <= 0 && Spawned < Endless::Count(Wave) && Raiders.Num() < 32)
	{
		const int32 Lane = (Wave - 1 + Spawned) % 4;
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
			Mob->Life = Endless::Enemy(Type,Wave).Health;
			Mob->bArcher = Type == Endless::Wisp;
			Mob->bArmoured = Type == Endless::Warden;
			Mob->Activity = uint8(HollowPose::Duty::Walk);
			Raiders.Add(Mob);
			++Spawned;
		}
		SpawnDelay = FMath::Max(.65f, 2.2f - Wave*.13f);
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
		for (int32 I=0; I<Book->Roster.Defenders.Num(); ++I)
		{
			auto& Member = Book->Roster.Defenders[I];
			auto* Guard = I && Book->Recruits.IsValidIndex(I) ? Book->Recruits[I].Get() : nullptr;
			if (I && !IsValid(Guard)) continue;
			Allies.Add(Fighter{I ? static_cast<AActor*>(Guard) : PC->GetPawn(), &Member, Book, Guard});
		}
	}
	auto Visible = [&](AActor* A, AActor* B)
	{
		FCollisionQueryParams Query;
		Query.AddIgnoredActor(A);
		Query.AddIgnoredActor(B);
		return !GetWorld()->LineTraceTestByChannel(A->GetActorLocation(), B->GetActorLocation(), ECC_Visibility, Query);
	};
	auto Strike = [Now](AVillageGuard* Unit, FVector Target, double Period)
	{
		Unit->Impact = Target;
		Unit->SetActorRotation(FRotator(0,(Target-Unit->GetActorLocation()).Rotation().Yaw,0));
		Unit->Activity = uint8(HollowPose::Duty::Watch);
		Unit->AttackAt = Now + Period;
		++Unit->Swing;
	};
	auto SetDown = [](Fighter& Ally, bool bOut)
	{
		if (Ally.Guard)
		{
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
				if (Duel.Press(Now)) Ally.Ledger->ClientMelee(Duel.Beat);
			}
			if (!Duel.Contact(Now)) continue;
		}
		else if (Ally.Guard->AttackAt > Now) continue;
		const auto Move = HollowMelee::Spec(Duel.Beat);
		const FVector Facing = CastChecked<APlayerController>(Ally.Ledger->GetOwner())->GetControlRotation().Vector().GetSafeNormal2D();
		double Best = !Ally.Guard ? Move.Reach : Member.ClassId ? 1250 : 225;
		AVillageGuard* Victim = nullptr;
		for (auto& Entry : Raiders)
		{
			auto* Mob = Entry.Get();
			if (!Mob || Mob->Life <= 0 || Mob->DistanceLeft > 7070) continue;
			const double D = FVector::Dist(Ally.Body->GetActorLocation(), Mob->GetActorLocation());
			if (!Ally.Guard && FVector::DotProduct(Facing,
				(Mob->GetActorLocation()-Ally.Body->GetActorLocation()).GetSafeNormal2D()) < Move.Cosine) continue;
			if (D < Best && Visible(Ally.Body,Mob)) { Best = D; Victim = Mob; }
		}
		if (!Victim) continue;
		Victim->Life -= Member.Power() * (Ally.Guard ? 1 : Move.Power);
		if (Ally.Guard) Strike(Ally.Guard, Victim->GetActorLocation(), .92);
		else
		{
			Ally.Ledger->ClientMelee(4);
			if (Duel.Beat == 3)
			{
				Victim->ContactAt = 0.;
				Victim->AttackAt = FMath::Max(Victim->AttackAt, Now+.65);
			}
		}
	}

	for (int32 I=Raiders.Num()-1; I>=0; --I)
	{
		auto* Mob = Raiders[I].Get();
		if (!Mob || Mob->Life <= 0)
		{
			if (Mob) Mob->Destroy();
			Raiders.RemoveAtSwap(I);
			--Remaining;
			continue;
		}
		const auto Stats = Endless::Enemy(Mob->EnemyKind,Wave);
		const FVector Direction = Roads[Mob->Lane];
		const double Wall = Mob->Lane == 0 ? 280. : 780.;
		Fighter* Target = nullptr;
		double Best = Stats.Reach;
		for (Fighter& Ally : Allies)
		{
			if (!Ally.Stats->Health || Mob->DistanceLeft > 7070) continue;
			if (Mob->ContactAt && Mob->Intended.Get() != Ally.Body) continue;
			const double D = FVector::Dist(Ally.Body->GetActorLocation(), Mob->GetActorLocation());
			if (D <= Best && Visible(Mob,Ally.Body)) { Best = D; Target = &Ally; }
		}
		if (Mob->ContactAt || Target || Mob->DistanceLeft <= Wall + Stats.Reach)
		{
			if (!Mob->ContactAt)
			{
				if (Now < Mob->AttackAt) continue;
				Mob->Intended = Target ? Target->Body : static_cast<AActor*>(this);
				Mob->ContactAt = Now + (Mob->bArcher ? .46 : .32);
				Strike(Mob, Target ? Target->Body->GetActorLocation() : Direction*Wall + FVector(0,0,110),
					Mob->bArcher ? 1.8 : 1.35);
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
					if (Defence) Target->Ledger->ClientMelee(4 + Defence);
					if (Defence == 2)
					{
						Mob->AttackAt = Now + 2.3;
						continue;
					}
					if (Defence) Damage = FMath::Max(1,Damage/4);
				}
				Member.Health = FMath::Max(0, Member.Health - Damage);
				++Target->Ledger->Roster.Revision;
				if (!Member.Health)
				{
					SetDown(*Target,true);
					if (!Target->Guard)
					{
						Target->Ledger->Duel = {};
						Target->Ledger->RecoverAt = Now + 7.;
					}
				}
			}
			else BastionHP = FMath::Max(0,BastionHP - Stats.Damage);
		}
		else
		{
			// Queue behind the next enemy on this road, including stopped casters.
			double Travel = Stats.Speed * Step;
			for (auto& Other : Raiders)
				if (Other.IsValid() && Other->Lane == Mob->Lane && Other->DistanceLeft < Mob->DistanceLeft)
					Travel = FMath::Min(Travel, Mob->DistanceLeft - Other->DistanceLeft - 112.);
			if (Travel <= 0) { Mob->Activity = uint8(HollowPose::Duty::Wait); continue; }
			Mob->DistanceLeft -= Travel;
			Mob->Activity = uint8(HollowPose::Duty::Walk);
			Mob->SetActorLocationAndRotation(Direction*Mob->DistanceLeft +
				FVector(0,0,106+Endless::Height(Mob->Lane,Mob->DistanceLeft)), (-Direction).Rotation());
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
			if (!Ally.Guard && BastionHP) Ally.Ledger->Roster.Crowns += 75;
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
		SpawnDelay = 14;
	}
}
