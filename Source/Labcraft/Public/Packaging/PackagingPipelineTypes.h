// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PackagingPipelineTypes.generated.h"

/**
 * Packaging pipeline configuration specifying target platform, build mode, and UAT flags.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FPackagingPipelineConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    FString TargetPlatform = TEXT("Win64");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    FString Configuration = TEXT("Development");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    bool bCook = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    bool bStage = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    bool bPak = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    bool bArchive = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    bool bNullRHI = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    bool bUnattended = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Packaging")
    bool bEnablePSOCache = true;

    /** Validates configuration parameters */
    bool ValidateConfig(FString& OutError) const
    {
        if (TargetPlatform.IsEmpty())
        {
            OutError = TEXT("Target platform cannot be empty.");
            return false;
        }

        if (Configuration != TEXT("Development") && Configuration != TEXT("Shipping") && Configuration != TEXT("Test"))
        {
            OutError = FString::Printf(TEXT("Invalid configuration '%s'. Must be Development, Shipping, or Test."), *Configuration);
            return false;
        }

        if (!bCook || !bStage || !bPak)
        {
            OutError = TEXT("Standalone packaged client requires cook, stage, and pak enabled.");
            return false;
        }

        return true;
    }

    /** Formats the UAT BuildCookRun parameter string */
    FString GenerateUATArguments(const FString& InUProjectPath, const FString& InArchiveDir) const
    {
        FString Args = FString::Printf(TEXT("BuildCookRun -project=\"%s\" -noP4 -platform=%s -clientconfig=%s"),
            *InUProjectPath, *TargetPlatform, *Configuration);

        if (bCook) Args += TEXT(" -cook");
        if (bStage) Args += TEXT(" -stage");
        if (bPak) Args += TEXT(" -pak");
        if (bArchive && !InArchiveDir.IsEmpty())
        {
            Args += FString::Printf(TEXT(" -archive -archivedirectory=\"%s\""), *InArchiveDir);
        }
        if (bNullRHI) Args += TEXT(" -nullrhi");
        if (bUnattended) Args += TEXT(" -unattended -utf8output");
        Args += TEXT(" -build -compile");

        return Args;
    }
};

/**
 * Headless automation test runner configuration for CI/CD regression verification.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAutomationRunnerConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Testing")
    FString TestFilter = TEXT("Labcraft");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Testing")
    bool bNullRHI = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Testing")
    bool bUnattended = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Testing")
    bool bNoPause = true;

    bool ValidateConfig(FString& OutError) const
    {
        if (TestFilter.IsEmpty())
        {
            OutError = TEXT("Automation test filter cannot be empty.");
            return false;
        }
        return true;
    }

    /** Formats the commandline string passed to UnrealEditor-Cmd.exe */
    FString GenerateCommandletArguments(const FString& InUProjectPath) const
    {
        FString Cmd = FString::Printf(TEXT("\"%s\" -ExecCmds=\"Automation RunTest %s;Quit\""),
            *InUProjectPath, *TestFilter);

        if (bNullRHI) Cmd += TEXT(" -nullrhi");
        if (bUnattended) Cmd += TEXT(" -unattended");
        if (bNoPause) Cmd += TEXT(" -NoPause");
        Cmd += TEXT(" -TestExit=\"Automation Test Exited With Code\"");

        return Cmd;
    }
};
