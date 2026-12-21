#include "Blackthorn/VillageRoster.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Blackthorn/VillageLedger.h"
#include "Blackthorn/VillageGuard.h"
#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageHUD.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldTest, "Bastionfall.Field.Interface",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

class FFieldScreens : public IAutomationLatentCommand
{
	FFieldTest* Test;
	int32 Step = 0;
	int32 Frames = 0;
public:
	explicit FFieldScreens(FFieldTest* InTest) : Test(InTest) {}
	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const auto& Context : GEngine->GetWorldContexts())
			if (Context.WorldType==EWorldType::Game) World=Context.World();
		auto* PC=World ? World->GetFirstPlayerController() : nullptr;
		auto* Book=PC ? PC->FindComponentByClass<UVillageLedger>() : nullptr;
		auto* Map=Book ? Book->GetSurvey() : nullptr;
		auto* UI=PC ? Cast<AVillageHUD>(PC->GetHUD()) : nullptr;
		if (!Test->TestTrue(TEXT("Fresh Hollow game"),UI && Map && Map->Viewer.IsValid())) return true;
		if (!Frames)
		{
			switch (Step)
			{
			case 0:
				Test->TestTrue(TEXT("Paint and map loaded"),UI->Brush && UI->Chart && UI->Icons && UI->Arc && UI->Armoury);
				break;
			case 1: UI->HandleKey(TEXT("Endless")); break;
			case 2: Map->VillageKey(TEXT("Chart")); break;
			case 3: Map->VillageKey(TEXT("Kit")); break;
			case 4: Map->VillageKey(TEXT("Wheel")); break;
			case 5:
				Map->VillageKey(TEXT("Wheel"));
				Test->TestFalse(TEXT("Input restored"),UI->BlocksRun());
				Map->Overlook();
				break;
			case 6: UI->Open(EVillageSite::Barracks,*Book); break;
			case 7:
				UI->Open(EVillageSite::None,*Book);
				Map->Walk();
				Test->TestEqual(TEXT("Preparation stays silent"),UI->StartedWave,0);
				Test->TestTrue(TEXT("Both horn calls loaded"),UI->Recording(TEXT("WarHorn")) && UI->Recording(TEXT("WarHornFifth")));
				Test->TestEqual(TEXT("Solid for one second"),UI->WaveOpacity(1.),1.f);
				Test->TestEqual(TEXT("Half fade"),UI->WaveOpacity(1.75),.5f);
				Test->TestEqual(TEXT("Gone at 2.5s"),UI->WaveOpacity(2.5),0.f);
				Map->StartWave();
				break;
			case 8:
				Test->TestEqual(TEXT("First wave called"),UI->StartedWave,1);
				Map->Wave=5;
				break;
			case 9:
				Test->TestEqual(TEXT("Fifth wave called"),UI->StartedWave,5);
				Map->Remaining=0;
				Map->AdvanceSiege(.06f);
				Test->TestTrue(TEXT("One minute grace"),Map->bPreparingWave && FMath::IsNearlyEqual(Map->NextWaveAt-Map->Clock(),60.,.01));
				Map->VillageKey(TEXT("Confirm"));
				Test->TestFalse(TEXT("Enter skips grace"),Map->bPreparingWave);
				Map->Remaining=0;
				Map->AdvanceSiege(.06f);
				Map->NextWaveAt=Map->Clock()-.01;
				Map->AdvanceSiege(.06f);
				Test->TestFalse(TEXT("Deadline starts next wave"),Map->bPreparingWave);
				return true;
			}
			if (Step>=2 && Step<=4)
			{
				Test->TestTrue(TEXT("Overlay holds input"),UI->BlocksRun());
				const int Before=Map->Wave;
				Map->VillageKey(TEXT("Confirm"));
				Test->TestEqual(TEXT("No wave triggered"),Map->Wave,Before);
				const FName Names[]={TEXT("Chart"),TEXT("Kit"),TEXT("Wheel")};
				Map->VillageKey(Names[Step-2]);
			}
		}
		if (++Frames==15 && FParse::Param(FCommandLine::Get(),TEXT("FieldShots")))
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("FieldView%d.png"),Step),true,false);
		if (Frames>=24) { ++Step; Frames=0; }
		return false;
	}
};

bool FFieldTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FFieldScreens(this));
	return true;
}

// Run with -game in a fresh Blackthorn Hollow session.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBindingTransferTest, "Bastionfall.Binding.Transfer",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FBindingTransferTest::RunTest(const FString& Parameters)
{
	UWorld* World = nullptr;
	for (const auto& Context : GEngine->GetWorldContexts())
		if (Context.WorldType==EWorldType::Game) World = Context.World();
	auto* PC = World ? World->GetFirstPlayerController() : nullptr;
	auto* Book = PC ? PC->FindComponentByClass<UVillageLedger>() : nullptr;
	auto* Map = Book ? Book->GetSurvey() : nullptr;
	if (!Map || !PC->HasAuthority() || Book->Roster.Defenders.Num()!=1 || Map->Wave)
	{
		AddError(TEXT("Start a fresh Blackthorn Hollow host session"));
		return false;
	}
	auto* HUD = Cast<AVillageHUD>(PC->GetHUD());
	if (!TestNotNull(TEXT("Village HUD"),HUD)) return false;
	HUD->HandleKey(TEXT("EnterVillage"));
	Map->Overlook();
	const FVector Overhead = Map->Lens->GetComponentLocation();
	Book->ServerBind(-1);
	Book->ServerBind(99);
	TestEqual(TEXT("Unknown slots refused"),Book->BoundSlot,0);
	for (int32 ClassId : {0,1})
	{
		FVillageDefender Member;
		Member.ClassId = ClassId;
		Member.Health = 31;
		Member.Weapon = 2;
		auto* Unit = AVillageGuard::Muster(PC,Map,1,Member);
		if (!TestNotNull(TEXT("Live recruit"),Unit)) return false;
		Book->Roster.Defenders.Add(Member);
		Book->Recruits.SetNum(2);
		Book->Recruits[1] = Unit;
		Unit->SetOwner(nullptr);
		Book->ServerBind(1);
		TestEqual(TEXT("Foreign unit refused"),Book->BoundSlot,0);
		Unit->SetOwner(PC);
		Unit->bDown = true;
		Book->ServerBind(1);
		TestEqual(TEXT("Downed unit refused"),Book->BoundSlot,0);
		Unit->bDown = false;
		Unit->AttackAt = World->GetTimeSeconds()+3.;
		const double Recovery = Unit->AttackAt;
		Unit->LinePost = Unit->GetActorLocation()+FVector(150,0,0);
		Unit->bForming = true;
		const FVector Post = Unit->LinePost;
		Map->Chosen = 0;
		Map->VillageKey(TEXT("Next"));
		for (int32 Pass=0; Pass<3; ++Pass)
		{
			Map->VillageKey(TEXT("Interact"));
			Map->PositionCamera();
			Map->UpdateBinding(*Book,.3f);
			Book->PoseHands(false,false,.016f);
			TestTrue(TEXT("First person"),Map->Lens->GetComponentLocation().Equals(Unit->GetActorLocation()+FVector(0,0,57),.1));
			TestTrue(TEXT("Own body hidden"),PC->HiddenActors.Contains(Unit));
			TestTrue(TEXT("Direct control"),Unit->bDirected && Book->BoundSlot==1);
			Book->ServerSteer(1,FVector2D(1,1),FRotator::ZeroRotator,true,false);
			TestEqual(TEXT("Only infantry brace"),Unit->bBraced,ClassId==0);
			Book->ServerStrike(1,FRotator::ZeroRotator);
			TestEqual(TEXT("Recovery respected"),Unit->StrikeUntil,0.);
			Map->ToggleView();
			Map->PositionCamera();
			Map->UpdateBinding(*Book,.3f);
			TestTrue(TEXT("Command camera restored"),Map->Lens->GetComponentLocation().Equals(Overhead,.1));
			TestFalse(TEXT("Body visible again"),PC->HiddenActors.Contains(Unit));
			TestTrue(TEXT("AI restored"),!Unit->bDirected && Unit->Steering.IsZero());
			TestTrue(TEXT("Same guard and post"),Book->Recruits[1]==Unit && Post.Equals(Unit->LinePost));
			TestEqual(TEXT("Health retained"),Book->Roster.Defenders[1].Health,31);
			TestEqual(TEXT("Equipment retained"),int32(Unit->WeaponTier),2);
			TestEqual(TEXT("No cooldown reset"),Unit->AttackAt,Recovery);
		}
		Book->Roster.Defenders.Pop();
		Book->Recruits.Reset();
		Unit->Destroy();
	}
	TestTrue(TEXT("Leader delegated"),Book->bCommanding);
	for (int32 I=0; I<40; ++I) Map->ZoomIn();
	TestEqual(TEXT("Close command view"),Map->Distance,850.f);
	const int32 Revision = Book->Roster.Revision;
	const uint8 Yard = uint8(EVillageSite::Barracks);
	Book->ServerOrder(Yard,0,0,Revision);
	Book->ServerOrder(Yard,0,0,Revision);
	TestEqual(TEXT("One remote purchase despite replay"),Book->Roster.Defenders.Num(),2);
	Book->ServerOrder(Yard,1,0,Book->Roster.Revision);
	if (TestEqual(TEXT("Both classes recruited remotely"),Book->Roster.Defenders.Num(),3))
	{
		Book->ServerBind(1);
		Map->UpdateBinding(*Book,.3f);
		Book->ServerBind(99);
		TestEqual(TEXT("Bad switch retains control"),Book->BoundSlot,1);
		Map->VillageKey(TEXT("Next"));
		Map->UpdateBinding(*Book,.3f);
		TestTrue(TEXT("Switch to archer"),Book->BoundSlot==2 && Book->Recruits[2]->bDirected &&
			!Book->Recruits[1]->bDirected && !PC->HiddenActors.Contains(Book->Recruits[1].Get()));
		Map->ReleaseView();
		Map->UpdateBinding(*Book,.3f);
	}
	// A live target at sword distance exercises the same host logic as a wave.
	Map->StartEndless();
	TestTrue(TEXT("Siege ready"),Map->Wave>0);
	if (Map->Wave)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		auto* Foe = World->SpawnActor<AVillageGuard>(AVillageGuard::StaticClass(),
			PC->GetPawn()->GetActorLocation()+FVector(150,0,0),FRotator::ZeroRotator,Params);
		if (!TestNotNull(TEXT("Attacker"),Foe)) return false;
		Foe->SetActorEnableCollision(false);
		Foe->Life=100;
		Foe->EnemyKind=1;
		Foe->DistanceLeft=1500.;
		Foe->AttackAt=World->GetTimeSeconds()+5.;
		Map->Raiders.Add(Foe);
		Map->AdvanceSiege(.06f);
		TestTrue(TEXT("Delegated leader attacks"),Book->Duel.Pending);
		Map->Raiders.Reset();
		Foe->Destroy();
	}
	Map->Walk();
	TestFalse(TEXT("Leader returned"),Book->bCommanding);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBlackthornTradeTest, "Bastionfall.Village.Trades",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBlackthornTradeTest::RunTest(const FString& Parameters)
{
	using Site = EVillageSite;
	FVillageRoster Party;
	const FVillageRoster Other;
	auto Buy = [&Party](Site Counter, int32 Choice, int32 Slot = 0)
	{
		return Party.Purchase(Counter, Counter, Choice, Slot, Party.Revision) == nullptr;
	};

	TestFalse(TEXT("Castle is read-only"), Buy(Site::Castle, 0));
	TestFalse(TEXT("Missing service"), Buy(Site::None, 1));
	TestTrue(TEXT("Wrong counter"), Party.Purchase(Site::Food, Site::Chapel, 1, 0, 0) != nullptr);
	TestFalse(TEXT("Invalid slot"), Buy(Site::Food, 0, -1));
	TestFalse(TEXT("Invalid item"), Buy(Site::Barracks, 2));
	TestEqual(TEXT("No charge for refused orders"), Party.Crowns, 600);
	TestEqual(TEXT("No revision for refused orders"), Party.Revision, 0);

	const FVillageOffer Footman = Party.Quote(Site::Barracks, 0, 0);
	const FVillageOffer Archer = Party.Quote(Site::Barracks, 1, 0);
	TestEqual(TEXT("Footman health at muster"), Footman.Preview.Health, 100);
	TestEqual(TEXT("Footman armour"), Footman.Preview.Armour(), 6);
	TestEqual(TEXT("Archer power"), Archer.Preview.Power(), 14);
	TestEqual(TEXT("Stew shows actual capped health"), Party.Quote(Site::Food, 1, 0).Preview.Health, 100);
	TestEqual(TEXT("Locket preserves missing health"), Party.Quote(Site::Chapel, 0, 0).Preview.Health, 75);
	TestEqual(TEXT("Bonus applies to meals"), Party.Quote(Site::Chapel, 1, 0).Preview.Healing(1), 75);
	TestEqual(TEXT("Gear projection"), Party.Quote(Site::Smith, 1, 0).Preview.Armour(), 9);
	TestEqual(TEXT("Browsing costs nothing"), Party.Crowns, 600);
	TestEqual(TEXT("Browsing does not heal"), Party.Defenders[0].Health, 55);
	TestEqual(TEXT("Browsing cannot recruit"), Party.Defenders.Num(), 1);
	TestEqual(TEXT("Browsing leaves revision alone"), Party.Revision, 0);

	TestTrue(TEXT("Buy bread"), Buy(Site::Food, 0));
	TestTrue(TEXT("Replay rejected"), Party.Purchase(Site::Food, Site::Food, 0, 0, 0) != nullptr);
	TestEqual(TEXT("Healed once"), Party.Defenders[0].Health, 80);
	TestEqual(TEXT("Charged once"), Party.Crowns, 590);
	TestTrue(TEXT("Recruit Archer"), Buy(Site::Barracks, 1));
	TestTrue(TEXT("Recruit Footman"), Buy(Site::Barracks, 0));
	TestEqual(TEXT("Archer cost and Footman cost"), Party.Crowns, 340);
	TestEqual(TEXT("One new member per order"), Party.Defenders.Num(), 3);
	TestEqual(TEXT("Archer class"), Party.Defenders[1].ClassId, 1);
	TestEqual(TEXT("Archer matches preview"), Party.Defenders[1].Health, Archer.Preview.Health);
	TestFalse(TEXT("Full health"), Buy(Site::Food, 1, 1));

	TestTrue(TEXT("Equip Hearthstone"), Buy(Site::Chapel, 1));
	TestFalse(TEXT("Cannot stack duplicate charm"), Buy(Site::Chapel, 1));
	TestEqual(TEXT("Healing bonus"), Party.Defenders[0].Healing(0), 40);
	TestTrue(TEXT("Heal to cap"), Buy(Site::Food, 0));
	TestEqual(TEXT("Clamped health"), Party.Defenders[0].Health, 100);
	TestTrue(TEXT("Equip locket on Archer"), Buy(Site::Chapel, 0, 1));
	TestEqual(TEXT("Archer health"), Party.Defenders[1].Health, 100);
	TestEqual(TEXT("Original member unchanged"), Party.Defenders[0].MaxHealth(), 100);
	TestEqual(TEXT("No charge for duplicates or excess food"), Party.Crowns, 235);

	for (int32 Tier = 1; Tier <= FVillageRoster::MaxTier; ++Tier)
	{
		TestTrue(TEXT("Upgrade Archer weapon"), Buy(Site::Smith, 0, 1));
		TestEqual(TEXT("Archer power"), Party.Defenders[1].Power(), 14 + 2 * Tier);
	}
	TestFalse(TEXT("Weapon capped"), Buy(Site::Smith, 0, 1));
	TestEqual(TEXT("No fictional fourth tier"), Party.Quote(Site::Smith, 0, 1).Preview.Weapon, 3);
	TestEqual(TEXT("No price at max tier"), Party.Quote(Site::Smith, 0, 1).Price, 0);
	TestTrue(TEXT("Armour upgrade"), Buy(Site::Smith, 1, 2));
	TestEqual(TEXT("Armour changed"), Party.Defenders[2].Armour(), 9);
	TestEqual(TEXT("First Footman separate"), Party.Defenders[0].Armour(), 6);
	TestFalse(TEXT("Insufficient funds"), Buy(Site::Smith, 1, 2));
	TestEqual(TEXT("Can inspect unaffordable gear"), Party.Quote(Site::Smith, 1, 2).Preview.Gear, 2);
	TestEqual(TEXT("Price shortfall"), Party.Quote(Site::Smith, 1, 2).Shortfall, 45);
	TestEqual(TEXT("Owned charm takes precedence"), Party.Quote(Site::Chapel, 0, 1).Shortfall, 0);
	TestEqual(TEXT("Underfunded order did not charge"), Party.Crowns, 15);
	TestEqual(TEXT("Underfunded order did not grant"), Party.Defenders[2].Gear, 1);
	TestEqual(TEXT("Separate purse"), Other.Crowns, 600);
	TestEqual(TEXT("Separate defenders"), Other.Defenders.Num(), 1);

	FVillageRoster Full;
	Full.Crowns = 3000;
	TSet<FString> Names;
	for (int32 Slot = 1; Slot <= 30; ++Slot)
	{
		TestTrue(TEXT("Recruit beyond first page"), Full.Purchase(Site::Barracks, Site::Barracks, 0, 0, Full.Revision) == nullptr);
		Names.Add(FVillageRoster::Name(Slot));
	}
	TestEqual(TEXT("Distinct names"), Names.Num(), 30);
	TestEqual(TEXT("Leader and all recruits"), Full.Defenders.Num(), 31);
	TestEqual(TEXT("Each purchase charged once"), Full.Crowns, 0);
	TestTrue(TEXT("Still requires funds"), Full.Purchase(Site::Barracks, Site::Barracks, 0, 0, Full.Revision) != nullptr);
	return true;
}
#endif
