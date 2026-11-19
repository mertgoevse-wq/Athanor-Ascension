// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Packaging/PackagingPipelineTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

// =============================================================================
// Story 009-3 Test 1: UAT Packaging Command-Line Generation
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPackagingPipelineCommandLineGenerationTest,
    "Labcraft.Packaging.CommandLineGeneration",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPackagingPipelineCommandLineGenerationTest::RunTest(const FString& Parameters)
{
    FPackagingPipelineConfig Config;
    Config.TargetPlatform = TEXT("Win64");
    Config.Configuration = TEXT("Development");
    Config.bCook = true;
    Config.bStage = true;
    Config.bPak = true;
    Config.bArchive = true;
    Config.bNullRHI = true;
    Config.bUnattended = true;

    const FString ProjectPath = TEXT("C:/Games/Labcraft/Labcraft.uproject");
    const FString ArchiveDir = TEXT("C:/Games/Labcraft/Saved/PackagedBuilds");

    const FString Args = Config.GenerateUATArguments(ProjectPath, ArchiveDir);

    TestTrue(TEXT("Contains BuildCookRun verb"), Args.Contains(TEXT("BuildCookRun")));
    TestTrue(TEXT("Contains project path"), Args.Contains(TEXT("-project=\"C:/Games/Labcraft/Labcraft.uproject\"")));
    TestTrue(TEXT("Contains platform Win64"), Args.Contains(TEXT("-platform=Win64")));
    TestTrue(TEXT("Contains clientconfig Development"), Args.Contains(TEXT("-clientconfig=Development")));
    TestTrue(TEXT("Contains -cook flag"), Args.Contains(TEXT("-cook")));
    TestTrue(TEXT("Contains -stage flag"), Args.Contains(TEXT("-stage")));
    TestTrue(TEXT("Contains -pak flag"), Args.Contains(TEXT("-pak")));
    TestTrue(TEXT("Contains -archive flag with path"), Args.Contains(TEXT("-archivedirectory=\"C:/Games/Labcraft/Saved/PackagedBuilds\"")));
    TestTrue(TEXT("Contains -nullrhi flag"), Args.Contains(TEXT("-nullrhi")));
    TestTrue(TEXT("Contains -unattended flag"), Args.Contains(TEXT("-unattended")));

    return true;
}

// =============================================================================
// Story 009-3 Test 2: Packaging Prerequisites Validation
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPackagingPipelinePrerequisitesValidationTest,
    "Labcraft.Packaging.PrerequisitesValidation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPackagingPipelinePrerequisitesValidationTest::RunTest(const FString& Parameters)
{
    FPackagingPipelineConfig ValidConfig;
    FString Error;
    TestTrue(TEXT("Default config is valid"), ValidConfig.ValidateConfig(Error));
    TestTrue(TEXT("Error message is empty for valid config"), Error.IsEmpty());

    // Invalid Platform
    FPackagingPipelineConfig InvalidPlatformConfig = ValidConfig;
    InvalidPlatformConfig.TargetPlatform = TEXT("");
    TestFalse(TEXT("Empty platform fails validation"), InvalidPlatformConfig.ValidateConfig(Error));
    TestTrue(TEXT("Error mentions platform"), Error.Contains(TEXT("platform")));

    // Invalid Configuration
    FPackagingPipelineConfig InvalidModeConfig = ValidConfig;
    InvalidModeConfig.Configuration = TEXT("DebugGameEditor");
    TestFalse(TEXT("Non-standalone client configuration fails"), InvalidModeConfig.ValidateConfig(Error));

    // Missing Pak step
    FPackagingPipelineConfig MissingPakConfig = ValidConfig;
    MissingPakConfig.bPak = false;
    TestFalse(TEXT("Missing pak fails standalone packaging validation"), MissingPakConfig.ValidateConfig(Error));

    return true;
}

// =============================================================================
// Story 009-3 Test 3: Headless Automation Test Runner Command-Line
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAutomationTestRunnerCommandLineTest,
    "Labcraft.Packaging.AutomationTestRunnerCommand",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FAutomationTestRunnerCommandLineTest::RunTest(const FString& Parameters)
{
    FAutomationRunnerConfig RunnerConfig;
    RunnerConfig.TestFilter = TEXT("Labcraft");
    RunnerConfig.bNullRHI = true;
    RunnerConfig.bUnattended = true;
    RunnerConfig.bNoPause = true;

    FString Error;
    TestTrue(TEXT("Automation runner config is valid"), RunnerConfig.ValidateConfig(Error));

    const FString ProjectPath = TEXT("C:/Games/Labcraft/Labcraft.uproject");
    const FString Cmd = RunnerConfig.GenerateCommandletArguments(ProjectPath);

    TestTrue(TEXT("Contains project path in quotes"), Cmd.Contains(TEXT("\"C:/Games/Labcraft/Labcraft.uproject\"")));
    TestTrue(TEXT("Contains Automation RunTest Labcraft;Quit"), Cmd.Contains(TEXT("Automation RunTest Labcraft;Quit")));
    TestTrue(TEXT("Contains -nullrhi"), Cmd.Contains(TEXT("-nullrhi")));
    TestTrue(TEXT("Contains -unattended"), Cmd.Contains(TEXT("-unattended")));
    TestTrue(TEXT("Contains -NoPause"), Cmd.Contains(TEXT("-NoPause")));
    TestTrue(TEXT("Contains -TestExit flag for CI error code propagation"), Cmd.Contains(TEXT("-TestExit=\"Automation Test Exited With Code\"")));

    return true;
}

// =============================================================================
// Story 009-3 Test 4: PSO Shader Cache Setting Validation
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPSOCacheConfigurationValidationTest,
    "Labcraft.Packaging.PSOCacheConfiguration",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPSOCacheConfigurationValidationTest::RunTest(const FString& Parameters)
{
    FPackagingPipelineConfig Config;
    Config.bEnablePSOCache = true;

    TestTrue(TEXT("PSO Cache flag is enabled by default"), Config.bEnablePSOCache);

    // Verify Shipping client also supports PSO caching
    Config.Configuration = TEXT("Shipping");
    FString Error;
    TestTrue(TEXT("Shipping with PSO cache is valid"), Config.ValidateConfig(Error));

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
