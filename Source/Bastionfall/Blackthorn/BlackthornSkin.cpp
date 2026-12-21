#include "Blackthorn/BlackthornSkin.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace HollowSkin
{
	static const FName Names[] = {
		TEXT("pelvis"),TEXT("spine"),TEXT("chest"),TEXT("head"),
		TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),TEXT("upper_l"),TEXT("lower_l"),TEXT("hand_l"),
		TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r"),TEXT("upper_r"),TEXT("lower_r"),TEXT("hand_r")
	};

	static FVector Point(HollowPose::V P) { return FVector(P.X,P.Y,P.Z); }

	static FQuat Along(FVector D)
	{
		const FVector Axis = D.GetSafeNormal();
		if (Axis.IsNearlyZero()) return FQuat::Identity;
		return FQuat::FindBetweenNormals(-FVector::UpVector,Axis);
	}
}

bool FBlackthornSkin::Bind(USceneComponent* Parent, USkeletalMesh* Asset, UMaterialInterface* Finish, bool bFirstPerson)
{
	if (IsValid(Mesh.Get())) return true;
	if (!Parent || !Asset || !Finish || bInvalid) return false;
	// A mesh can retain its reference bones after losing its USkeleton package.
	// RegisterComponent would assert in FBoneContainer in that case.
	if (!Asset->GetSkeleton())
	{
		UE_LOG(LogTemp, Warning, TEXT("BHMotion skipping %s missing skeleton"), *Asset->GetPathName());
		return false;
	}
	const FReferenceSkeleton& Ref = Asset->GetRefSkeleton();
	const auto& BindPose = Ref.GetRefBonePose();
	TArray<FTransform> Global;
	for (int32 I=0; I<BindPose.Num(); ++I)
	{
		const int32 Up = Ref.GetParentIndex(I);
		Global.Add(Up == INDEX_NONE ? BindPose[I] : BindPose[I]*Global[Up]);
	}
	TArray<FVector> Pivots;
	Rest.Reset();
	for (FName Name : HollowSkin::Names)
	{
		const int32 Id = Ref.FindBoneIndex(Name);
		// Some importers omit unweighted leaf bones from the arms-only asset.
		const int32 Slot = Rest.Num();
		if (bFirstPerson && !(Slot >= 7 && Slot <= 9) && Slot < 13)
		{
			Rest.Add(FQuat::Identity);
			Pivots.Add(FVector::ZeroVector);
			continue;
		}
		if (!Global.IsValidIndex(Id))
		{
			UE_LOG(LogTemp,Warning,TEXT("BHMotion fallback %s missing bone %s"),*Asset->GetName(),*Name.ToString());
			bInvalid = true;
			return false;
		}
		Rest.Add(Global[Id].GetRotation());
		Pivots.Add(Global[Id].GetLocation());
	}
	// FBX can rotate the scene root. Derive game axes from anatomical landmarks.
	const FVector Right = Pivots[13]-Pivots[7];
	if (!FMath::IsNearlyEqual(Right.Size(),46.,.5))
	{
		UE_LOG(LogTemp,Warning,TEXT("BHMotion fallback %s shoulder spacing %.2f cm expected 46"),*Asset->GetName(),Right.Size());
		bInvalid = true;
		return false;
	}
	const FQuat Align = FRotationMatrix::MakeFromYZ(Right,Pivots[7]-Pivots[8]).ToQuat().Inverse();
	for (auto& R : Rest) R = Align*R;

	Mesh = NewObject<UPoseableMeshComponent>(Parent->GetOwner());
	Mesh->SetupAttachment(Parent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetOnlyOwnerSee(bFirstPerson);
	Mesh->SetCastShadow(!bFirstPerson);
	Mesh->SetBoundsScale(bFirstPerson ? 3.f : 1.55f);
	Mesh->SetSkinnedAssetAndUpdate(Asset,true);
	Mesh->SetMaterial(0,Finish);
	Mesh->RegisterComponent();
	Samples = 0;
	UE_LOG(LogTemp, Display, TEXT("BHMotion bound %s owner=%s registered=%d"),
		*Asset->GetName(), *GetNameSafe(Mesh->GetOwner()), int32(Mesh->IsRegistered()));
	return true;
}

void FBlackthornSkin::Show(bool bVisible)
{
	if (IsValid(Mesh.Get()) && Mesh->IsVisible()!=bVisible) Mesh->SetVisibility(bVisible);
}

void FBlackthornSkin::Clear()
{
	if (IsValid(Mesh.Get())) Mesh->DestroyComponent();
	Mesh = nullptr;
}

void FBlackthornSkin::Set(int32 Index, FVector Point, FQuat Rotation)
{
	Mesh->SetBoneTransformByName(HollowSkin::Names[Index],FTransform(Rotation*Rest[Index],Point),
		EBoneSpaces::ComponentSpace);
}

void FBlackthornSkin::Pose(const HollowPose::Bones& B, const FTransform& Root, bool bArmsOnly, bool bCivilian)
{
	using namespace HollowSkin;
	// Read back the previous evaluated pose in mesh space so actor travel
	// and camera motion cannot be mistaken for wrist movement.
	if (Samples >= 0 && ++Samples >= 4)
	{
		const FVector Wrist = Mesh->GetSocketTransform(Names[15], RTS_Component).GetLocation();
		if (Samples == 4) FirstWrist = Wrist;
		const double Distance = FVector::Dist(FirstWrist,Wrist);
		if (Distance > 2. || Samples == 120)
		{
			UE_LOG(LogTemp, Display, TEXT("BHMotion %s owner=%s hand_r displacement=%.2f cm after %d poses"),
				*GetNameSafe(Mesh->GetSkinnedAsset()), *GetNameSafe(Mesh->GetOwner()), Distance, Samples);
			Samples = -1;
		}
	}
	Show(true);
	Mesh->SetRelativeTransform(Root);
	// Parents first. UPoseableMeshComponent converts component space to local bone space.
	if (!bArmsOnly)
	{
		const FVector Hip = Point(B.Pelvis), Chest = Point(B.Chest);
		const double Pitch = -FMath::RadiansToDegrees(FMath::Atan2(Chest.X-Hip.X,Chest.Z-Hip.Z));
		Set(0,Hip,FRotator(0,-.25*B.Twist,-.5*B.Roll).Quaternion());
		Set(1,(Hip+Chest)*.5,FRotator(Pitch*.55,B.Twist*.36,B.Roll*.45).Quaternion());
		Set(2,Chest,FRotator(Pitch,B.Twist,B.Roll).Quaternion());
		Set(3,Point(B.Head),FRotator(B.Pitch,B.Yaw,.36*B.Roll).Quaternion());
	}
	for (int32 I=0; I<2; ++I)
	{
		const auto& L = B.LegsAndArms[I];
		const int32 Id = 4+I*6;
		if (!bArmsOnly)
		{
			Set(Id,Point(L.Hip),Along(Point(L.Knee-L.Hip)));
			Set(Id+1,Point(L.Knee),Along(Point(L.Ankle-L.Knee)));
			Set(Id+2,Point(L.Ankle),FRotator(L.FootPitch,I ? 5. : -5.,0).Quaternion());
		}
		Set(Id+3,Point(L.Shoulder),Along(Point(L.Elbow-L.Shoulder)));
		Set(Id+4,Point(L.Elbow),Along(Point(L.Wrist-L.Elbow)));
		if (bCivilian)
		{
			// The empty hand extends down the local -Z axis in the resident rig.
			Set(Id+5,Point(L.Wrist),Along(Point(L.Wrist-L.Elbow)));
			continue;
		}
		Set(Id+5,Point(L.Wrist),I ? FRotationMatrix::MakeFromZY(Point(B.Blade),FVector::RightVector).ToQuat()
			: FRotator(0,-12.,-6.).Quaternion());
	}
}
