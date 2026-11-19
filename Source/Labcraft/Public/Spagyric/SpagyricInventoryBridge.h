// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "Spagyric/SpagyricPrimeProperties.h"
#include "SpagyricInventoryBridge.generated.h"

// Standard Chemical Species IDs for the Five Primes in Inventory
#define PRIME_ID_AZURSCHWEFEL     TEXT("CHEM_PRIME_AZURSCHWEFEL")
#define PRIME_ID_ROTES_QUECKSILBER TEXT("CHEM_PRIME_ROTES_QUECKSILBER")
#define PRIME_ID_ASTRALES_VITRIOL TEXT("CHEM_PRIME_ASTRALES_VITRIOL")
#define PRIME_ID_AETHERISCHER_AZOTH TEXT("CHEM_PRIME_AETHERISCHER_AZOTH")
#define PRIME_ID_TERRA_DAMNATA    TEXT("CHEM_PRIME_TERRA_DAMNATA")

#define ITEM_DEF_ANIMA_FLASK      TEXT("EQUIP_ANIMA_MATRIX_FLASK")

/**
 * Bridge library connecting player inventory and chemical storage
 * to Spagyric Anima Matrix Flask synthesis, packing, and deconstruction.
 */
UCLASS()
class LABCRAFT_API USpagyricInventoryBridge : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * Scans an inventory component and aggregates available unreserved moles
     * and weighted purity across the Five Primes.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Inventory")
    static FSpagyricPrimeConcentration ScanPrimeInventory(const ULabcraftInventoryComponent* Inventory);

    /**
     * Synthesizes an Anima Matrix Flask using reagents in the inventory.
     * Atomically consumes the required moles and places a sealed flask item in inventory.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Inventory")
    static bool SynthesizeAndPackMatrixFlask(
        ULabcraftInventoryComponent* Inventory,
        EAnimaConstructClass TargetClass,
        int32 PlayerSkillLevel,
        FAnimaMatrixFlask& OutFlask,
        FGuid& OutItemInstanceId,
        FString& OutErrorMessage);

    /**
     * Converts an FAnimaMatrixFlask into an FInventoryEquipmentItem representing the physical sealed flask.
     */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Inventory")
    static FInventoryEquipmentItem ConvertFlaskToEquipmentItem(const FAnimaMatrixFlask& Flask);

    /**
     * Extracts FAnimaMatrixFlask data from an equipment item.
     */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Inventory")
    static bool ExtractFlaskFromEquipmentItem(const FInventoryEquipmentItem& Item, FAnimaMatrixFlask& OutFlask);

    /**
     * Deconstructs / decants a sealed Anima Matrix Flask back into prime reagents
     * returned to the player inventory, scaled by YieldRetentionBonus (0.0 to 0.50).
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Inventory")
    static bool DeconstructFlaskToReagents(
        ULabcraftInventoryComponent* Inventory,
        const FGuid& FlaskItemInstanceId,
        float YieldRetentionBonus,
        FString& OutErrorMessage);
};
