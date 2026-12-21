#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "Blackthorn/VillagePaths.h"
#include "Blackthorn/VillageCombat.h"
#include "Engine/NetSerialization.h"
#include "Blackthorn/CompanyAnimInstance.h"
#include "Blackthorn/BlackthornSkin.h"
#include "Blackthorn/ResidentLife.h"
#include "BlackthornSurvey.generated.h"

class ABastionfallCharacter;
class UCameraComponent;
class UDirectionalLightComponent;
class UEnhancedInputComponent;
class UExponentialHeightFogComponent;
class UInputAction;
class UInputMappingContext;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class USkeletalMesh;
class USkyLightComponent;
class UPointLightComponent;
class AVillageGuard;
class ABlackthornSurvey;

/** A movable editing unit, e.g. the slate on the cottage. Instances are saved in the level. */
UCLASS()
class BASTIONFALL_API ABlackthornBatch : public AActor
{
	GENERATED_BODY()

public:
	ABlackthornBatch();

#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, Category="Hollow")
	static bool BakeFootmanMotion(UAnimSequence* InputClip, UAnimSequence* OutputClip);

	UFUNCTION(BlueprintCallable, Category="Hollow")
	static UFootmanLoadout* AssembleLocalCompany(USkeletalMesh* BodyMesh, USkeletalMesh* SwordMesh,
		USkeletalMesh* ShieldMesh, const TArray<UAnimSequence*>& Takes, const FString& Folder, const FString& LoadoutRole);

	UFUNCTION(BlueprintCallable, Category="Hollow")
	static bool BakeCompany(ABlackthornSurvey* MapActor, USkeletalMesh* Model, const TArray<UAnimSequence*>& Takes,
		const FString& Folder, const FString& CompanyRole);

	/** Bake one reusable, non-colliding shape from the Hollow authoring tools. */
	UFUNCTION(BlueprintCallable, Category="Hollow")
	static UStaticMesh* BakeShape(const FString& PackagePath, const TArray<FVector>& Points,
		const TArray<int32>& Indices, const TArray<FLinearColor>& Colours);
#endif

	/** Placements describe world-space centres and full extents in centimetres. */
	UFUNCTION(BlueprintCallable, Category="Hollow")
	int32 Populate(UStaticMesh* Shape, UMaterialInterface* Surface, const TArray<FTransform>& Placements, bool bSolid);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hollow")
	TObjectPtr<UInstancedStaticMeshComponent> Pieces;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hollow")
	bool bRainSensitive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hollow")
	bool bScaleGuide = false;

	UPROPERTY(EditAnywhere, Category="Hollow")
	int32 CullMetres = 0;

	UPROPERTY(EditAnywhere, Category="Hollow")
	FName Motion;

	UPROPERTY(EditAnywhere, Category="Hollow")
	FName DoorSite;

	UPROPERTY(EditAnywhere, Category="Hollow")
	int32 HingeSide = 0;

	int32 DoorBit = 0;
	float Opening = 0.f;
};

/** Local M1 walkthrough. Only active in maps containing this actor. */
UCLASS()
class BASTIONFALL_API ABlackthornSurvey : public AActor
{
	GENERATED_BODY()

public:
	ABlackthornSurvey();
	bool IsFirstLight() const { return ActorHasTag(TEXT("FirstLight")); }
	UPROPERTY(VisibleAnywhere, Category="Village")
	TMap<FName, FCompanyAppearance> Company;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, Category="Village")
	TMap<FName, FVector> DoorInwards;

	UPROPERTY(EditAnywhere, Category="Village")
	TMap<FName, FVector> HomeEntries;

	UPROPERTY(EditAnywhere, Category="Village")
	TArray<FVector> ResidentCells;

	UPROPERTY(EditAnywhere, Category="Village")
	bool bLivingVillage = false;

	UPROPERTY(EditAnywhere, Category="Village", meta=(ClampMin="1", ClampMax="1440"))
	float DayMinutes = 12.f;

	UPROPERTY(EditAnywhere, Category="Village", meta=(ClampMin="0", ClampMax="24"))
	float StartHour = 17.f;

	UPROPERTY(EditAnywhere, Category="Village")
	TObjectPtr<UMaterialInterface> UniformMaterial;

	UPROPERTY(EditAnywhere, Category="Village")
	TObjectPtr<UMaterialInterface> HarnessMaterial;

	UPROPERTY(EditAnywhere, Category="Village")
	TObjectPtr<UMaterialInterface> RaiderMaterial;

	UPROPERTY(EditAnywhere, Category="Village")
	TObjectPtr<USkeletalMesh> TroopSkin;
	UPROPERTY(EditAnywhere, Category="Village")
	TObjectPtr<USkeletalMesh> LeaderSkin;
	UPROPERTY(EditAnywhere, Category="Village")
	TObjectPtr<USkeletalMesh> ArmSkin;

	UPROPERTY(EditAnywhere, Category="Village")
	TArray<FLinearColor> UniformColours;

	UPROPERTY(EditAnywhere, Category="Village")
	bool bEndlessReady = false;
	UPROPERTY(Replicated)
	int32 Wave = 0;
	UPROPERTY(Replicated)
	int32 BastionHP = 500;
	UPROPERTY(Replicated)
	int32 Remaining = 0;
	UPROPERTY(Replicated)
	bool bPreparingWave = false;
	UPROPERTY(Replicated)
	double NextWaveAt = 0.;
	UPROPERTY(Replicated)
	TArray<int32> IncomingRoads;
	void StartEndless();
	void StartWave();
	void AdvanceSiege(float DeltaSeconds);

	// Host-only list. Avoid a world actor search per guard per frame.
	TArray<TWeakObjectPtr<AVillageGuard>> Patrol;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survey")
	FVector NorthView;

	/** Opt in per level. Earlier saves keep their daylight setup. */
	UPROPERTY(EditAnywhere, Category="Survey")
	bool bDuskLighting = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survey")
	FVector GateView;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survey")
	FVector OverviewView = FVector(7015.4, 0, 15045);

	UPROPERTY(EditAnywhere, Category="Survey", meta=(ClampMin="45", ClampMax="120"))
	float HorizontalFov = 84.f;

	UPROPERTY(EditAnywhere, Category="Survey", meta=(ClampMin="4400"))
	float MaxDistance = 20000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survey")
	TObjectPtr<UMaterialInterface> RainMaterial;

	UPROPERTY(EditAnywhere, Category="Survey")
	TMap<FName, FKey> ReviewKeys;

	UPROPERTY(EditAnywhere, Category="Survey", meta=(ClampMin="0.1"))
	float TransitionSeconds = 4.f;

	/** World-space counter positions in cm. Older walkthroughs have no services. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Survey")
	TMap<FName, FVector> ServicePoints;

	/** Generated together with the scenery. XYZ in cm, including paving height. */
	UPROPERTY(EditAnywhere, Category="Patrol")
	TArray<FVector> WalkCells;

	UPROPERTY(EditAnywhere, Category="Patrol")
	TArray<FVector> MusterPoints;

	UPROPERTY(EditAnywhere, Category="Patrol")
	TMap<FName, FVector> PatrolPosts;

	UPROPERTY(EditAnywhere, Category="Patrol")
	TArray<TObjectPtr<UMaterialInterface>> TroopMaterials;

	UPROPERTY(EditAnywhere, Category="Patrol")
	TArray<TObjectPtr<UStaticMesh>> TroopShapes;

	FVector ViewLocation() const;
	int32 MinuteOfDay() const;
	bool InCommandView() const { return bOrbit; }
	uint8 CurrentWeather() const { return bLivingVillage ? WeatherId : (bStorm ? 4 : 0); }
	float KitWetness() const { return Wetness; }
	bool IsRaining() const { return bStorm; }
	const HollowPaths::Streets& GetStreets() const { return Streets; }

	// Local effects share one bounded fragment budget. Only contact events cross the network.
	void Scatter(FVector Point, FVector Direction, HollowCombat::Impact Hit);
	void Streak(FVector A, FVector B, float Width, FLinearColor Colour, float Seconds);
private:
	// Local civilian presentation only. These never enter the defender roster.
	UPROPERTY(Transient)
	TArray<FBlackthornSkin> Residents;
	TArray<FTransform> ResidentStands;
	void PlaceResidents();
	HollowResidents::Village CivilLife;
	UPROPERTY(Replicated)
	TArray<FVector_NetQuantize10> CivilPositions;
	struct FCivilMotion
	{
		double Phase = 0., Speed = 0., Greeting = 0.;
	};
	TArray<FCivilMotion> CivilMotion;
	void PoseResidents(double Seconds, float DeltaSeconds);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastContact(FVector_NetQuantize Point, FVector_NetQuantizeNormal Direction,
		uint8 Kind, AVillageGuard* Recipient);
	void UpdateMarks(float DeltaSeconds);
	struct FMark
	{
		FVector Position, Velocity, Axis;
		FLinearColor Colour;
		float Width, Length, Age, Duration, Gravity;
		bool bHighlight = false;
		bool bGroundDust = false;
	};
	TArray<FMark> Marks;
	FRandomStream FragmentRandom{7319};
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Fragments;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> DustPuffs;
	int32 UploadedMarks = 0;
	int32 UploadedDust = 0;
	friend class AVillageGuard;
	friend class AVillageHUD;
	friend class FBindingTransferTest;
	friend class FFieldScreens;
	TArray<TWeakObjectPtr<AVillageGuard>> Raiders;
	TArray<TWeakObjectPtr<AVillageGuard>> FallenRaiders;
	float SiegeClock = 0.f;
	float SpawnDelay = 0.f;
	int32 Spawned = 0;
	TArray<int32> SpawnRoads;
	int32 LastArrival[4] = {};
	HollowPaths::Streets Streets;
	void RegisterVisitors();
	void VillageKey(FName Name);
	bool ShowingTitle() const;
	float VisitorCheck = 0.f;
	virtual void BeginPlay() override;
	void AttachControls(APlayerController* Player, ABastionfallCharacter* Walker);
	void Inspect();
	void Walk();
	void Overlook();
	void FrameNorth();
	void FrameGate();
	void ToggleView();
	void ToggleStorm();
	void SkipTime();
	void NextWeather();
	void ChangeWeather(uint8 Id);
	void UpdateDoors(float DeltaSeconds);
	void UpdateVillage(float DeltaSeconds);
	double Clock() const;
	void SetWetness(float Value);
	bool UnderRoof(const FVector& Location) const;

	UPROPERTY(Replicated)
	int32 OpenDoors = 0;
	UPROPERTY(Replicated)
	uint8 WeatherId = 0;
	UPROPERTY(Replicated)
	float EventTime = 0.f;
	UPROPERTY(Replicated)
	FVector4 WeatherFrom = FVector4(0., .009, 0., .23);
	UPROPERTY(Replicated)
	float HourOffset = 0.f;
	float EventLeft = 36.f;
	float DoorCheck = 0.f;
	float LightCheck = 0.f;
	float SkyCheck = 0.f;
	float RainAmount = 0.f;
	TArray<TWeakObjectPtr<ABlackthornBatch>> Doors;
	TArray<TWeakObjectPtr<UPointLightComponent>> Lanterns;
	TArray<float> LampPower;
	TMap<FName, TArray<TWeakObjectPtr<UMaterialInstanceDynamic>>> Animated;
	void ToggleGuide();
	void ZoomIn();
	void ZoomOut();
	void PositionCamera();
	void ApplyLighting();
	void BlendWeather();
	void UpdateWeather(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category="Survey")
	TObjectPtr<UCameraComponent> Lens;

	UPROPERTY(VisibleAnywhere, Category="Survey")
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY(VisibleAnywhere, Category="Survey")
	TObjectPtr<USkyLightComponent> Fill;

	UPROPERTY(VisibleAnywhere, Category="Survey")
	TObjectPtr<UExponentialHeightFogComponent> Mist;

	UPROPERTY(VisibleAnywhere, Category="Survey")
	TObjectPtr<UInstancedStaticMeshComponent> Rain;

	UPROPERTY(Transient)
	TObjectPtr<UEnhancedInputComponent> Controls;
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Keys;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> WetSurfaces;
	UPROPERTY(Transient)
	TArray<TObjectPtr<ABlackthornBatch>> Guides;

	TWeakObjectPtr<APlayerController> Viewer;
	TWeakObjectPtr<ABastionfallCharacter> Character;
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UInputAction>> Held;
	FVector Focus = FVector::ZeroVector;
	float Pitch = -65.f;
	float Yaw = 180.f;
	float Distance = 16600.f;
	float Wetness = 0.f;
	float Fall = 0.f;
	bool bOrbit = false;
	friend class UVillageLedger;
	int32 Chosen = 0;
	int32 Riding = 0;
	FRotator BindingLook = FRotator::ZeroRotator;
	float Dive = 0.f;
	float SendIn = 0.f;
	FVector EyePoint = FVector::ZeroVector;
	TWeakObjectPtr<AVillageGuard> HiddenGuard;
	bool ReleaseView();
	void UpdateBinding(class UVillageLedger& Book, float Seconds);
	void CommandCursor(bool bShow);
	bool bStorm = false;
	bool bGuideVisible = false;
};
