#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "SpagyricSummoningSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConstructSummonedSignature, const FConstructRuntimeState&, NewConstruct);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConstructDissolvedSignature, const FGuid&, ConstructGuid);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnConstructOrderChangedSignature, const FGuid&, ConstructGuid, EConstructCommandOrder, NewOrder);

/**
 * USpagyricSummoningSubsystem
 * Central engine subsystem managing the synthesis of Anima Matrix Flasks,
 * construct entity lifecycles, continuous Anima Resonance ($R_A$) upkeep,
 * and tactical auxiliary army command dispatch.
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

    // Dynamic Multicast Events
    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric")
    FOnConstructSummonedSignature OnConstructSummoned;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric")
    FOnConstructDissolvedSignature OnConstructDissolved;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric")
    FOnConstructOrderChangedSignature OnConstructOrderChanged;

protected:
    UPROPERTY()
    TArray<FConstructRuntimeState> ActiveConstructs;
};
