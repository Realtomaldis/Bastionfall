#include "Blackthorn/VillageHUD.h"

#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageLedger.h"
#include "Blackthorn/VillageCycle.h"
#include "Components/AudioComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

void AVillageHUD::BeginPlay()
{
	Super::BeginPlay();
	const FString Root = FPaths::ProjectDir() / TEXT("Resources/Village");
	auto LoadFace = [this, &Root](const TCHAR* File, int32 Size)
	{
		UFont* Face = NewObject<UFont>(this);
		Face->FontCacheType = EFontCacheType::Runtime;
		Face->LegacyFontSize = Size;
		FTypefaceEntry& Entry = Face->CompositeFont.DefaultTypeface.Fonts.AddDefaulted_GetRef();
		Entry.Name = FName(TEXT("Regular"));
		Entry.Font = FFontData(Root / File, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		return Face;
	};
	Heading = LoadFace(TEXT("AlegreyaSC-Bold.ttf"), 56);
	Body = LoadFace(TEXT("Andika-Regular.ttf"), 28);
	Cover = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Hollow.jpg"));
	Icons = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Icons.png"));
	Ornament = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Trim.png"));
	Footman = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Footman.png"));
	Archer = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Archer.png"));
}

void AVillageHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsValid(Score)) Score->Stop();
	SetMenuInput(false);
	Super::EndPlay(Reason);
}

void AVillageHUD::SetMenuInput(bool bEnable)
{
	if (bMenuInput == bEnable || !IsValid(PlayerOwner)) return;
	bMenuInput = bEnable;
	PlayerOwner->bShowMouseCursor = bEnable;
	// Survey bindings are on a separate input component. Suppress the template
	// pawn (including jump) without touching the host clock or another player.
	APawn* Walker = PlayerOwner->GetPawn();
	if (bEnable)
	{
		if (Walker) Walker->DisableInput(PlayerOwner);
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerOwner->SetInputMode(Mode);
	}
	else
	{
		if (Walker && Walker == PlayerOwner->GetViewTarget()) Walker->EnableInput(PlayerOwner);
		PlayerOwner->SetInputMode(FInputModeGameOnly());
	}
}

bool AVillageHUD::Mouse(float& X, float& Y) const
{
	if (!bMenuInput || !PlayerOwner->GetMousePosition(X, Y)) return false;
	X = (X - Left) / Unit;
	Y = (Y - Top) / Unit;
	return true;
}

bool AVillageHUD::Control(FName Action, float X, float Y, float W, float H)
{
	const FControl Item{Action, X, Y, W, H};
	Controls.Add(Item);
	return Item.Contains(CursorX, CursorY);
}

void AVillageHUD::Open(EVillageSite Site, UVillageLedger& Ledger)
{
	if (Site != OpenSite)
	{
		static const FName Chimes[] = {TEXT("Castle"), TEXT("Barracks"), TEXT("Food"), TEXT("Chapel"), TEXT("Smith"), TEXT("Close")};
		Cue(Chimes[static_cast<int32>(Site)]);
	}
	OpenSite = Site;
	Choice = 0;
	ShownRevision = INDEX_NONE;
	Controls.Reset();
	Ledger.Receipt.Reset();
}

void AVillageHUD::TitleKey(FName Action)
{
	if (Page != EPage::Title)
	{
		if (Action == TEXT("Menu") || Action == TEXT("Confirm") || Action == TEXT("Interact"))
			Page = EPage::Title;
		return;
	}
	auto* Book = PlayerOwner->FindComponentByClass<UVillageLedger>();
	auto* WorldMap = Book ? Book->GetSurvey() : nullptr;
	const int32 Options = WorldMap && WorldMap->bEndlessReady && WorldMap->HasAuthority() && !WorldMap->Wave ? 4 : 3;
	if (Action == TEXT("Previous") || Action == TEXT("TurnLeft")) MenuIndex = (MenuIndex + Options - 1) % Options;
	if (Action == TEXT("Next") || Action == TEXT("TurnRight")) MenuIndex = (MenuIndex + 1) % Options;
	if (Action == TEXT("EnterVillage") || (Action == TEXT("Menu") && bEntered)) MenuIndex = 0;
	else if (Action == TEXT("Endless") && Options == 4) MenuIndex = 3;
	else if (Action == TEXT("GuidePage")) MenuIndex = 1;
	else if (Action == TEXT("CreditsPage")) MenuIndex = 2;
	else if (Action != TEXT("Confirm")) return;
	if (MenuIndex == 3 && Options == 4)
	{
		WorldMap->StartEndless();
		MenuIndex = 0;
	}
	if (MenuIndex == 0)
	{
		bEntered = true;
		Page = EPage::Village;
		SetMenuInput(false);
	}
	else Page = MenuIndex == 1 ? EPage::Guide : EPage::Credits;
}

void AVillageHUD::HandleKey(FName Action)
{
	UVillageLedger* Ledger = PlayerOwner->FindComponentByClass<UVillageLedger>();
	if (!Ledger) return;
	if (Action == TEXT("Select") && !BlocksRun() && OpenSite == EVillageSite::None)
	{
		const auto* Map = Ledger->GetSurvey();
		if (Map && Map->Wave && Map->BastionHP) Ledger->ServerCut();
		return;
	}
	if (Action == TEXT("Select"))
	{
		float X, Y;
		if (!Mouse(X, Y)) return;
		for (const FControl& Item : Controls)
		{
			if (Item.Contains(X, Y))
			{
				Action = Item.Action;
				break;
			}
		}
		if (Action == TEXT("Select")) return;
	}
	if (ShowingTitle())
	{
		TitleKey(Action);
		Controls.Reset();
		return;
	}
	if (Action == TEXT("Menu"))
	{
		if (OpenSite != EVillageSite::None) Open(EVillageSite::None, *Ledger);
		else
		{
			Page = EPage::Title;
			MenuIndex = 0;
		}
		return;
	}
	if (Action == TEXT("Interact"))
	{
		Open(OpenSite == EVillageSite::None ? Ledger->Nearby() : EVillageSite::None, *Ledger);
		return;
	}
	if (OpenSite == EVillageSite::None)
	{
		if (Action == TEXT("GuideSite"))
		{
			const uint8 Next = static_cast<uint8>(Destination) + 1;
			Destination = Next > static_cast<uint8>(EVillageSite::None) ? EVillageSite::Castle : static_cast<EVillageSite>(Next);
		}
		return;
	}
	if (Ledger->Nearby() != OpenSite)
	{
		Open(EVillageSite::None, *Ledger);
		return;
	}

	const FVillageRoster& Roster = Ledger->GetRoster();
	if (!Roster.Defenders.IsValidIndex(Slot) || Ledger->bAwaitingReply || Ledger->bShowRecruit) return;
	const int32 Count = Roster.Defenders.Num();
	const bool bPrevious = Action == TEXT("TurnLeft") || Action == TEXT("Previous");
	const bool bNext = Action == TEXT("TurnRight") || Action == TEXT("Next");
	if (OpenSite == EVillageSite::Castle)
	{
		if (Action == TEXT("Confirm"))
		{
			Open(EVillageSite::None, *Ledger);
			return;
		}
		if (bPrevious || bNext || Action == FName(FVillageRoster::Name(Slot))) Cue(TEXT("Page"));
		const int32 OldSlot = Slot;
		if (bPrevious || bNext) Slot = (Slot + Count + (bNext ? 1 : -1)) % Count;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (Action == FName(FVillageRoster::Name(Index)))
			{
				Slot = Index;
				if (OldSlot != Slot) Cue(TEXT("Page"));
			}
		}
		return;
	}
	if (Action == TEXT("Confirm"))
	{
		// Only buy a quote already displayed for this exact selection and revision.
		if (ShownRevision != Roster.Revision || Roster.Quote(OpenSite, Choice, Slot).Blocked)
		{
			Cue(TEXT("Denied"));
			return;
		}
		ShownRevision = INDEX_NONE;
		Ledger->bAwaitingReply = true;
		Ledger->Receipt.Reset();
		Ledger->ServerOrder(static_cast<uint8>(OpenSite), Choice, Slot, Roster.Revision);
		return;
	}
	if (Action == TEXT("BuyFirst") || Action == TEXT("BuySecond"))
		Choice = Action == TEXT("BuyFirst") ? 0 : 1;
	else if (bPrevious || bNext)
	{
		if (OpenSite == EVillageSite::Barracks || Action == TEXT("Previous") || Action == TEXT("Next"))
			Choice = 1 - Choice;
		else Slot = (Slot + Count + (bNext ? 1 : -1)) % Count;
	}
	else return;
	Cue(TEXT("Choose"), .32f);
	ShownRevision = INDEX_NONE;
	Ledger->Receipt.Reset();
}

void AVillageHUD::DrawHUD()
{
	Super::DrawHUD();
	Controls.Reset();
	if (!Canvas || !PlayerOwner || !PlayerOwner->GetPawn())
	{
		OpenSite = EVillageSite::None;
		SetMenuInput(false);
		return;
	}
	UVillageLedger* Ledger = PlayerOwner->FindComponentByClass<UVillageLedger>();
	const ABlackthornSurvey* Map = Ledger ? Ledger->GetSurvey() : nullptr;
	if (!Map || !Ledger->GetRoster().Defenders.IsValidIndex(Slot) || Canvas->SizeX <= 0 || Canvas->SizeY <= 0)
	{
		SetMenuInput(false);
		return;
	}
	UpdateScore(*Map);
	const int32 Health = Ledger->GetRoster().Defenders[0].Health;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Health < LastLeaderHealth) HurtAt = Now;
	LastLeaderHealth = Health;
	if (Now-HurtAt < .32 && !BlocksRun() && PlayerOwner->GetViewTarget() == PlayerOwner->GetPawn())
	{
		const float W = Canvas->SizeX, H = Canvas->SizeY;
		const float Fade = 1.f - float((Now-HurtAt)/.32);
		for (int32 I=0; I<16; ++I)
		{
			const float X = W*.009f, Y = H*.009f;
			const FLinearColor RedEdge(.68f,.012f,.018f,.48f*Fade*Fade*(1.f-I/16.f));
			DrawRect(RedEdge,0,I*Y,W,Y);
			DrawRect(RedEdge,0,H-(I+1)*Y,W,Y);
			DrawRect(RedEdge,I*X,0,X,H);
			DrawRect(RedEdge,W-(I+1)*X,0,X,H);
		}
	}
	Unit = FMath::Min(Canvas->SizeX / 1440.f, Canvas->SizeY / 810.f);
	Left = (Canvas->SizeX - 1440.f * Unit) * .5f;
	Top = (Canvas->SizeY - 810.f * Unit) * .5f;
	if (Map->Wave && !Map->BastionHP)
	{
		OpenSite = EVillageSite::None;
		SetMenuInput(false);
		DrawGuide(*Map, *Ledger, EVillageSite::None);
		return;
	}
	if (PlayerOwner->GetViewTarget() != PlayerOwner->GetPawn())
	{
		OpenSite = EVillageSite::None;
		SetMenuInput(false);
		// The north and gate bookmarks remain unobstructed for visual comparisons.
		if (Map->InCommandView() && PlayerOwner->GetViewTarget() == Map)
			DrawGuide(*Map, *Ledger, EVillageSite::None);
		return;
	}
	if (!Mouse(CursorX, CursorY)) CursorX = CursorY = -1.f;
	if (ShowingTitle())
	{
		SetMenuInput(true);
		DrawTitle(*Map);
		return;
	}
	const EVillageSite Nearby = Ledger->Nearby();
	// Edge-triggered so closing or hiring while inside never immediately reopens.
	EVillageSite Entered = EVillageSite::None;
	if (Nearby != EVillageSite::None)
	{
		const FName Site(UVillageLedger::Title(Nearby));
		const FVector* Door = Map->ServicePoints.Find(Site);
		const FVector* In = Map->DoorInwards.Find(Site);
		if (Door && In)
		{
			const FVector Delta = PlayerOwner->GetPawn()->GetActorLocation() - *Door;
			if (HollowCycle::Inside(FVector::DotProduct(Delta, *In), Delta.X * In->Y - Delta.Y * In->X,
				Delta.Z, InsideSite == Nearby)) Entered = Nearby;
		}
	}
	if (Ledger->bShowRecruit)
	{
		InsideSite = Entered;
		Ledger->bShowRecruit = false;
		OpenSite = EVillageSite::None;
	}
	else if (InsideSite != Entered)
	{
		InsideSite = Entered;
		Open(Entered, *Ledger);
	}
	if (OpenSite != Nearby && OpenSite != EVillageSite::None) Open(EVillageSite::None, *Ledger);
	SetMenuInput(OpenSite != EVillageSite::None);
	if (bMenuInput)
	{
		DrawPanel(*Map, *Ledger);
		ShownRevision = Ledger->GetRoster().Revision;
	}
	else DrawGuide(*Map, *Ledger, Nearby);
}

USoundWave* AVillageHUD::Recording(FName Sound)
{
	if (const auto* Found = Sounds.Find(Sound)) return Found->Get();
	const FString Path = FString::Printf(TEXT("/Game/BlackthornAudio/%s.%s"), *Sound.ToString(), *Sound.ToString());
	auto* WaveAsset = LoadObject<USoundWave>(nullptr, *Path);
	Sounds.Add(Sound, WaveAsset);
	return WaveAsset;
}

void AVillageHUD::Cue(FName Sound, float Volume)
{
	if (auto* Clip = Recording(Sound))
		UGameplayStatics::PlaySound2D(this, Clip, Volume);
}

void AVillageHUD::TroopCue(FName Sound, FVector Origin)
{
	if (!PlayerOwner || !PlayerOwner->PlayerCameraManager) return;
	const auto Range = FVector::Dist(PlayerOwner->PlayerCameraManager->GetCameraLocation(), Origin);
	const float Gain = FMath::Clamp(1.f - float(Range / 1650.), 0.f, 1.f);
	if (Gain > .02f)
		Cue(Sound, Gain * (Sound.ToString().StartsWith(TEXT("Step")) ? .14f : .45f));
}

void AVillageHUD::UpdateScore(const ABlackthornSurvey& Map)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (LastHP > Map.BastionHP && Map.BastionHP && Now >= NextCrack)
	{
		static const FName Cracks[] = {TEXT("Crack0"), TEXT("Crack1"), TEXT("Crack2")};
		Cue(Cracks[FMath::RandHelper(3)], .72f);
		NextCrack = Now + .32;
	}
	if (!Map.BastionHP && LastHP > 0) Cue(TEXT("Fall"), .8f);
	LastHP = Map.BastionHP;
	const bool bBattle = !ShowingTitle() && Map.Wave > 0 && Map.Countdown == 0;
	const FName Desired = Map.BastionHP ? FName(bBattle ? TEXT("AshMarch") : TEXT("Lanterns")) : NAME_None;
	if (Desired == Playing) return;
	if (IsValid(Score)) Score->FadeOut(.85f, 0.f);
	Score = nullptr;
	Playing = Desired;
	if (Playing.IsNone()) return;
	if (auto* Theme = Recording(Playing))
	{
		Score = UGameplayStatics::CreateSound2D(this, Theme);
		if (Score) Score->FadeIn(.75f, bBattle ? .43f : .36f);
	}
}
