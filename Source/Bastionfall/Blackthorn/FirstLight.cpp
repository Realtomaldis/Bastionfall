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
	PlayerOwner->FlushPressedKeys();
	SetMenuInput(false);
	APlayerCameraManager* Camera = PlayerOwner->PlayerCameraManager;
#if WITH_EDITOR
	if (FParse::Param(FCommandLine::Get(), TEXT("FirstLightAudit")) && FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")) && !GIsEditor && GetNetMode()==NM_Standalone)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("OnFoot.png"),false,false);
		FTimerHandle Review, Finish;
		GetWorldTimerManager().SetTimer(Finish, FTimerDelegate::CreateWeakLambda(this, [this]() { PlayerOwner->ConsoleCommand(TEXT("quit")); }),6.5f,false);
		FTimerHandle Command, View;
		GetWorldTimerManager().SetTimer(Command, FTimerDelegate::CreateWeakLambda(this, [this]() {
			if (auto* Book = PlayerOwner->FindComponentByClass<UVillageLedger>())
				if (auto* Map = Book->GetSurvey()) Map->ToggleView();
		}),2.f,false);
		GetWorldTimerManager().SetTimer(View, FTimerDelegate::CreateWeakLambda(this, []() {
			FScreenshotRequest::RequestScreenshot(TEXT("RuinsOverview.png"),false,false);
		}),5.f,false);
		const FVector Start = PlayerOwner->GetPawn()->GetActorLocation();
		GetWorldTimerManager().SetTimer(Review, FTimerDelegate::CreateWeakLambda(this, [this, Start]()
		{
			UE_LOG(LogTemp, Display, TEXT("FirstLight audit movement %.1f cm"), FVector::Distance(Start, PlayerOwner->GetPawn()->GetActorLocation()));
			FScreenshotRequest::RequestScreenshot(TEXT("AfterWalk.png"),false,false);
		}),1.5f,false);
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
