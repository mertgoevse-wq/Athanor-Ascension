// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameMode/LabcraftGameMode.h"
#include "Character/LabcraftCharacter.h"
#include "Controller/LabcraftPlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Engine/Engine.h"

ALabcraftGameMode::ALabcraftGameMode()
    : bCreativeMode(false)
{
    // Set default pawn class to our character
    DefaultPawnClass = ALabcraftCharacter::StaticClass();

    // Set default player controller class
    PlayerControllerClass = ALabcraftPlayerController::StaticClass();

    // Enable network replication
    bReplicates = true;
}

void ALabcraftGameMode::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ALabcraftGameMode, bCreativeMode);
}

void ALabcraftGameMode::SetCreativeMode(bool bNewCreativeMode)
{
    if (bCreativeMode != bNewCreativeMode)
    {
        bCreativeMode = bNewCreativeMode;
        OnRep_CreativeMode();
    }
}

void ALabcraftGameMode::ToggleCreativeMode()
{
    SetCreativeMode(!bCreativeMode);
}

void ALabcraftGameMode::OnRep_CreativeMode()
{
    UE_LOG(LogTemp, Log, TEXT("LabcraftGameMode: Creative Mode changed to: %s"), bCreativeMode ? TEXT("ENABLED") : TEXT("DISABLED"));
    OnCreativeModeToggled.Broadcast(bCreativeMode);
}

bool ALabcraftGameMode::IsCreativeModeActive(const UObject* WorldContextObject)
{
    if (!WorldContextObject)
    {
        return false;
    }

    UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
    if (!World)
    {
        return false;
    }

    ALabcraftGameMode* GameMode = World->GetAuthGameMode<ALabcraftGameMode>();
    if (GameMode)
    {
        return GameMode->IsCreativeMode();
    }

    return false;
}