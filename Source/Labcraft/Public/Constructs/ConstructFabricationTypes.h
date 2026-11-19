// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "ConstructFabricationTypes.generated.h"

/**
 * 4-Stage Directed Acyclic Graph (DAG) for authentic laboratory construct assembly.
 */
UENUM(BlueprintType)
enum class EConstructFabricationStage : uint8
{
    Unstarted            UMETA(DisplayName = "Unstarted / Workstation Idle"),
    SubstrateSynthesis   UMETA(DisplayName = "Stage 1: Chemical Substrate Synthesis (Polymers/Crystals)"),
    ChassisAssembly      UMETA(DisplayName = "Stage 2: Structural Apparatus Chassis Assembly (ASTM Glass)"),
    AnimaInfusion        UMETA(DisplayName = "Stage 3: Spagyric Anima Matrix Infusion"),
    OpticalCalibration   UMETA(DisplayName = "Stage 4: Spectrophotometric Alignment & Calibration"),
    Completed            UMETA(DisplayName = "Completed & Ready for Awakening"),
    Aborted              UMETA(DisplayName = "Aborted / Decommissioned")
};

/**
 * Resulting specification and properties of a fabricated construct companion.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructSpecification
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|Fabrication")
    FName ConstructId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|Fabrication")
    EAnimaConstructClass ConstructClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    /** Overall composite fabrication quality in [0.0, 1.0] */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|Fabrication")
    float ConstructQuality = 1.0f;

    /** Glassware vibration dampening factor [0.0 = unstable, 1.0 = vibration-free] */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|Fabrication")
    float VibrationDampeningFactor = 0.9f;

    /** Physical apparatus load limit in kilograms */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|Fabrication")
    float CarryingCapacityKg = 25.0f;

    /** Multiplier for speed of hazard remediation (cooling, neutralizing spills) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|Fabrication")
    float HazardRemediationSpeed = 1.0f;
};

/**
 * Pure C++ pipeline state machine managing the 4-stage assembly process.
 * Decoupled from rendering and physics for deterministic headless testability.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructAssemblyPipeline
{
    GENERATED_BODY()

    FConstructAssemblyPipeline()
        : CurrentStage(EConstructFabricationStage::Unstarted)
        , TargetConstructClass(EAnimaConstructClass::VitreousGlasswareCarrier)
        , SubstrateQuality(0.0f)
        , ChassisQuality(0.0f)
        , AnimaQuality(0.0f)
        , CalibrationResonance(0.0f)
        , SealPressureBar(0.0f)
        , ChassisJointSpec(NAME_None)
    {
    }

    /** Resets and initializes the pipeline for a target construct archetype */
    void Initialize(EAnimaConstructClass InTargetClass)
    {
        CurrentStage = EConstructFabricationStage::Unstarted;
        TargetConstructClass = InTargetClass;
        SubstrateQuality = 0.0f;
        ChassisQuality = 0.0f;
        AnimaQuality = 0.0f;
        CalibrationResonance = 0.0f;
        SealPressureBar = 0.0f;
        ChassisJointSpec = NAME_None;
    }

    /** Stage 1: Chemical Substrates (PEDOT:PSS, Quartz resonator, MOFs) */
    bool AdvanceToSubstrateSynthesis(float InQuality, FString& OutError)
    {
        if (CurrentStage != EConstructFabricationStage::Unstarted && CurrentStage != EConstructFabricationStage::SubstrateSynthesis)
        {
            OutError = TEXT("Cannot enter SubstrateSynthesis: invalid state transition");
            return false;
        }

        if (InQuality <= 0.0f || InQuality > 1.0f)
        {
            OutError = TEXT("Substrate quality must be strictly between 0.0 and 1.0");
            return false;
        }

        SubstrateQuality = FMath::Clamp(InQuality, 0.0f, 1.0f);
        CurrentStage = EConstructFabricationStage::SubstrateSynthesis;
        return true;
    }

    /** Stage 2: Structural Apparatus Chassis (ASTM 24/40 Joints, PTFE Valves, Borosilicate) */
    bool AdvanceToChassisAssembly(float InChassisQuality, FName InJointSpec, FString& OutError)
    {
        if (CurrentStage != EConstructFabricationStage::SubstrateSynthesis)
        {
            OutError = TEXT("Cannot enter ChassisAssembly: SubstrateSynthesis must be completed first");
            return false;
        }

        if (InChassisQuality <= 0.0f || InJointSpec.IsNone())
        {
            OutError = TEXT("Invalid chassis parameters: quality must be > 0 and joint spec specified");
            return false;
        }

        ChassisQuality = FMath::Clamp(InChassisQuality, 0.0f, 1.0f);
        ChassisJointSpec = InJointSpec;
        CurrentStage = EConstructFabricationStage::ChassisAssembly;
        return true;
    }

    /** Stage 3: Spagyric Anima Matrix Infusion (Sealed flask with distilled Primes) */
    bool AdvanceToAnimaInfusion(float InAnimaQuality, FString& OutError)
    {
        if (CurrentStage != EConstructFabricationStage::ChassisAssembly)
        {
            OutError = TEXT("Cannot enter AnimaInfusion: ChassisAssembly must be completed first");
            return false;
        }

        if (InAnimaQuality <= 0.0f)
        {
            OutError = TEXT("Anima Matrix quality must be greater than 0.0");
            return false;
        }

        AnimaQuality = FMath::Clamp(InAnimaQuality, 0.0f, 1.0f);
        CurrentStage = EConstructFabricationStage::AnimaInfusion;
        return true;
    }

    /** Stage 4: Spectrophotometric Alignment & Calibration (R_A >= 0.85, Pressure >= 1.0 bar) */
    bool AdvanceToOpticalCalibration(float InResonance, float InSealPressure, FString& OutError)
    {
        if (CurrentStage != EConstructFabricationStage::AnimaInfusion)
        {
            OutError = TEXT("Cannot enter OpticalCalibration: AnimaInfusion must be completed first");
            return false;
        }

        // Strict physical calibration tolerance: R_A >= 0.85
        if (InResonance < 0.85f)
        {
            OutError = FString::Printf(TEXT("Spectrophotometric Resonance defect: R_A = %.2f (Required >= 0.85)"), InResonance);
            return false;
        }

        if (InSealPressure < 1.0f)
        {
            OutError = FString::Printf(TEXT("Pneumatic seal breach: Pressure = %.2f bar (Required >= 1.0 bar)"), InSealPressure);
            return false;
        }

        CalibrationResonance = InResonance;
        SealPressureBar = InSealPressure;
        CurrentStage = EConstructFabricationStage::OpticalCalibration;
        return true;
    }

    /** Finalizes assembly into an instantiated construct specification */
    bool FinalizeAssembly(FConstructSpecification& OutConstruct, FString& OutError)
    {
        if (CurrentStage != EConstructFabricationStage::OpticalCalibration)
        {
            OutError = TEXT("Cannot finalize assembly: OpticalCalibration stage not reached or completed");
            return false;
        }

        // Composite Quality: Q_construct = (Q_sub + Q_chassis + Q_anima + R_calib) / 4.0
        const float CompositeQuality = 0.25f * (SubstrateQuality + ChassisQuality + AnimaQuality + CalibrationResonance);

        OutConstruct.ConstructId = FName(*FString::Printf(TEXT("Construct_%s_%04d"), *UEnum::GetValueAsString(TargetConstructClass), FMath::RandRange(1000, 9999)));
        OutConstruct.ConstructClass = TargetConstructClass;
        OutConstruct.ConstructQuality = CompositeQuality;
        OutConstruct.VibrationDampeningFactor = FMath::Clamp(CompositeQuality, 0.5f, 1.0f);
        OutConstruct.CarryingCapacityKg = 15.0f + (CompositeQuality * 20.0f);
        OutConstruct.HazardRemediationSpeed = 0.8f + (CompositeQuality * 0.6f);

        CurrentStage = EConstructFabricationStage::Completed;
        return true;
    }

    /** Aborts the assembly session safely, calculating reusable structural parts */
    bool AbortAssembly(TArray<FName>& OutRecoverableComponents, FString& OutReason)
    {
        if (CurrentStage == EConstructFabricationStage::Completed)
        {
            OutReason = TEXT("Cannot abort: fabrication is already completed");
            return false;
        }

        OutRecoverableComponents.Empty();

        // Structural components (Chassis) are recoverable; consumed substrates/anima are expended
        if (CurrentStage >= EConstructFabricationStage::ChassisAssembly && !ChassisJointSpec.IsNone())
        {
            OutRecoverableComponents.Add(ChassisJointSpec);
            OutRecoverableComponents.Add(FName("PTFE_Solenoid_Valve_Assembly"));
        }

        CurrentStage = EConstructFabricationStage::Aborted;
        OutReason = TEXT("Fabrication aborted safely. Structural apparatus recovered.");
        return true;
    }

    EConstructFabricationStage GetCurrentStage() const { return CurrentStage; }
    EAnimaConstructClass GetTargetClass() const { return TargetConstructClass; }
    float GetCompositeQuality() const { return 0.25f * (SubstrateQuality + ChassisQuality + AnimaQuality + CalibrationResonance); }

private:
    UPROPERTY()
    EConstructFabricationStage CurrentStage;

    UPROPERTY()
    EAnimaConstructClass TargetConstructClass;

    UPROPERTY()
    float SubstrateQuality;

    UPROPERTY()
    float ChassisQuality;

    UPROPERTY()
    float AnimaQuality;

    UPROPERTY()
    float CalibrationResonance;

    UPROPERTY()
    float SealPressureBar;

    UPROPERTY()
    FName ChassisJointSpec;
};
