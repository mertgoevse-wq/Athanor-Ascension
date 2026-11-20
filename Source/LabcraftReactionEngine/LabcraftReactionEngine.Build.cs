// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LabcraftReactionEngine : ModuleRules
{
	public LabcraftReactionEngine(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"Projects",
			"RenderCore",
			"RHI",
			"Niagara"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore"
		});

		// Add public include paths for module headers
		PublicIncludePaths.AddRange(new string[] {
			"LabcraftReactionEngine/Public"
		});

		CppStandard = CppStandardVersion.Cpp17;
		bUseUnity = true;

		// For SIMD/AVX optimizations
		if (Target.Architecture == UnrealArch.X64)
		{
			PublicDefinitions.Add("LAB_REACTIONENGINE_SIMD=1");
		}

		// Enable fast math for performance-critical chemistry calculations
		PublicDefinitions.Add("LAB_REACTIONENGINE_FAST_MATH=1");

		// Disable warnings-as-errors for this module to avoid C4668/C4067 from engine headers with MSVC 14.44
		bWarningsAsErrors = false;
	}
}