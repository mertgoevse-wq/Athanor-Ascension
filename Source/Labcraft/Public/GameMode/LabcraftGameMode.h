// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "LabcraftGameMode.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCreativeModeToggled, bool, bIsCreativeMode);

/**
 * ALabcraftGameMode - Main GameMode for Labcraft
 * Sets default pawn to ALabcraftCharacter and player controller to ALabcraftPlayerController.
 * Coordinates Creative Mode / Sandbox Mode state (ADR-0003, ADR-0006).
 */
UCLASS(Blueprintable, hidecategories = ("Input", "Rendering", "Actor Tick", "Collision"))
class LABCRAFT_API ALabcraftGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ALabcraftGameMode();

    /** Flag indicating whether Creative / Sandbox Mode is active */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, ReplicatedUsing = OnRep_CreativeMode, Category = "GameMode|CreativeMode")
    bool bCreativeMode;

    /** Broadcast event whenever Creative Mode is toggled */
    UPROPERTY(BlueprintAssignable, Category = "GameMode|CreativeMode")
    FOnCreativeModeToggled OnCreativeModeToggled;

    /** Set creative mode status */
    UFUNCTION(BlueprintCallable, Category = "GameMode|CreativeMode")
    void SetCreativeMode(bool bNewCreativeMode);

    /** Toggle creative mode on or off */
    UFUNCTION(BlueprintCallable, Category = "GameMode|CreativeMode")
    void ToggleCreativeMode();

    /** Check if creative mode is currently active */
    UFUNCTION(BlueprintPure, Category = "GameMode|CreativeMode")
    bool IsCreativeMode() const { return bCreativeMode; }

    /** Static convenience helper to check creative mode from any UObject context */
    UFUNCTION(BlueprintPure, Category = "GameMode|CreativeMode", meta = (WorldContext = "WorldContextObject"))
    static bool IsCreativeModeActive(const UObject* WorldContextObject);

protected:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** RepNotify triggered when bCreativeMode replicates to clients */
    UFUNCTION()
    virtual void OnRep_CreativeMode();
};