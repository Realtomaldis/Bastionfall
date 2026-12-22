#include "Blackthorn/VillageHUD.h"
#include "Blackthorn/VillageLedger.h"
#include "Blackthorn/BlackthornSurvey.h"
#include "BastionfallCharacter.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "MediaSoundComponent.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "Blackthorn/VillagePose.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace FirstLight
{
	// Last camera sample of Cut 02. The Blender pass now renders in Harvest's
	// coordinates. Only the footage changes handedness, never the level.
	const FVector Eye(2960.,-263.,168.);
	const FRotator Look = FVector(-2260.,203.,92.).Rotation();
	constexpr float Fov = 83.974426f; // 36 mm sensor, 20 mm lens

	void Align(ABastionfallCharacter& Walker, APlayerController& PC)
	{
		PC.SetControlRotation(Look);
		Walker.GetCameraBoom()->SetRelativeLocation(FVector(0.,0.,Eye.Z-Walker.GetActorLocation().Z));
		Walker.GetFollowCamera()->SetFieldOfView(Fov);
	}
}

void AVillageHUD::BeginFirstLight()
{
	bIntroStarted = true;
	Page = EPage::Prologue;
	SetMenuInput(true);
	PlayerOwner->bShowMouseCursor = false;
	PlayerOwner->SetInputMode(FInputModeGameOnly());
	auto* Walker = CastChecked<ABastionfallCharacter>(PlayerOwner->GetPawn());
	Walker->GetCharacterMovement()->StopMovementImmediately();
	FirstLight::Align(*Walker, *PlayerOwner);
	IntroProgressAt = FPlatformTime::Seconds();
	IntroPlayer = NewObject<UMediaPlayer>(this);
	IntroPlayer->SetDesiredPlayerName(TEXT("ElectraPlayer"));
	IntroPlayer->PlayOnOpen = true;
	IntroPlayer->SetLooping(false);
	IntroPlayer->OnEndReached.AddDynamic(this, &AVillageHUD::IntroEnded);
	IntroScreen = NewObject<UMediaTexture>(this);
	IntroScreen->NewStyleOutput = true;
	IntroScreen->SRGB = true;
	IntroScreen->SetMediaPlayer(IntroPlayer);
	IntroScreen->UpdateResource();
	IntroSound = NewObject<UMediaSoundComponent>(this);
	IntroSound->SetMediaPlayer(IntroPlayer);
	IntroSound->RegisterComponent();
	IntroSound->Start();
	const FString Movie = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/FirstLight.mp4"));
	UE_LOG(LogTemp,Display,TEXT("FirstLight opening %s"), *Movie);
	if (!IntroPlayer->OpenFile(Movie))
	{
		UE_LOG(LogTemp,Error,TEXT("FirstLight could not open the prologue"));
		bIntroFinished = true;
	}
}

void AVillageHUD::IntroEnded()
{
	bIntroFinished = true;
}

void AVillageHUD::CloseFirstLight()
{
	if (IntroSound)
	{
		IntroSound->Stop();
		IntroSound->SetMediaPlayer(nullptr);
		IntroSound->DestroyComponent();
		IntroSound = nullptr;
	}
	if (IntroScreen) IntroScreen->SetMediaPlayer(nullptr);
	if (IntroPlayer)
	{
		IntroPlayer->OnEndReached.RemoveDynamic(this, &AVillageHUD::IntroEnded);
		IntroPlayer->Close();
	}
	IntroScreen = nullptr;
	IntroPlayer = nullptr;
}

void AVillageHUD::EnterRuins()
{
	CloseFirstLight();
	Page = EPage::Village;
	bEntered = true;
	RuinsAt = GetWorld()->GetTimeSeconds();
	Cue(TEXT("FarCries"), .19f);
	auto* Book = PlayerOwner->FindComponentByClass<UVillageLedger>();
	auto* Survey = Book ? Book->GetSurvey() : nullptr;
	if (Survey && Survey->TroopShapes.IsValidIndex(HollowPose::KitBlade) && Survey->HarnessMaterial)
	{
		if (auto* Blade = Survey->TroopShapes[HollowPose::KitBlade].Get())
		{
			FVector Ground(2360.,-445.,0.);
			FHitResult Hit;
			if (GetWorld()->LineTraceSingleByChannel(Hit,Ground+FVector(0,0,120),Ground-FVector(0,0,150),ECC_Visibility))
				Ground = Hit.ImpactPoint;
			auto* Sword = NewObject<UStaticMeshComponent>(Survey);
			Sword->SetStaticMesh(Blade);
			Sword->SetMaterial(0,Survey->HarnessMaterial);
			Sword->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const FBox Bounds = Blade->GetBoundingBox();
			const FVector Scale = FVector(3.,10.,110.)/Bounds.GetSize();
			const FQuat Rotation = FRotationMatrix::MakeFromZX(FVector(-.6,.8,0),FVector::UpVector).ToQuat();
			Sword->SetWorldTransform(FTransform(Rotation,Ground+FVector(0,0,6)-Rotation.RotateVector(Bounds.GetCenter()*Scale),Scale));
			Sword->RegisterComponent();
			Book->FallenSword = Sword;
			UE_LOG(LogTemp,Display,TEXT("First Light sword at %s"),*Ground.ToString());
		}
	}
	PlayerOwner->FlushPressedKeys();
	SetMenuInput(false);
	APlayerCameraManager* Camera = PlayerOwner->PlayerCameraManager;
#if WITH_EDITOR
	if (FParse::Param(FCommandLine::Get(), TEXT("FirstLightAudit")) && FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")) && !GIsEditor && GetNetMode()==NM_Standalone)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("OnFoot.png"),false,false);
		FTimerHandle Review, Finish;
		GetWorldTimerManager().SetTimer(Finish, FTimerDelegate::CreateWeakLambda(this, [this]() { PlayerOwner->ConsoleCommand(TEXT("quit")); }),13.5f,false);
		FTimerHandle Command, View;
		GetWorldTimerManager().SetTimer(Command, FTimerDelegate::CreateWeakLambda(this, [this]() {
			if (auto* Book = PlayerOwner->FindComponentByClass<UVillageLedger>())
				if (auto* Map = Book->GetSurvey()) Map->ToggleView();
		}),9.f,false);
		GetWorldTimerManager().SetTimer(View, FTimerDelegate::CreateWeakLambda(this, []() {
			FScreenshotRequest::RequestScreenshot(TEXT("RuinsOverview.png"),false,false);
		}),12.f,false);
		const FVector Start = PlayerOwner->GetPawn()->GetActorLocation();
		GetWorldTimerManager().SetTimer(Review, FTimerDelegate::CreateWeakLambda(this, [this, Start]()
		{
			UE_LOG(LogTemp, Display, TEXT("FirstLight audit movement %.1f cm"), FVector::Distance(Start, PlayerOwner->GetPawn()->GetActorLocation()));
			FScreenshotRequest::RequestScreenshot(TEXT("AfterWalk.png"),false,false);
		}),8.f,false);
		PlayerOwner->GetPawn()->AddMovementInput(FirstLight::Look.Vector(),1.f);
	}
#endif
	UE_LOG(LogTemp,Display,TEXT("FirstLight handed off at %.3fs. Eye %s facing %s FOV %.3f input %d"),
		IntroSeconds, *Camera->GetCameraLocation().ToString(), *Camera->GetCameraRotation().ToString(),
		Camera->GetFOVAngle(), int32(PlayerOwner->GetPawn()->InputEnabled()));
}

void AVillageHUD::DrawFirstLight()
{
	using namespace FirstLight;
	// Let the capsule settle on the paving while the movie plays. The camera
	// is already in gameplay space when the letterbox recedes.
	Align(*CastChecked<ABastionfallCharacter>(PlayerOwner->GetPawn()), *PlayerOwner);
	const double Now = FPlatformTime::Seconds();
	const double Time = IntroPlayer->GetTime().GetTotalSeconds();
#if WITH_EDITOR
	if (FParse::Param(FCommandLine::Get(), TEXT("FirstLightAudit")) && !GIsEditor)
	{
		if (IntroSeconds < 1. && Time >= 1. && FParse::Param(FCommandLine::Get(), TEXT("FirstLightQuick")))
			IntroPlayer->Seek(FTimespan::FromSeconds(86.));
		if (IntroSeconds < 6. && Time >= 6.) FScreenshotRequest::RequestScreenshot(TEXT("Prologue.png"),false,false);
		if (IntroSeconds < 88.8 && Time >= 88.8) FScreenshotRequest::RequestScreenshot(TEXT("LastShot.png"),false,false);
	}
#endif
	if (Time > IntroSeconds)
	{
		IntroProgressAt = Now;
		IntroSeconds = Time;
	}
	if (IntroPlayer->HasError() || Now-IntroProgressAt > 20.)
	{
		UE_LOG(LogTemp,Error,TEXT("FirstLight playback stalled at %.2f. Continuing on foot."),IntroSeconds);
		bIntroFinished = true;
	}
	if (bIntroFinished)
	{
		EnterRuins();
		return;
	}
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	const float Width = FMath::Min(W,H*1280.f/540.f);
	const float Height = Width*540.f/1280.f;
	const float Opacity = 1.f - FMath::SmoothStep(89.1f,89.99f,float(Time));
	if (Time <= 0.) DrawRect(FLinearColor::Black,0,0,W,H);
	else
	{
		const float BarY = (H-Height)*.5f, BarX = (W-Width)*.5f;
		const FLinearColor Bars(0,0,0,Opacity);
		DrawRect(Bars,0,0,W,BarY);
		DrawRect(Bars,0,H-BarY,W,BarY);
		DrawRect(Bars,0,0,BarX,H);
		DrawRect(Bars,W-BarX,0,BarX,H);
	}
	if (IntroScreen->GetResource() && Time > 0.)
		DrawTexture(IntroScreen,(W-Width)*.5f,(H-Height)*.5f,Width,Height,0,0,1,1,
			FLinearColor(1,1,1,Opacity));
}

void AVillageHUD::DrawSilence(float Age)
{
	if (Age < 95.f && Age >= NextBreath)
	{
		const float Recovery = FMath::SmoothStep(0.f,95.f,Age);
		Cue(TEXT("Winded"), .57f*(1.f-Recovery));
		NextBreath = Age + 2.25 + 2.4*Recovery + FMath::FRandRange(0.f,.38f);
	}
	if (Age >= NextRaven)
	{
		Cue(TEXT("Rook"), FMath::FRandRange(.10f,.17f));
		NextRaven = Age + FMath::FRandRange(31.f,54.f);
	}
	// Project windblown motes in world space so turning leaves them behind.
	const FVector EyePos = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	FRandomStream Dust(737);
	for (int32 I=0; I<620; ++I)
	{
		FVector P(Dust.FRand()*1800.,Dust.FRand()*1800.,Dust.FRand()*1800.);
		P += FVector(28.*Age,12.*Age+14.*FMath::Sin(Age+I),-Age*Dust.FRandRange(12.f,33.f));
		P -= EyePos;
		for (int32 K=0; K<3; ++K) P[K] -= 1800.*FMath::FloorToDouble(P[K]/1800.+.5);
		const float D = P.Size();
		FVector2D Pixel;
		if (D<45 || D>900 || !PlayerOwner->ProjectWorldLocationToScreen(EyePos+P,Pixel,true)) continue;
		const float S = Unit*FMath::Clamp(710.f/D,1.f,3.f);
		DrawRect(FLinearColor(.7f,.64f,.56f,.72f*(1.f-D/900.f)),Pixel.X,Pixel.Y,S,.72f*S);
	}
	if (Age>5 && Age<18)
	{
		auto GoldText = FLinearColor::FromSRGBColor(FColor(245,185,20));
		GoldText.A = FMath::SmoothStep(5.f,7.f,Age)*(1.f-FMath::SmoothStep(15.f,18.f,Age));
		Label(TEXT("Search for survivors"),720,162,29,GoldText,600,true,true);
	}
}
