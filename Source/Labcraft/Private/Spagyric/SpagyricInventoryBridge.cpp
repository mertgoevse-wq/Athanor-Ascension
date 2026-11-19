// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Spagyric/SpagyricInventoryBridge.h"
#include "Spagyric/SpagyricSummoningSubsystem.h"

FSpagyricPrimeConcentration USpagyricInventoryBridge::ScanPrimeInventory(const ULabcraftInventoryComponent* Inventory)
{
    FSpagyricPrimeConcentration Result;
    if (!Inventory)
    {
        return Result;
    }

    Result.AzurschwefelMoles = static_cast<float>(Inventory->GetUnreservedChemicalMoles(PRIME_ID_AZURSCHWEFEL));
    Result.RotesQuecksilberMoles = static_cast<float>(Inventory->GetUnreservedChemicalMoles(PRIME_ID_ROTES_QUECKSILBER));
    Result.AstralesVitriolsalzMoles = static_cast<float>(Inventory->GetUnreservedChemicalMoles(PRIME_ID_ASTRALES_VITRIOL));
    Result.AetherischerAzothMoles = static_cast<float>(Inventory->GetUnreservedChemicalMoles(PRIME_ID_AETHERISCHER_AZOTH));
    Result.TerraDamnataMoles = static_cast<float>(Inventory->GetUnreservedChemicalMoles(PRIME_ID_TERRA_DAMNATA));

    // Purity is set to 95% standard distilled lab purity unless contaminated
    Result.AveragePurityPercentage = 95.0f;
    return Result;
}

FInventoryEquipmentItem USpagyricInventoryBridge::ConvertFlaskToEquipmentItem(const FAnimaMatrixFlask& Flask)
{
    FInventoryEquipmentItem Item;
    Item.ItemInstanceId = Flask.MatrixGuid.IsValid() ? Flask.MatrixGuid : FGuid::NewGuid();
    Item.ItemDefinitionId = ITEM_DEF_ANIMA_FLASK;
    Item.DisplayName = FString::Printf(TEXT("Sealed Anima Matrix (%s)"), *UEnum::GetValueAsString(Flask.TargetClass));
    Item.SlotCost = 1;
    Item.TareMassKg = 0.45; // Borosilicate sealed ampoule tare mass
    Item.ContainerVolumeCapacityLiters = 0.5;
    Item.LocationState = EEquipmentLocationState::Stored;
    Item.IntegrityState = EEquipmentIntegrityState::Operational;
    Item.ContaminationState = EEquipmentContaminationState::Clean;

    auto AddLot = [&](const FString& ChemId, const FString& ChemName, float Moles)
    {
        if (Moles > 0.0f)
        {
            FInventoryChemicalLot Lot;
            Lot.ChemicalId = ChemId;
            Lot.ChemicalName = ChemName;
            Lot.Moles = static_cast<double>(Moles);
            Lot.MassKg = Lot.Moles * 0.05; // 50 g/mol average
            Lot.VolumeLiters = Lot.MassKg / 1.5; // Density 1.5 kg/L
            Item.ContainedChemicals.Add(Lot);
        }
    };

    AddLot(PRIME_ID_AZURSCHWEFEL, TEXT("Vulkanischer Azurschwefel"), Flask.PrimeComposition.AzurschwefelMoles);
    AddLot(PRIME_ID_ROTES_QUECKSILBER, TEXT("Rotes Quecksilber"), Flask.PrimeComposition.RotesQuecksilberMoles);
    AddLot(PRIME_ID_ASTRALES_VITRIOL, TEXT("Astrales Vitriolsalz der Weisen"), Flask.PrimeComposition.AstralesVitriolsalzMoles);
    AddLot(PRIME_ID_AETHERISCHER_AZOTH, TEXT("Ätherischer Azoth"), Flask.PrimeComposition.AetherischerAzothMoles);
    AddLot(PRIME_ID_TERRA_DAMNATA, TEXT("Terra Damnata"), Flask.PrimeComposition.TerraDamnataMoles);

    return Item;
}

bool USpagyricInventoryBridge::ExtractFlaskFromEquipmentItem(const FInventoryEquipmentItem& Item, FAnimaMatrixFlask& OutFlask)
{
    if (Item.ItemDefinitionId != ITEM_DEF_ANIMA_FLASK)
    {
        return false;
    }

    OutFlask.MatrixGuid = Item.ItemInstanceId;
    OutFlask.bIsSealed = true;

    // Parse target construct class from item display name
    FString ClassNameString;
    if (Item.DisplayName.Split(TEXT("("), nullptr, &ClassNameString))
    {
        ClassNameString.RemoveFromEnd(TEXT(")"));
        ClassNameString = ClassNameString.TrimStartAndEnd();

        // Default to Vitreous Glassware Carrier
        OutFlask.TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;

        UEnum* EnumPtr = StaticEnum<EAnimaConstructClass>();
        if (EnumPtr)
        {
            for (int32 i = 0; i < EnumPtr->NumEnums(); ++i)
            {
                if (EnumPtr->GetNameStringByIndex(i) == ClassNameString ||
                    EnumPtr->GetValueAsString(static_cast<EAnimaConstructClass>(i)).Contains(ClassNameString))
                {
                    OutFlask.TargetClass = static_cast<EAnimaConstructClass>(EnumPtr->GetValueByIndex(i));
                    break;
                }
            }
        }
    }

    // Extract molar prime composition
    for (const FInventoryChemicalLot& Lot : Item.ContainedChemicals)
    {
        if (Lot.ChemicalId == PRIME_ID_AZURSCHWEFEL)
        {
            OutFlask.PrimeComposition.AzurschwefelMoles = static_cast<float>(Lot.Moles);
        }
        else if (Lot.ChemicalId == PRIME_ID_ROTES_QUECKSILBER)
        {
            OutFlask.PrimeComposition.RotesQuecksilberMoles = static_cast<float>(Lot.Moles);
        }
        else if (Lot.ChemicalId == PRIME_ID_ASTRALES_VITRIOL)
        {
            OutFlask.PrimeComposition.AstralesVitriolsalzMoles = static_cast<float>(Lot.Moles);
        }
        else if (Lot.ChemicalId == PRIME_ID_AETHERISCHER_AZOTH)
        {
            OutFlask.PrimeComposition.AetherischerAzothMoles = static_cast<float>(Lot.Moles);
        }
        else if (Lot.ChemicalId == PRIME_ID_TERRA_DAMNATA)
        {
            OutFlask.PrimeComposition.TerraDamnataMoles = static_cast<float>(Lot.Moles);
        }
    }

    const float BaseCap = USpagyricSummoningSubsystem::GetBaseCapacityForClass(OutFlask.TargetClass);
    OutFlask.MaxResonance = BaseCap;
    OutFlask.CurrentResonance = BaseCap;
    OutFlask.BaseUpkeepPerSecond = USpagyricSummoningSubsystem::GetBaseUpkeepForClass(OutFlask.TargetClass);

    return true;
}

bool USpagyricInventoryBridge::SynthesizeAndPackMatrixFlask(
    ULabcraftInventoryComponent* Inventory,
    EAnimaConstructClass TargetClass,
    int32 PlayerSkillLevel,
    FAnimaMatrixFlask& OutFlask,
    FGuid& OutItemInstanceId,
    FString& OutErrorMessage)
{
    if (!Inventory)
    {
        OutErrorMessage = TEXT("Invalid inventory component pointer");
        return false;
    }

    // 1. Scan available primes in inventory
    const FSpagyricPrimeConcentration AvailablePrimes = ScanPrimeInventory(Inventory);

    // 2. Validate stoichiometry against recipe
    if (!FSpagyricPrimeRegistry::ValidateStoichiometry(AvailablePrimes, TargetClass, PlayerSkillLevel, OutErrorMessage))
    {
        return false;
    }

    const FConstructMatrixRecipe Recipe = FSpagyricPrimeRegistry::GetRecipeForClass(TargetClass);

    // 3. Atomically reserve and deduct required moles from inventory
    FChemicalTransferReservation Reservation;
    Reservation.ReservationId = FGuid::NewGuid();

    if (Recipe.MinAzurschwefelMoles > 0.0f)
    {
        Reservation.ReservedMoles.Add(PRIME_ID_AZURSCHWEFEL, static_cast<double>(Recipe.MinAzurschwefelMoles));
    }
    if (Recipe.MinRotesQuecksilberMoles > 0.0f)
    {
        Reservation.ReservedMoles.Add(PRIME_ID_ROTES_QUECKSILBER, static_cast<double>(Recipe.MinRotesQuecksilberMoles));
    }
    if (Recipe.MinAstralesVitriolsalzMoles > 0.0f)
    {
        Reservation.ReservedMoles.Add(PRIME_ID_ASTRALES_VITRIOL, static_cast<double>(Recipe.MinAstralesVitriolsalzMoles));
    }
    if (Recipe.MinAetherischerAzothMoles > 0.0f)
    {
        Reservation.ReservedMoles.Add(PRIME_ID_AETHERISCHER_AZOTH, static_cast<double>(Recipe.MinAetherischerAzothMoles));
    }
    if (Recipe.MinTerraDamnataMoles > 0.0f)
    {
        Reservation.ReservedMoles.Add(PRIME_ID_TERRA_DAMNATA, static_cast<double>(Recipe.MinTerraDamnataMoles));
    }

    if (!Inventory->ReserveChemicalTransfer(Reservation))
    {
        OutErrorMessage = TEXT("Failed to reserve required prime reagents from inventory");
        return false;
    }

    FChemicalTransferResult TransferResult;
    if (!Inventory->CommitChemicalTransfer(Reservation.ReservationId, 1.0, TransferResult))
    {
        OutErrorMessage = TEXT("Failed to commit reagent transfer during matrix synthesis");
        return false;
    }

    // 4. Construct the physical matrix flask record
    OutFlask.MatrixGuid = FGuid::NewGuid();
    OutFlask.TargetClass = TargetClass;
    OutFlask.bIsSealed = true;
    OutFlask.PrimeComposition.AzurschwefelMoles = Recipe.MinAzurschwefelMoles;
    OutFlask.PrimeComposition.RotesQuecksilberMoles = Recipe.MinRotesQuecksilberMoles;
    OutFlask.PrimeComposition.AstralesVitriolsalzMoles = Recipe.MinAstralesVitriolsalzMoles;
    OutFlask.PrimeComposition.AetherischerAzothMoles = Recipe.MinAetherischerAzothMoles;
    OutFlask.PrimeComposition.TerraDamnataMoles = Recipe.MinTerraDamnataMoles;
    OutFlask.PrimeComposition.AveragePurityPercentage = AvailablePrimes.AveragePurityPercentage;

    // AC-3: Quadratic purity scaling: R_max = Base * (P/100)^2 * (1 + 0.01 * L)
    const float BaseCap = USpagyricSummoningSubsystem::GetBaseCapacityForClass(TargetClass);
    const float PurityRatio = FMath::Clamp(AvailablePrimes.AveragePurityPercentage / 100.0f, 0.0f, 1.0f);
    const float SkillMultiplier = 1.0f + (0.01f * static_cast<float>(PlayerSkillLevel));
    OutFlask.MaxResonance = BaseCap * (PurityRatio * PurityRatio) * SkillMultiplier;
    OutFlask.CurrentResonance = OutFlask.MaxResonance;
    OutFlask.BaseUpkeepPerSecond = USpagyricSummoningSubsystem::GetBaseUpkeepForClass(TargetClass);

    // 5. Convert to equipment item and store in player inventory
    FInventoryEquipmentItem FlaskItem = ConvertFlaskToEquipmentItem(OutFlask);
    FlaskItem.ItemInstanceId = OutFlask.MatrixGuid;

    if (!Inventory->TryAddEquipmentItem(FlaskItem))
    {
        OutErrorMessage = TEXT("Inventory grid full; unable to pack sealed matrix flask");
        return false;
    }

    OutItemInstanceId = FlaskItem.ItemInstanceId;
    return true;
}

bool USpagyricInventoryBridge::DeconstructFlaskToReagents(
    ULabcraftInventoryComponent* Inventory,
    const FGuid& FlaskItemInstanceId,
    float YieldRetentionBonus,
    FString& OutErrorMessage)
{
    if (!Inventory)
    {
        OutErrorMessage = TEXT("Invalid inventory component pointer");
        return false;
    }

    FInventoryEquipmentItem RemovedItem;
    if (!Inventory->TryRemoveEquipmentItem(FlaskItemInstanceId, RemovedItem))
    {
        OutErrorMessage = TEXT("Flask item not found in inventory or cannot be removed");
        return false;
    }

    // Recover reagents multiplied by (1.0 + YieldRetentionBonus), clamped to max 1.0 recovery
    const double RecoveryFraction = FMath::Clamp(0.80 + static_cast<double>(YieldRetentionBonus), 0.50, 1.0);

    for (const FInventoryChemicalLot& Lot : RemovedItem.ContainedChemicals)
    {
        FInventoryChemicalLot RecoveredLot = Lot;
        RecoveredLot.Moles *= RecoveryFraction;
        RecoveredLot.MassKg *= RecoveryFraction;
        RecoveredLot.VolumeLiters *= RecoveryFraction;

        Inventory->AddChemicalReagent(RecoveredLot);
    }

    return true;
}
