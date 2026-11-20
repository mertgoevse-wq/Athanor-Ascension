// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChemBoxReactionChamberActor.generated.h"

class UReagentContainerComponent;
class UReactionKineticsComponent;
class UGlasswareVesselComponent;
class UChemBoxRemediationToolComponent;
class UPrimitiveComponent;
class UChemBoxKineticsGraphWidget;
struct FChemboxMoleculeData;
struct FChemboxReactionPrediction;

/**
 * Internal simulation state for background thread execution.
 * Complete type required for TUniquePtr destruction.
 */
struct FReactionSimulationState
{
    TArray<FChemboxReactionComponent> Reactants;
    float TemperatureKelvin = 298.15f;
    float PressureBar = 1.0f;
    float VolumeLiters = 1.0f;
    bool bGodModeEnabled = true;
    bool bShouldStop = false;
    TFunction<void(const FChemboxReactionPrediction&)> CompletionCallback;
    TFunction<void(float, const TMap<FString, double>&)> ProgressCallback;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnReactionComplete, const FChemboxReactionPrediction&, Prediction);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnReactionProgress, float, ElapsedTime, const TArray<FChemboxReactionComponent>&, SpeciesConcentrations);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVesselFracture, const FVector&, ImpactLocation);

/**
 * Species concentration history entry for Blueprint-compatible return.
 */
USTRUCT(BlueprintType)
struct FChemboxSpeciesHistory
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Chamber")
    FString SpeciesName;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Chamber")
    TArray<float> ConcentrationHistory;
};

/**
 * Universal Reaction Chamber for Creative Mode ChemBox Sandbox.
 * Non-ticking actor hosting unbounded thermodynamic simulation with God Mode immunity.
 * Delegates kinetics to pure C++ FReactionKineticsSolver (ADR-0001).
 */
UCLASS(Blueprintable, BlueprintType, ClassGroup = (ChemBox), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API AChemBoxReactionChamberActor : public AActor
{
    GENERATED_BODY()

public:
    AChemBoxReactionChamberActor(const FObjectInitializer& ObjectInitializer);

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /** Initialize chamber with reaction parameters */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    void InitializeChamber(
        const TArray<FChemboxReactionComponent>& InReactants,
        float InTemperatureKelvin,
        float InPressureBar,
        float InVolumeLiters,
        bool bInGodModeEnabled = true
    );

    /** Start the reaction simulation asynchronously */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    void StartReaction();

    /** Stop the running reaction */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    void StopReaction();

    /** Clear all environmental hazards (spills, gas clouds, fragments) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    void ClearAllHazards();

    /** Add reagent to chamber during simulation */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    void AddReagent(const FChemboxReactionComponent& Reagent, float VolumeLiters);

    /** Set temperature (unbounded: 0.1 K - 20,000 K) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    void SetTemperature(float TemperatureKelvin);

    /** Set pressure (unbounded: 0.01 - 100,000 bar) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    void SetPressure(float PressureBar);

    /** Get current species concentration history for kinetics graph (Blueprint-compatible) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    TArray<FChemboxSpeciesHistory> GetSpeciesConcentrationHistory() const;

    /** Get time samples for kinetics graph */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    TArray<float> GetTimeSamples() const;

    /** Enable/disable God Mode damage immunity */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Chamber")
    void SetGodMode(bool bEnabled);

    // Properties
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Chamber", meta = (ClampMin = "0.1", ClampMax = "20000"))
    float TemperatureKelvin = 298.15f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Chamber", meta = (ClampMin = "0.01", ClampMax = "100000"))
    float PressureBar = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Chamber", meta = (ClampMin = "0.001", ClampMax = "10000"))
    float VolumeLiters = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Chamber")
    bool bGodModeEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Chamber")
    bool bAutoRemediateOnFracture = true;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Chamber")
    bool bIsReactionRunning = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Chamber")
    float ElapsedReactionTime = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Chamber")
    float CurrentYield = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Chamber")
    float CurrentPurity = 0.0f;

    // Components
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Chamber", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UPrimitiveComponent> RootSceneComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Chamber", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UGlasswareVesselComponent> VesselComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Chamber", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UReactionKineticsComponent> KineticsComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Chamber", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UChemBoxRemediationToolComponent> RemediationComponent;

    // Delegates
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Chamber")
    FOnReactionComplete OnReactionComplete;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Chamber")
    FOnReactionProgress OnReactionProgress;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Chamber")
    FOnVesselFracture OnVesselFracture;

protected:
    /** Initialize internal simulation state */
    void InitializeSimulation();

    /** Handle reaction completion from background thread */
    void OnReactionCompleted(const FChemboxReactionPrediction& Prediction);

    /** Handle reaction progress update from background thread */
    void OnReactionProgressUpdate(float ElapsedTime, const TArray<FChemboxReactionComponent>& SpeciesConcentrations);

    /** Handle vessel fracture event */
    void OnVesselFractured(const FVector& ImpactLocation);

    /** Apply God Mode protection to player */
    void ApplyGodModeProtection();

    /** Validate simulation parameters */
    bool ValidateParameters() const;

private:
    TArray<FChemboxReactionComponent> CurrentReactants;
    TMap<FString, TArray<float>> SpeciesConcentrationHistory;
    TArray<float> TimeSamples;
    bool bSimulationInitialized = false;
    TUniquePtr<class FReactionSimulationState> SimulationState;
};