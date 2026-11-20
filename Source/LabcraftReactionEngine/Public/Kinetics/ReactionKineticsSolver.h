// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kinetics/KineticSolverTypes.h"
#include "Kinetics/KineticIntegrator.h"

/**
 * Wrapper class for the pure C++ reaction kinetics solver.
 * Provides a simple interface for running chemical kinetics simulations.
 * Uses only LabcraftReactionEngine types to avoid circular dependencies.
 */
class LABCRAFTREACTIONENGINE_API FReactionKineticsSolver
{
public:
    /**
     * Simple reactant definition for the pure C++ solver.
     */
    struct FSimpleReactant
    {
        FString Name;
        double Moles;
        double MolecularWeight;
        double EnthalpyOfFormation;
        double Entropy;
    };

    /**
     * Simple prediction result from the pure C++ solver.
     */
    struct FSimplePrediction
    {
        bool bConverged = false;
        TMap<FString, double> FinalConcentrations; // Species name -> concentration (mol/L)
        TMap<FString, double> FinalMoleculeCounts;
        double EnthalpyDeltaKJPerMol = -50.0;
        double ActivationEnergyKJPerMol = 75.0;
        double EquilibriumConstant = 1.5e3;
        bool bIsExothermic = true;
        bool bFormsPrecipitate = false;
        TArray<FString> EvolvedGases;
    };

    /**
     * Run a full chemical reaction simulation and return the prediction.
     *
     * @param Reactants - Array of simple reactant definitions
     * @param TemperatureKelvin - Reaction temperature in Kelvin
     * @param PressureBar - Reaction pressure in bar
     * @param VolumeLiters - Reaction volume in liters
     * @param ProgressCallback - Optional callback for progress updates (called on background thread)
     * @return FSimplePrediction with simulation results
     */
    static FSimplePrediction RunSimulation(
        const TArray<FSimpleReactant>& Reactants,
        float TemperatureKelvin,
        float PressureBar,
        float VolumeLiters,
        TFunction<void(float, const TMap<FString, double>&)> ProgressCallback = nullptr
    );

private:
    /**
     * Build reaction network from reactants (simplified for now)
     */
    static TArray<FReactionStep> BuildReactionNetwork(
        const TArray<FSimpleReactant>& Reactants
    );

    /**
     * Run progress updates via callback during simulation
     */
    static void RunProgressUpdates(
        const TMap<FString, FKineticSpecies>& InitialSpecies,
        const TArray<FReactionStep>& ReactionNetwork,
        double TemperatureK,
        double TotalTimeSeconds,
        double DeltaTimeSeconds,
        TFunction<void(float, const TMap<FString, double>&)> ProgressCallback
    );
};