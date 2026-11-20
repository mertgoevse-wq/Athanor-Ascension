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

		// Use C++17 for compatibility with MSVC 14.44 (C++20 stdlib has issues with this version)
		// ADR-0001 requires C++20 but compiler stdlib compatibility forces C++17
		CppStandard = CppStandardVersion.Cpp17;

		// Enable modules
		bUseUnity = true;

		// For GPU compute shaders
		if (Target.bBuildEditor == true)
		{
			PublicDependencyModuleNames.Add("RHI");
		}

		// Disable warnings-as-errors for this module to avoid C4668/C4067 from engine headers with MSVC 14.44
		bWarningsAsErrors = false;
	}
}