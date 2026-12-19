#include "Blackthorn/VillageRoster.h"

namespace
{
	constexpr FVillageClass Classes[] = {
		{TEXT("Footman"), 100, 100, 10, 6},
		{TEXT("Archer"), 150, 80, 14, 2}
	};
}

const FVillageClass& FVillageDefender::Definition() const
{
	return Classes[ClassId];
}

FString FVillageRoster::Name(int32 Slot)
{
	static constexpr const TCHAR* Names[] = {
		TEXT("Mara"), TEXT("Oswin"), TEXT("Elin"), TEXT("Bryn"), TEXT("Tove"), TEXT("Hale"),
		TEXT("Alden"), TEXT("Iris"), TEXT("Rowan"), TEXT("Nell"), TEXT("Edric")
	};
	constexpr int32 Pool = UE_ARRAY_COUNT(Names);
	if (Slot < Pool) return FString(Names[Slot]);
	// Keep Mara unique and number subsequent groups of recruits.
	return FString::Printf(TEXT("%s %d"), Names[1+(Slot-1)%(Pool-1)], 1+(Slot-1)/(Pool-1));
}

FVillageOffer FVillageRoster::Quote(EVillageSite Site, int32 Choice, int32 Slot) const
{
	FVillageOffer Offer{TEXT(""), 0, TEXT("Invalid order")};
	if (!Defenders.IsValidIndex(Slot) || (Choice != 0 && Choice != 1))
	{
		return Offer;
	}

	const FVillageDefender& Member = Defenders[Slot];
	switch (Site)
	{
	case EVillageSite::Barracks:
		Offer = {Classes[Choice].Name, Classes[Choice].Cost};
		Offer.Preview.ClassId = Choice;
		Offer.Preview.Health = Offer.Preview.MaxHealth();
		break;
	case EVillageSite::Food:
		Offer = Choice == 0 ? FVillageOffer{TEXT("Rye loaf"), 10} : FVillageOffer{TEXT("Hearth stew"), 20};
		Offer.Preview = Member;
		Offer.Preview.Health = FMath::Min(Member.MaxHealth(), Member.Health + Member.Healing(Choice));
		if (Member.Health >= Member.MaxHealth())
		{
			Offer.Blocked = TEXT("Full health");
		}
		break;
	case EVillageSite::Chapel:
		Offer = Choice == 0 ? FVillageOffer{TEXT("Iron locket"), 60} : FVillageOffer{TEXT("Hearthstone"), 35};
		Offer.Preview = Member;
		if (Choice == 0 ? Member.bLocket : Member.bHearthstone)
		{
			Offer.Blocked = TEXT("Equipped");
		}
		else if (Choice == 0)
		{
			Offer.Preview.bLocket = true;
			Offer.Preview.Health += Offer.Preview.MaxHealth() - Member.MaxHealth();
		}
		else
		{
			Offer.Preview.bHearthstone = true;
		}
		break;
	case EVillageSite::Smith:
		{
			const int32 Tier = Choice == 0 ? Member.Weapon : Member.Gear;
			Offer = {Choice == 0 ? TEXT("Weapon") : TEXT("Armour"), 40 + 20 * Tier};
			Offer.Preview = Member;
			if (Tier >= MaxTier)
			{
				Offer.Price = 0;
				Offer.Blocked = TEXT("Max tier");
			}
			else
			{
				++(Choice == 0 ? Offer.Preview.Weapon : Offer.Preview.Gear);
			}
			break;
		}
	default:
		return Offer;
	}
	if (!Offer.Blocked && Crowns < Offer.Price)
	{
		Offer.Blocked = TEXT("Need Crowns");
		Offer.Shortfall = Offer.Price - Crowns;
	}
	return Offer;
}

const TCHAR* FVillageRoster::Purchase(EVillageSite Nearby, EVillageSite Requested, int32 Choice, int32 Slot,
	int32 ExpectedRevision)
{
	if (Nearby == EVillageSite::None || Nearby != Requested)
	{
		return TEXT("Move closer to the counter");
	}
	if (Revision != ExpectedRevision)
	{
		return TEXT("Roster changed. Check your order.");
	}
	const FVillageOffer Offer = Quote(Requested, Choice, Slot);
	if (Offer.Blocked)
	{
		return Offer.Blocked;
	}

	if (Requested == EVillageSite::Barracks)
	{
		Defenders.AddDefaulted_GetRef() = Offer.Preview;
	}
	else
	{
		Defenders[Slot] = Offer.Preview;
	}
	Crowns -= Offer.Price;
	Spent += Offer.Price;
	++Revision;
	return nullptr;
}
