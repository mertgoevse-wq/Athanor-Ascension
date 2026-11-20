// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ReagentContainerComponent.generated.h"

class FCompoundCatalogEntry;
struct FChemboxReactionComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnReagentAdded, const FString&, ReagentName, float, AmountMoles, float, Concentration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnReagentRemoved, const FString&, ReagentName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnContainerEmpty, const FString&, ContainerId);

/**
 * Reagent Container Component - manages chemical reagent storage and dispensing.
 * Tracks inventory of reagents with concentrations, volumes, and purity.
 * Used by both the ChemBox Palette (for dispensing) and Reaction Chamber (for receiving).
 */
UCLASS(ClassGroup = (ChemBox), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API UReagentContainerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UReagentContainerComponent();

    virtual void BeginPlay() override;

    /** Add a reagent to the container */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|ReagentContainer")
    bool AddReagent(
        const FString& ReagentName,
        float AmountMoles,
        float ConcentrationMolar = 1.0f,
        float PurityPercent = 100.0f,
        float TemperatureKelvin = 298.15f,
        const FString& ContainerId = TEXT("Default")
    );

    /** Remove a reagent from the container (dispense) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|ReagentContainer")
    bool RemoveReagent(
        const FString& ReagentName,
        float AmountMoles,
        float& OutActualAmountRemoved,
        float& OutActualConcentration,
        const FString& ContainerId = TEXT("Default")
    );

    /** Check if container has sufficient reagent */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|ReagentContainer")
    bool HasReagent(const FString& ReagentName, float RequiredMoles, const FString& ContainerId = TEXT("Default")) const;

    /** Get amount of reagent in container */
    UFUNCTION(BlueprintPure, Category = "ChemBox|ReagentContainer")
    float GetReagentAmount(const FString& ReagentName, const FString& ContainerId = TEXT("Default")) const;

    /** Get concentration of reagent in container */
    UFUNCTION(BlueprintPure, Category = "ChemBox|ReagentContainer")
    float GetReagentConcentration(const FString& ReagentName, const FString& ContainerId = TEXT("Default")) const;

    /** Get purity of reagent in container */
    UFUNCTION(BlueprintPure, Category = "ChemBox|ReagentContainer")
    float GetReagentPurity(const FString& ReagentName, const FString& ContainerId = TEXT("Default")) const;

    /** Get temperature of reagent in container */
    UFUNCTION(BlueprintPure, Category = "ChemBox|ReagentContainer")
    float GetReagentTemperature(const FString& ReagentName, const FString& ContainerId = TEXT("Default")) const;

    /** List all reagents in a container */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|ReagentContainer")
    TArray<FString> ListReagents(const FString& ContainerId = TEXT("Default")) const;

    /** List all container IDs */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|ReagentContainer")
    TArray<FString> ListContainers() const;

    /** Clear a specific container */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|ReagentContainer")
    void ClearContainer(const FString& ContainerId);

    /** Clear all containers */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|ReagentContainer")
    void ClearAllContainers();

    /** Get total number of unique reagents across all containers */
    UFUNCTION(BlueprintPure, Category = "ChemBox|ReagentContainer")
    int32 GetTotalReagentCount() const;

    /** Set container capacity (max moles) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|ReagentContainer")
    void SetContainerCapacity(const FString& ContainerId, float MaxMoles);

    /** Get container capacity */
    UFUNCTION(BlueprintPure, Category = "ChemBox|ReagentContainer")
    float GetContainerCapacity(const FString& ContainerId) const;

    /** Get container current fill level (0.0 - 1.0) */
    UFUNCTION(BlueprintPure, Category = "ChemBox|ReagentContainer")
    float GetContainerFillLevel(const FString& ContainerId) const;

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|ReagentContainer|Config")
    float DefaultContainerCapacityMoles = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|ReagentContainer|Config")
    bool bAllowOverfill = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|ReagentContainer|Config")
    bool bAutoCreateContainers = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|ReagentContainer|Config")
    float DefaultReagentPurity = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|ReagentContainer|Config")
    float DefaultReagentConcentration = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|ReagentContainer|Config")
    float DefaultReagentTemperature = 298.15f;

    // Delegates
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|ReagentContainer|Events")
    FOnReagentAdded OnReagentAdded;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|ReagentContainer|Events")
    FOnReagentRemoved OnReagentRemoved;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|ReagentContainer|Events")
    FOnContainerEmpty OnContainerEmpty;

protected:
    /** Internal reagent data structure */
    struct FReagentData
    {
        FString Name;
        float AmountMoles = 0.0f;
        float ConcentrationMolar = 1.0f;
        float PurityPercent = 100.0f;
        float TemperatureKelvin = 298.15f;

        FReagentData() = default;
        FReagentData(const FString& InName, float InMoles, float InConc, float InPurity, float InTemp)
            : Name(InName), AmountMoles(InMoles), ConcentrationMolar(InConc), PurityPercent(InPurity), TemperatureKelvin(InTemp) {}
    };

    /** Internal container data structure */
    struct FContainerData
    {
        FString ContainerId;
        float MaxCapacityMoles = 1000.0f;
        TMap<FString, FReagentData> Reagents; // ReagentName -> ReagentData

        FContainerData() = default;
        FContainerData(const FString& InId, float InCapacity)
            : ContainerId(InId), MaxCapacityMoles(InCapacity) {}

        float GetCurrentTotalMoles() const
        {
            float Total = 0.0f;
            for (const auto& Pair : Reagents)
            {
                Total += Pair.Value.AmountMoles;
            }
            return Total;
        }

        float GetFillLevel() const
        {
            return MaxCapacityMoles > 0.0f ? GetCurrentTotalMoles() / MaxCapacityMoles : 0.0f;
        }
    };

    /** Get or create a container */
    FContainerData& GetOrCreateContainer(const FString& ContainerId);

    /** Get a container (const) */
    const FContainerData* FindContainer(const FString& ContainerId) const;

    /** Validate reagent amount */
    bool ValidateAmount(float AmountMoles) const;

    /** Check container capacity */
    bool CheckCapacity(const FString& ContainerId, float AdditionalMoles) const;

private:
    /** All containers managed by this component */
    TMap<FString, FContainerData> Containers; // ContainerId -> ContainerData

    /** Default container ID */
    const FString DefaultContainerId = TEXT("Default");
};