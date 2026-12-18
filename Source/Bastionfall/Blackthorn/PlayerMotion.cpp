#include "Blackthorn/PlayerMotion.h"
#include "Blackthorn/WatchMesh.h"
#include "Blackthorn/BlackthornSurvey.h"
#include "Blackthorn/VillageMelee.h"
#include "Blackthorn/VillageExchange.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInterface.h"

void FPlayerMotion::Hide()
{
	if (Mesh.IsValid() && Mesh->IsVisible())
	{
		Mesh->SetVisibility(false,true);
		Active = NAME_None;
		Stamp = -1.;
	}
}

bool FPlayerMotion::Update(ABlackthornSurvey& Map, USceneComponent* Parent, const FTransform& Placement,
	bool bFirstPerson, float Delta, double Speed, double Now, int32 Beat, double Start,
	uint8 Line, bool bGuard, bool bAir, bool bDown, int32 Hit, double HitAt)
{
	const auto* Kit = Map.Company.Find(TEXT("Player"));
	if (!Kit || bFailed || !Map.HarnessMaterial) return false;
	if (!Mesh.IsValid())
	{
		auto* Model = bFirstPerson ? Kit->Arms.Get() : Kit->Model.Get();
		if (!Model || !Kit->Sword || !Kit->Shield || !Kit->Graph) return false;
		const auto& Ref = Model->GetRefSkeleton();
		auto Shoulder = [&](int32 Index)
		{
			FTransform Joint = Ref.GetRefBonePose()[Index];
			while ((Index = Ref.GetParentIndex(Index)) != INDEX_NONE)
				Joint = Joint * Ref.GetRefBonePose()[Index];
			return Joint.GetLocation();
		};
		const int32 L = Ref.FindBoneIndex(TEXT("upper_l")), R = Ref.FindBoneIndex(TEXT("upper_r"));
		if (L == INDEX_NONE || R == INDEX_NONE) return false;
		Align = FRotationMatrix::MakeFromYZ(Shoulder(R)-Shoulder(L),FVector::UpVector).ToQuat().Inverse();
		auto Make = [&](USkeletalMesh* Asset, USkeletalMeshComponent* Leader)
		{
			USkeletalMeshComponent* Part = bFirstPerson && !Leader ?
				NewObject<UWatchMesh>(Parent->GetOwner()) : NewObject<USkeletalMeshComponent>(Parent->GetOwner());
			Part->SetupAttachment(Leader ? Leader : Parent);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCanEverAffectNavigation(false);
			Part->SetOnlyOwnerSee(bFirstPerson);
			Part->SetCastShadow(!bFirstPerson);
			Part->SetBoundsScale(2.f);
			Part->SetSkinnedAssetAndUpdate(Asset,true);
			Part->SetMaterial(0,Map.HarnessMaterial.Get());
			if (!Leader) Part->SetAnimInstanceClass(Kit->Graph.Get());
			Part->RegisterComponent();
			if (Leader) Part->SetLeaderPoseComponent(Leader);
			return Part;
		};
		Mesh = Make(Model,nullptr);
		if (!Cast<UCompanyAnimInstance>(Mesh->GetAnimInstance()))
		{
			Mesh->DestroyComponent();
			bFailed = true;
			return false;
		}
		if (bFirstPerson)
		{
			auto* ViewMesh = CastChecked<UWatchMesh>(Mesh.Get());
			if (!ViewMesh->BindViewArms(Ref,Align))
			{
				ViewMesh->DestroyComponent();
				bFailed = true;
				return false;
			}
			ViewMesh->AddTickPrerequisiteActor(&Map);
			ViewMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
		Make(Kit->Sword.Get(),Mesh.Get());
		Make(Kit->Shield.Get(),Mesh.Get());
		UE_LOG(LogTemp,Display,TEXT("BHPlayer bound %s view=%s"),*Model->GetName(),
			bFirstPerson ? TEXT("camera grips") : TEXT("world"));
	}
	auto* Anim = Cast<UCompanyAnimInstance>(Mesh->GetAnimInstance());
	if (!Anim) { Hide(); return false; }
	Mesh->SetRelativeTransform(FTransform(Align)*Placement);
	if (bFirstPerson)
	{
		auto* ViewMesh = CastChecked<UWatchMesh>(Mesh.Get());
		ViewMesh->SwordGrip = SwordGrip;
		ViewMesh->ShieldGrip = ShieldGrip;
		ViewMesh->bViewArms = true;
	}
	if (!Mesh->IsVisible()) Mesh->SetVisibility(true,true);
	const float Goal = Speed < 500. ? float(Speed*.1) : FMath::Min(100.f,50.f+float(Speed-500.)/6.f);
	Anim->GroundPace = FMath::FInterpTo(Anim->GroundPace,Goal,Delta,14.f);
	FName Label;
	double Cue = 0., Window = 0.;
	bool bLoop = false;
	const double Duration = HollowMelee::Spec(Beat).Duration;
	if (bDown) { Label = TEXT("Kneel"); bLoop = true; }
	else if (Beat && Now >= Start && Now-Start < Duration)
	{
		const int32 Side = HollowExchange::Flank(Line);
		Label = Beat == 3 ? TEXT("Counter") : (Side ? Side < 0 : Beat == 2) ? TEXT("Reverse") : TEXT("Cut");
		const int32 Elevation = HollowExchange::Elevation(Line);
		if (Beat != 3 && Elevation && Kit->StrikeCount > 2)
		{
			const int32 Index = (Elevation > 0 ? 2 : 4) + (Label == TEXT("Reverse") ? 1 : 0);
			Label = FName(*FString::Printf(TEXT("Strike%d"),Index % Kit->StrikeCount));
		}
		Window = Duration;
		Cue = Start;
	}
	else if (Hit >= 5 && Now-HitAt < .35 && HitAt > Start)
	{
		Label = Hit == 7 ? TEXT("Stagger") : Hit == 6 ? TEXT("Parry") : TEXT("Guard");
		Cue = HitAt;
		Window = .35;
	}
	else if (bGuard) { Label = TEXT("Hold"); bLoop = true; }
	else if (bAir && Kit->Actions.Contains(TEXT("Jump"))) { Label = TEXT("Jump"); Window = .9; }
	if (Label == Active && Cue == Stamp) return true;
	Active = Label;
	Stamp = Cue;
	const FName Slot(TEXT("DefaultSlot"));
	const auto* Clip = Kit->Actions.Find(Label);
	if (Clip && *Clip)
	{
		const float Rate = Window ? float((*Clip)->GetPlayLength()/Window) : 1.f;
		const float Age = Label == TEXT("Jump") || bLoop ? 0.f : float(FMath::Max(0.,Now-Cue)*Rate);
		Anim->PlaySlotAnimationAsDynamicMontage(Clip->Get(),Slot,.06f,.09f,Rate,bLoop ? 100000 : 1,-1.f,Age);
	}
	else Anim->StopSlotAnimation(.09f,Slot);
	return true;
}
