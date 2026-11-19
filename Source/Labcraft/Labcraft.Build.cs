// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Labcraft : ModuleRules
{
	public Labcraft(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"Niagara",
			"Chaos",
			"PhysicsCore",
			"RenderCore",
			"RHI",
			"Projects",
			"UMG",
			"LabcraftReactionEngine"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore"
		});

		// Enable C++20 features (ADR-0001)
		CppStandard = CppStandardVersion.Cpp20;

		// Enable modules
		bUseUnity = true;

		// For GPU compute shaders
		if (Target.bBuildEditor == true)
		{
			PublicDependencyModuleNames.Add("RHI");
		}
	}
}
