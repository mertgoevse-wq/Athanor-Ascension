// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "SpagyricSummoningSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConstructSummonedSignature, const FConstructRuntimeState&, NewConstruct);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConstructDissolvedSignature, const FGuid&, ConstructGuid);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnConstructOrderChangedSignature, const FGuid&, ConstructGuid, EConstructCommandOrder, NewOrder);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnConstructAutonomyModeChangedSignature, const FGuid&, ConstructGuid, EConstructAutonomyMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnConstructAmbientTaskChangedSignature, const FGuid&, ConstructGuid, EAmbientAssistTask, NewTask);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnConstructAssemblyStageAdvancedSignature, const FGuid&, AssemblyGuid, EConstructSynthesisStage, NewStage);

/**
 * USpagyricSummoningSubsystem
 * Central engine subsystem managing:
 * 1. Multi-stage scientific chemical substrate synthesis & apparatus fabrication
 * 2. Anima Matrix Flask synthesis ($R_A$ resonance stoichiometry)
 * 3. Construct entity lifecycles and continuous Anima upkeep
 * 4. Dual autonomy state machine (AutonomousAssist vs CommandDirect)
 * 5. Tactical auxiliary army command dispatch
 */
UCLASS()
class LABCRAFT_API USpagyricSummoningSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Synthesizes an Anima Matrix Flask validating prime stoichiometry and purity */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric")
    bool SynthesizeMatrixFlask(
        const FSpagyricPrimeConcentration& InPrimes,
        EAnimaConstructClass TargetClass,
        int32 PlayerSpagyricSkillLevel,
        FAnimaMatrixFlask& OutFlask,
        FString& OutErrorMessage);

    /** Computes maximum simultaneous army capacity: N_active = 1 + floor(L/20) + Perk [max 6] */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric")
    int32 CalculateMaxArmyCapacity(int32 PlayerSpagyricSkillLevel, bool bHasGrandmasterPerk) const;

    /** Checks whether a new construct can be summoned */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric")
    bool CanSummonConstruct(int32 PlayerSpagyricSkillLevel, bool bHasGrandmasterPerk, FString& OutFailReason) const;

    /** Registers a newly materialized construct entity from an Anima flask */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric")
    bool RegisterSummonedConstruct(
        const FAnimaMatrixFlask& InFlask,
        int32 PlayerSpagyricSkillLevel,
        bool bHasGrandmasterPerk,
        FGuid& OutConstructGuid);

    /** Ticks continuous resonance decay across all active entities */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric")
    void TickResonanceDecay(float DeltaTime, int32 PlayerSpagyricSkillLevel);

    /** Recharges an active construct's resonance via elixir titration */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric")
    bool RechargeResonance(const FGuid& ConstructGuid, float ReagentPurity, float ReagentVolumeML);

    /** Issues a tactical command order to a specific construct */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric")
    bool IssueCommandOrder(const FGuid& ConstructGuid, EConstructCommandOrder NewOrder);

    /** Broadcasts a tactical command order to all active constructs in the army */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric")
    void BroadcastCommandToAll(EConstructCommandOrder NewOrder);

    /** Dissolves a construct immediately, safely returning residual matrix precipitate */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric")
    bool DissolveConstruct(const FGuid& ConstructGuid);

    /** Returns all currently active construct runtime states */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric")
    TArray<FConstructRuntimeState> GetActiveConstructStates() const;

    /** Returns count of active constructs */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric")
    int32 GetActiveConstructCount() const { return ActiveConstructs.Num(); }

    /** Returns base upkeep rate for a given construct class */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric")
    static float GetBaseUpkeepForClass(EAnimaConstructClass ConstructClass);

    /** Returns base max resonance capacity for a given construct class */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric")
    static float GetBaseCapacityForClass(EAnimaConstructClass ConstructClass);

    // =========================================================================
    // DUAL AUTONOMY STATE MACHINE & AMBIENT ASSISTANCE
    // =========================================================================

    /** Sets autonomy mode for a construct (AutonomousAssist vs CommandDirect) */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Autonomy")
    bool SetConstructAutonomyMode(const FGuid& ConstructGuid, EConstructAutonomyMode NewMode);

    /** Gets autonomy mode for a construct */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Autonomy")
    bool GetConstructAutonomyMode(const FGuid& ConstructGuid, EConstructAutonomyMode& OutMode) const;

    /**
     * Evaluates ambient laboratory hazards and assigns autonomous assistance tasks.
     * In CommandDirect mode, ignores ambient hazards and strictly adheres to player radial orders.
     * In AutonomousAssist mode, prioritizes: Exotherm Control > Toxic Scrubbing > Spill Neutralization > Watch.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Autonomy")
    bool EvaluateAmbientLaboratoryAssistance(
        const FGuid& ConstructGuid,
        bool bHasSpillHazard,
        bool bHasExothermHazard,
        bool bHasToxicVaporHazard,
        EAmbientAssistTask& OutAssignedTask);

    /** Sets the current ambient assistance task explicitly */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Autonomy")
    bool SetConstructAmbientTask(const FGuid& ConstructGuid, EAmbientAssistTask NewTask);

    // =========================================================================
    // MULTI-STAGE SCIENTIFIC CONSTRUCT ASSEMBLY & WORKBENCH FABRICATION
    // =========================================================================

    /** Queries the authentic multi-stage synthesis recipe for a construct class */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Synthesis")
    static FConstructSynthesisRecipe GetSynthesisRecipeForClass(EAnimaConstructClass ConstructClass);

    /** Begins a new multi-stage construct assembly session at a laboratory workbench */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Synthesis")
    bool BeginConstructAssembly(EAnimaConstructClass TargetClass, FGuid& OutAssemblyGuid);

    /** Stage 1: Supplies chemical synthetic substrates (polymers, crystals, MOFs) */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Synthesis")
    bool SupplyChemicalSubstrates(const FGuid& AssemblyGuid, const TArray<FName>& SuppliedSubstrates, FString& OutErrorMessage);

    /** Stage 2: Assembles hardware laboratory apparatus components (glassware, valves, chassis) */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Synthesis")
    bool AssembleApparatusComponents(const FGuid& AssemblyGuid, const TArray<FName>& SuppliedComponents, FString& OutErrorMessage);

    /** Stage 3: Infuses sealed Spagyric Anima Matrix Flask into assembled chassis */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Synthesis")
    bool InfuseSpagyricAnima(const FGuid& AssemblyGuid, const FAnimaMatrixFlask& Flask, FString& OutErrorMessage);

    /** Stage 4: Conducts spectrophotometric calibration and activates the construct entity */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Synthesis")
    bool CalibrateAndCompleteAssembly(const FGuid& AssemblyGuid, float DurationWorkedSeconds, bool& bOutComplete, FString& OutErrorMessage);

    /** Queries active assembly progress record */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Synthesis")
    bool GetAssemblyProgress(const FGuid& AssemblyGuid, FConstructAssemblyProgress& OutProgress) const;

    // Dynamic Multicast Events
    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric")
    FOnConstructSummonedSignature OnConstructSummoned;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric")
    FOnConstructDissolvedSignature OnConstructDissolved;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric")
    FOnConstructOrderChangedSignature OnConstructOrderChanged;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric|Autonomy")
    FOnConstructAutonomyModeChangedSignature OnConstructAutonomyModeChanged;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric|Autonomy")
    FOnConstructAmbientTaskChangedSignature OnConstructAmbientTaskChanged;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric|Synthesis")
    FOnConstructAssemblyStageAdvancedSignature OnConstructAssemblyStageAdvanced;

protected:
    UPROPERTY()
    TArray<FConstructRuntimeState> ActiveConstructs;

    UPROPERTY()
    TMap<FGuid, FConstructAssemblyProgress> ActiveAssemblies;
};
