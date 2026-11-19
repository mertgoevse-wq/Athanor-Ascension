// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LabcraftGameMode.generated.h"

/**
 * ALabcraftGameMode - Main GameMode for Labcraft
 * Sets default pawn to ALabcraftCharacter and player controller to ALabcraftPlayerController
 */
UCLASS(Blueprintable, hidecategories = ("Input", "Rendering", "Actor Tick", "Collision"))
class LABCRAFT_API ALabcraftGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ALabcraftGameMode();
};