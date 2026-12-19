#include "Blackthorn/VillageRoster.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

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
