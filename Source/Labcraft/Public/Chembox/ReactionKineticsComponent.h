// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ReactionKineticsComponent.generated.h"

struct FChemboxReactionComponent;
struct FChemboxReactionPrediction;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnReactionProgress, float, ElapsedTime, const TArray<FChemboxReactionComponent>&, SpeciesConcentrations);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnReactionComplete, const FChemboxReactionPrediction&, Prediction);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnReactionMilestone, const FString&, MilestoneName);

/**
 * Reaction Kinetics Component - manages the chemical kinetics simulation for the reaction chamber.
 * Delegates actual numerical integration to LabcraftReactionEngine's FKineticIntegrator.
 * Provides Blueprint-accessible interface for reaction control and monitoring.
 */
UCLASS(ClassGroup = (ChemBox), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API UReactionKineticsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UReactionKineticsComponent();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /** Initialize the kinetics component with reaction parameters */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void Initialize(
        const TArray<FChemboxReactionComponent>& InReactants,
        float InTemperatureKelvin,
        float InPressureBar,
        float InVolumeLiters
    );

    /** Start the reaction simulation */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void StartSimulation();

    /** Stop the reaction simulation */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void StopSimulation();

    /** Pause the reaction simulation */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void PauseSimulation();

    /** Resume the paused reaction simulation */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void ResumeSimulation();

    /** Add reagent during simulation */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void AddReagent(const FChemboxReactionComponent& Reagent, float VolumeLiters);

    /** Update temperature during simulation */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void UpdateTemperature(float NewTemperatureKelvin);

    /** Update pressure during simulation */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void UpdatePressure(float NewPressureBar);

    /** Get current elapsed reaction time */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    float GetElapsedTime() const { return ElapsedReactionTime; }

    /** Get current species concentrations */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    TArray<FChemboxReactionComponent> GetCurrentConcentrations() const { return CurrentSpeciesConcentrations; }

    /** Get concentration history for a specific species */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    TArray<float> GetSpeciesHistory(const FString& SpeciesName) const;

    /** Get time samples for graphing */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    TArray<float> GetTimeSamples() const { return TimeSamples; }

    /** Check if simulation is running */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    bool IsRunning() const { return bIsSimulationRunning; }

    /** Check if simulation is paused */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    bool IsPaused() const { return bIsPaused; }

    /** Get current yield percentage */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    float GetCurrentYield() const { return CurrentYield; }

    /** Get current purity percentage */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    float GetCurrentPurity() const { return CurrentPurity; }

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics|Config")
    float MaxSimulationTimeSeconds = 3600.0f; // 1 hour max

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics|Config")
    float TimeStepSeconds = 0.1f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics|Config")
    int32 MaxHistoryPoints = 1000;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics|Config")
    float YieldConvergenceThreshold = 0.99f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics|Config")
    bool bAutoStopAtEquilibrium = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics|Config")
    float EquilibriumDetectionWindowSeconds = 10.0f;

    // State
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    bool bIsSimulationRunning = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    bool bIsPaused = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    bool bIsInitialized = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    float ElapsedReactionTime = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    float CurrentTemperatureKelvin = 298.15f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    float CurrentPressureBar = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    float CurrentVolumeLiters = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    float CurrentYield = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    float CurrentPurity = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics|State")
    TArray<FChemboxReactionComponent> CurrentSpeciesConcentrations;

    // Delegates
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Kinetics|Events")
    FOnReactionProgress OnReactionProgress;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Kinetics|Events")
    FOnReactionComplete OnReactionComplete;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Kinetics|Events")
    FOnReactionMilestone OnReactionMilestone;

protected:
    /** Initialize internal simulation state */
    void InitializeSimulationState();

    /** Run one simulation step */
    void RunSimulationStep(float DeltaTime);

    /** Check for equilibrium conditions */
    bool CheckEquilibrium() const;

    /** Detect reaction milestones (e.g., 50% conversion, peak rate) */
    void DetectMilestones();

    /** Convert internal species representation to Blueprint format */
    TArray<FChemboxReactionComponent> ConvertToBlueprintFormat() const;

    /** Store history point for graphing */
    void StoreHistoryPoint();

    /** Build reaction network from reactants */
    void BuildReactionNetwork();

    /** Run simulation on background thread */
    void RunSimulationAsync();

    /** Progress update callback from solver */
    void OnReactionProgressUpdate(float ElapsedTime, const TArray<FChemboxReactionComponent>& SpeciesConcentrations);

    /** Completion callback from solver */
    void OnReactionCompleted(const FChemboxReactionPrediction& Prediction);

    /** Update yield and purity from current concentrations */
    void UpdateYieldAndPurity(const TArray<FChemboxReactionComponent>& SpeciesConcentrations);

private:
    // Internal simulation state
    struct FSimulationState
    {
        TArray<FChemboxReactionComponent> Reactants;
        float TemperatureKelvin = 298.15f;
        float PressureBar = 1.0f;
        float VolumeLiters = 1.0f;
        float ElapsedTime = 0.0f;
        bool bShouldStop = false;
        bool bIsPaused = false;
        TMap<FString, TArray<float>> SpeciesHistory;
        TArray<float> TimeHistory;
        float LastYield = 0.0f;
        float YieldStabilityCounter = 0.0f;
    };

    TUniquePtr<FSimulationState> SimulationState;

    // Reaction network built from reactants
    TArray<struct FReactionStep> ReactionNetwork;

    // History for graphing
    TMap<FString, TArray<float>> SpeciesConcentrationHistory;
    TArray<float> TimeSamples;

    // Milestone tracking
    bool bHalfConversionReached = false;
    bool bPeakRateDetected = false;
    float PreviousMaxRate = 0.0f;
};