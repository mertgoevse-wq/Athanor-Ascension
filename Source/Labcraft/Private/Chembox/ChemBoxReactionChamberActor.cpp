// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/ChemBoxReactionChamberActor.h"
#include "ChemBox/ChemBoxRemediationToolComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Async/Async.h"
#include "HAL/PlatformTime.h"

// Include LabcraftReactionEngine types for the kinetics solver
#include "Kinetics/KineticSolverTypes.h"
#include "Kinetics/KineticIntegrator.h"
#include "Kinetics/ReactionKineticsSolver.h"


AChemBoxReactionChamberActor::AChemBoxReactionChamberActor(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryActorTick.bCanEverTick = false; // Non-ticking actor - simulation runs on background thread

    RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
    RootComponent = RootSceneComponent.Get();

    VesselComponent = CreateDefaultSubobject<UGlasswareVesselComponent>(TEXT("VesselComponent"));
    VesselComponent->SetupAttachment(RootComponent);

    KineticsComponent = CreateDefaultSubobject<UReactionKineticsComponent>(TEXT("KineticsComponent"));

    RemediationComponent = CreateDefaultSubobject<UChemBoxRemediationToolComponent>(TEXT("RemediationComponent"));
}

void AChemBoxReactionChamberActor::BeginPlay()
{
    Super::BeginPlay();

    // Bind component delegates
    if (VesselComponent)
    {
        VesselComponent->OnVesselFracture.AddDynamic(this, &AChemBoxReactionChamberActor::OnVesselFractured);
    }

    if (RemediationComponent)
    {
        // Add hazard classes to track
        RemediationComponent->HazardClassesToTrack.Add(ASurfaceSpillActor::StaticClass());
        RemediationComponent->HazardClassesToTrack.Add(AGasCloudActor::StaticClass());
        RemediationComponent->HazardClassesToTrack.Add(AChaosFragmentActor::StaticClass());
    }

    // Apply God Mode protection if enabled
    if (bGodModeEnabled)
    {
        ApplyGodModeProtection();
    }
}

void AChemBoxReactionChamberActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopReaction();
    Super::EndPlay(EndPlayReason);
}

void AChemBoxReactionChamberActor::InitializeChamber(
    const TArray<FChemboxReactionComponent>& InReactants,
    float InTemperatureKelvin,
    float InPressureBar,
    float InVolumeLiters,
    bool bInGodModeEnabled)
{
    CurrentReactants = InReactants;
    TemperatureKelvin = FMath::Clamp(InTemperatureKelvin, 0.1f, 20000.0f);
    PressureBar = FMath::Clamp(InPressureBar, 0.01f, 100000.0f);
    VolumeLiters = FMath::Clamp(InVolumeLiters, 0.001f, 10000.0f);
    bGodModeEnabled = bInGodModeEnabled;

    bSimulationInitialized = false;
    ElapsedReactionTime = 0.0f;
    CurrentYield = 0.0f;
    CurrentPurity = 0.0f;
    SpeciesConcentrationHistory.Empty();
    TimeSamples.Empty();

    InitializeSimulation();
}

void AChemBoxReactionChamberActor::InitializeSimulation()
{
    if (bSimulationInitialized)
    {
        return;
    }

    // Validate parameters
    if (!ValidateParameters())
    {
        UE_LOG(LogTemp, Warning, TEXT("ChemBoxReactionChamber: Invalid simulation parameters"));
        return;
    }

    // Initialize vessel component with chamber parameters
    if (VesselComponent)
    {
        VesselComponent->SetVolume(VolumeLiters);
        VesselComponent->SetTemperature(TemperatureKelvin);
        VesselComponent->SetPressure(PressureBar);
        VesselComponent->SetGodMode(bGodModeEnabled);
    }

    // Initialize kinetics component
    if (KineticsComponent)
    {
        KineticsComponent->Initialize(CurrentReactants, TemperatureKelvin, PressureBar, VolumeLiters);
    }

    bSimulationInitialized = true;
}

void AChemBoxReactionChamberActor::StartReaction()
{
    if (bIsReactionRunning || !bSimulationInitialized)
    {
        return;
    }

    bIsReactionRunning = true;
    ElapsedReactionTime = 0.0f;

    // Create simulation state for background thread
    SimulationState = MakeUnique<FReactionSimulationState>();
    SimulationState->Reactants = CurrentReactants;
    SimulationState->TemperatureKelvin = TemperatureKelvin;
    SimulationState->PressureBar = PressureBar;
    SimulationState->VolumeLiters = VolumeLiters;
    SimulationState->bGodModeEnabled = bGodModeEnabled;
    SimulationState->bShouldStop = false;

    SimulationState->ProgressCallback = [this](float ElapsedTime, const TMap<FString, double>& SpeciesConcentrations)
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

        // Called on background thread - marshal to game thread
        AsyncTask(ENamedThreads::GameThread, [this, ElapsedTime, BlueprintConcentrations]()
        {
            OnReactionProgressUpdate(ElapsedTime, BlueprintConcentrations);
        });
    };

    SimulationState->CompletionCallback = [this](const FChemboxReactionPrediction& Prediction)
    {
        AsyncTask(ENamedThreads::GameThread, [this, Prediction]()
        {
            OnReactionCompleted(Prediction);
        });
    };

    // Run simulation on background thread
    Async(EAsyncExecution::ThreadPool, [this]()
    {
        RunSimulationAsync();
    });
}

void AChemBoxReactionChamberActor::RunSimulationAsync()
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
        SimulationState->ProgressCallback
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

        SimulationState->CompletionCallback.ExecuteIfBound(LabcraftPrediction);
    }
}

void AChemBoxReactionChamberActor::StopReaction()
{
    if (!bIsReactionRunning)
    {
        return;
    }

    if (SimulationState.IsValid())
    {
        SimulationState->bShouldStop = true;
    }

    bIsReactionRunning = false;
}

void AChemBoxReactionChamberActor::ClearAllHazards()
{
    if (RemediationComponent)
    {
        RemediationComponent->ClearAllHazards();
    }
}

void AChemBoxReactionChamberActor::AddReagent(const FChemboxReactionComponent& Reagent, float VolumeLiters)
{
    CurrentReactants.Add(Reagent);

    if (bIsReactionRunning && KineticsComponent)
    {
        KineticsComponent->AddReagent(Reagent, VolumeLiters);
    }
}

void AChemBoxReactionChamberActor::SetTemperature(float InTemperatureKelvin)
{
    TemperatureKelvin = FMath::Clamp(InTemperatureKelvin, 0.1f, 20000.0f);

    if (VesselComponent)
    {
        VesselComponent->SetTemperature(TemperatureKelvin);
    }

    if (KineticsComponent && bIsReactionRunning)
    {
        KineticsComponent->UpdateTemperature(TemperatureKelvin);
    }
}

void AChemBoxReactionChamberActor::SetPressure(float InPressureBar)
{
    PressureBar = FMath::Clamp(InPressureBar, 0.01f, 100000.0f);

    if (VesselComponent)
    {
        VesselComponent->SetPressure(PressureBar);
    }

    if (KineticsComponent && bIsReactionRunning)
    {
        KineticsComponent->UpdatePressure(PressureBar);
    }
}

TArray<FChemboxSpeciesHistory> AChemBoxReactionChamberActor::GetSpeciesConcentrationHistory() const
{
    TArray<FChemboxSpeciesHistory> Result;
    for (const auto& Pair : SpeciesConcentrationHistory)
    {
        FChemboxSpeciesHistory Entry;
        Entry.SpeciesName = Pair.Key;
        Entry.ConcentrationHistory = Pair.Value;
        Result.Add(Entry);
    }
    return Result;
}

TArray<float> AChemBoxReactionChamberActor::GetTimeSamples() const
{
    return TimeSamples;
}

void AChemBoxReactionChamberActor::SetGodMode(bool bEnabled)
{
    bGodModeEnabled = bEnabled;

    if (VesselComponent)
    {
        VesselComponent->SetGodMode(bEnabled);
    }

    if (bEnabled)
    {
        ApplyGodModeProtection();
    }
}

void AChemBoxReactionChamberActor::OnReactionCompleted(const FChemboxReactionPrediction& Prediction)
{
    bIsReactionRunning = false;

    // Store final results
    CurrentYield = Prediction.EquilibriumConstantKeq > 0 ? 1.0f / (1.0f + 1.0f / Prediction.EquilibriumConstantKeq) : 0.0f;
    CurrentPurity = Prediction.bFormsPrecipitate ? 0.95f : 0.99f; // Simplified

    // Broadcast completion
    OnReactionComplete.Broadcast(Prediction);
}

void AChemBoxReactionChamberActor::OnReactionProgressUpdate(float ElapsedTime, const TArray<FChemboxReactionComponent>& SpeciesConcentrations)
{
    ElapsedReactionTime = ElapsedTime;

    // Store time sample
    TimeSamples.Add(ElapsedTime);

    // Store concentration history for each species
    for (const FChemboxReactionComponent& Species : SpeciesConcentrations)
    {
        TArray<float>& History = SpeciesConcentrationHistory.FindOrAdd(Species.MoleculeName);
        History.Add(Species.StoichiometricMoles); // Using stoichiometric moles as concentration proxy

        // Cap history size
        if (History.Num() > 1000)
        {
            History.RemoveAt(0);
        }
    }

    // Broadcast progress
    OnReactionProgress.Broadcast(ElapsedTime, SpeciesConcentrations);
}

void AChemBoxReactionChamberActor::OnVesselFractured(const FVector& ImpactLocation)
{
    UE_LOG(LogTemp, Log, TEXT("ChemBoxReactionChamber: Vessel fractured at %s"), *ImpactLocation.ToString());

    // Stop reaction
    StopReaction();

    // Broadcast fracture event
    OnVesselFracture.Broadcast(ImpactLocation);

    // Auto-remediate if enabled
    if (bAutoRemediateOnFracture)
    {
        ClearAllHazards();
    }
}

void AChemBoxReactionChamberActor::ApplyGodModeProtection()
{
    // Apply to player character via GAS attribute override
    // In Creative Mode, we set a global God Mode flag that the Safety system respects
    UGameInstance* GameInstance = GetGameInstance();
    if (GameInstance)
    {
        // This would typically interact with USafetyStateComponent or similar
        // For now, we ensure the vessel component knows about God Mode
        if (VesselComponent)
        {
            VesselComponent->SetGodMode(true);
        }
    }
}

bool AChemBoxReactionChamberActor::ValidateParameters() const
{
    if (CurrentReactants.IsEmpty())
    {
        return false;
    }

    if (TemperatureKelvin < 0.1f || TemperatureKelvin > 20000.0f)
    {
        return false;
    }

    if (PressureBar < 0.01f || PressureBar > 100000.0f)
    {
        return false;
    }

    if (VolumeLiters < 0.001f || VolumeLiters > 10000.0f)
    {
        return false;
    }

    return true;
}