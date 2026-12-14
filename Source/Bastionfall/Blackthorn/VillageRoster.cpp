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

const TCHAR* FVillageRoster::Name(int32 Slot)
{
	static constexpr const TCHAR* Names[] = {
		TEXT("Mara"), TEXT("Oswin"), TEXT("Elin"), TEXT("Bryn"), TEXT("Tove"), TEXT("Hale")
	};
	static_assert(UE_ARRAY_COUNT(Names) == Capacity);
	return Names[Slot];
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
		if (Defenders.Num() >= Capacity)
		{
			Offer.Blocked = TEXT("Roster full");
		}
		break;
	case EVillageSite::Food:
		Offer = Choice == 0 ? FVillageOffer{TEXT("Rye loaf"), 10} : FVillageOffer{TEXT("Hearth stew"), 20};
		if (Member.Health >= Member.MaxHealth())
		{
			Offer.Blocked = TEXT("Full health");
		}
		break;
	case EVillageSite::Chapel:
		Offer = Choice == 0 ? FVillageOffer{TEXT("Iron locket"), 60} : FVillageOffer{TEXT("Hearthstone"), 35};
		if (Choice == 0 ? Member.bLocket : Member.bHearthstone)
		{
			Offer.Blocked = TEXT("Equipped");
		}
		break;
	case EVillageSite::Smith:
		{
			const int32 Tier = Choice == 0 ? Member.Weapon : Member.Gear;
			Offer = {Choice == 0 ? TEXT("Weapon") : TEXT("Armour"), 40 + 20 * Tier};
			if (Tier >= MaxTier)
			{
				Offer.Blocked = TEXT("Max tier");
			}
			break;
		}
	default:
		return Offer;
	}
	if (!Offer.Blocked && Crowns < Offer.Price)
	{
		Offer.Blocked = TEXT("Need Crowns");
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
		FVillageDefender& Recruit = Defenders.AddDefaulted_GetRef();
		Recruit.ClassId = Choice;
		Recruit.Health = Recruit.MaxHealth();
	}
	else
	{
		FVillageDefender& Member = Defenders[Slot];
		switch (Requested)
		{
		case EVillageSite::Food:
			Member.Health = FMath::Min(Member.MaxHealth(), Member.Health + Member.Healing(Choice));
			break;
		case EVillageSite::Chapel:
			if (Choice == 0)
			{
				Member.bLocket = true;
				Member.Health += 20;
			}
			else
			{
				Member.bHearthstone = true;
			}
			break;
		case EVillageSite::Smith:
			++(Choice == 0 ? Member.Weapon : Member.Gear);
			break;
		default:
			return TEXT("No purchases here");
		}
	}
	Crowns -= Offer.Price;
	++Revision;
	return nullptr;
}
