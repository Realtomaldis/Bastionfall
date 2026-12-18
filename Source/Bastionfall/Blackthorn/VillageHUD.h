#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Blackthorn/VillageRoster.h"
#include "VillageHUD.generated.h"

class ABlackthornSurvey;
class UVillageLedger;
class UTexture2D;
class USoundWave;
class UAudioComponent;
class UFont;

/** Local interface for service maps. Only the ledger can issue a purchase on the host. */
UCLASS()
class AVillageHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void DrawHUD() override;
	void HandleKey(FName Action);
	bool BlocksRun() const { return ShowingTitle() || bMenuInput; }
	void Cue(FName Sound, float Volume = .55f);
	void Threat(FVector Origin, double Remaining, bool bSpell);
	void ConfirmContact(int32 Kind, float Bearing);
	void TroopCue(FName Sound, FVector Origin);
	bool ShowingTitle() const { return Page != EPage::Village; }

private:
	enum class EPage : uint8 { Title, Guide, Credits, Village };
	struct FControl
	{
		FName Action;
		float X, Y, W, H;
		bool Contains(float PX, float PY) const { return PX >= X && PY >= Y && PX < X + W && PY < Y + H; }
	};

	void SetMenuInput(bool bEnable);
	void Open(EVillageSite Site, UVillageLedger& Ledger);
	void TitleKey(FName Action);
	bool Mouse(float& X, float& Y) const;
	bool Control(FName Action, float X, float Y, float W, float H);
	void DrawTitle(const ABlackthornSurvey& Map);
	void DrawForecast(const ABlackthornSurvey& Map, float Y);
	void DrawGuide(const ABlackthornSurvey& Map, const UVillageLedger& Ledger, EVillageSite Nearby);
	void DrawPanel(const ABlackthornSurvey& Map, const UVillageLedger& Ledger);
	void DrawOffer(const ABlackthornSurvey& Map, const FVillageRoster& Roster, int32 Index);
	void DrawCastle(const ABlackthornSurvey& Map, const UVillageLedger& Ledger);
	void Stats(const FVillageDefender& Member, float X, float Y);
	void Price(int32 Amount, float X, float Y);
	void Portrait(int32 ClassId, float X, float Y, float Size);
	void Icon(int32 Index, float X, float Y, float Size);
	void Trim(float X, float Y, float W, float H, int32 U, int32 V, int32 Width, int32 Height, FLinearColor Tint);
	void Frame(float X, float Y, float W, float H, FLinearColor Fill, FLinearColor Border, float Radius = 11.f);
	void Button(FName Action, const FString& Text, float X, float Y, float W, bool bActive, bool bEnabled = true);
	void Label(const FString& Text, float X, float Y, float Size, FLinearColor Colour, float MaxWidth,
		bool bCentre = false, bool bHeading = false);

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Cover;
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Icons;
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Ornament;
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Footman;
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Archer;
	UPROPERTY(Transient)
	TObjectPtr<UFont> Heading;
	UPROPERTY(Transient)
	TObjectPtr<UFont> Body;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<USoundWave>> Sounds;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Score;
	USoundWave* Recording(FName Sound);
	void UpdateScore(const ABlackthornSurvey& Map);
	FName Playing;
	FVector ThreatOrigin = FVector::ZeroVector;
	double ThreatEnd = -10.;
	double ConfirmAt = -10.;
	int32 Confirmation = 0;
	bool bArcane = false;
	double NextStep = 0., ResetVoices = 0.;
	int32 Voices = 0;
	int32 LastLeaderHealth = INDEX_NONE;
	double HurtAt = -10.;
	double DamageCueAt = -10.;
	float DamageBearing = 0.f;
	int32 LastHP = INDEX_NONE;
	int32 AnnouncedWave = 0;
	double NextCrack = 0.;
	float Unit = 1.f;
	float Left = 0.f;
	float Top = 0.f;
	float CursorX = -1.f;
	float CursorY = -1.f;
	TArray<FControl> Controls;
	EPage Page = EPage::Title;
	int32 MenuIndex = 0;
	bool bEntered = false;
	bool bMenuInput = false;
	int32 Slot = 0;
	int32 Choice = 0;
	int32 ShownRevision = INDEX_NONE;
	EVillageSite InsideSite = EVillageSite::None;
	EVillageSite OpenSite = EVillageSite::None;
	EVillageSite Destination = EVillageSite::None;
};
