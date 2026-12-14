#include "Blackthorn/BlackthornSurvey.h"

#include "BastionfallCharacter.h"
#include "Blackthorn/VillageHUD.h"
#include "Blackthorn/VillageLedger.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ABlackthornBatch::ABlackthornBatch()
{
	Pieces = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Pieces"));
	SetRootComponent(Pieces);
	Pieces->SetMobility(EComponentMobility::Static);
}

int32 ABlackthornBatch::Populate(UStaticMesh* Shape, UMaterialInterface* Surface,
	const TArray<FTransform>& Placements, bool bSolid)
{
	if (!Shape || !Surface || Pieces->GetInstanceCount() != 0)
	{
		return 0;
	}
	// Use actual engine bounds, including any offset between mesh centre and pivot.
	const FBox Bounds = Shape->GetBoundingBox();
	const FVector Dimensions = Bounds.GetSize();
	if (Dimensions.GetMin() <= 0.)
	{
		return 0;
	}
	Pieces->Modify();
	Pieces->SetStaticMesh(Shape);
	Pieces->SetMaterial(0, Surface);
	Pieces->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
	Pieces->SetCanEverAffectNavigation(false);
	Pieces->SetCastShadow(!bScaleGuide);
	TArray<FTransform> Instances;
	Instances.Reserve(Placements.Num());
	for (const FTransform& Placement : Placements)
	{
		const FVector Scale = Placement.GetScale3D() / Dimensions;
		const FVector Pivot = Placement.GetLocation() - Placement.GetRotation().RotateVector(Bounds.GetCenter() * Scale);
		Instances.Emplace(Placement.GetRotation(), Pivot, Scale);
	}
	Pieces->AddInstances(Instances, false, true, false);
	return Pieces->GetInstanceCount();
}

ABlackthornSurvey::ABlackthornSurvey()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("SurveyCamera"));
	Lens->SetupAttachment(RootComponent);
	Lens->SetFieldOfView(84.f);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("ColdSun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetAtmosphereSunLight(true);

	USkyAtmosphereComponent* Sky = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
	Sky->SetupAttachment(RootComponent);
	Fill = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	Fill->SetupAttachment(RootComponent);
	Fill->SetMobility(EComponentMobility::Movable);
	Fill->SetRealTimeCaptureEnabled(true);
	Mist = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Mist"));
	Mist->SetupAttachment(RootComponent);
	ApplyLighting();

	// Fix exposure between bookmarks so looking at a lantern won't change the next comparison.
	UPostProcessComponent* Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Exposure"));
	Grade->SetupAttachment(RootComponent);
	Grade->bUnbound = true;
	Grade->Settings.bOverride_AutoExposureMethod = true;
	Grade->Settings.AutoExposureMethod = AEM_Manual;
	Grade->Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Grade->Settings.AutoExposureApplyPhysicalCameraExposure = false;
	Grade->Settings.bOverride_AutoExposureBias = true;
	Grade->Settings.AutoExposureBias = 0.f;

	Rain = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Rain"));
	Rain->SetupAttachment(RootComponent);
	Rain->SetMobility(EComponentMobility::Movable);
	Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Rain->SetCanEverAffectNavigation(false);
	Rain->SetCastShadow(false);
	Rain->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Drop(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Rain->SetStaticMesh(Drop.Object);

	ReviewKeys = {
		{TEXT("Interact"), EKeys::F}, {TEXT("GuideSite"), EKeys::M},
		{TEXT("BuyFirst"), EKeys::One}, {TEXT("BuySecond"), EKeys::Two},
		{TEXT("View"), EKeys::Tab}, {TEXT("Weather"), EKeys::T}, {TEXT("Guide"), EKeys::V},
		{TEXT("Overview"), EKeys::Home}, {TEXT("North"), EKeys::N}, {TEXT("Gate"), EKeys::G},
		{TEXT("Closer"), EKeys::MouseScrollUp}, {TEXT("Farther"), EKeys::MouseScrollDown},
		{TEXT("Forward"), EKeys::W}, {TEXT("Back"), EKeys::S}, {TEXT("Left"), EKeys::A},
		{TEXT("Right"), EKeys::D}, {TEXT("TurnLeft"), EKeys::Q}, {TEXT("TurnRight"), EKeys::E},
		{TEXT("TiltUp"), EKeys::PageUp}, {TEXT("TiltDown"), EKeys::PageDown}
	};
}

void ABlackthornSurvey::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyLighting();
}

void ABlackthornSurvey::ApplyLighting()
{
	// A lower, colder key leaves the street lamps in charge of the doorways.
	// Retain sky fill on roofs and a short clear foreground at walking height.
	Sun->SetRelativeRotation(FRotator(bDuskLighting ? -23 : -31, 136, 0));
	Sun->SetLightColor(bDuskLighting ? FLinearColor(.54f, .72f, 1.f) : FLinearColor(.85f, .91f, 1.f));
	Fill->SetIntensity(bDuskLighting ? 2.1f : 1.5f);
	Mist->SetStartDistance(bDuskLighting ? 440.f : 0.f);
	Mist->SetFogHeightFalloff(bDuskLighting ? .42f : .24f);
	Mist->SetFogInscatteringColor(bDuskLighting ? FLinearColor(.061f, .105f, .17f)
		: FLinearColor(.31f, .43f, .56f));
	BlendWeather();
}

void ABlackthornSurvey::BlendWeather()
{
	Sun->SetIntensity(bDuskLighting ? FMath::Lerp(3.6f, 1.95f, Wetness) : FMath::Lerp(9.f, 2.9f, Wetness));
	Mist->SetFogDensity(bDuskLighting ? FMath::Lerp(.036f, .061f, Wetness) : FMath::Lerp(.016f, .043f, Wetness));
}

void ABlackthornSurvey::BeginPlay()
{
	Super::BeginPlay();
	for (const FVector& Cell : WalkCells)
	{
		Streets.Add({Cell.X, Cell.Y}, static_cast<float>(Cell.Z));
	}
	ApplyLighting();
	TMap<UMaterialInterface*, UMaterialInstanceDynamic*> SharedMaterials;
	for (TActorIterator<ABlackthornBatch> It(GetWorld()); It; ++It)
	{
		if (It->bScaleGuide)
		{
			Guides.Add(*It);
			It->SetActorHiddenInGame(true);
		}
		if (It->bRainSensitive)
		{
			UMaterialInterface* Base = It->Pieces->GetMaterial(0);
			if (Base)
			{
				UMaterialInstanceDynamic*& Material = SharedMaterials.FindOrAdd(Base);
				if (!Material)
				{
					Material = UMaterialInstanceDynamic::Create(Base, this);
					WetSurfaces.Add(Material);
				}
				It->Pieces->SetMaterial(0, Material);
			}
		}
	}

	if (RainMaterial)
	{
		Rain->SetMaterial(0, RainMaterial);
	}
	// One moving component. Repeated 12 m layers make wraparound continuous.
	FRandomStream Random(1717);
	TArray<FTransform> Drops;
	for (int32 Index = 0; Index < 380; ++Index)
	{
		FVector P(Random.FRandRange(-850, 850), Random.FRandRange(-850, 850), Random.FRandRange(0, 1200));
		const FVector Scale(.006, .006, Random.FRandRange(.12, .31));
		for (int32 Layer = -1; Layer <= 1; ++Layer)
		{
			Drops.Emplace(FRotator(0, 0, -7), P + FVector(0, 147, 1200) * Layer, Scale);
		}
	}
	Rain->AddInstances(Drops, false, false, false);
}

void ABlackthornSurvey::AttachControls(APlayerController* Player, ABastionfallCharacter* Walker)
{
	Viewer = Player;
	Character = Walker;
	// Use the existing template's collision and movement for the eye-level walk.
	USpringArmComponent* Boom = Walker->GetCameraBoom();
	Boom->TargetArmLength = 0;
	Boom->SocketOffset = FVector::ZeroVector;
	Boom->SetRelativeLocation(FVector(0, 0, 72));
	Walker->GetFollowCamera()->SetRelativeLocation(FVector::ZeroVector);
	Walker->GetFollowCamera()->SetFieldOfView(HorizontalFov);
	Lens->SetFieldOfView(HorizontalFov);
	Walker->GetMesh()->SetVisibility(false, true);
	Controls = NewObject<UEnhancedInputComponent>(this);
	Controls->RegisterComponent();
	Keys = NewObject<UInputMappingContext>(this);
	for (const auto& Pair : ReviewKeys)
	{
		UInputAction* Action = NewObject<UInputAction>(Keys);
		Action->ValueType = EInputActionValueType::Boolean;
		Action->bConsumeInput = false;
		Keys->MapKey(Action, Pair.Value);
		Held.Add(Pair.Key, Action);
		Controls->BindActionValue(Action);
	}

	auto Bind = [this](FName Name, void (ABlackthornSurvey::*Handler)())
	{
		if (const auto* Action = Held.Find(Name))
		{
			Controls->BindAction(Action->Get(), ETriggerEvent::Started, this, Handler);
		}
	};
	Bind(TEXT("View"), &ABlackthornSurvey::ToggleView);
	Bind(TEXT("Weather"), &ABlackthornSurvey::ToggleStorm);
	Bind(TEXT("Guide"), &ABlackthornSurvey::ToggleGuide);
	Bind(TEXT("Overview"), &ABlackthornSurvey::Overlook);
	Bind(TEXT("North"), &ABlackthornSurvey::FrameNorth);
	Bind(TEXT("Gate"), &ABlackthornSurvey::FrameGate);
	Bind(TEXT("Closer"), &ABlackthornSurvey::ZoomIn);
	Bind(TEXT("Farther"), &ABlackthornSurvey::ZoomOut);
	if (!ServicePoints.IsEmpty())
	{
		for (const FName Name : {FName(TEXT("Interact")), FName(TEXT("GuideSite")), FName(TEXT("BuyFirst")),
			FName(TEXT("BuySecond")), FName(TEXT("TurnLeft")), FName(TEXT("TurnRight"))})
		{
			if (const auto* Action = Held.Find(Name))
			{
				Controls->BindAction(Action->Get(), ETriggerEvent::Started, this, &ABlackthornSurvey::VillageKey, Name);
			}
		}
	}
	Player->PushInputComponent(Controls);
	if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()))
	{
		Input->AddMappingContext(Keys, 1);
	}
}

void ABlackthornSurvey::RegisterVisitors()
{
	// Controllers own the session state across view changes. Check late joins as well.
	for (auto It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Player = It->Get();
		if (Player && Player->GetPawn() && !Player->FindComponentByClass<UVillageLedger>())
		{
			UVillageLedger* Ledger = NewObject<UVillageLedger>(Player);
			Ledger->RegisterComponent();
			Player->ClientSetHUD(AVillageHUD::StaticClass());
		}
	}
}

void ABlackthornSurvey::VillageKey(FName Name)
{
	if (Viewer.IsValid() && Character.IsValid() && Viewer->GetViewTarget() == Character.Get())
	{
		if (AVillageHUD* HUD = Cast<AVillageHUD>(Viewer->GetHUD()))
		{
			HUD->HandleKey(Name);
		}
	}
}

void ABlackthornSurvey::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Viewer.IsValid())
	{
		Walk();
		Viewer->PopInputComponent(Controls);
		if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Viewer->GetLocalPlayer()))
		{
			Input->RemoveMappingContext(Keys);
		}
	}
	Super::EndPlay(Reason);
}

void ABlackthornSurvey::Inspect()
{
	if (Viewer.IsValid() && Character.IsValid())
	{
		Character->DisableInput(Viewer.Get());
		// Keep bookmarked comparisons clear even if the pawn is standing at the lens.
		Character->GetMesh()->SetVisibility(bOrbit, true);
		Viewer->SetViewTarget(this);
	}
}

void ABlackthornSurvey::Walk()
{
	bOrbit = false;
	if (Viewer.IsValid() && Character.IsValid())
	{
		Character->EnableInput(Viewer.Get());
		Character->GetMesh()->SetVisibility(false, true);
		Viewer->SetViewTarget(Character.Get());
	}
}

void ABlackthornSurvey::ToggleView()
{
	if (Viewer.IsValid() && Viewer->GetViewTarget() == this)
	{
		Walk();
	}
	else
	{
		Overlook();
	}
}

void ABlackthornSurvey::Overlook()
{
	Focus = FVector::ZeroVector;
	const FRotator Heading = (-OverviewView).Rotation();
	Yaw = Heading.Yaw;
	Pitch = Heading.Pitch;
	Distance = FMath::Clamp(static_cast<float>(OverviewView.Size()), 4400.f, MaxDistance);
	bOrbit = true;
	PositionCamera();
	Inspect();
}

void ABlackthornSurvey::FrameNorth()
{
	bOrbit = false;
	Lens->SetWorldLocationAndRotation(NorthView, FRotator(6.66, 180, 0));
	Inspect();
}

void ABlackthornSurvey::FrameGate()
{
	bOrbit = false;
	Lens->SetWorldLocationAndRotation(GateView, FRotator(14, 0, 0));
	Inspect();
}

void ABlackthornSurvey::PositionCamera()
{
	const FRotator Rotation(Pitch, Yaw, 0.f);
	Lens->SetWorldLocationAndRotation(Focus - Rotation.Vector() * Distance, Rotation);
}

void ABlackthornSurvey::ZoomIn()
{
	if (bOrbit)
	{
		Distance = FMath::Max(4400.f, Distance * .86f);
	}
}

void ABlackthornSurvey::ZoomOut()
{
	if (bOrbit)
	{
		Distance = FMath::Min(MaxDistance, Distance / .86f);
	}
}

void ABlackthornSurvey::ToggleGuide()
{
	bGuideVisible = !bGuideVisible;
	for (ABlackthornBatch* Guide : Guides)
	{
		if (IsValid(Guide))
		{
			Guide->SetActorHiddenInGame(!bGuideVisible);
		}
	}
}

void ABlackthornSurvey::ToggleStorm()
{
	bStorm = !bStorm;
}

void ABlackthornSurvey::UpdateWeather(float DeltaSeconds)
{
	const float Target = bStorm ? 1.f : 0.f;
	if (Wetness != Target)
	{
		Wetness = FMath::FInterpConstantTo(Wetness, Target, DeltaSeconds, 1.f / FMath::Max(.1f, TransitionSeconds));
		BlendWeather();
		for (UMaterialInstanceDynamic* Surface : WetSurfaces)
		{
			Surface->SetScalarParameterValue(TEXT("Wetness"), Wetness);
		}
	}

	// At tactical heights show the wet ground and mist without streaks across the lens.
	const bool bShowDrops = !bOrbit && Wetness > .02f && Character.IsValid();
	Rain->SetVisibility(bShowDrops);
	if (bShowDrops)
	{
		Fall = FMath::Fmod(Fall + DeltaSeconds * 1340.f, 1200.f);
		const FVector Anchor = Viewer->GetViewTarget() == this ? Lens->GetComponentLocation() : Character->GetActorLocation();
		Rain->SetWorldLocation(Anchor - FVector(0, Fall * .1225, Fall));
	}
}

void ABlackthornSurvey::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!ServicePoints.IsEmpty() && GetNetMode() != NM_Client)
	{
		VisitorCheck -= DeltaSeconds;
		if (VisitorCheck <= 0.f)
		{
			RegisterVisitors();
			VisitorCheck = 1.f;
		}
	}
	if (!Controls)
	{
		// PIE spawns the default pawn after level actors may have begun play.
		APlayerController* Player = GetWorld()->GetFirstPlayerController();
		if (Player && Player->IsLocalController())
		{
			if (ABastionfallCharacter* Walker = Cast<ABastionfallCharacter>(Player->GetPawn()))
			{
				AttachControls(Player, Walker);
			}
		}
	}
	if (!Viewer.IsValid() || !Character.IsValid())
	{
		return;
	}

	if (bOrbit)
	{
		auto Down = [this](FName Name) -> float
		{
			const auto* Action = Held.Find(Name);
			return Action && Controls->GetBoundActionValue(Action->Get()).Get<bool>() ? 1.f : 0.f;
		};
		Yaw += (Down(TEXT("TurnRight")) - Down(TEXT("TurnLeft"))) * 68.f * DeltaSeconds;
		const float Tilt = Down(TEXT("TiltUp")) - Down(TEXT("TiltDown"));
		Pitch = FMath::Clamp(Pitch + Tilt * 36.f * DeltaSeconds, -82.f, -39.f);
		const FVector Pan(Down(TEXT("Forward")) - Down(TEXT("Back")), Down(TEXT("Right")) - Down(TEXT("Left")), 0);
		Focus += FRotator(0, Yaw, 0).RotateVector(Pan.GetSafeNormal()) * Distance * DeltaSeconds * .54;
		Focus = Focus.GetClampedToMaxSize(6200.);
		PositionCamera();
	}
	UpdateWeather(DeltaSeconds);
}
