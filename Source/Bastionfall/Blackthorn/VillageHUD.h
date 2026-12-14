#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Blackthorn/VillageRoster.h"
#include "VillageHUD.generated.h"

class ABlackthornSurvey;
class UVillageLedger;

/** Keyboard-first service panel for the walk. Leave the comparison views clear. */
UCLASS()
class AVillageHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	void HandleKey(FName Action);

private:
	void DrawGuide(const ABlackthornSurvey& Map, EVillageSite Nearby);
	void DrawPanel(const ABlackthornSurvey& Map, const UVillageLedger& Ledger);
	void Panel(float X, float Y, float W, float H, FLinearColor Colour);
	void Label(const FString& Text, float X, float Y, float Size, FLinearColor Colour, float MaxWidth);
	float Unit = 1.f;
	float Left = 0.f;
	float Top = 0.f;
	int32 Slot = 0;
	EVillageSite InsideSite = EVillageSite::None;
	EVillageSite OpenSite = EVillageSite::None;
	EVillageSite Destination = EVillageSite::None;
};
