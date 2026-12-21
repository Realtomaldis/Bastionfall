// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

using UnrealBuildTool;

public class Bastionfall : ModuleRules
{
	public Bastionfall(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine", "AnimGraphRuntime",
			"PhysicsCore",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetTools", "AnimGraph", "BlueprintGraph", "Kismet", "KismetCompiler", "AssetRegistry", "MeshDescription", "StaticMeshDescription" });
		}
		PrivateDependencyModuleNames.AddRange(new[] { "SlateCore", "MediaAssets", "AudioMixer" });
		RuntimeDependencies.Add("$(ProjectDir)/Resources/Village/*", StagedFileType.UFS);

		PublicIncludePaths.AddRange(new string[] {
			"Bastionfall",
			"Bastionfall/Variant_Platforming",
			"Bastionfall/Variant_Platforming/Animation",
			"Bastionfall/Variant_Combat",
			"Bastionfall/Variant_Combat/AI",
			"Bastionfall/Variant_Combat/Animation",
			"Bastionfall/Variant_Combat/Gameplay",
			"Bastionfall/Variant_Combat/Interfaces",
			"Bastionfall/Variant_Combat/UI",
			"Bastionfall/Variant_SideScrolling",
			"Bastionfall/Variant_SideScrolling/AI",
			"Bastionfall/Variant_SideScrolling/Gameplay",
			"Bastionfall/Variant_SideScrolling/Interfaces",
			"Bastionfall/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
