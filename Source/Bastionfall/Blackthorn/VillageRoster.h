#pragma once

#include "CoreMinimal.h"
#include "VillageRoster.generated.h"

enum class EVillageSite : uint8
{
	Castle, Barracks, Food, Chapel, Smith, None
};

struct FVillageClass
{
	const TCHAR* Name;
	int32 Cost;
	int32 Health;
	int32 Power;
	int32 Armour;
};

USTRUCT()
struct FVillageDefender
{
	GENERATED_BODY()

	UPROPERTY()
	int32 ClassId = 0;

	UPROPERTY()
	int32 Health = 55;

	UPROPERTY()
	int32 Weapon = 0;

	UPROPERTY()
	int32 Gear = 0;

	UPROPERTY()
	bool bLocket = false;

	UPROPERTY()
	bool bHearthstone = false;

	const FVillageClass& Definition() const;
	int32 MaxHealth() const { return Definition().Health + (bLocket ? 20 : 0); }
	int32 Power() const { return Definition().Power + 2 * Weapon; }
	int32 Armour() const { return Definition().Armour + 3 * Gear; }
	int32 Healing(int32 Choice) const { return (Choice == 0 ? 25 : 60) + (bHearthstone ? 15 : 0); }
};

/** The same projection drives comparison cards and the validated host purchase. */
struct FVillageOffer
{
	const TCHAR* Label;
	int32 Price;
	const TCHAR* Blocked = nullptr;
	FVillageDefender Preview{};
	int32 Shortfall = 0;
};

/** One play session, owned by one controller. Slots are append-only identity keys. */
USTRUCT()
struct FVillageRoster
{
	GENERATED_BODY()

	static constexpr int32 StartingCrowns = 600;
	static constexpr int32 Capacity = 11;
	static constexpr int32 MaxTier = 3;
	static const TCHAR* Name(int32 Slot);

	FVillageRoster() { Defenders.AddDefaulted(); }

	UPROPERTY()
	TArray<FVillageDefender> Defenders;

	UPROPERTY()
	int32 Crowns = StartingCrowns;

	UPROPERTY()
	int32 Spent = 0;

	UPROPERTY()
	int32 Revision = 0;

	FVillageOffer Quote(EVillageSite Site, int32 Choice, int32 Slot) const;
	/** Returns a refusal, or null on success. Replaying the same request cannot charge twice. */
	const TCHAR* Purchase(EVillageSite Nearby, EVillageSite Requested, int32 Choice, int32 Slot, int32 ExpectedRevision);
};
