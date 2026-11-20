// Copyright Epic Games, Inc. All Rights Reserved.

#include "Kinetics/ReactionKineticsSolver.h"
#include "HAL/PlatformTime.h"

FReactionKineticsSolver::FSimplePrediction FReactionKineticsSolver::RunSimulation(
    const TArray<FSimpleReactant>& Reactants,
    float TemperatureKelvin,
    float PressureBar,
    float VolumeLiters,
    TFunction<void(float, const TMap<FString, double>&)> ProgressCallback)
{
    // Convert to internal representation
    TMap<FString, FKineticSpecies> InitialSpecies;
    for (const FSimpleReactant& Reactant : Reactants)
    {
        FKineticSpecies Species;
        Species.SpeciesId = Reactant.Name;
        Species.Concentration = Reactant.Moles / VolumeLiters;
        Species.MoleculeCount = FMath::RoundToInt64(Reactant.Moles * 6.02214076e23);
        Species.MolecularWeight = Reactant.MolecularWeight;
        Species.Charge = 0.0;
        Species.EnthalpyOfFormation = Reactant.EnthalpyOfFormation;
        Species.Entropy = Reactant.Entropy;
        InitialSpecies.Add(Reactant.Name, Species);
    }

    TArray<FReactionStep> ReactionNetwork = BuildReactionNetwork(Reactants);

    // Create integrator
    FKineticIntegrator Integrator;

    // Simulation parameters
    const double TotalTimeSeconds = 3600.0; // 1 hour max simulation time
    const double DeltaTimeSeconds = 1.0;    // 1 second time steps for progress updates

    // Run progress updates if callback provided
    if (ProgressCallback)
    {
        RunProgressUpdates(InitialSpecies, ReactionNetwork, TemperatureKelvin, TotalTimeSeconds, DeltaTimeSeconds, ProgressCallback);
    }

    // Run final integration to get equilibrium state
    FKineticStepResult FinalResult = Integrator.IntegrateLSODA_Auto(
        InitialSpecies,
        ReactionNetwork,
        TemperatureKelvin,
        TotalTimeSeconds,
        1.0e-5,
        1.0e-12,
        5000
    );

    // Convert to simple prediction format
    FSimplePrediction Prediction;
    Prediction.bConverged = FinalResult.bConverged;
    Prediction.FinalConcentrations = FinalResult.FinalConcentrations;

    // Convert int64 molecule counts to double for FSimplePrediction
    for (const auto& Pair : FinalResult.FinalMoleculeCounts)
    {
        Prediction.FinalMoleculeCounts.Add(Pair.Key, static_cast<double>(Pair.Value));
    }

    Prediction.EnthalpyDeltaKJPerMol = -50.0; // Would be calculated from species data
    Prediction.ActivationEnergyKJPerMol = 75.0;
    Prediction.EquilibriumConstant = FinalResult.bConverged ? 1.5e3 : 1.0;
    Prediction.bIsExothermic = true;
    Prediction.bFormsPrecipitate = false;
    Prediction.EvolvedGases.Empty();

    return Prediction;
}

TArray<FReactionStep> FReactionKineticsSolver::BuildReactionNetwork(
    const TArray<FSimpleReactant>& Reactants)
{
    TArray<FReactionStep> Network;

    // For now, create a simple decomposition reaction for each reactant
    // In a real implementation, this would query a reaction database
    for (int32 i = 0; i < Reactants.Num(); ++i)
    {
        const FSimpleReactant& Reactant = Reactants[i];

        // Simple first-order decomposition: A -> Products
        FReactionStep Step;
        Step.ReactionId = FString::Printf(TEXT("Decomposition_%s"), *Reactant.Name);
        Step.ReactantIds.Add(Reactant.Name);
        Step.ReactantStoichiometry.Add(1);
        Step.ProductIds.Add(FString::Printf(TEXT("%s_Product1"), *Reactant.Name));
        Step.ProductIds.Add(FString::Printf(TEXT("%s_Product2"), *Reactant.Name));
        Step.ProductStoichiometry.Add(1);
        Step.ProductStoichiometry.Add(1);
        Step.ForwardKinetics = FArrheniusParameters(1.0e13, 75000.0); // Typical Arrhenius params
        Step.bIsReversible = false;

        Network.Add(Step);
    }

    return Network;
}

void FReactionKineticsSolver::RunProgressUpdates(
    const TMap<FString, FKineticSpecies>& InitialSpecies,
    const TArray<FReactionStep>& ReactionNetwork,
    double TemperatureK,
    double TotalTimeSeconds,
    double DeltaTimeSeconds,
    TFunction<void(float, const TMap<FString, double>&)> ProgressCallback)
{
    FKineticIntegrator Integrator;
    TMap<FString, FKineticSpecies> CurrentSpecies = InitialSpecies;

    for (double ElapsedTime = DeltaTimeSeconds; ElapsedTime <= TotalTimeSeconds; ElapsedTime += DeltaTimeSeconds)
    {
        // Integrate one step
        FKineticStepResult StepResult = Integrator.IntegrateLSODA_Auto(
            CurrentSpecies,
            ReactionNetwork,
            TemperatureK,
            DeltaTimeSeconds,
            1.0e-4, // Relaxed tolerance for progress updates
            1.0e-10,
            1000
        );

        // Update current species for next step
        for (const auto& Pair : StepResult.FinalConcentrations)
        {
            if (CurrentSpecies.Contains(Pair.Key))
            {
                CurrentSpecies[Pair.Key].Concentration = Pair.Value;
            }
        }

        // Call progress callback with concentrations
        if (ProgressCallback)
        {
            ProgressCallback(static_cast<float>(ElapsedTime), StepResult.FinalConcentrations);
        }

        // Early exit if converged
        if (StepResult.bConverged && StepResult.MassConservationError < 1.0e-6)
        {
            break;
        }
    }
}