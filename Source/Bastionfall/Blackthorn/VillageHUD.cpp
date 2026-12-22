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
#include "Blackthorn/VillageGuard.h"
#include "ImageUtils.h"
#include "Misc/ScopeExit.h"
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
	Icons = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Sigils.png"));
	Brush = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Drybrush.png"));
	Chart = FImageUtils::ImportFileAsTexture2D(Root / TEXT("HollowChart.png"));
	Armoury = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Armoury.png"));
	Arc = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Arc.png"));
	Ornament = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Trim.png"));
	Footman = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Footman.png"));
	Archer = FImageUtils::ImportFileAsTexture2D(Root / TEXT("Archer.png"));
	// Keep synchronous loading of these short cues out of the first exchange.
	for (const TCHAR* Name : {TEXT("Sweep"),TEXT("Lunge"),TEXT("Buckler"),TEXT("Ring"),
		TEXT("Rivet"),TEXT("Crush"),TEXT("Fletch"),TEXT("Kindle"),TEXT("Cinder"),
		TEXT("Step0"),TEXT("Step1"),TEXT("Step2"),TEXT("Loose"),TEXT("Strike"),TEXT("WarHorn"),TEXT("WarHornFifth")})
	{
		Recording(FName(Name));
	}
}

void AVillageHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	CloseFirstLight();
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
	if ((!bMenuInput && !PlayerOwner->bShowMouseCursor) || !PlayerOwner->GetMousePosition(X, Y)) return false;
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
	const bool bEndless = WorldMap && WorldMap->bEndlessReady && WorldMap->HasAuthority() && !WorldMap->Wave;
	const bool bStory = bEndless && !bEntered && GetNetMode() == NM_Standalone;
	const bool bReturn = WorldMap && WorldMap->IsFirstLight();
	const int32 Options = bStory ? 5 : (bEndless || bReturn ? 4 : 3);
	if (Action == TEXT("Previous") || Action == TEXT("TurnLeft")) MenuIndex = (MenuIndex + Options - 1) % Options;
	if (Action == TEXT("Next") || Action == TEXT("TurnRight")) MenuIndex = (MenuIndex + 1) % Options;
	if (Action == TEXT("EnterVillage") || (Action == TEXT("Menu") && bEntered)) MenuIndex = 0;
	else if (Action == TEXT("Endless") && bEndless) MenuIndex = 3;
	else if (Action == TEXT("Story") && bStory) MenuIndex = 4;
	else if (Action == TEXT("ReturnVillage") && bReturn) MenuIndex = 3;
	else if (Action == TEXT("GuidePage")) MenuIndex = 1;
	else if (Action == TEXT("CreditsPage")) MenuIndex = 2;
	else if (Action != TEXT("Confirm")) return;
	if (MenuIndex == 4 && bStory)
	{
		UGameplayStatics::OpenLevel(this, TEXT("/Game/BlackthornHollow_Story/L_FirstLight"));
		return;
	}
	if (MenuIndex == 3 && bReturn)
	{
		UGameplayStatics::OpenLevel(this, TEXT("/Game/BlackthornHollow_Harvest/L_BlackthornHollow"));
		return;
	}
	if (MenuIndex == 3 && bEndless)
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
	if (Page == EPage::Prologue)
	{
		if (Action == TEXT("Confirm") && IntroSeconds > .5) bIntroFinished = true;
		return;
	}
	UVillageLedger* Ledger = PlayerOwner->FindComponentByClass<UVillageLedger>();
	if (!Ledger) return;
	if (Action == TEXT("Select") && !BlocksRun() && OpenSite == EVillageSite::None)
	{
		const auto* Map = Ledger->GetSurvey();
		if (Map && Map->Wave && Map->BastionHP) Ledger->RequestCut();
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
		if (Action == TEXT("Confirm") && !bMenuInput)
		{
			if (auto* Map = Ledger->GetSurvey()) Map->StartWave();
		}
		else if (Action == TEXT("GuideSite"))
		{
			const uint8 Next = static_cast<uint8>(Destination) + 1;
			Destination = Next > static_cast<uint8>(EVillageSite::None) ? EVillageSite::Castle : static_cast<EVillageSite>(Next);
		}
		return;
	}

	const FVillageRoster& Roster = Ledger->GetRoster();
	if (!Roster.Defenders.IsValidIndex(Slot) || Ledger->bAwaitingReply) return;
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
		if (bPrevious || bNext || Action == FName(*FVillageRoster::Name(Slot))) Cue(TEXT("Page"));
		const int32 OldSlot = Slot;
		if (bPrevious || bNext) Slot = (Slot + Count + (bNext ? 1 : -1)) % Count;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (Action == FName(*FVillageRoster::Name(Index)))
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

void AVillageHUD::Threat(FVector Origin, double Remaining, bool bSpell)
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (ThreatEnd > Time && ThreatEnd < Time+Remaining-.005) return;
	ThreatEnd = Time+Remaining;
	bArcane = bSpell;
	ThreatOrigin = Origin;
}

void AVillageHUD::ConfirmContact(int32 Kind, float Bearing)
{
	Confirmation = Kind;
	ConfirmAt = GetWorld()->GetTimeSeconds();
	// A normal block still takes chip damage. A parry takes none.
	if (Kind == 7 || Kind == 5)
	{
		DamageCueAt = ConfirmAt;
		DamageBearing = Bearing;
	}
}

bool AVillageHUD::CommandAction(FName Action, ABlackthornSurvey& Map, UVillageLedger& Ledger)
{
	if (Map.Riding || Ledger.BoundSlot) return false;
	if (Shopping())
	{
		HandleKey(Action);
		return true;
	}
	if (Action!=TEXT("Select")) return false;
	float X,Y;
	if (!Mouse(X,Y)) return false;
	const auto& Members = Ledger.GetRoster().Defenders;
	// Later controls draw on top of world labels.
	for (int32 Index=Controls.Num()-1; Index>=0; --Index)
	{
		const auto Item = Controls[Index];
		if (!Item.Contains(X,Y)) continue;
		if (Item.Action==TEXT("MoreTroops"))
		{
			RosterPage = (RosterPage+1)%FMath::DivideAndRoundUp(Members.Num(),10);
			return true;
		}
		for (uint8 Id=0; Id<uint8(EVillageSite::None); ++Id)
		{
			const auto Site = EVillageSite(Id);
			if (Item.Action!=FName(UVillageLedger::Title(Site))) continue;
			Slot = Members.IsValidIndex(Map.Chosen) ? Map.Chosen : 0;
			Open(Site,Ledger);
			return true;
		}
		for (int32 I=0; I<Members.Num(); ++I)
		{
			if (Item.Action!=FName(*FVillageRoster::Name(I))) continue;
			if (!Members[I].Health) return true;
			if (!I) { Map.Walk(); return true; }
			if (!Ledger.Recruits.IsValidIndex(I) || !IsValid(Ledger.Recruits[I])) return true;
			if (Map.Chosen==I) Ledger.ServerBind(I);
			else
			{
				Map.Chosen=I;
				Map.Focus=Ledger.Recruits[I]->GetActorLocation();
				Map.Focus.Z=0.;
				Cue(TEXT("Choose"),.32f);
			}
			return true;
		}
	}
	return false;
}

void AVillageHUD::DrawCommand(const ABlackthornSurvey& Map, const UVillageLedger& Ledger)
{
	const auto Ink=FLinearColor::FromSRGBColor(FColor(20,21,22,244));
	const auto Gold=FLinearColor::FromSRGBColor(FColor(245,185,20));
	const auto PanelInk=FLinearColor::FromSRGBColor(FColor(242,239,229));
	auto Chip = [&](FName Action,const FString& Text,float X,float Y,float W,bool Selected,FLinearColor Tint)
	{
		const bool Hot = Control(Action,X,Y,W,34);
		if (Hot || Selected) Tint=Gold;
		Frame(X,Y,W,34,Hot || Selected ? Tint : Ink,Hot || Selected ? Tint : FLinearColor(.12f,.15f,.16f),6);
		Label(Text,X+W*.5f,Y+17,22,Hot || Selected ? Ink : Tint,W-12,true);
	};
	for (uint8 Id=0; Id<uint8(EVillageSite::None); ++Id)
	{
		const FString Title = UVillageLedger::Title(EVillageSite(Id));
		const FName Key(*Title);
		const FVector* Door = Map.ServicePoints.Find(Key);
		if (!Door) continue;
		FVector2D P;
		if (PlayerOwner->ProjectWorldLocationToScreen(*Door+FVector(0,0,190),P))
		{
			const float X=(P.X-Left)/Unit, Y=(P.Y-Top)/Unit;
			if (X>225 && X<1120 && Y>180 && Y<650)
			{
				DrawLine(P.X,P.Y,P.X,P.Y+13*Unit,Gold,2*Unit);
				Chip(Key,Title,X-58,Y-34,116,false,Gold);
			}
		}
	}
	Label(TEXT("VILLAGE"),35,133,19,Gold,156);
	for (uint8 Id=0; Id<uint8(EVillageSite::None); ++Id)
	{
		const FString Title = UVillageLedger::Title(EVillageSite(Id));
		if (Map.ServicePoints.Contains(FName(*Title)))
			Chip(FName(*Title),Title,35,156+Id*39,156,false,Gold);
	}
	const auto& Members = Ledger.GetRoster().Defenders;
	RosterPage = FMath::Clamp(RosterPage,0,(Members.Num()-1)/10);
	Label(TEXT("GARRISON"),1170,133,19,PanelInk,230);
	for (int32 I=RosterPage*10; I<FMath::Min(RosterPage*10+10,Members.Num()); ++I)
	{
		const auto& M = Members[I];
		const FString Name = FVillageRoster::Name(I);
		const FString Row = FString::Printf(TEXT("%s   /   %s   %d"),*Name,I ? M.Definition().Name : TEXT("Leader"),M.Health);
		Chip(FName(*Name),Row,1170,156+39*(I%10),235,I && I==Map.Chosen,M.Health ? PanelInk : FLinearColor::Gray);
	}
	if (Members.Num()>10) Chip(TEXT("MoreTroops"),TEXT("Next page  >"),1170,546,235,false,PanelInk);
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
	if (Map->IsFirstLight())
	{
		if (!bIntroStarted) BeginFirstLight();
		if (Page == EPage::Prologue)
		{
			DrawFirstLight();
			return;
		}
	}
	else UpdateScore(*Map);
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
	if (Map->IsFirstLight() && RuinsAt >= 0 && Page == EPage::Village && Overlay.IsNone() &&
		PlayerOwner->GetViewTarget() == PlayerOwner->GetPawn() && !Shopping())
	{
		SetMenuInput(false);
		DrawSilence(float(Now-RuinsAt));
		if (Now-RuinsAt < 150.) return;
	}
	// Paint over every local view, including an open map or shop.
	ON_SCOPE_EXIT
	{
		if (StartedWave && Map->BastionHP && !ShowingTitle())
			DrawWaveCall(Now-WaveStartTime);
	};
	if (!Overlay.IsNone() && Map->BastionHP) { DrawField(*Map,*Ledger); return; }
	if (Map->Wave && !Map->BastionHP)
	{
		OpenSite = EVillageSite::None;
		SetMenuInput(false);
		DrawGuide(*Map, *Ledger, EVillageSite::None);
		return;
	}
	if (!ShowingTitle() && !BlocksRun())
	{
		for (const auto& Mark : Map->Marks)
		{
			if (!Mark.bHighlight) continue;
			const double AgeSeconds = Mark.Age;
			const FVector WorldPoint = Mark.Position+Mark.Velocity*AgeSeconds-
				FVector(0,0,.5*Mark.Gravity*AgeSeconds*AgeSeconds);
			FVector2D Pixel, Trail;
			if (!PlayerOwner->ProjectWorldLocationToScreen(WorldPoint,Pixel,true) ||
				!PlayerOwner->ProjectWorldLocationToScreen(WorldPoint-Mark.Axis*Mark.Length*.65,Trail,true)) continue;
			const float Strength = 1.f-Mark.Age/Mark.Duration;
			const bool bHot = Mark.Colour.R > 1.f;
			const float Stroke = Unit*(bHot ? 2.f : 3.f);
			const FLinearColor Tint = bHot ? FLinearColor(1.f,.73f,.26f,Strength) : FLinearColor(.85f,.41f,.12f,Strength);
			DrawLine(Pixel.X,Pixel.Y,Trail.X,Trail.Y,Tint,Stroke);
		}
	}
	if (PlayerOwner->GetViewTarget() != PlayerOwner->GetPawn())
	{
		if (Map->InCommandView() && PlayerOwner->GetViewTarget()==Map && !Map->Riding)
		{
			if (!Mouse(CursorX,CursorY)) CursorX=CursorY=-1.f;
			if (Shopping())
			{
				DrawPanel(*Map,*Ledger);
				ShownRevision=Ledger->GetRoster().Revision;
				return;
			}
		}
		else OpenSite = EVillageSite::None;
		SetMenuInput(false);
		// The north and gate bookmarks remain unobstructed for visual comparisons.
		if (Map->InCommandView() && PlayerOwner->GetViewTarget() == Map)
		{
			const auto PanelInk=FLinearColor::FromSRGBColor(FColor(245,185,20));
			const int32 Selected = Map->Riding ? Map->Riding : Map->Chosen;
			const auto& Members = Ledger->GetRoster().Defenders;
			if (!Map->Riding)
			{
				DrawGuide(*Map, *Ledger, EVillageSite::None);
				for (int32 I=1; I<Ledger->Recruits.Num(); ++I)
				{
					const auto* Soldier = Ledger->Recruits[I].Get();
					FVector2D P;
					if (!IsValid(Soldier) || !Members.IsValidIndex(I) || !Members[I].Health ||
						!PlayerOwner->ProjectWorldLocationToScreen(Soldier->GetActorLocation(),P)) continue;
					const float W = Unit*(I==Selected ? 44.f : 25.f);
					DrawRect(FLinearColor::Black,P.X-W/2-1,P.Y-24*Unit-1,W+2,5*Unit+2);
					DrawRect(I==Selected ? PanelInk : FLinearColor(.8f,.56f,.23f),P.X-W/2,P.Y-24*Unit,
						W*Members[I].Health/Members[I].MaxHealth(),5*Unit);
				}
				DrawCommand(*Map,*Ledger);
			}
			else
			{
				DrawRect(PanelInk,Canvas->SizeX*.5-2,Canvas->SizeY*.5-2,4,4);
			}
			FString Hint = Map->IsFirstLight() ? TEXT("Search for survivors") :
				TEXT("Select Barracks to recruit a Footman or Archer");
			if (Selected && Members.IsValidIndex(Selected) && Members[Selected].Health)
			{
				const auto& M = Members[Selected];
				const FString Key = Map->ReviewKeys.FindRef(TEXT("Interact")).GetDisplayName().ToString();
				Hint = FString::Printf(TEXT("%s   /   %s    %d / %d HP     %s    [%s] %s"),
					*FVillageRoster::Name(Selected),M.Definition().Name,M.Health,M.MaxHealth(),
					Map->Riding ? (M.ClassId ? TEXT("Shoot / Aim   Up / Down switch") : TEXT("Strike / Guard   Up / Down switch")) : TEXT(""),
					*Key,Map->Riding ? TEXT("Release") : TEXT("Bind"));
			}
			else if (Members.Num()>1) Hint = TEXT("Click a soldier or choose a name   /   F to bind");
			Frame(384,667,672,53,FLinearColor::FromSRGBColor(FColor(20,21,22,238)),PanelInk);
			Label(Hint,720,694,24,PanelInk,642,true);
			if (Map->Riding && Map->NextWaveAt>0.) DrawForecast(*Map,38);
			DrawField(*Map,*Ledger);
		}
		return;
	}
	if (!Mouse(CursorX, CursorY)) CursorX = CursorY = -1.f;
	if (ShowingTitle())
	{
		SetMenuInput(true);
		DrawTitle(*Map);
		return;
	}
	if (Map->Wave && Health && !BlocksRun())
	{
		const FVector2D Middle(Canvas->SizeX*.5,Canvas->SizeY*.5);
		const float DamageOpacity = float(HollowCombat::DamageAlpha(Now-DamageCueAt));
		if (DamageOpacity > 0.f && PlayerOwner->GetViewTarget() == PlayerOwner->GetPawn())
		{
			const double BearingRad = FMath::DegreesToRadians(double(DamageBearing)-PlayerOwner->GetControlRotation().Yaw);
			const FVector2D Outward(FMath::Sin(BearingRad),-FMath::Cos(BearingRad));
			const FVector2D Tangent(-Outward.Y,Outward.X);
			const FVector2D Apex = Middle+Outward*(155.*Unit);
			for (double Sign : {-1.,1.})
			{
				const FVector2D Wing = Apex+(Tangent*(Sign*32.)-Outward*17.)*Unit;
				DrawLine(Apex.X,Apex.Y,Wing.X,Wing.Y,FLinearColor(.10f,.008f,.003f,DamageOpacity),10.f*Unit);
				DrawLine(Apex.X,Apex.Y,Wing.X,Wing.Y,FLinearColor(1.f,.075f,.025f,DamageOpacity),6.f*Unit);
			}
		}
		// One closing pair of brackets for the nearest deadline. Keep the aim point clear.
		if (ThreatEnd > Now)
		{
			const FVector Local = FRotator(0,PlayerOwner->GetControlRotation().Yaw,0).UnrotateVector(
				ThreatOrigin-PlayerOwner->GetPawn()->GetActorLocation());
			const FVector2D Out = FVector2D(Local.Y,-Local.X).GetSafeNormal();
			const FVector2D Across(-Out.Y,Out.X);
			const FVector2D Centre = Middle+Out*(78.*Unit);
			const double SecondsToImpact = ThreatEnd-Now;
			const bool bImminent = SecondsToImpact <= HollowMelee::ParryWindow;
			const double Gap = SecondsToImpact*68.*Unit;
			const FLinearColor Ink = bArcane ? FLinearColor(.21f,.89f,.68f,.92f) : FLinearColor(1.f,.4f,.095f,.92f);
			// The centre notch lights at the melee timing window. Arrows
			// retain their distinct colour because they can only be blocked.
			if (bImminent)
			{
				const FVector2D Tip = Centre+Out*(13.*Unit);
				const FLinearColor Signal = bArcane ? Ink : FLinearColor(1.f,.84f,.41f,1.f);
				DrawLine(Centre.X,Centre.Y,Tip.X,Tip.Y,Signal,3.5f*Unit);
			}
			for (double Sign : {-1.,1.})
			{
				const FVector2D A = Centre+Across*(Sign*Gap);
				const FVector2D B = A+Across*(Sign*12.*Unit)+Out*(7.*Unit);
				DrawLine(A.X,A.Y,B.X,B.Y,Ink,2.5f*Unit);
			}
		}
		if (Now-ConfirmAt < .22 && Confirmation != 7)
		{
			const float Alpha = 1.f-float((Now-ConfirmAt)/.22);
			const FLinearColor Ink = Confirmation == 6 ? FLinearColor(1.f,.65f,.14f,Alpha) :
				Confirmation == 5 ? FLinearColor(.35f,.7f,1.f,Alpha) : FLinearColor(.96f,.9f,.78f,Alpha);
			for (double X : {-1.,1.})
				for (double Y : {-1.,1.})
				{
					const FVector2D D(X*Unit,Y*Unit);
					const FVector2D A = Middle+D*(14.-6.*Alpha);
					const FVector2D B = A+D*(Confirmation == 6 ? 11. : 6.);
					DrawLine(A.X,A.Y,B.X,B.Y,Ink,2.f*Unit);
				}
		}
	}
	const EVillageSite Nearby = Ledger->Nearby();
	// Track doorway crossings even while shopping so Exit stays closed.
	EVillageSite Entered = EVillageSite::None;
	const EVillageSite DoorSite = Nearby != EVillageSite::None ? Nearby : InsideSite;
	if (DoorSite != EVillageSite::None)
	{
		const FName Site(UVillageLedger::Title(DoorSite));
		const FVector* Door = Map->ServicePoints.Find(Site);
		const FVector* In = Map->DoorInwards.Find(Site);
		if (Door && In)
		{
			const FVector Delta = PlayerOwner->GetPawn()->GetActorLocation() - *Door;
			if (HollowCycle::Inside(FVector::DotProduct(Delta, *In), Delta.X * In->Y - Delta.Y * In->X,
				Delta.Z, InsideSite == DoorSite)) Entered = DoorSite;
		}
	}
	// A recruit crossing the doorway can briefly obscure the service point.
	// Keep the panel open. ServerOrder still validates range on every purchase.
	if (!bFreeCursor && OpenSite == EVillageSite::None && Entered != EVillageSite::None && InsideSite != Entered)
		Open(Entered, *Ledger);
	InsideSite = Entered;
	SetMenuInput(OpenSite != EVillageSite::None);
	if (bMenuInput)
	{
		DrawPanel(*Map, *Ledger);
		ShownRevision = Ledger->GetRoster().Revision;
	}
	else { DrawGuide(*Map, *Ledger, Nearby); DrawField(*Map,*Ledger); }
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
	if (Gain <= .02f) return;
	const double Time = GetWorld()->GetTimeSeconds();
	const bool bStep = Sound == TEXT("Step0") || Sound == TEXT("Step1") || Sound == TEXT("Step2");
	if (bStep && Time < NextStep) return;
	if (bStep) NextStep = Time+.068;
	if (Time >= ResetVoices) { ResetVoices = Time+.1; Voices = 0; }
	if (Voices >= 6) return;
	if (auto* Clip = Recording(Sound))
	{
		++Voices;
		UGameplayStatics::PlaySound2D(this,Clip,Gain*(bStep ? .14f : .46f)*FMath::FRandRange(.89f,1.f),
			FMath::FRandRange(.94f,1.06f));
	}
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
	if (!ShowingTitle() && Map.Wave > AnnouncedWave && Map.bPreparingWave && Map.BastionHP)
	{
		AnnouncedWave = Map.Wave;
		Cue(TEXT("Alarm"),.62f);
	}
	if (Map.Wave>StartedWave && !Map.bPreparingWave && Map.BastionHP)
	{
		StartedWave = Map.Wave;
		if (!ShowingTitle())
		{
			WaveStartTime = Now;
			const bool Fifth = StartedWave%5==0;
			Cue(Fifth ? TEXT("WarHornFifth") : TEXT("WarHorn"),Fifth ? 1.f : .78f);
		}
	}
	const bool bBattle = !ShowingTitle() && Map.Wave > 0 && !Map.bPreparingWave;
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
