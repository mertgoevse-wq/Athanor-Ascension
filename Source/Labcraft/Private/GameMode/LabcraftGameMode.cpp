// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameMode/LabcraftGameMode.h"
#include "Character/LabcraftCharacter.h"
#include "Controller/LabcraftPlayerController.h"

ALabcraftGameMode::ALabcraftGameMode()
{
    // Set default pawn class to our character
    DefaultPawnClass = ALabcraftCharacter::StaticClass();

    // Set default player controller class
    PlayerControllerClass = ALabcraftPlayerController::StaticClass();
}