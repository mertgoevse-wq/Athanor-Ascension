// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Character/OpenWorldProgressionTypes.h"
#include "OpenWorldBankingSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBankVaultDepositSignature, const FGuid&, ItemGuid, int32, Quantity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBankVaultWithdrawSignature, const FGuid&, ItemGuid, int32, Quantity);

/**
 * UOpenWorldBankingSubsystem
 * Global bank vault storage network across open-world city hubs and academic sanctuaries.
 * Preserves chemical reagent lots, delicate borosilicate glassware, and sealed Anima matrix flasks.
 */
UCLASS()
class LABCRAFT_API UOpenWorldBankingSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Deposits an item or reagent into player's global bank vault */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Banking")
    bool DepositItem(
        const FString& ItemId,
        int32 Quantity,
        float PurityPercentage,
        bool bIsSealedGlassware,
        FGuid& OutItemGuid);

    /** Withdraws an item from global bank vault */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Banking")
    bool WithdrawItem(const FGuid& ItemGuid, int32 Quantity, FBankStorageSlot& OutWithdrawnSlot);

    /** Queries total count of occupied bank vault slots */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Banking")
    int32 GetOccupiedSlotCount() const { return VaultSlots.Num(); }

    /** Queries maximum vault capacity */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Banking")
    int32 GetMaxVaultCapacity() const { return MaxVaultCapacity; }

    /** Upgrades bank vault capacity */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Banking")
    void ExpandVaultCapacity(int32 AdditionalSlots);

    /** Returns all vault slots */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Banking")
    const TArray<FBankStorageSlot>& GetAllVaultSlots() const { return VaultSlots; }

    /** Finds a specific slot by ItemGuid */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Banking")
    bool FindVaultSlot(const FGuid& ItemGuid, FBankStorageSlot& OutSlot) const;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Banking")
    FOnBankVaultDepositSignature OnBankDeposit;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Banking")
    FOnBankVaultWithdrawSignature OnBankWithdraw;

protected:
    UPROPERTY()
    TArray<FBankStorageSlot> VaultSlots;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Banking")
    int32 MaxVaultCapacity = 100;
};
