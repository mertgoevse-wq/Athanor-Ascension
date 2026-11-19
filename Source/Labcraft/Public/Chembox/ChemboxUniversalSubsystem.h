#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Chembox/ChemboxUniversalTypes.h"
#include "ChemboxUniversalSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChemboxReactionCompletedSignature, const FChemboxReactionPrediction&, Prediction);

/**
 * UChemboxUniversalSubsystem
 * Universal Creative Mode / Sandbox reaction engine capable of predicting
 * arbitrary chemical combinations without predefined static gameplay recipes.
 */
UCLASS()
class LABCRAFT_API UChemboxUniversalSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Simulates a universal chemical reaction between arbitrary input compounds */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|ChemBox")
    FChemboxReactionPrediction SimulateUniversalReaction(
        const TArray<FString>& ReactantNames,
        float TemperatureKelvin = 298.15f,
        float PressureBar = 1.0f,
        const FString& Solvent = TEXT("Ethanol"));

    /** Registers a new molecule into the local ChemBox compound cache */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|ChemBox")
    void RegisterCachedMolecule(const FChemboxMoleculeData& NewMolecule);

    /** Looks up a molecule by common name or CAS number */
    UFUNCTION(BlueprintPure, Category = "Labcraft|ChemBox")
    bool FindCachedMolecule(const FString& Query, FChemboxMoleculeData& OutMolecule) const;

    /** Returns total number of indexed molecules in local cache */
    UFUNCTION(BlueprintPure, Category = "Labcraft|ChemBox")
    int32 GetCachedMoleculeCount() const { return CachedMolecules.Num(); }

    /** Sets the preferred simulation tier mode */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|ChemBox")
    void SetSimulationMode(EChemboxSimulationMode NewMode) { CurrentMode = NewMode; }

    /** Returns active simulation tier mode */
    UFUNCTION(BlueprintPure, Category = "Labcraft|ChemBox")
    EChemboxSimulationMode GetSimulationMode() const { return CurrentMode; }

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|ChemBox")
    FOnChemboxReactionCompletedSignature OnReactionCompleted;

protected:
    UPROPERTY()
    TMap<FString, FChemboxMoleculeData> CachedMolecules;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|ChemBox")
    EChemboxSimulationMode CurrentMode = EChemboxSimulationMode::DeterministicOffline;

    void PopulateBaselineMolecules();
};
