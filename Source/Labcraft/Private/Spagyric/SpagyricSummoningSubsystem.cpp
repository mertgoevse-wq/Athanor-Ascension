// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "Spagyric/SpagyricSummoningSubsystem.h"

void USpagyricSummoningSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ActiveConstructs.Empty();
    ActiveAssemblies.Empty();
}

void USpagyricSummoningSubsystem::Deinitialize()
{
    ActiveConstructs.Empty();
    ActiveAssemblies.Empty();
    Super::Deinitialize();
}

float USpagyricSummoningSubsystem::GetBaseUpkeepForClass(EAnimaConstructClass ConstructClass)
{
    switch (ConstructClass)
    {
    case EAnimaConstructClass::VitreousGlasswareCarrier: return 0.5f;
    case EAnimaConstructClass::CryoNixieCondenser:       return 0.8f;
    case EAnimaConstructClass::PyrosolSalamander:        return 1.2f;
    case EAnimaConstructClass::GalvanicClockworkGolem:   return 1.5f;
    case EAnimaConstructClass::AlkahestEtchSwarm:        return 1.8f;
    case EAnimaConstructClass::AstralSpectralSkryer:     return 0.7f;
    case EAnimaConstructClass::FulminatingChimera:       return 2.5f;
    case EAnimaConstructClass::QuintessenceTitan:        return 3.5f;
    default: return 1.0f;
    }
}

float USpagyricSummoningSubsystem::GetBaseCapacityForClass(EAnimaConstructClass ConstructClass)
{
    switch (ConstructClass)
    {
    case EAnimaConstructClass::VitreousGlasswareCarrier: return 500.0f;
    case EAnimaConstructClass::CryoNixieCondenser:       return 800.0f;
    case EAnimaConstructClass::PyrosolSalamander:        return 1200.0f;
    case EAnimaConstructClass::GalvanicClockworkGolem:   return 1500.0f;
    case EAnimaConstructClass::AlkahestEtchSwarm:        return 1000.0f;
    case EAnimaConstructClass::AstralSpectralSkryer:     return 700.0f;
    case EAnimaConstructClass::FulminatingChimera:       return 2000.0f;
    case EAnimaConstructClass::QuintessenceTitan:        return 5000.0f;
    default: return 1000.0f;
    }
}

bool USpagyricSummoningSubsystem::SynthesizeMatrixFlask(
    const FSpagyricPrimeConcentration& InPrimes,
    EAnimaConstructClass TargetClass,
    int32 PlayerSpagyricSkillLevel,
    FAnimaMatrixFlask& OutFlask,
    FString& OutErrorMessage)
{
    // Validate minimum stoichiometry requirements per class
    bool bStoichiometryValid = false;

    switch (TargetClass)
    {
    case EAnimaConstructClass::VitreousGlasswareCarrier:
        bStoichiometryValid = (InPrimes.AstralesVitriolsalzMoles >= 2.0f && InPrimes.RotesQuecksilberMoles >= 1.0f);
        break;
    case EAnimaConstructClass::CryoNixieCondenser:
        bStoichiometryValid = (InPrimes.AetherischerAzothMoles >= 2.0f && InPrimes.RotesQuecksilberMoles >= 1.5f);
        break;
    case EAnimaConstructClass::PyrosolSalamander:
        bStoichiometryValid = (InPrimes.AzurschwefelMoles >= 3.0f && InPrimes.RotesQuecksilberMoles >= 1.0f);
        break;
    case EAnimaConstructClass::GalvanicClockworkGolem:
        bStoichiometryValid = (InPrimes.TerraDamnataMoles >= 3.0f && InPrimes.AstralesVitriolsalzMoles >= 2.0f);
        break;
    case EAnimaConstructClass::AlkahestEtchSwarm:
        bStoichiometryValid = (InPrimes.AetherischerAzothMoles >= 2.5f && InPrimes.AzurschwefelMoles >= 2.0f);
        break;
    case EAnimaConstructClass::AstralSpectralSkryer:
        bStoichiometryValid = (InPrimes.RotesQuecksilberMoles >= 2.5f && InPrimes.AetherischerAzothMoles >= 1.5f);
        break;
    case EAnimaConstructClass::FulminatingChimera:
        bStoichiometryValid = (InPrimes.AzurschwefelMoles >= 3.0f && InPrimes.TerraDamnataMoles >= 2.0f && InPrimes.RotesQuecksilberMoles >= 1.5f);
        break;
    case EAnimaConstructClass::QuintessenceTitan:
        bStoichiometryValid = (InPrimes.AzurschwefelMoles >= 2.0f &&
                               InPrimes.RotesQuecksilberMoles >= 2.0f &&
                               InPrimes.AstralesVitriolsalzMoles >= 2.0f &&
                               InPrimes.AetherischerAzothMoles >= 2.0f &&
                               InPrimes.TerraDamnataMoles >= 2.0f);
        break;
    }

    if (!bStoichiometryValid)
    {
        OutErrorMessage = TEXT("Stoichiometric deficit: Insufficient alchemical prime moles for requested construct matrix.");
        return false;
    }

    // Capacity scales quadratically with purity: R_max = B_class * (P / 100)^2 * (1.0 + 0.01 * L)
    const float BaseCap = GetBaseCapacityForClass(TargetClass);
    const float NormalizedPurity = FMath::Clamp(InPrimes.AveragePurityPercentage / 100.0f, 0.1f, 1.0f);
    const float SkillFactor = 1.0f + (0.01f * static_cast<float>(PlayerSpagyricSkillLevel));
    const float CalculatedMaxResonance = BaseCap * FMath::Square(NormalizedPurity) * SkillFactor;

    OutFlask.MatrixGuid = FGuid::NewGuid();
    OutFlask.TargetClass = TargetClass;
    OutFlask.PrimeComposition = InPrimes;
    OutFlask.MaxResonance = CalculatedMaxResonance;
    OutFlask.CurrentResonance = CalculatedMaxResonance;
    OutFlask.BaseUpkeepPerSecond = GetBaseUpkeepForClass(TargetClass);
    OutFlask.bIsSealed = true;

    return true;
}

int32 USpagyricSummoningSubsystem::CalculateMaxArmyCapacity(int32 PlayerSpagyricSkillLevel, bool bHasGrandmasterPerk) const
{
    // N_active = 1 + floor(L / 20) + Perk [max 6]
    int32 BaseCapacity = 1 + (PlayerSpagyricSkillLevel / 20);
    if (bHasGrandmasterPerk)
    {
        BaseCapacity += 1;
    }
    return FMath::Clamp(BaseCapacity, 1, 6);
}

bool USpagyricSummoningSubsystem::CanSummonConstruct(int32 PlayerSpagyricSkillLevel, bool bHasGrandmasterPerk, FString& OutFailReason) const
{
    const int32 MaxCap = CalculateMaxArmyCapacity(PlayerSpagyricSkillLevel, bHasGrandmasterPerk);
    if (ActiveConstructs.Num() >= MaxCap)
    {
        OutFailReason = FString::Printf(TEXT("Auxiliary army capacity reached (%d / %d active entities). Dissolve an active construct first."), ActiveConstructs.Num(), MaxCap);
        return false;
    }
    return true;
}

bool USpagyricSummoningSubsystem::RegisterSummonedConstruct(
    const FAnimaMatrixFlask& InFlask,
    int32 PlayerSpagyricSkillLevel,
    bool bHasGrandmasterPerk,
    FGuid& OutConstructGuid)
{
    FString FailReason;
    if (!CanSummonConstruct(PlayerSpagyricSkillLevel, bHasGrandmasterPerk, FailReason))
    {
        return false;
    }

    FConstructRuntimeState NewState;
    NewState.ConstructGuid = FGuid::NewGuid();
    NewState.ConstructClass = InFlask.TargetClass;
    NewState.CurrentResonance = InFlask.CurrentResonance;
    NewState.MaxResonance = InFlask.MaxResonance;

    // Decay rate: mu_eff = mu_base * (1.0 - L / 200.0)
    const float DecayReductionFactor = FMath::Clamp(1.0f - (static_cast<float>(PlayerSpagyricSkillLevel) / 200.0f), 0.5f, 1.0f);
    NewState.EffectiveDecayRatePerSecond = InFlask.BaseUpkeepPerSecond * DecayReductionFactor;
    NewState.CurrentOrder = EConstructCommandOrder::FollowAndGuard;
    NewState.bIsDissolving = false;
    NewState.AutonomyMode = EConstructAutonomyMode::AutonomousAssist;
    NewState.CurrentAmbientTask = EAmbientAssistTask::IdleWatch;
    NewState.bIsPerformingAmbientAction = false;

    ActiveConstructs.Add(NewState);
    OutConstructGuid = NewState.ConstructGuid;

    OnConstructSummoned.Broadcast(NewState);
    return true;
}

void USpagyricSummoningSubsystem::TickResonanceDecay(float DeltaTime, int32 PlayerSpagyricSkillLevel)
{
    if (DeltaTime <= 0.0f)
    {
        return;
    }

    const float DecayReductionFactor = FMath::Clamp(1.0f - (static_cast<float>(PlayerSpagyricSkillLevel) / 200.0f), 0.5f, 1.0f);

    for (int32 i = ActiveConstructs.Num() - 1; i >= 0; --i)
    {
        FConstructRuntimeState& State = ActiveConstructs[i];
        const float BaseUpkeep = GetBaseUpkeepForClass(State.ConstructClass);
        State.EffectiveDecayRatePerSecond = BaseUpkeep * DecayReductionFactor;

        State.CurrentResonance -= (State.EffectiveDecayRatePerSecond * DeltaTime);

        if (State.CurrentResonance <= 0.0f)
        {
            State.CurrentResonance = 0.0f;
            State.bIsDissolving = true;
            const FGuid DeadGuid = State.ConstructGuid;
            ActiveConstructs.RemoveAt(i);
            OnConstructDissolved.Broadcast(DeadGuid);
        }
    }
}

bool USpagyricSummoningSubsystem::RechargeResonance(const FGuid& ConstructGuid, float ReagentPurity, float ReagentVolumeML)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        if (State.ConstructGuid == ConstructGuid)
        {
            // Energy delta: dR = Volume * (Purity / 100.0) * 10.0
            const float RestoredResonance = ReagentVolumeML * (FMath::Clamp(ReagentPurity, 0.0f, 100.0f) / 100.0f) * 10.0f;
            State.CurrentResonance = FMath::Clamp(State.CurrentResonance + RestoredResonance, 0.0f, State.MaxResonance);
            return true;
        }
    }
    return false;
}

bool USpagyricSummoningSubsystem::IssueCommandOrder(const FGuid& ConstructGuid, EConstructCommandOrder NewOrder)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        if (State.ConstructGuid == ConstructGuid)
        {
            State.CurrentOrder = NewOrder;
            OnConstructOrderChanged.Broadcast(ConstructGuid, NewOrder);
            return true;
        }
    }
    return false;
}

void USpagyricSummoningSubsystem::BroadcastCommandToAll(EConstructCommandOrder NewOrder)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        State.CurrentOrder = NewOrder;
        OnConstructOrderChanged.Broadcast(State.ConstructGuid, NewOrder);
    }
}

bool USpagyricSummoningSubsystem::DissolveConstruct(const FGuid& ConstructGuid)
{
    for (int32 i = 0; i < ActiveConstructs.Num(); ++i)
    {
        if (ActiveConstructs[i].ConstructGuid == ConstructGuid)
        {
            ActiveConstructs.RemoveAt(i);
            OnConstructDissolved.Broadcast(ConstructGuid);
            return true;
        }
    }
    return false;
}

TArray<FConstructRuntimeState> USpagyricSummoningSubsystem::GetActiveConstructStates() const
{
    return ActiveConstructs;
}

// =============================================================================
// DUAL AUTONOMY STATE MACHINE & AMBIENT ASSISTANCE
// =============================================================================

bool USpagyricSummoningSubsystem::SetConstructAutonomyMode(const FGuid& ConstructGuid, EConstructAutonomyMode NewMode)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        if (State.ConstructGuid == ConstructGuid)
        {
            State.AutonomyMode = NewMode;
            if (NewMode == EConstructAutonomyMode::CommandDirect)
            {
                State.CurrentAmbientTask = EAmbientAssistTask::IdleWatch;
                State.bIsPerformingAmbientAction = false;
            }
            OnConstructAutonomyModeChanged.Broadcast(ConstructGuid, NewMode);
            return true;
        }
    }
    return false;
}

bool USpagyricSummoningSubsystem::GetConstructAutonomyMode(const FGuid& ConstructGuid, EConstructAutonomyMode& OutMode) const
{
    for (const FConstructRuntimeState& State : ActiveConstructs)
    {
        if (State.ConstructGuid == ConstructGuid)
        {
            OutMode = State.AutonomyMode;
            return true;
        }
    }
    return false;
}

bool USpagyricSummoningSubsystem::EvaluateAmbientLaboratoryAssistance(
    const FGuid& ConstructGuid,
    bool bHasSpillHazard,
    bool bHasExothermHazard,
    bool bHasToxicVaporHazard,
    EAmbientAssistTask& OutAssignedTask)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        if (State.ConstructGuid == ConstructGuid)
        {
            // If in CommandDirect mode, strictly ignore ambient distractions and obey radial wheel orders
            if (State.AutonomyMode == EConstructAutonomyMode::CommandDirect)
            {
                OutAssignedTask = EAmbientAssistTask::IdleWatch;
                State.CurrentAmbientTask = EAmbientAssistTask::IdleWatch;
                State.bIsPerformingAmbientAction = false;
                return false;
            }

            // In AutonomousAssist mode, evaluate safety priority cascade:
            // 1. Exotherm runaway hazard (fire/explosion risk)
            // 2. Toxic airborne vapor hazard (respiratory hazard)
            // 3. Chemical surface spill hazard (corrosion hazard)
            // 4. Normal idle observation
            if (bHasExothermHazard)
            {
                OutAssignedTask = EAmbientAssistTask::ExtinguishExotherm;
            }
            else if (bHasToxicVaporHazard)
            {
                OutAssignedTask = EAmbientAssistTask::RegulateAtmosphere;
            }
            else if (bHasSpillHazard)
            {
                OutAssignedTask = EAmbientAssistTask::NeutralizeSpill;
            }
            else
            {
                OutAssignedTask = EAmbientAssistTask::IdleWatch;
            }

            State.CurrentAmbientTask = OutAssignedTask;
            State.bIsPerformingAmbientAction = (OutAssignedTask != EAmbientAssistTask::IdleWatch);
            OnConstructAmbientTaskChanged.Broadcast(ConstructGuid, OutAssignedTask);
            return true;
        }
    }
    return false;
}

bool USpagyricSummoningSubsystem::SetConstructAmbientTask(const FGuid& ConstructGuid, EAmbientAssistTask NewTask)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        if (State.ConstructGuid == ConstructGuid)
        {
            State.CurrentAmbientTask = NewTask;
            State.bIsPerformingAmbientAction = (NewTask != EAmbientAssistTask::IdleWatch);
            OnConstructAmbientTaskChanged.Broadcast(ConstructGuid, NewTask);
            return true;
        }
    }
    return false;
}

// =============================================================================
// MULTI-STAGE SCIENTIFIC CONSTRUCT ASSEMBLY & WORKBENCH FABRICATION
// =============================================================================

FConstructSynthesisRecipe USpagyricSummoningSubsystem::GetSynthesisRecipeForClass(EAnimaConstructClass ConstructClass)
{
    FConstructSynthesisRecipe Recipe;
    Recipe.TargetClass = ConstructClass;

    switch (ConstructClass)
    {
    case EAnimaConstructClass::VitreousGlasswareCarrier:
        Recipe.RequiredChemicalSubstrates = {
            FName("ConductivePolyanilinePolymer"),
            FName("PiezoelectricQuartzResonator")
        };
        Recipe.RequiredApparatusComponents = {
            FName("BorosilicateChassis_24_40"),
            FName("PrecisionPTFESolenoidValve"),
            FName("QuartzReactionCuvette")
        };
        Recipe.RequiredPrimes.AstralesVitriolsalzMoles = 2.0f;
        Recipe.RequiredPrimes.RotesQuecksilberMoles = 1.0f;
        Recipe.RequiredWorkstationType = FName("Lab.AnalyticalTeaching");
        Recipe.CalibrationDurationSeconds = 10.0f;
        break;

    case EAnimaConstructClass::CryoNixieCondenser:
        Recipe.RequiredChemicalSubstrates = {
            FName("MetalOrganicFramework_MOF808"),
            FName("GalliumIndiumLiquidMetalTrace")
        };
        Recipe.RequiredApparatusComponents = {
            FName("VacuumJacketedDewarColumn"),
            FName("CryogenicColdFingerCondenser"),
            FName("PTFEGasManifold")
        };
        Recipe.RequiredPrimes.AetherischerAzothMoles = 2.0f;
        Recipe.RequiredPrimes.RotesQuecksilberMoles = 1.5f;
        Recipe.RequiredWorkstationType = FName("Lab.CryoRefrigeration");
        Recipe.CalibrationDurationSeconds = 15.0f;
        break;

    case EAnimaConstructClass::PyrosolSalamander:
        Recipe.RequiredChemicalSubstrates = {
            FName("SiliconCarbideRefractoryMatrix"),
            FName("CeramicThermistorComposite")
        };
        Recipe.RequiredApparatusComponents = {
            FName("FusedQuartzCombustionTube"),
            FName("HighTempCeramicNozzle"),
            FName("TitaniumExoskeletonFrame")
        };
        Recipe.RequiredPrimes.AzurschwefelMoles = 3.0f;
        Recipe.RequiredPrimes.RotesQuecksilberMoles = 1.0f;
        Recipe.RequiredWorkstationType = FName("Lab.MaterialsSciencePyrometallurgy");
        Recipe.CalibrationDurationSeconds = 18.0f;
        break;

    case EAnimaConstructClass::GalvanicClockworkGolem:
        Recipe.RequiredChemicalSubstrates = {
            FName("FerriticStainlessCore"),
            FName("NeodymiumAlnicoMagneticArray")
        };
        Recipe.RequiredApparatusComponents = {
            FName("PrecisionEscapementGearTrain"),
            FName("SchlenkVacuumJunction_3Way"),
            FName("316SteelStructuralGimbal")
        };
        Recipe.RequiredPrimes.TerraDamnataMoles = 3.0f;
        Recipe.RequiredPrimes.AstralesVitriolsalzMoles = 2.0f;
        Recipe.RequiredWorkstationType = FName("Lab.HighPrecisionMachining");
        Recipe.CalibrationDurationSeconds = 25.0f;
        break;

    case EAnimaConstructClass::AlkahestEtchSwarm:
        Recipe.RequiredChemicalSubstrates = {
            FName("FluoropolymerPTFEMembrane"),
            FName("MesoporousSilicaMicrocapsules")
        };
        Recipe.RequiredApparatusComponents = {
            FName("BorosilicateMicrocapillaryArray"),
            FName("UltrasonicNebulizerHorn")
        };
        Recipe.RequiredPrimes.AetherischerAzothMoles = 2.5f;
        Recipe.RequiredPrimes.AzurschwefelMoles = 2.0f;
        Recipe.RequiredWorkstationType = FName("Lab.MaterialsSciencePVD");
        Recipe.CalibrationDurationSeconds = 20.0f;
        break;

    default:
        Recipe.RequiredChemicalSubstrates = {
            FName("StandardPolymerSubstrate"),
            FName("QuartzResonator")
        };
        Recipe.RequiredApparatusComponents = {
            FName("BorosilicateChassis_24_40"),
            FName("PrecisionSolenoidValve")
        };
        Recipe.RequiredPrimes.AzurschwefelMoles = 2.0f;
        Recipe.RequiredPrimes.RotesQuecksilberMoles = 2.0f;
        Recipe.RequiredWorkstationType = FName("Lab.AdvancedSynthesisBench");
        Recipe.CalibrationDurationSeconds = 15.0f;
        break;
    }

    return Recipe;
}

bool USpagyricSummoningSubsystem::BeginConstructAssembly(EAnimaConstructClass TargetClass, FGuid& OutAssemblyGuid)
{
    FConstructAssemblyProgress Progress;
    Progress.AssemblyGuid = FGuid::NewGuid();
    Progress.TargetClass = TargetClass;
    Progress.CurrentStage = EConstructSynthesisStage::SubstrateChemicalSynthesis;
    Progress.StageProgressNormalized = 0.0f;
    Progress.bHasSubstratesSupplied = false;
    Progress.bHasApparatusAssembled = false;
    Progress.bHasAnimaInfused = false;
    Progress.AssembledResonanceMax = GetBaseCapacityForClass(TargetClass);

    ActiveAssemblies.Add(Progress.AssemblyGuid, Progress);
    OutAssemblyGuid = Progress.AssemblyGuid;

    OnConstructAssemblyStageAdvanced.Broadcast(Progress.AssemblyGuid, Progress.CurrentStage);
    return true;
}

bool USpagyricSummoningSubsystem::SupplyChemicalSubstrates(
    const FGuid& AssemblyGuid,
    const TArray<FName>& SuppliedSubstrates,
    FString& OutErrorMessage)
{
    FConstructAssemblyProgress* Found = ActiveAssemblies.Find(AssemblyGuid);
    if (!Found)
    {
        OutErrorMessage = TEXT("Assembly session not found.");
        return false;
    }

    if (Found->CurrentStage != EConstructSynthesisStage::SubstrateChemicalSynthesis)
    {
        OutErrorMessage = TEXT("Assembly is not in Chemical Substrate Synthesis stage.");
        return false;
    }

    const FConstructSynthesisRecipe Recipe = GetSynthesisRecipeForClass(Found->TargetClass);

    for (const FName& ReqSubstrate : Recipe.RequiredChemicalSubstrates)
    {
        if (!SuppliedSubstrates.Contains(ReqSubstrate))
        {
            OutErrorMessage = FString::Printf(TEXT("Missing required chemical substrate: %s"), *ReqSubstrate.ToString());
            return false;
        }
    }

    Found->bHasSubstratesSupplied = true;
    Found->CurrentStage = EConstructSynthesisStage::StructuralApparatusAssembly;
    Found->StageProgressNormalized = 0.33f;

    OnConstructAssemblyStageAdvanced.Broadcast(AssemblyGuid, Found->CurrentStage);
    return true;
}

bool USpagyricSummoningSubsystem::AssembleApparatusComponents(
    const FGuid& AssemblyGuid,
    const TArray<FName>& SuppliedComponents,
    FString& OutErrorMessage)
{
    FConstructAssemblyProgress* Found = ActiveAssemblies.Find(AssemblyGuid);
    if (!Found)
    {
        OutErrorMessage = TEXT("Assembly session not found.");
        return false;
    }

    if (Found->CurrentStage != EConstructSynthesisStage::StructuralApparatusAssembly)
    {
        OutErrorMessage = TEXT("Assembly is not in Structural Apparatus Assembly stage.");
        return false;
    }

    const FConstructSynthesisRecipe Recipe = GetSynthesisRecipeForClass(Found->TargetClass);

    for (const FName& ReqComp : Recipe.RequiredApparatusComponents)
    {
        if (!SuppliedComponents.Contains(ReqComp))
        {
            OutErrorMessage = FString::Printf(TEXT("Missing required apparatus component: %s"), *ReqComp.ToString());
            return false;
        }
    }

    Found->bHasApparatusAssembled = true;
    Found->CurrentStage = EConstructSynthesisStage::SpagyricAnimaInfusion;
    Found->StageProgressNormalized = 0.66f;

    OnConstructAssemblyStageAdvanced.Broadcast(AssemblyGuid, Found->CurrentStage);
    return true;
}

bool USpagyricSummoningSubsystem::InfuseSpagyricAnima(
    const FGuid& AssemblyGuid,
    const FAnimaMatrixFlask& Flask,
    FString& OutErrorMessage)
{
    FConstructAssemblyProgress* Found = ActiveAssemblies.Find(AssemblyGuid);
    if (!Found)
    {
        OutErrorMessage = TEXT("Assembly session not found.");
        return false;
    }

    if (Found->CurrentStage != EConstructSynthesisStage::SpagyricAnimaInfusion)
    {
        OutErrorMessage = TEXT("Assembly is not in Spagyric Anima Infusion stage.");
        return false;
    }

    if (Flask.TargetClass != Found->TargetClass)
    {
        OutErrorMessage = TEXT("Matrix flask class mismatch for target construct assembly.");
        return false;
    }

    if (!Flask.bIsSealed || Flask.CurrentResonance <= 0.0f)
    {
        OutErrorMessage = TEXT("Anima Matrix Flask is unsealed or depleted.");
        return false;
    }

    Found->bHasAnimaInfused = true;
    Found->AssembledResonanceMax = Flask.MaxResonance;
    Found->CurrentStage = EConstructSynthesisStage::WorkbenchCalibration;
    Found->StageProgressNormalized = 0.85f;

    OnConstructAssemblyStageAdvanced.Broadcast(AssemblyGuid, Found->CurrentStage);
    return true;
}

bool USpagyricSummoningSubsystem::CalibrateAndCompleteAssembly(
    const FGuid& AssemblyGuid,
    float DurationWorkedSeconds,
    bool& bOutComplete,
    FString& OutErrorMessage)
{
    bOutComplete = false;
    FConstructAssemblyProgress* Found = ActiveAssemblies.Find(AssemblyGuid);
    if (!Found)
    {
        OutErrorMessage = TEXT("Assembly session not found.");
        return false;
    }

    if (Found->CurrentStage != EConstructSynthesisStage::WorkbenchCalibration)
    {
        OutErrorMessage = TEXT("Assembly is not in Workbench Calibration stage.");
        return false;
    }

    const FConstructSynthesisRecipe Recipe = GetSynthesisRecipeForClass(Found->TargetClass);
    if (DurationWorkedSeconds < Recipe.CalibrationDurationSeconds)
    {
        Found->StageProgressNormalized = 0.85f + (0.15f * (DurationWorkedSeconds / Recipe.CalibrationDurationSeconds));
        OutErrorMessage = FString::Printf(TEXT("Calibration in progress (%.1f / %.1f s)."), DurationWorkedSeconds, Recipe.CalibrationDurationSeconds);
        return false;
    }

    Found->CurrentStage = EConstructSynthesisStage::Complete;
    Found->StageProgressNormalized = 1.0f;
    bOutComplete = true;

    OnConstructAssemblyStageAdvanced.Broadcast(AssemblyGuid, Found->CurrentStage);
    return true;
}

bool USpagyricSummoningSubsystem::GetAssemblyProgress(const FGuid& AssemblyGuid, FConstructAssemblyProgress& OutProgress) const
{
    if (const FConstructAssemblyProgress* Found = ActiveAssemblies.Find(AssemblyGuid))
    {
        OutProgress = *Found;
        return true;
    }
    return false;
}
