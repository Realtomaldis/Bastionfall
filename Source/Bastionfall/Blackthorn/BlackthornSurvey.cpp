#include "Blackthorn/BlackthornSurvey.h"
#include "HAL/IConsoleManager.h"

#include "BastionfallCharacter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Blackthorn/VillageCycle.h"
#include "Blackthorn/VillageHUD.h"
#include "Blackthorn/VillageGuard.h"
#include "Blackthorn/VillageLedger.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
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
	Pieces->SetCastShadow(!bScaleGuide && (CullMetres == 0 || CullMetres > 50));
	if (CullMetres > 0)
	{
		Pieces->SetCullDistances(0, CullMetres * 100);
	}
	if (HingeSide != 0)
	{
		Pieces->SetMobility(EComponentMobility::Movable);
	}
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
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);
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
		{TEXT("Guard"), EKeys::RightMouseButton}, {TEXT("Run"), EKeys::LeftShift},
		{TEXT("Confirm"), EKeys::Enter}, {TEXT("Menu"), EKeys::P}, {TEXT("Select"), EKeys::LeftMouseButton},
		{TEXT("Previous"), EKeys::Up}, {TEXT("Next"), EKeys::Down},
		{TEXT("Interact"), EKeys::F}, {TEXT("GuideSite"), EKeys::H},
		{TEXT("Chart"), EKeys::M}, {TEXT("Kit"), EKeys::I}, {TEXT("Wheel"), EKeys::R}, {TEXT("Cursor"), EKeys::LeftAlt},
		{TEXT("BuyFirst"), EKeys::One}, {TEXT("BuySecond"), EKeys::Two},
		{TEXT("AdvanceTime"), EKeys::Y}, {TEXT("AdvanceWeather"), EKeys::U},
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

#if WITH_EDITOR
bool ReviewCompanyMotion(FCompanyAppearance& Kit, const FString& UnitKind);
#endif

void ABlackthornSurvey::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		const auto* CombatQuality = IConsoleManager::Get().FindConsoleVariable(TEXT("bf.CombatFX"));
		UE_LOG(LogTemp, Display, TEXT("BHCombat Part3 FX=%d mesh=%d uniform=%d raiderMaterial=%d bodySeconds=%.1f"),
			CombatQuality ? CombatQuality->GetInt() : -1,
			int32(TroopShapes.IsValidIndex(2) && TroopShapes[2] != nullptr),
			int32(UniformMaterial != nullptr), int32(RaiderMaterial != nullptr), HollowCombat::BodySeconds);
	}
	// Override the grade on already-generated maps as well as fresh ones.
	if (auto* Exposure = FindComponentByClass<UPostProcessComponent>())
	{
		Exposure->Settings.bOverride_MotionBlurAmount = true;
		Exposure->Settings.MotionBlurAmount = 0.f;
	}
#if WITH_EDITOR
	for (const FString& LoadoutRole : {FString(TEXT("Player")), FString(TEXT("Footman")), FString(TEXT("Archer")),
		FString(TEXT("Waxbound")), FString(TEXT("Warden")), FString(TEXT("Wisp"))})
	{
		FString LocalKitPath;
		const FString Marker = FPaths::ProjectSavedDir() / (LoadoutRole + TEXT("Loadout.txt"));
		if (!FFileHelper::LoadFileToString(LocalKitPath, *Marker) ||
			!LocalKitPath.StartsWith(TEXT("/Game/MixamoLocal/") + LoadoutRole) ||
			!LocalKitPath.EndsWith(TEXT("/DA_") + LoadoutRole + TEXT(".DA_") + LoadoutRole)) continue;
		const auto* LocalKit = LoadObject<UFootmanLoadout>(nullptr, *LocalKitPath);
		if (LocalKit && LocalKit->Appearance.Model && LocalKit->Appearance.Graph &&
			(((LoadoutRole == TEXT("Archer") || LoadoutRole == TEXT("Wisp")) && LocalKit->Appearance.Bow) ||
			 ((LoadoutRole == TEXT("Waxbound") || LoadoutRole == TEXT("Warden")) && LocalKit->Appearance.Sword) ||
			 ((LoadoutRole == TEXT("Footman") || (LoadoutRole == TEXT("Player") && LocalKit->Appearance.Arms)) && LocalKit->Appearance.Sword && LocalKit->Appearance.Shield)))
		{
			FCompanyAppearance Reviewed = LocalKit->Appearance;
			if (!ReviewCompanyMotion(Reviewed,LoadoutRole))
			{
				UE_LOG(LogTemp,Warning,TEXT("BHDuel %s using map defaults after motion review"),*LoadoutRole);
				continue;
			}
			Company.Add(FName(*LoadoutRole), MoveTemp(Reviewed));
			UE_LOG(LogTemp, Display, TEXT("BHCompany activated %s"), *LocalKitPath);
		}
		else UE_LOG(LogTemp, Warning, TEXT("BHCompany could not load %s, using map defaults"), *LoadoutRole);
	}
#endif
	UE_LOG(LogTemp, Display, TEXT("BHMotion map=%s leader=%s arms=%s troops=%s material=%s"),
		*GetWorld()->GetMapName(), *GetNameSafe(LeaderSkin.Get()), *GetNameSafe(ArmSkin.Get()),
		*GetNameSafe(TroopSkin.Get()), *GetNameSafe(HarnessMaterial.Get()));
	// Saved walkthroughs may have serialised the previous key map.
	if (!ServicePoints.IsEmpty())
	{
		const auto& Defaults = GetDefault<ABlackthornSurvey>()->ReviewKeys;
		if (!ReviewKeys.Contains(TEXT("Chart")) && ReviewKeys.FindRef(TEXT("GuideSite"))==EKeys::M)
			ReviewKeys.Add(TEXT("GuideSite"),EKeys::H);
		for (const FName Key : {FName(TEXT("Chart")), FName(TEXT("Kit")), FName(TEXT("Wheel")), FName(TEXT("Cursor")),
			FName(TEXT("Confirm")), FName(TEXT("Menu")), FName(TEXT("Select")),
			FName(TEXT("Guard")), FName(TEXT("Run")), FName(TEXT("Previous")), FName(TEXT("Next"))})
		{
			if (!ReviewKeys.Contains(Key)) ReviewKeys.Add(Key, Defaults.FindChecked(Key));
		}
	}
	for (const FVector& Cell : WalkCells)
	{
		Streets.Add({Cell.X, Cell.Y}, static_cast<float>(Cell.Z));
	}
	// The existing village bake stops at the foot of the clear southern road.
	if (bEndlessReady) Streets.AddSouthRise();
	ApplyLighting();
	// Reserve the low eight bits for services. Both peers must use the same home order.
	TArray<FName> HomeNames;
	HomeEntries.GetKeys(HomeNames);
	HomeNames.Sort([](FName A, FName B) { return A.LexicalLess(B); });
	TMap<UMaterialInterface*, UMaterialInstanceDynamic*> SharedMaterials;
	for (TActorIterator<ABlackthornBatch> It(GetWorld()); It; ++It)
	{
		if (It->bScaleGuide)
		{
			Guides.Add(*It);
			It->SetActorHiddenInGame(true);
		}
		if (It->HingeSide != 0)
		{
			const int32 HomeIndex = HomeNames.IndexOfByKey(It->DoorSite);
			if (HomeIndex != INDEX_NONE && HomeIndex < 23)
			{
				It->DoorBit = 1 << (8 + HomeIndex);
				Doors.Add(*It);
			}
			for (uint8 Id = 0; Id < static_cast<uint8>(EVillageSite::None); ++Id)
			{
				if (It->DoorSite == FName(UVillageLedger::Title(static_cast<EVillageSite>(Id))))
				{
					It->DoorBit = 1 << Id;
					Doors.Add(*It);
					break;
				}
			}
		}
		if (GetNetMode() != NM_DedicatedServer && (It->bRainSensitive || !It->Motion.IsNone()))
		{
			UMaterialInterface* Base = It->Pieces->GetMaterial(0);
			if (Base)
			{
				UMaterialInstanceDynamic*& Material = SharedMaterials.FindOrAdd(Base);
				if (!Material)
				{
					Material = UMaterialInstanceDynamic::Create(Base, this);
					if (It->bRainSensitive) WetSurfaces.Add(Material);
					if (!It->Motion.IsNone()) Animated.FindOrAdd(It->Motion).Add(Material);
				}
				It->Pieces->SetMaterial(0, Material);
			}
		}
	}

	if (IsFirstLight())
	{
		// Low, cold light through suspended ash over the north road.
		Sun->SetRelativeRotation(FRotator(-33., 145., 0.));
		Sun->SetLightColor(FLinearColor(.89f,.88f,.83f));
		Sun->SetIntensity(3.6f);
		Fill->SetIntensity(2.f);
		Mist->SetStartDistance(185.f);
		Mist->SetFogDensity(.28f);
		Mist->SetFogHeightFalloff(.045f);
		Mist->SetFogMaxOpacity(.94f);
		Mist->SetFogInscatteringColor(FLinearColor(.48f,.54f,.62f));
		if (auto* Volume = FindComponentByClass<UPostProcessComponent>())
		{
			Volume->Settings.bOverride_ColorSaturation = true;
			Volume->Settings.ColorSaturation = FVector4(1.,1.,1.,.73);
		}
	}
	if (bLivingVillage) PlaceResidents();
	if (GetNetMode() == NM_DedicatedServer) return;
	if (bLivingVillage)
	{
		for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("HollowLamp")))
			{
				UPointLightComponent* Light = It->FindComponentByClass<UPointLightComponent>();
				if (Light)
				{
					Lanterns.Add(Light);
					LampPower.Add(Light->Intensity);
				}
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
	for (int32 Index = 0; Index < (bLivingVillage ? 310 : 380); ++Index)
	{
		FVector P(Random.FRandRange(-850, 850), Random.FRandRange(-850, 850), Random.FRandRange(0, 1200));
		if (bLivingVillage) P.Z -= 300.;
		const FVector Scale(.006, .006, Random.FRandRange(.12, .31));
		for (int32 Layer = bLivingVillage ? 0 : -1; Layer <= 1; ++Layer)
		{
			Drops.Emplace(FRotator(0, 0, -7), P + FVector(0, -147, 1200) * Layer, Scale);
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
	Bind(TEXT("AdvanceTime"), &ABlackthornSurvey::SkipTime);
	Bind(TEXT("AdvanceWeather"), &ABlackthornSurvey::NextWeather);
	Bind(TEXT("Guide"), &ABlackthornSurvey::ToggleGuide);
	Bind(TEXT("Overview"), &ABlackthornSurvey::Overlook);
	Bind(TEXT("North"), &ABlackthornSurvey::FrameNorth);
	Bind(TEXT("Gate"), &ABlackthornSurvey::FrameGate);
	Bind(TEXT("Closer"), &ABlackthornSurvey::ZoomIn);
	Bind(TEXT("Farther"), &ABlackthornSurvey::ZoomOut);
	if (!ServicePoints.IsEmpty())
	{
		for (const FName Name : {FName(TEXT("Interact")), FName(TEXT("GuideSite")), FName(TEXT("BuyFirst")),
			FName(TEXT("BuySecond")), FName(TEXT("TurnLeft")), FName(TEXT("TurnRight")),
			FName(TEXT("Chart")), FName(TEXT("Kit")), FName(TEXT("Wheel")), FName(TEXT("Cursor")),
			FName(TEXT("Confirm")), FName(TEXT("Menu")), FName(TEXT("Select")), FName(TEXT("Previous")), FName(TEXT("Next"))})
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
	if (Viewer.IsValid())
		if (auto* UI = Cast<AVillageHUD>(Viewer->GetHUD()); UI && UI->OverlayInput(Name,*this)) return;
	if (bOrbit && Viewer.IsValid() && Viewer->GetViewTarget()==this)
	{
		auto* Book = Viewer->FindComponentByClass<UVillageLedger>();
		if (!Book) return;
		auto* UI = Cast<AVillageHUD>(Viewer->GetHUD());
		if (UI && UI->CommandAction(Name,*this,*Book)) return;
		if (Book->BoundSlot || Riding)
		{
			if (Name==TEXT("Next") || Name==TEXT("Previous"))
			{
				const int32 Count = Book->Recruits.Num();
				for (int32 Offset=1; Offset<Count; ++Offset)
				{
					const int32 I = (Riding+Count+(Name==TEXT("Next") ? Offset : -Offset))%Count;
					if (!I || !IsValid(Book->Recruits[I]) || Book->Recruits[I]->bDown) continue;
					Book->ServerBind(I);
					break;
				}
			}
			else if (Name==TEXT("Confirm")) StartWave();
			else if (Name==TEXT("Interact")) ReleaseView();
			else if (Name==TEXT("Select") && Riding) Book->ServerStrike(Riding,BindingLook);
			return;
		}
		if (Name==TEXT("Select"))
		{
			float X,Y;
			if (!Viewer->GetMousePosition(X,Y)) return;
			Chosen = 0;
			double Best = 52.;
			for (int32 I=1; I<Book->Recruits.Num(); ++I)
			{
				auto* Guard = Book->Recruits[I].Get();
				FVector2D P;
				if (!IsValid(Guard) || Guard->bDown ||
					!Viewer->ProjectWorldLocationToScreen(Guard->GetActorLocation(),P)) continue;
				const double Gap = FMath::Min(FVector2D::Distance(P,FVector2D(X,Y)),
					FVector2D::Distance(P,FVector2D(X,Y+24.*(UI ? UI->Unit : 1.f))));
				if (Gap<Best) { Chosen=I; Best=Gap; }
			}
		}
		if (Name==TEXT("Next") || Name==TEXT("Previous"))
		{
			const int32 N = Book->Recruits.Num();
			for (int32 I=0; I<N; ++I)
			{
				Chosen = (Chosen+N+(Name==TEXT("Next") ? 1 : -1))%N;
				if (IsValid(Book->Recruits[Chosen]) && !Book->Recruits[Chosen]->bDown) break;
			}
		}
		if (Name==TEXT("Interact") && Chosen) Book->ServerBind(Chosen);
	}
	if (bOrbit && Name == TEXT("Confirm") && Viewer.IsValid() && Viewer->GetViewTarget() == this)
	{
		StartWave();
		return;
	}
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
		// Retain the ash veil without obscuring the entire valley from above.
		if (IsFirstLight()) Mist->SetFogMaxOpacity(bOrbit ? .28f : .94f);
		Character->DisableInput(Viewer.Get());
		CommandCursor(bOrbit);
		if (auto* Book = Viewer->FindComponentByClass<UVillageLedger>()) Book->ServerCommand(bOrbit);
		// Keep bookmarked comparisons clear even if the pawn is standing at the lens.
		Character->GetMesh()->SetVisibility(bOrbit, true);
		Viewer->SetViewTarget(this);
	}
}

void ABlackthornSurvey::Walk()
{
	bOrbit = false;
	if (IsFirstLight()) Mist->SetFogMaxOpacity(.94f);
	if (Viewer.IsValid() && Character.IsValid())
	{
		CommandCursor(false);
		if (auto* Book = Viewer->FindComponentByClass<UVillageLedger>()) Book->ServerCommand(false);
		Character->EnableInput(Viewer.Get());
		Character->GetMesh()->SetVisibility(false, true);
		Viewer->SetViewTarget(Character.Get());
	}
}

bool ABlackthornSurvey::ShowingTitle() const
{
	const AVillageHUD* HUD = Viewer.IsValid() ? Cast<AVillageHUD>(Viewer->GetHUD()) : nullptr;
	return HUD && HUD->ShowingTitle();
}

void ABlackthornSurvey::CommandCursor(bool bShow)
{
	if (!Viewer.IsValid() || ServicePoints.IsEmpty()) return;
	Viewer->bShowMouseCursor = bShow;
	if (bShow)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Viewer->SetInputMode(Mode);
	}
	else Viewer->SetInputMode(FInputModeGameOnly());
}

bool ABlackthornSurvey::ReleaseView()
{
	if (!bOrbit || !Viewer.IsValid()) return false;
	auto* Book = Viewer->FindComponentByClass<UVillageLedger>();
	if (!Book || (!Riding && !Book->BoundSlot)) return false;
	Book->ServerBind(0);
	return true;
}

void ABlackthornSurvey::UpdateBinding(UVillageLedger& Book, float Seconds)
{
	const int32 Slot = Book.BoundSlot;
	auto* Unit = Slot && Book.Recruits.IsValidIndex(Slot) ? Book.Recruits[Slot].Get() : nullptr;
	const bool Active = IsValid(Unit) && Book.Roster.Defenders.IsValidIndex(Slot);
	if (Active && Riding!=Slot)
	{
		if (Riding)
		{
			Viewer->HiddenActors.Remove(HiddenGuard.Get());
			Dive = .62f;
		}
		Riding = Chosen = Slot;
		BindingLook = Unit->GetActorRotation();
		CommandCursor(false);
		HiddenGuard = Unit;
		Viewer->HiddenActors.AddUnique(Unit);
		SendIn = 0.f;
	}
	if (!Active && Riding)
	{
		Viewer->HiddenActors.Remove(HiddenGuard.Get());
		HiddenGuard.Reset();
		Riding = 0;
		Book.PoseHands(false,false,Seconds);
		CommandCursor(true);
	}
	if (Active)
	{
		float X,Y;
		Viewer->GetInputMouseDelta(X,Y);
		if (Viewer->bShowMouseCursor) X=Y=0.f;
		BindingLook.Yaw = FRotator::NormalizeAxis(BindingLook.Yaw+X*.15);
		BindingLook.Pitch = FMath::Clamp(BindingLook.Pitch-Y*.15,-72.,72.);
		auto Down = [this](FName Key)
		{
			if (Viewer->bShowMouseCursor) return false;
			const auto* A = Held.Find(Key);
			return A && Controls->GetBoundActionValue(A->Get()).Get<bool>();
		};
		SendIn -= Seconds;
		if (SendIn<=0.f)
		{
			Book.ServerSteer(Slot,FVector2D(int(Down(TEXT("Forward")))-Down(TEXT("Back")),
				int(Down(TEXT("Right")))-Down(TEXT("Left"))),BindingLook,Down(TEXT("Guard")),Down(TEXT("Run")));
			SendIn = .025f;
		}
		EyePoint = Unit->GetActorLocation()+FVector(0,0,57);
		Lens->SetFieldOfView(Unit->bArcher && Down(TEXT("Guard")) ? HorizontalFov*.68f : HorizontalFov);
	}
	else Lens->SetFieldOfView(HorizontalFov);
	Dive = FMath::FInterpConstantTo(Dive,Active ? 1.f : 0.f,Seconds,4.f);
	if (Dive>0.f)
	{
		const float T = FMath::SmoothStep(0.f,1.f,Dive);
		Lens->SetWorldLocationAndRotation(FMath::Lerp(Lens->GetComponentLocation(),EyePoint,T),
			FQuat::Slerp(Lens->GetComponentQuat(),BindingLook.Quaternion(),T));
	}
}

void ABlackthornSurvey::ToggleView()
{
	if (ShowingTitle()) return;
	if (Viewer.IsValid())
		if (auto* UI=Cast<AVillageHUD>(Viewer->GetHUD()); UI && (!UI->Overlay.IsNone() || UI->bFreeCursor))
		{
			UI->SetOverlay(NAME_None,*this);
			return;
		}
	if (ReleaseView()) return;
	if (Viewer.IsValid() && bOrbit)
		if (auto* UI = Cast<AVillageHUD>(Viewer->GetHUD()); UI && UI->Shopping())
		{
			UI->HandleKey(TEXT("Interact"));
			return;
		}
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
	const auto* UI = Viewer.IsValid() ? Cast<AVillageHUD>(Viewer->GetHUD()) : nullptr;
	if ((UI && (UI->BlocksRun() || UI->Shopping())) || ReleaseView()) return;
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
	const auto* UI = Viewer.IsValid() ? Cast<AVillageHUD>(Viewer->GetHUD()) : nullptr;
	if ((UI && (UI->BlocksRun() || UI->Shopping())) || ReleaseView()) return;
	bOrbit = false;
	Lens->SetWorldLocationAndRotation(NorthView, FRotator(6.66, 180, 0));
	Inspect();
}

void ABlackthornSurvey::FrameGate()
{
	const auto* UI = Viewer.IsValid() ? Cast<AVillageHUD>(Viewer->GetHUD()) : nullptr;
	if ((UI && (UI->BlocksRun() || UI->Shopping())) || ReleaseView()) return;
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
		if (!Viewer.IsValid() || Riding || Viewer->IsLookInputIgnored()) return;
		const auto* UI = Cast<AVillageHUD>(Viewer->GetHUD());
		if (UI && (UI->Shopping() || UI->BlocksRun())) return;
		const float Closer = FMath::Max(850.f,Distance*.84f);
		FVector Origin, Ray;
		if (Viewer->DeprojectMousePositionToWorld(Origin,Ray) && Ray.Z<-.1)
		{
			const FVector Ground = Origin-Ray*(Origin.Z/Ray.Z);
			Focus = FMath::Lerp(Focus,Ground,1.f-Closer/Distance).GetClampedToMaxSize(7600.);
		}
		Distance = Closer;
	}
}

void ABlackthornSurvey::ZoomOut()
{
	if (bOrbit)
	{
		if (!Viewer.IsValid() || Riding || Viewer->IsLookInputIgnored()) return;
		const auto* UI = Cast<AVillageHUD>(Viewer->GetHUD());
		if (!UI || (!UI->Shopping() && !UI->BlocksRun())) Distance = FMath::Min(MaxDistance, Distance / .84f);
	}
}

void ABlackthornSurvey::ToggleGuide()
{
	if (ShowingTitle()) return;
	bGuideVisible = !bGuideVisible;
	for (ABlackthornBatch* Guide : Guides)
	{
		if (IsValid(Guide))
		{
			Guide->SetActorHiddenInGame(!bGuideVisible);
		}
	}
}

void ABlackthornSurvey::UpdateWeather(float DeltaSeconds)
{
	if (!bLivingVillage)
	{
		const float Target = bStorm ? 1.f : 0.f;
		if (Wetness != Target)
		{
			SetWetness(FMath::FInterpConstantTo(Wetness, Target, DeltaSeconds, 1.f / FMath::Max(.1f, TransitionSeconds)));
			BlendWeather();
		}
		RainAmount = Wetness;
	}

	// At tactical heights show the wet ground and mist without streaks across the lens.
	const FVector Anchor = Viewer->GetViewTarget() == this ? Lens->GetComponentLocation() : Character->GetActorLocation();
	const bool bShowDrops = !bOrbit && RainAmount > .02f && !UnderRoof(Anchor);
	Rain->SetVisibility(bShowDrops);
	if (bShowDrops)
	{
		Fall = FMath::Fmod(Fall + DeltaSeconds * (880.f + RainAmount * 460.f), 1200.f);
		Rain->SetWorldLocation(Anchor + FVector(0, Fall * .1225, -Fall));
	}
}

void ABlackthornSurvey::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && Wave && BastionHP > 0) AdvanceSiege(DeltaSeconds);
	if (GetNetMode() != NM_DedicatedServer && (!Marks.IsEmpty() || UploadedMarks || UploadedDust)) UpdateMarks(DeltaSeconds);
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
	if (!ResidentStands.IsEmpty()) PoseResidents(Clock(),DeltaSeconds);
	if (!Doors.IsEmpty()) UpdateDoors(DeltaSeconds);
	if (bLivingVillage) UpdateVillage(DeltaSeconds);

	if (!Viewer.IsValid() || !Character.IsValid())
	{
		return;
	}

	if (LeaderSkin)
	{
		if (const auto* State = GetWorld()->GetGameState())
		{
			for (APlayerState* Player : State->PlayerArray)
			{
				if (auto* Pawn = Player ? Cast<ABastionfallCharacter>(Player->GetPawn()) : nullptr)
					Pawn->PresentVillageBody(*this,State->GetServerWorldTimeSeconds(),Pawn != Character.Get() || bOrbit);
			}
		}
	}
	const auto* RunAction = Held.Find(TEXT("Run"));
	const auto* VillageUI = Cast<AVillageHUD>(Viewer->GetHUD());
	if (auto* Book = Viewer->FindComponentByClass<UVillageLedger>())
	{
		const auto* Block = Held.Find(TEXT("Guard"));
		const bool bOnFoot = Wave > 0 && BastionHP > 0 && Viewer->GetViewTarget() == Character.Get()
			&& VillageUI && !VillageUI->BlocksRun() && Book->GetRoster().Defenders[0].Health > 0;
		static TAutoConsoleVariable<int32> PreviewFX(TEXT("bf.PreviewCombatFX"),0,
			TEXT("Set to 1 on foot to preview local combat effects once without changing health."));
		if (bOnFoot && PreviewFX.GetValueOnGameThread() == 1)
		{
			PreviewFX->Set(0,ECVF_SetByConsole);
			FVector EyePosition;
			FRotator EyeFacing;
			Viewer->GetPlayerViewPoint(EyePosition,EyeFacing);
			const FVector Ahead = EyeFacing.Vector();
			const FVector CentrePoint = EyePosition+Ahead*260.;
			const FVector OffsetRight = EyeFacing.RotateVector(FVector(0.,85.,0));
			Scatter(CentrePoint-OffsetRight,-Ahead,HollowCombat::Impact::Parry);
			Scatter(CentrePoint+OffsetRight,-Ahead,HollowCombat::Impact::Block);
			Scatter(CentrePoint-FVector(0,0,72),-Ahead,HollowCombat::Impact::GroundDust);
			Book->LocalImpact(7,float(EyeFacing.Yaw+90.));
			UE_LOG(LogTemp,Display,TEXT("BHCombat preview active marks=%d"),Marks.Num());
		}
		if (!Riding) Book->PoseHands(bOnFoot, Block && Controls->GetBoundActionValue(Block->Get()).Get<bool>(), DeltaSeconds);
	}
	Character->SetVillageRun(RunAction && !bOrbit && Viewer->GetViewTarget() == Character.Get()
		&& (!VillageUI || !VillageUI->BlocksRun()) && !Viewer->IsMoveInputIgnored()
		&& Controls->GetBoundActionValue(RunAction->Get()).Get<bool>());

	if (bOrbit && !Riding && Dive==0.f && (!VillageUI || (!VillageUI->Shopping() && !VillageUI->BlocksRun())))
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
		Focus = Focus.GetClampedToMaxSize(7600.);
		if (ServicePoints.IsEmpty()) PositionCamera();
	}
	if (bOrbit && !ServicePoints.IsEmpty())
	{
		PositionCamera();
		if (auto* Book = Viewer->FindComponentByClass<UVillageLedger>())
		{
			if (BastionHP && Wave && !Book->LeaderMove.IsNearlyZero())
				Character->AddMovementInput(Book->LeaderMove,.65f,true);
			UpdateBinding(*Book,DeltaSeconds);
			if (Riding)
			{
				const auto* GuardKey = Held.Find(TEXT("Guard"));
				Book->PoseHands(false,GuardKey && Controls->GetBoundActionValue(GuardKey->Get()).Get<bool>(),DeltaSeconds);
			}
		}
	}
	UpdateWeather(DeltaSeconds);
}

void ABlackthornSurvey::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABlackthornSurvey, CivilPositions);
	DOREPLIFETIME(ABlackthornSurvey, Wave);
	DOREPLIFETIME(ABlackthornSurvey, BastionHP);
	DOREPLIFETIME(ABlackthornSurvey, Remaining);
	DOREPLIFETIME(ABlackthornSurvey, bPreparingWave);
	DOREPLIFETIME(ABlackthornSurvey, NextWaveAt);
	DOREPLIFETIME(ABlackthornSurvey, IncomingRoads);
	DOREPLIFETIME(ABlackthornSurvey, OpenDoors);
	DOREPLIFETIME(ABlackthornSurvey, WeatherId);
	DOREPLIFETIME(ABlackthornSurvey, WeatherFrom);
	DOREPLIFETIME(ABlackthornSurvey, EventTime);
	DOREPLIFETIME(ABlackthornSurvey, HourOffset);
}

double ABlackthornSurvey::Clock() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	return State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

int32 ABlackthornSurvey::MinuteOfDay() const
{
	const double Hours = StartHour + HourOffset + Clock() * .4 / FMath::Max(1.f, DayMinutes);
	return static_cast<int32>(FMath::Fmod(Hours, 24.) * 60.);
}

void ABlackthornSurvey::SkipTime()
{
	if (HasAuthority() && bLivingVillage)
	{
		HourOffset = FMath::Fmod(HourOffset + 3.f, 24.f);
		SkyCheck = 0.f;
		ForceNetUpdate();
	}
}

void ABlackthornSurvey::ToggleStorm()
{
	if (ShowingTitle() || IsFirstLight()) return;
	if (!bLivingVillage) bStorm = !bStorm;
	else ChangeWeather(HollowCycle::Events[WeatherId].Rain > 0.f ? HollowCycle::Clear : HollowCycle::Squall);
}

void ABlackthornSurvey::NextWeather()
{
	ChangeWeather(static_cast<uint8>((WeatherId + 1) % HollowCycle::Count));
}

static HollowCycle::Weather VillageForecast(const FVector4& From, uint8 Id, float Age, float Seconds)
{
	const HollowCycle::Weather A{float(From.X), float(From.Y), float(From.Z), float(From.W)};
	return HollowCycle::Blend(A, HollowCycle::Events[Id], Age / FMath::Max(.1f, Seconds));
}

void ABlackthornSurvey::ChangeWeather(uint8 Id)
{
	if (!HasAuthority() || !bLivingVillage) return;
	const float Now = static_cast<float>(Clock());
	const auto Previous = VillageForecast(WeatherFrom, WeatherId, Now - EventTime, TransitionSeconds);
	WeatherFrom = FVector4(Previous.CloudCover, Previous.FogDensity, Previous.Rain, Previous.Wind);
	EventTime = Now;
	WeatherId = Id;
	EventLeft = FMath::FRandRange(42.f, 94.f);
	ForceNetUpdate();
}

void ABlackthornSurvey::SetWetness(float Value)
{
	if (Wetness == Value) return;
	Wetness = Value;
	for (UMaterialInstanceDynamic* Surface : WetSurfaces)
	{
		Surface->SetScalarParameterValue(TEXT("Wetness"), Wetness);
	}
}

void ABlackthornSurvey::UpdateVillage(float DeltaSeconds)
{
	if (HasAuthority())
	{
		EventLeft -= DeltaSeconds;
		if (EventLeft <= 0.f) ChangeWeather(HollowCycle::Next(WeatherId, FMath::RandRange(0, 99)));
	}

	// Keep the weather clock authoritative, including when the host has no viewport.
	LightCheck -= DeltaSeconds;
	SkyCheck -= DeltaSeconds;
	if (LightCheck > 0.f) return;
	const float Elapsed = .1f - LightCheck;
	LightCheck = .1f;
	const double Now = Clock();
	const auto Weather = VillageForecast(WeatherFrom, WeatherId, float(Now - EventTime), TransitionSeconds);
	RainAmount = Weather.Rain;
	bStorm = RainAmount > .15f;
	if (GetNetMode() == NM_DedicatedServer) return;

	const auto Day = HollowCycle::Light(Now, DayMinutes, StartHour + HourOffset);
	const float Bright = Day.Brightness * (1.f - .58f * Weather.CloudCover);
	auto Drive = [this](FName Type, FName Parameter, float Value)
	{
		if (const auto* Materials = Animated.Find(Type))
		{
			for (const auto& Material : *Materials)
			{
				if (Material.IsValid()) Material->SetScalarParameterValue(Parameter, Value);
			}
		}
	};
	const float Gust = Weather.Wind * (.86f + .14f * float(std::sin(Now * .84)));
	Drive(TEXT("Wind"), TEXT("Wind"), Gust);
	Drive(TEXT("Water"), TEXT("Wind"), Gust);
	Drive(TEXT("Glow"), TEXT("Embers"), 1.14f - Bright * .72f);
	SetWetness(FMath::FInterpConstantTo(Wetness, RainAmount, Elapsed, RainAmount > Wetness ? .24f : .046f));

	if (SkyCheck <= 0.f)
	{
		// Sun motion and shadow invalidation need not run at the render frame rate.
		SkyCheck = .25f;
		Sun->SetRelativeRotation(FRotator(Day.Pitch, Day.Yaw, 0.));
		const FLinearColor Moon(.31f, .46f, .84f);
		const FLinearColor Frost(.81f, .88f, 1.f);
		const FLinearColor Dusk(1.f, .59f, .35f);
		Sun->SetLightColor(FMath::Lerp(FMath::Lerp(Moon, Frost, Day.Brightness), Dusk,
			Day.Horizon * (1.f - Weather.CloudCover) * .82f));
		Sun->SetIntensity((1.26f + Day.Brightness * 6.6f) * (1.f - .61f * Weather.CloudCover));
		Fill->SetIntensity(1.52f + .5f * Day.Brightness + .27f * Weather.CloudCover);
		Mist->SetFogDensity(Weather.FogDensity + (1.f - Bright) * .017f);
		Mist->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.025f,.046f,.104f),
			FLinearColor(.27f,.36f,.48f), .12f + Bright * .88f));
	}
	const FVector Eye = ViewLocation();
	for (int32 I = 0; I < Lanterns.Num(); ++I)
	{
		UPointLightComponent* Lamp = Lanterns[I].Get();
		if (!Lamp) continue;
		const double D2 = FVector::DistSquared(Eye, Lamp->GetComponentLocation());
		// Keep a steady low-cost pool in the middle distance. Mesh glow survives the light fade.
		const float Power = LampPower[I] * (1.13f - Bright * .62f);
		const float Flutter = D2 > 2400. * 2400. ? 1.f :
			float(1. + .043 * std::sin(11. * Now + I * 2.1) + .035 * std::sin(21.1 * Now + I));
		if (FMath::Abs(Lamp->Intensity - Power * Flutter) > .75f)
		{
			Lamp->SetIntensity(Power * Flutter);
		}
	}
}

bool ABlackthornSurvey::UnderRoof(const FVector& Location) const
{
	// The gatehouse and striped market canopy also shelter the player outside the halls.
	if (bLivingVillage && Location.Z < 490. && Location.X > 495. && Location.X < 705.
		&& FMath::Abs(Location.Y) < 200.) return true;
	if (bLivingVillage && Location.Z < 258. && Location.X > 1085. && Location.X < 1744.
		&& Location.Y > 454. && Location.Y < 669.) return true;
	for (const auto& Pair : DoorInwards)
	{
		const FVector* Centre = ServicePoints.Find(Pair.Key);
		if (!Centre) continue;
		const FVector Delta = Location - *Centre;
		const double Depth = FVector::DotProduct(Delta, Pair.Value);
		if (Depth > -12. && Depth < 300. && FMath::Abs(Delta.Z) < 153.
			&& FMath::Abs(Delta.X * Pair.Value.Y - Delta.Y * Pair.Value.X) < 135.) return true;
	}
	return false;
}

void ABlackthornSurvey::UpdateDoors(float DeltaSeconds)
{
	DoorCheck -= DeltaSeconds;
	if (HasAuthority() && DoorCheck <= 0.f)
	{
		DoorCheck = .06f;
		int32 Mask = 0;
		for (const auto& Pair : Doors)
		{
			const ABlackthornBatch* Leaf = Pair.Get();
			if (!Leaf || Leaf->HingeSide < 0) continue;
			const FName Site = Leaf->DoorSite;
			const FVector* Home = HomeEntries.Find(Site);
			const FVector* Entry = Home ? Home : ServicePoints.Find(Site);
			const FVector* ShopIn = DoorInwards.Find(Site);
			if (!Entry || (!Home && !ShopIn)) continue;
			const FVector In = Home ? FRotator(0.,Home->Z+90.,0.).Vector() : *ShopIn;
			auto NearDoor = [&](const FVector& P, bool Civilian)
			{
				const FVector D(P.X-Entry->X,P.Y-Entry->Y,0.);
				const double Depth = FVector::DotProduct(D,In);
				const double Across = D.X*In.Y-D.Y*In.X;
				return Civilian ? Depth >= -280. && Depth < 125. && FMath::Abs(Across)<110. :
					HollowCycle::Approach(Depth,Across,P.Z-(Home ? 132. : Entry->Z));
			};
			for (const FVector_NetQuantize10& P : CivilPositions)
				if (NearDoor(P,true)) { Mask |= Leaf->DoorBit; break; }
			for (auto It=GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				const APlayerController* Player = It->Get();
				const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
				if (Pawn && NearDoor(Pawn->GetActorLocation(),false)) { Mask |= Leaf->DoorBit; break; }
			}
		}
		if (Mask != OpenDoors)
		{
			OpenDoors = Mask;
			ForceNetUpdate();
		}
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	for (const auto& Pair : Doors)
	{
		ABlackthornBatch* Leaf = Pair.Get();
		if (!Leaf) continue;
		const bool bOpen = (OpenDoors & Leaf->DoorBit) != 0;
		const float Goal = bOpen ? 1.f : 0.f;
		if (Leaf->Opening == Goal) continue;
		Leaf->Opening = FMath::FInterpConstantTo(Leaf->Opening, Goal, DeltaSeconds, bOpen ? 2.8f : 1.36f);
		Leaf->SetActorRotation(FRotator(0., -86. * Leaf->HingeSide * HollowCycle::Ease(Leaf->Opening), 0.));
	}
}


FVector ABlackthornSurvey::ViewLocation() const
{
	return !Viewer.IsValid() || !Character.IsValid() || Viewer->GetViewTarget() == this
		? Lens->GetComponentLocation() : Character->GetActorLocation();
}
