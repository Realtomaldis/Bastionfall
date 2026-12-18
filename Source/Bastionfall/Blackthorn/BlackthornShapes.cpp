#include "Blackthorn/BlackthornSurvey.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"

UStaticMesh* ABlackthornBatch::BakeShape(const FString& PackagePath, const TArray<FVector>& Points,
	const TArray<int32>& Indices, const TArray<FLinearColor>& Colours)
{
	if (!PackagePath.StartsWith(TEXT("/Game/BlackthornHollow")) || !PackagePath.Contains(TEXT("/Meshes/SM_"))
		|| !FPackageName::IsValidLongPackageName(PackagePath) || FPackageName::DoesPackageExist(PackagePath)
		|| FindPackage(nullptr, *PackagePath) || Points.Num() != Colours.Num()
		|| Indices.IsEmpty() || Indices.Num() % 3 != 0) return nullptr;

	for (const int32 Index : Indices)
	{
		if (!Points.IsValidIndex(Index) || Points[Index].ContainsNaN()) return nullptr;
	}

	FMeshDescription Geometry;
	FStaticMeshAttributes Attributes(Geometry);
	Attributes.Register();
	auto Positions = Attributes.GetVertexPositions();
	auto ColoursOut = Attributes.GetVertexInstanceColors();
	auto UVs = Attributes.GetVertexInstanceUVs();
	UVs.SetNumChannels(1);
	const FPolygonGroupID Group = Geometry.CreatePolygonGroup();
	const FName SlotName(TEXT("Wilds"));
	Attributes.GetPolygonGroupMaterialSlotNames()[Group] = SlotName;

	TArray<FVertexID> Vertices;
	Vertices.Reserve(Points.Num());
	for (const FVector& Point : Points)
	{
		const FVertexID Vertex = Geometry.CreateVertex();
		Positions[Vertex] = FVector3f(Point);
		Vertices.Add(Vertex);
	}

	// Reverse the mathematical winding for Unreal. Separate corners let the builder
	// split normals along the facets. UV0 gives even tiny leaves a valid tangent basis.
	const FVector2f UV[3] = {{0.f, 0.f}, {1.f, 0.f}, {0.f, 1.f}};
	TArray<FVertexInstanceID> Corners;
	for (int32 I = 0; I < Indices.Num(); I += 3)
	{
		Corners.Reset(3);
		for (int32 J = 0; J < 3; ++J)
		{
			const int32 Index = Indices[I + 2 - J];
			const FVertexInstanceID Corner = Geometry.CreateVertexInstance(Vertices[Index]);
			const FLinearColor& C = Colours[Index];
			ColoursOut[Corner] = FVector4f(C.R, C.G, C.B, C.A);
			UVs.Set(Corner, 0, UV[J]);
			Corners.Add(Corner);
		}
		Geometry.CreateTriangle(Group, Corners);
	}
	auto Creases = Attributes.GetEdgeHardnesses();
	const bool bHard = !PackagePath.Contains(TEXT("/Meshes/SM_Kit"));
	for (const FEdgeID Edge : Geometry.Edges().GetElementIDs()) Creases[Edge] = bHard;

	UPackage* Package = CreatePackage(*PackagePath);
	UStaticMesh* Mesh = NewObject<UStaticMesh>(Package, *FPackageName::GetLongPackageAssetName(PackagePath),
		RF_Public | RF_Standalone | RF_Transactional);
	Mesh->GetStaticMaterials().Emplace(nullptr, SlotName, SlotName);
	FStaticMeshSourceModel& Model = Mesh->AddSourceModel();
	Model.BuildSettings.bRecomputeNormals = true;
	Model.BuildSettings.bRecomputeTangents = true;
	Model.BuildSettings.bGenerateLightmapUVs = false;
	Mesh->SetLightMapCoordinateIndex(0);
	Mesh->CreateMeshDescription(0, MoveTemp(Geometry));
	Mesh->CommitMeshDescription(0);
	if (PackagePath.Contains(TEXT("/Meshes/SM_Vale")))
	{
		Mesh->CreateBodySetup();
		Mesh->GetBodySetup()->CollisionTraceFlag = CTF_UseComplexAsSimple;
	}
	Mesh->Build(false);
	Mesh->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(Mesh);
	return Mesh;
}
#endif
