// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "LabcraftCreateStarterLabCommandlet.generated.h"

/**
 * Creates the Starter Lab level (Lab_StarterLab.umap) with basic laboratory interior,
 * workbench surface, lighting, and a glassware actor placed via Center-of-Mass terrain placement.
 * Invocation:
 *   UnrealEditor-Cmd.exe Labcraft.uproject -run=LabcraftCreateStarterLab
 */
UCLASS()
class LABCRAFTEDITOR_API ULabcraftCreateStarterLabCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	ULabcraftCreateStarterLabCommandlet();

	virtual int32 Main(const FString& Params) override;
};