// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class LabcraftEditorTarget : TargetRules
{
	public LabcraftEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.AddRange(new string[] { "Labcraft", "LabcraftEditor", "LabcraftReactionEngine" });

		// Allow overriding build environment settings to suppress engine header warnings
		bOverrideBuildEnvironment = true;

		// Disable shared PCHs to avoid engine header warnings in shared PCH compilation
		bUseSharedPCHs = false;

		// Disable warnings-as-errors for engine headers that trigger C4668/C4067 with MSVC 14.44
		// C4668: __has_feature not defined as preprocessor macro (treated as 0)
		// C4067: Unexpected tokens following preprocessor directive
		// These are in engine headers we can't modify (ConcurrentLinearAllocator.h)
		bWarningsAsErrors = false;

		// Set default warning level to Warning (not Error) to prevent engine header warnings from being treated as errors
		DefaultWarningLevel = WarningLevel.Warning;

		// Suppress specific MSVC warnings from engine headers (C4668: __has_feature not defined, C4067: unexpected tokens)
		// These are in engine headers we cannot modify (ConcurrentLinearAllocator.h)
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			AdditionalCompilerArguments = "/wd4668 /wd4067 /D\"__has_feature(x)=0\"";
		}
	}
}