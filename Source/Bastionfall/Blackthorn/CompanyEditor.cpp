#include "Blackthorn/BlackthornSurvey.h"

#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "IAssetTools.h"
#include "Animation/BlendSpace1D.h"
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_Slot.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/AnimBlueprintFactory.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

namespace CompanyEditor
{
	static UEdGraphPin* Pin(UEdGraphNode* Node, EEdGraphPinDirection Direction, FName Name = NAME_None)
	{
		for (UEdGraphPin* P : Node->Pins)
			if (P && P->Direction == Direction && (Name.IsNone() || P->PinName == Name)) return P;
		return nullptr;
	}

	static bool Link(UEdGraphNode* From, UEdGraphNode* To, FName Input = NAME_None)
	{
		auto* Out = Pin(From, EGPD_Output);
		auto* In = Pin(To, EGPD_Input, Input);
		return Out && In && From->GetGraph()->GetSchema()->TryCreateConnection(Out, In);
	}
}

static bool BuildCompanyKit(FCompanyAppearance& Kit, USkeletalMesh* Model,
	const TArray<UAnimSequence*>& Takes, const FString& Folder, const FString& CompanyRole)
{
	const bool bRaider = CompanyRole == TEXT("Waxbound") || CompanyRole == TEXT("Wisp") ||
		CompanyRole == TEXT("Warden");
	if (!Model || !Model->GetSkeleton() || !Folder.StartsWith(TEXT("/Game/")) ||
		(!bRaider && CompanyRole != TEXT("Footman") && CompanyRole != TEXT("Player") && CompanyRole != TEXT("Archer"))) return false;
	Kit.Model = Model;
	for (UAnimSequence* Take : Takes)
	{
		if (!Take || Take->GetSkeleton() != Model->GetSkeleton() || Take->GetPlayLength() <= 0.f) return false;
		FString Label = Take->GetName();
		int32 Separator;
		if (Label.FindLastChar('_', Separator)) Label.RightChopInline(Separator+1);
		const FName Key(*Label);
		if (Kit.Actions.Contains(Key)) return false;
		Kit.Actions.Add(Key, Take);
	}
	TArray<FName> Required = {TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Cut"), TEXT("Reverse"),
		TEXT("Guard"), TEXT("Parry"), TEXT("Counter"), TEXT("Rebound"), TEXT("ReboundBack"), TEXT("Stagger")};
	if (Kit.Bow)
	{
		Required = {TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Aim"), TEXT("Loose"), TEXT("Stagger")};
	}
	if (bRaider)
	{
		Required.Add(TEXT("Fall"));
	}
	else
	{
		Required.Add(CompanyRole == TEXT("Player") ? TEXT("Hold") : TEXT("Salute"));
		Required.Add(TEXT("Kneel"));
	}
	if ((!bRaider && !Kit.Sword && !Kit.Bow) || (CompanyRole == TEXT("Wisp") && !Kit.Bow)) Required.Add(TEXT("Loose"));
	for (FName Key : Required)
		if (!Kit.Actions.Contains(Key))
		{
			UE_LOG(LogTemp, Error, TEXT("BHCompany %s missing take %s"), *CompanyRole, *Key.ToString());
			return false;
		}

	const FString SpaceName = TEXT("BS_") + CompanyRole;
	const FString PackageName = Folder / SpaceName;
	if (FindPackage(nullptr, *PackageName)) return false;
	UBlendSpace* Space = NewObject<UBlendSpace1D>(CreatePackage(*PackageName), FName(*SpaceName),
		RF_Public | RF_Standalone | RF_Transactional);
	Space->SetSkeleton(Model->GetSkeleton());
	for (int32 I = 0; I < 3; ++I)
		Space->AddSample(Kit.Actions.FindChecked(Required[I]).Get(), FVector(I*50., 0., 0.));
	Space->ValidateSampleData();
	Space->ResampleData();
	Space->PostEditChange();
	if (Space->GetNumberOfBlendSamples() != 3) return false;
	FAssetRegistryModule::AssetCreated(Space);
	Space->MarkPackageDirty();

	auto* Factory = NewObject<UAnimBlueprintFactory>();
	Factory->TargetSkeleton = Model->GetSkeleton();
	Factory->ParentClass = UCompanyAnimInstance::StaticClass();
	Factory->PreviewSkeletalMesh = Model;
	auto& Tools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	auto* BP = Cast<UAnimBlueprint>(Tools.CreateAsset(TEXT("ABP_") + CompanyRole, Folder,
		UAnimBlueprint::StaticClass(), Factory));
	if (!BP) return false;
	TArray<UAnimGraphNode_Root*> Roots;
	FBlueprintEditorUtils::GetAllNodesOfClass(BP, Roots);
	if (Roots.Num() != 1) return false;
	UEdGraph& Graph = *Roots[0]->GetGraph();

	FGraphNodeCreator<UK2Node_VariableGet> MakeSpeed(Graph);
	auto* SpeedNode = MakeSpeed.CreateNode();
	SpeedNode->VariableReference.SetSelfMember(GET_MEMBER_NAME_CHECKED(UCompanyAnimInstance, GroundPace));
	SpeedNode->NodePosX = -900;
	MakeSpeed.Finalize();

	FGraphNodeCreator<UAnimGraphNode_BlendSpacePlayer> MakePlayer(Graph);
	auto* PlayerNode = MakePlayer.CreateNode();
	PlayerNode->Node.SetBlendSpace(Space);
	PlayerNode->NodePosX = -650;
	MakePlayer.Finalize();

	FGraphNodeCreator<UAnimGraphNode_Slot> MakeSlot(Graph);
	auto* SlotNode = MakeSlot.CreateNode();
	SlotNode->Node.SlotName = TEXT("DefaultSlot");
	SlotNode->NodePosX = -300;
	MakeSlot.Finalize();

	if (!CompanyEditor::Link(SpeedNode, PlayerNode, TEXT("X")) ||
		!CompanyEditor::Link(PlayerNode, SlotNode) ||
		!CompanyEditor::Link(SlotNode, Roots[0]))
	{
		UE_LOG(LogTemp, Error, TEXT("BHCompany failed to wire %s"), *BP->GetName());
		return false;
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	FKismetEditorUtilities::CompileBlueprint(BP);
	if (BP->Status == BS_Error || !BP->GeneratedClass) return false;
	BP->MarkPackageDirty();
	Kit.Graph = BP->GeneratedClass.Get();
	return true;
}

bool ABlackthornBatch::BakeCompany(ABlackthornSurvey* MapActor, USkeletalMesh* Model,
	const TArray<UAnimSequence*>& Takes, const FString& Folder, const FString& CompanyRole)
{
	FCompanyAppearance Kit;
	if (!MapActor || !BuildCompanyKit(Kit, Model, Takes, Folder, CompanyRole)) return false;
	MapActor->Company.Add(FName(*CompanyRole), MoveTemp(Kit));
	return true;
}

bool PrepareFootmanTravel(UAnimSequence* Clip, const FString& UnitKind);

UFootmanLoadout* ABlackthornBatch::AssembleLocalCompany(USkeletalMesh* BodyMesh, USkeletalMesh* SwordMesh,
	USkeletalMesh* ShieldMesh, const TArray<UAnimSequence*>& Takes, const FString& Folder, const FString& LoadoutRole)
{
	if (!Folder.StartsWith(TEXT("/Game/MixamoLocal/")) || !BodyMesh || !SwordMesh ||
		BodyMesh->GetSkeleton() != SwordMesh->GetSkeleton() || (ShieldMesh && BodyMesh->GetSkeleton() != ShieldMesh->GetSkeleton()))
		return nullptr;
	FCompanyAppearance Kit;
	for (UAnimSequence* Clip : Takes)
	{
		if (!Clip || Clip->GetSkeleton() != BodyMesh->GetSkeleton() ||
			!Clip->GetPathName().StartsWith(Folder + TEXT("/")) || !PrepareFootmanTravel(Clip, LoadoutRole)) return nullptr;
	}
	if (LoadoutRole == TEXT("Wisp") || LoadoutRole == TEXT("Archer")) Kit.Bow = SwordMesh;
	else Kit.Sword = SwordMesh;
	Kit.Shield = ShieldMesh;
	if (LoadoutRole == TEXT("Player"))
	{
		Kit.Arms = LoadObject<USkeletalMesh>(nullptr, *(Folder / TEXT("Rig/BH_PlayerV2Arms.BH_PlayerV2Arms")));
		if (!Kit.Arms || Kit.Arms->GetSkeleton() != BodyMesh->GetSkeleton()) return nullptr;
	}
	if (!BuildCompanyKit(Kit, BodyMesh, Takes, Folder, LoadoutRole)) return nullptr;
	while (Kit.Actions.Contains(FName(*FString::Printf(TEXT("Strike%d"), Kit.StrikeCount))))
		++Kit.StrikeCount;
	const FString AssetName = TEXT("DA_") + LoadoutRole;
	auto* Asset = NewObject<UFootmanLoadout>(CreatePackage(*(Folder / AssetName)),
		FName(*AssetName), RF_Public | RF_Standalone | RF_Transactional);
	Asset->Appearance = MoveTemp(Kit);
	FAssetRegistryModule::AssetCreated(Asset);
	Asset->MarkPackageDirty();
	return Asset;
}
#endif
