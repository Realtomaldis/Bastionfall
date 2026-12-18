#include "Blackthorn/WatchMesh.h"

void UWatchMesh::FinalizeBoneTransform()
{
	if (FMath::Abs(LookYaw)+FMath::Abs(Nod) > .01)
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
