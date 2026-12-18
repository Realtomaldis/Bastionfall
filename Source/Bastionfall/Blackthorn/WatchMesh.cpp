#include "Blackthorn/WatchMesh.h"
#include "Engine/SkeletalMesh.h"

void UWatchMesh::FinalizeBoneTransform()
{
	if (bViewArms)
	{
		PoseViewArm(0, SwordGrip, 1.);
		PoseViewArm(3, ShieldGrip, -1.);
	}
	else if (FMath::Abs(LookYaw)+FMath::Abs(Nod) > .01)
	{
		const int32 HeadIndex = GetBoneIndex(TEXT("head"));
		auto& PoseBuffer = GetEditableComponentSpaceTransforms();
		if (PoseBuffer.IsValidIndex(HeadIndex))
		{
			FTransform& Joint = PoseBuffer[HeadIndex];
			const FQuat Offset = GetComponentQuat().Inverse()*FRotator(Nod,LookYaw,0).Quaternion()*GetComponentQuat();
			Joint.SetRotation((Offset*Joint.GetRotation()).GetNormalized());
		}
	}
	Super::FinalizeBoneTransform();
}

bool UWatchMesh::BindViewArms(const FReferenceSkeleton& Ref, const FQuat& Alignment)
{
	const FName Names[] = {TEXT("upper_r"), TEXT("lower_r"), TEXT("hand_r"),
		TEXT("upper_l"), TEXT("lower_l"), TEXT("hand_l")};
	for (int32 I = 0; I < 6; ++I)
	{
		int32 Bone = Ref.FindBoneIndex(Names[I]);
		if (Bone == INDEX_NONE) return false;
		ViewBones[I] = Bone;
		FQuat BindRotation = Ref.GetRefBonePose()[Bone].GetRotation();
		while ((Bone = Ref.GetParentIndex(Bone)) != INDEX_NONE)
			BindRotation = Ref.GetRefBonePose()[Bone].GetRotation() * BindRotation;
		ViewBind[I] = (Alignment * BindRotation).GetNormalized();
	}
	return true;
}

void UWatchMesh::PoseViewArm(int32 First, const FTransform& Grip, double Side)
{
	// The V2 bind extends along +/-Y. The prop centre is 6 cm past
	// the wrist. Keep the elbow behind the grip even on a cross-body cut.
	auto& Buffer = GetEditableComponentSpaceTransforms();
	const FTransform& Frame = GetRelativeTransform();
	const double Size = Frame.GetScale3D().X;
	const FVector Out(0.,Side,0.);
	const FVector Wrist = Grip.GetLocation() - Grip.GetRotation().RotateVector(Out * (6.*Size));
	const FVector Forearm = (Wrist - FVector(-4.,Side*36.,-34.)).GetSafeNormal();
	const FVector Elbow = Wrist - Forearm*(23.*Size);
	const FVector Upper = (Elbow - FVector(-36.,Side*24.,-26.)).GetSafeNormal();
	auto Place = [&](int32 I, const FVector& Point, const FQuat& Rotation)
	{
		if (!Buffer.IsValidIndex(ViewBones[I])) return;
		FTransform& Joint = Buffer[ViewBones[I]];
		Joint.SetLocation(Frame.InverseTransformPosition(Point));
		Joint.SetRotation((Frame.GetRotation().Inverse()*Rotation*ViewBind[I]).GetNormalized());
	};
	Place(First, Elbow - Upper*(30.*Size), FQuat::FindBetweenNormals(Out,Upper));
	Place(First+1, Elbow, FQuat::FindBetweenNormals(Out,Forearm));
	Place(First+2, Wrist, Grip.GetRotation());
}
