// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SpagyricSummoningTypes.generated.h"

/**
 * The Five Philosophical Alchemical Primes (Hermetic Cosmology).
 */
UENUM(BlueprintType)
enum class EAlchemicalPrime : uint8
{
    VulkanischerAzurschwefel UMETA(DisplayName = "Vulkanischer Azurschwefel (Azurschwefel)"),
    RotesQuecksilber         UMETA(DisplayName = "Rotes Quecksilber (Red Mercury)"),
    AstralesVitriolsalz      UMETA(DisplayName = "Astrales Vitriolsalz der Weisen"),
    AetherischerAzoth        UMETA(DisplayName = "Ätherischer Azoth (Prima Materia)"),
    TerraDamnata             UMETA(DisplayName = "Terra Damnata (Nigredo-Schlacke)")
};

/**
 * The Eight Specialized Anima Construct Classes.
 */
UENUM(BlueprintType)
enum class EAnimaConstructClass : uint8
{
    VitreousGlasswareCarrier UMETA(DisplayName = "Vitreous Glassware Carrier"),
    CryoNixieCondenser       UMETA(DisplayName = "Cryo-Nixie Condenser"),
    PyrosolSalamander        UMETA(DisplayName = "Pyrosol Salamander"),
    GalvanicClockworkGolem   UMETA(DisplayName = "Galvanischer Uhrwerk-Golem"),
    AlkahestEtchSwarm        UMETA(DisplayName = "Alkahest-Ätzschwarm"),
    AstralSpectralSkryer     UMETA(DisplayName = "Astraler Spektral-Skryer"),
    FulminatingChimera       UMETA(DisplayName = "Fulminierende Chimäre"),
    QuintessenceTitan        UMETA(DisplayName = "Quintessenz-Titan")
};

/**
 * Tactical Command Orders issued via radial wheel.
 */
UENUM(BlueprintType)
enum class EConstructCommandOrder : uint8
{
    FollowAndGuard          UMETA(DisplayName = "Follow & Guard"),
    OffensivePerimeter      UMETA(DisplayName = "Offensive Perimeter"),
    AssistChemicalReaction  UMETA(DisplayName = "Assist Chemical Reaction"),
    TransportApparatus      UMETA(DisplayName = "Transport Apparatus"),
    DissolveAndCondense     UMETA(DisplayName = "Dissolve & Condense")
};

/**
 * Operational autonomy level of alchemical companion constructs.
 * Governs whether the construct acts independently to assist laboratory safety and workflow,
 * or strictly stands by and awaits player orders via the tactical command wheel.
 */
UENUM(BlueprintType)
enum class EConstructAutonomyMode : uint8
{
    AutonomousAssist UMETA(DisplayName = "Autonomous Assist (Ambient & Safety Support)"),
    CommandDirect    UMETA(DisplayName = "Command Direct (Strict Wheel Orders Only)")
};

/**
 * Autonomous ambient assistance tasks performed when in AutonomousAssist mode.
 */
UENUM(BlueprintType)
enum class EAmbientAssistTask : uint8
{
    IdleWatch          UMETA(DisplayName = "Idle / Watchful Standby"),
    NeutralizeSpill    UMETA(DisplayName = "Neutralizing Hazardous Spill"),
    ExtinguishExotherm UMETA(DisplayName = "Supplying Cryogenics / Exotherm Control"),
    RegulateAtmosphere UMETA(DisplayName = "Scrubbing Toxic Vapors / Atmosphere"),
    MaintainApparatus  UMETA(DisplayName = "Stabilizing Vibration / Refilling Reagents")
};

/**
 * Multi-stage construct synthesis progression step.
 * Bridges authentic laboratory chemistry/apparatus with alchemical animation.
 */
UENUM(BlueprintType)
enum class EConstructSynthesisStage : uint8
{
    Unstarted                   UMETA(DisplayName = "0. Not Started"),
    SubstrateChemicalSynthesis  UMETA(DisplayName = "1. Chemical Substrate Synthesis (Polymer/Crystal/MOF)"),
    StructuralApparatusAssembly UMETA(DisplayName = "2. Apparatus & Frame Assembly (Glassware/Valves/Joints)"),
    SpagyricAnimaInfusion       UMETA(DisplayName = "3. Spagyric Anima Infusion (Prime Matrix Infusion)"),
    WorkbenchCalibration        UMETA(DisplayName = "4. Workbench Calibration & Spectrophotometric Alignment"),
    Complete                    UMETA(DisplayName = "5. Complete & Ready for Summoning")
};

/**
 * Molar concentration and purity breakdown for the Five Primes.
 */
USTRUCT(BlueprintType)
struct FSpagyricPrimeConcentration
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float AzurschwefelMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float RotesQuecksilberMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float AstralesVitriolsalzMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float AetherischerAzothMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float TerraDamnataMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float AveragePurityPercentage = 100.0f;

    float GetTotalMoles() const
    {
        return AzurschwefelMoles + RotesQuecksilberMoles + AstralesVitriolsalzMoles + AetherischerAzothMoles + TerraDamnataMoles;
    }
};

/**
 * Physical sealed Anima Matrix Flask data.
 */
USTRUCT(BlueprintType)
struct FAnimaMatrixFlask
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    FGuid MatrixGuid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    EAnimaConstructClass TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    FSpagyricPrimeConcentration PrimeComposition;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float CurrentResonance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float MaxResonance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float BaseUpkeepPerSecond = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    bool bIsSealed = true;
};

/**
 * Reagent and apparatus component requirements for multi-stage construct creation.
 */
USTRUCT(BlueprintType)
struct FConstructSynthesisRecipe
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    EAnimaConstructClass TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    // Stage 1: Chemical synthetic substrates (e.g. Conductive PEDOT:PSS, Piezoelectric Quartz)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    TArray<FName> RequiredChemicalSubstrates;

    // Stage 2: Hardware laboratory apparatus components (e.g. Borosilicate 24/40 chassis, PTFE Solenoid Valve)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    TArray<FName> RequiredApparatusComponents;

    // Stage 3: Required Spagyric Prime stoichiometry
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    FSpagyricPrimeConcentration RequiredPrimes;

    // Required laboratory workstation classification
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    FName RequiredWorkstationType = FName("Lab.AdvancedSynthesisBench");

    // Synthesis calibration duration in seconds
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    float CalibrationDurationSeconds = 15.0f;
};

/**
 * Live synthesis workbench assembly state.
 */
USTRUCT(BlueprintType)
struct FConstructAssemblyProgress
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    FGuid AssemblyGuid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    EAnimaConstructClass TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    EConstructSynthesisStage CurrentStage = EConstructSynthesisStage::Unstarted;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    float StageProgressNormalized = 0.0f; // [0.0, 1.0]

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    bool bHasSubstratesSupplied = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    bool bHasApparatusAssembled = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    bool bHasAnimaInfused = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Synthesis")
    float AssembledResonanceMax = 1000.0f;
};

/**
 * Live runtime state of an active construct entity.
 */
USTRUCT(BlueprintType)
struct FConstructRuntimeState
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    FGuid ConstructGuid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    EAnimaConstructClass ConstructClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float CurrentResonance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float MaxResonance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float EffectiveDecayRatePerSecond = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    EConstructCommandOrder CurrentOrder = EConstructCommandOrder::FollowAndGuard;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    bool bIsDissolving = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Autonomy")
    EConstructAutonomyMode AutonomyMode = EConstructAutonomyMode::AutonomousAssist;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Autonomy")
    EAmbientAssistTask CurrentAmbientTask = EAmbientAssistTask::IdleWatch;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Autonomy")
    bool bIsPerformingAmbientAction = false;
};
