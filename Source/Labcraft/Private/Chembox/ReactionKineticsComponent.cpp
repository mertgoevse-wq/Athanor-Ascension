// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/ReactionKineticsComponent.h"
#include "ChemBox/ChemboxUniversalTypes.h"
#include "Async/Async.h"
#include "HAL/PlatformTime.h"

// Include LabcraftReactionEngine types for the kinetics solver
#include "Kinetics/KineticSolverTypes.h"
#include "Kinetics/KineticIntegrator.h"
#include "Kinetics/ReactionKineticsSolver.h"

UReactionKineticsComponent::UReactionKineticsComponent()
{
    PrimaryComponentTick.bCanEverTick = false; // Simulation runs on background thread
}

void UReactionKineticsComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UReactionKineticsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopSimulation();
    Super::EndPlay(EndPlayReason);
}

void UReactionKineticsComponent::Initialize(
    const TArray<FChemboxReactionComponent>& InReactants,
    float InTemperatureKelvin,
    float InPressureBar,
    float InVolumeLiters)
{
    SimulationState = MakeUnique<FSimulationState>();
    SimulationState->Reactants = InReactants;
    SimulationState->TemperatureKelvin = FMath::Clamp(InTemperatureKelvin, 0.1f, 20000.0f);
    SimulationState->PressureBar = FMath::Clamp(InPressureBar, 0.01f, 100000.0f);
    SimulationState->VolumeLiters = FMath::Clamp(InVolumeLiters, 0.001f, 10000.0f);
    SimulationState->ElapsedTime = 0.0f;
    SimulationState->bShouldStop = false;
    SimulationState->bIsPaused = false;

    CurrentTemperatureKelvin = SimulationState->TemperatureKelvin;
    CurrentPressureBar = SimulationState->PressureBar;
    CurrentVolumeLiters = SimulationState->VolumeLiters;
    ElapsedReactionTime = 0.0f;
    CurrentYield = 0.0f;
    CurrentPurity = 0.0f;
    CurrentSpeciesConcentrations = InReactants;

    // Initialize history
    SpeciesConcentrationHistory.Empty();
    TimeSamples.Empty();

    for (const FChemboxReactionComponent& Reactant : InReactants)
    {
        SpeciesConcentrationHistory.Add(Reactant.MoleculeName, TArray<float>());
        SpeciesConcentrationHistory[Reactant.MoleculeName].Add(Reactant.StoichiometricMoles);
    }

    // Build reaction network from reactants (simplified - in reality this would come from a reaction database)
    BuildReactionNetwork();

    bIsInitialized = true;
    bHalfConversionReached = false;
    bPeakRateDetected = false;
    PreviousMaxRate = 0.0f;

    UE_LOG(LogTemp, Log, TEXT("ReactionKineticsComponent: Initialized with %d reactants"), InReactants.Num());
}

void UReactionKineticsComponent::BuildReactionNetwork()
{
    // In a real implementation, this would query a reaction database
    // For now, we create a simple decomposition network for demonstration
    ReactionNetwork.Empty();

    // This is a placeholder - the actual reaction network would be built
    // by looking up known reactions for the given reactants
    // The FReactionKineticsSolver in LabcraftReactionEngine would handle this
}

void UReactionKineticsComponent::StartSimulation()
{
    if (bIsSimulationRunning || !bIsInitialized)
    {
        return;
    }

    bIsSimulationRunning = true;
    bIsPaused = false;
    if (SimulationState.IsValid())
    {
        SimulationState->bShouldStop = false;
        SimulationState->bIsPaused = false;
    }

    // Start simulation on background thread
    Async(EAsyncExecution::ThreadPool, [this]()
    {
        RunSimulationAsync();
    });

    UE_LOG(LogTemp, Log, TEXT("ReactionKineticsComponent: Simulation started"));
}

void UReactionKineticsComponent::StopSimulation()
{
    if (!bIsSimulationRunning)
    {
        return;
    }

    if (SimulationState.IsValid())
    {
        SimulationState->bShouldStop = true;
    }

    bIsSimulationRunning = false;
    bIsPaused = false;

    UE_LOG(LogTemp, Log, TEXT("ReactionKineticsComponent: Simulation stopped"));
}

void UReactionKineticsComponent::PauseSimulation()
{
    if (!bIsSimulationRunning || bIsPaused)
    {
        return;
    }

    bIsPaused = true;
    if (SimulationState.IsValid())
    {
        SimulationState->bIsPaused = true;
    }

    UE_LOG(LogTemp, Log, TEXT("ReactionKineticsComponent: Simulation paused"));
}

void UReactionKineticsComponent::ResumeSimulation()
{
    if (!bIsSimulationRunning || !bIsPaused)
    {
        return;
    }

    bIsPaused = false;
    if (SimulationState.IsValid())
    {
        SimulationState->bIsPaused = false;
    }

    UE_LOG(LogTemp, Log, TEXT("ReactionKineticsComponent: Simulation resumed"));
}

void UReactionKineticsComponent::AddReagent(const FChemboxReactionComponent& Reagent, float VolumeLiters)
{
    if (!bIsInitialized)
    {
        return;
    }

    // Add to current reactants
    bool bFound = false;
    for (FChemboxReactionComponent& Existing : SimulationState->Reactants)
    {
        if (Existing.MoleculeName == Reagent.MoleculeName)
        {
            Existing.StoichiometricMoles += Reagent.StoichiometricMoles;
            bFound = true;
            break;
        }
    }

    if (!bFound)
    {
        SimulationState->Reactants.Add(Reagent);
        // Initialize history for new species
        SpeciesConcentrationHistory.Add(Reagent.MoleculeName, TArray<float>());
        SpeciesConcentrationHistory[Reagent.MoleculeName].Add(Reagent.StoichiometricMoles);
    }

    // Update Blueprint-accessible array
    CurrentSpeciesConcentrations = SimulationState->Reactants;

    UE_LOG(LogTemp, Log, TEXT("ReactionKineticsComponent: Added reagent %s"), *Reagent.MoleculeName);
}

void UReactionKineticsComponent::UpdateTemperature(float NewTemperatureKelvin)
{
    CurrentTemperatureKelvin = FMath::Clamp(NewTemperatureKelvin, 0.1f, 20000.0f);
    if (SimulationState.IsValid())
    {
        SimulationState->TemperatureKelvin = CurrentTemperatureKelvin;
    }
}

void UReactionKineticsComponent::UpdatePressure(float NewPressureBar)
{
    CurrentPressureBar = FMath::Clamp(NewPressureBar, 0.01f, 100000.0f);
    if (SimulationState.IsValid())
    {
        SimulationState->PressureBar = CurrentPressureBar;
    }
}

TArray<float> UReactionKineticsComponent::GetSpeciesHistory(const FString& SpeciesName) const
{
    const TArray<float>* History = SpeciesConcentrationHistory.Find(SpeciesName);
    return History ? *History : TArray<float>();
}

void UReactionKineticsComponent::RunSimulationAsync()
{
    if (!SimulationState.IsValid() || SimulationState->bShouldStop)
    {
        return;
    }

    // Convert Labcraft types to LabcraftReactionEngine simple types
    TArray<FReactionKineticsSolver::FSimpleReactant> SimpleReactants;
    for (const FChemboxReactionComponent& Reactant : SimulationState->Reactants)
    {
        FReactionKineticsSolver::FSimpleReactant SimpleReactant;
        SimpleReactant.Name = Reactant.MoleculeName;
        SimpleReactant.Moles = Reactant.StoichiometricMoles;
        SimpleReactant.MolecularWeight = 18.015; // Default, would be looked up
        SimpleReactant.EnthalpyOfFormation = -285.83; // Default
        SimpleReactant.Entropy = 69.91; // Default
        SimpleReactants.Add(SimpleReactant);
    }

    // Delegate to pure C++ FReactionKineticsSolver (ADR-0001)
    // This is the unbounded thermodynamics + Arrhenius/Eyring kinetics solver
    FReactionKineticsSolver::FSimplePrediction Prediction = FReactionKineticsSolver::RunSimulation(
        SimpleReactants,
        SimulationState->TemperatureKelvin,
        SimulationState->PressureBar,
        SimulationState->VolumeLiters,
        [this](float ElapsedTime, const TMap<FString, double>& SpeciesConcentrations)
        {
            // Convert TMap to TArray for Blueprint compatibility
            TArray<FChemboxReactionComponent> BlueprintConcentrations;
            for (const auto& Pair : SpeciesConcentrations)
            {
                FChemboxReactionComponent Comp;
                Comp.MoleculeName = Pair.Key;
                Comp.StoichiometricMoles = Pair.Value; // Using concentration as display proxy
                Comp.Purity = 100.0f;
                BlueprintConcentrations.Add(Comp);
            }

            // Progress callback - marshal to game thread
            AsyncTask(ENamedThreads::GameThread, [this, ElapsedTime, BlueprintConcentrations]()
            {
                OnReactionProgressUpdate(ElapsedTime, BlueprintConcentrations);
            });
        }
    );

    if (SimulationState.IsValid() && !SimulationState->bShouldStop)
    {
        // Convert simple prediction back to Labcraft prediction format
        FChemboxReactionPrediction LabcraftPrediction;
        LabcraftPrediction.ReactionTitle = TEXT("Simulated Chemical Reaction");
        LabcraftPrediction.bIsValidReaction = Prediction.bConverged;
        LabcraftPrediction.Reactants = SimulationState->Reactants;

        // Products from final concentrations
        for (const auto& Pair : Prediction.FinalConcentrations)
        {
            FChemboxReactionComponent Product;
            Product.MoleculeName = Pair.Key;
            Product.StoichiometricMoles = Pair.Value * SimulationState->VolumeLiters;
            Product.Purity = 100.0f;
            LabcraftPrediction.Products.Add(Product);
        }

        LabcraftPrediction.EnthalpyDeltaHKJPerMol = Prediction.EnthalpyDeltaKJPerMol;
        LabcraftPrediction.ActivationEnergyEaKJPerMol = Prediction.ActivationEnergyKJPerMol;
        LabcraftPrediction.EquilibriumConstantKeq = Prediction.EquilibriumConstant;
        LabcraftPrediction.bIsExothermic = Prediction.bIsExothermic;
        LabcraftPrediction.bFormsPrecipitate = Prediction.bFormsPrecipitate;
        LabcraftPrediction.EvolvedGases = Prediction.EvolvedGases;
        LabcraftPrediction.SourceEngine = EChemboxSimulationMode::DeterministicOffline;

        // Completion callback - marshal to game thread
        AsyncTask(ENamedThreads::GameThread, [this, LabcraftPrediction]()
        {
            OnReactionCompleted(LabcraftPrediction);
        });
    }
}

void UReactionKineticsComponent::OnReactionProgressUpdate(float ElapsedTime, const TArray<FChemboxReactionComponent>& SpeciesConcentrations)
{
    ElapsedReactionTime = ElapsedTime;
    CurrentSpeciesConcentrations = SpeciesConcentrations;

    // Store time sample
    TimeSamples.Add(ElapsedTime);

    // Store concentration history for each species
    for (const FChemboxReactionComponent& Species : SpeciesConcentrations)
    {
        TArray<float>& History = SpeciesConcentrationHistory.FindOrAdd(Species.MoleculeName);
        History.Add(Species.StoichiometricMoles);

        // Cap history size
        if (History.Num() > MaxHistoryPoints)
        {
            History.RemoveAt(0);
        }
    }

    // Cap time samples
    if (TimeSamples.Num() > MaxHistoryPoints)
    {
        TimeSamples.RemoveAt(0);
    }

    // Calculate yield and purity
    UpdateYieldAndPurity(SpeciesConcentrations);

    // Detect milestones
    DetectMilestones();

    // Broadcast progress
    OnReactionProgress.Broadcast(ElapsedTime, SpeciesConcentrations);
}

void UReactionKineticsComponent::OnReactionCompleted(const FChemboxReactionPrediction& Prediction)
{
    bIsSimulationRunning = false;

    // Store final results
    CurrentYield = Prediction.EquilibriumConstantKeq > 0 ? 1.0f / (1.0f + 1.0f / Prediction.EquilibriumConstantKeq) : 0.0f;
    CurrentPurity = Prediction.bFormsPrecipitate ? 0.95f : 0.99f;

    // Broadcast completion
    OnReactionComplete.Broadcast(Prediction);

    UE_LOG(LogTemp, Log, TEXT("ReactionKineticsComponent: Reaction completed. Yield: %.2f%%, Purity: %.2f%%"), CurrentYield * 100.0f, CurrentPurity * 100.0f);
}

void UReactionKineticsComponent::UpdateYieldAndPurity(const TArray<FChemboxReactionComponent>& SpeciesConcentrations)
{
    // Simplified yield calculation based on reactant consumption
    float TotalInitialMoles = 0.0f;
    float TotalCurrentMoles = 0.0f;

    for (const FChemboxReactionComponent& Initial : SimulationState->Reactants)
    {
        TotalInitialMoles += Initial.StoichiometricMoles;
    }

    for (const FChemboxReactionComponent& Current : SpeciesConcentrations)
    {
        TotalCurrentMoles += Current.StoichiometricMoles;
    }

    if (TotalInitialMoles > 0.0f)
    {
        // Yield based on conversion (simplified)
        const float Conversion = 1.0f - (TotalCurrentMoles / TotalInitialMoles);
        CurrentYield = FMath::Clamp(Conversion, 0.0f, 1.0f);
    }

    // Purity based on side products (simplified - assume high purity if few side products)
    CurrentPurity = SpeciesConcentrations.Num() <= SimulationState->Reactants.Num() + 2 ? 0.99f : 0.90f;
}

void UReactionKineticsComponent::DetectMilestones()
{
    // Detect 50% conversion
    if (!bHalfConversionReached && CurrentYield >= 0.5f)
    {
        bHalfConversionReached = true;
        OnReactionMilestone.Broadcast(TEXT("HalfConversion"));
    }

    // Detect peak rate (simplified - check if yield growth is slowing)
    const float CurrentRate = CurrentYield - SimulationState->LastYield;
    if (!bPeakRateDetected && CurrentRate < PreviousMaxRate && PreviousMaxRate > 0.01f)
    {
        bPeakRateDetected = true;
        OnReactionMilestone.Broadcast(TEXT("PeakRate"));
    }
    PreviousMaxRate = FMath::Max(PreviousMaxRate, CurrentRate);
    SimulationState->LastYield = CurrentYield;

    // Check for equilibrium
    if (bAutoStopAtEquilibrium && CheckEquilibrium())
    {
        StopSimulation();
        OnReactionMilestone.Broadcast(TEXT("Equilibrium"));
    }
}

bool UReactionKineticsComponent::CheckEquilibrium() const
{
    // Check if yield has been stable for the detection window
    if (SimulationState.IsValid())
    {
        const float YieldChange = FMath::Abs(CurrentYield - SimulationState->LastYield);
        if (YieldChange < 0.001f) // Very small change
        {
            SimulationState->YieldStabilityCounter += TimeStepSeconds;
            return SimulationState->YieldStabilityCounter >= EquilibriumDetectionWindowSeconds;
        }
        else
        {
            SimulationState->YieldStabilityCounter = 0.0f;
        }
    }
    return false;
}