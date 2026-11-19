// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Character/OpenWorldProgressionTypes.h"
#include "Character/OpenWorldBankingSubsystem.h"
#include "BankVaultTerminal.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * ABankVaultTerminal
 * Physical in-world vault terminal placed in streaming municipal bank interiors.
 * Contains zero persistent storage; all operations delegate to UOpenWorldBankingSubsystem.
 */
UCLASS()
class LABCRAFT_API ABankVaultTerminal : public AActor
{
    GENERATED_BODY()

public:
    ABankVaultTerminal();

    /**
     * Attempts to deposit an item into the player's global vault via the banking subsystem.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Banking")
    bool TryDeposit(
        const FString& ItemId,
        int32 Quantity,
        float PurityPercentage,
        bool bIsSealedGlassware,
        FGuid& OutItemGuid,
        UOpenWorldBankingSubsystem* InSubsystem = nullptr);

    /**
     * Attempts to withdraw an item from the player's global vault via the banking subsystem.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Banking")
    bool TryWithdraw(
        const FGuid& ItemGuid,
        int32 Quantity,
        FBankStorageSlot& OutWithdrawnSlot,
        UOpenWorldBankingSubsystem* InSubsystem = nullptr);

    /**
     * Checks if the global bank vault has reached its maximum capacity.
     */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Banking")
    bool IsVaultFull(UOpenWorldBankingSubsystem* InSubsystem = nullptr) const;

    /**
     * Returns total count of occupied bank vault slots.
     */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Banking")
    int32 GetVaultItemCount(UOpenWorldBankingSubsystem* InSubsystem = nullptr) const;

    /**
     * Retrieves all vault slots from the banking subsystem.
     */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Banking")
    TArray<FBankStorageSlot> GetVaultContents(UOpenWorldBankingSubsystem* InSubsystem = nullptr) const;

    /**
     * Helper to resolve the active banking subsystem.
     */
    UOpenWorldBankingSubsystem* ResolveBankingSubsystem(UOpenWorldBankingSubsystem* InSubsystem = nullptr) const;

public:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> RootSceneComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> TerminalMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> InteractionTrigger;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Banking|UI")
    FText InteractionPrompt;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Banking|Config")
    FString TerminalId;
};
