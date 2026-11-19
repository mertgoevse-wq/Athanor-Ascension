// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Constructs/ConstructBehaviorTypes.h"
#include "ConstructBehaviorComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTriageDecisionDispatched, const FConstructTriageDecision&, Decision);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAutonomyModeChanged, EConstructAutonomyMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTacticalCommandIssued, EConstructCommandOrder, NewCommand);

/**
 * UConstructBehaviorComponent
 *
 * Manages perception sweeps, autonomous hazard triage dispatch, and radial wheel tactical
 * command preemption for alchemical companion constructs.
 */
UCLASS(ClassGroup = (Labcraft), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API UConstructBehaviorComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UConstructBehaviorComponent();

    virtual void BeginPlay() override;

    /** Scans candidate hazards in the environment and returns filtered, sorted perceived threats */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|AI")
    void ScanEnvironmentalHazards(const TArray<FConstructPerceivedHazard>& InWorldHazards, TArray<FConstructPerceivedHazard>& OutPerceived);

    /** Evaluates perceived hazards and dispatches the highest priority remediation action */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|AI")
    bool EvaluateAndDispatchTriage(const TArray<FConstructPerceivedHazard>& PerceivedHazards, FConstructTriageDecision& OutDecision);

    /** Preempts all ambient actions with a player command order issued from the radial wheel */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|AI")
    bool IssueTacticalCommand(EConstructCommandOrder InCommand);

    /** Releases tactical override and returns the construct to autonomous ambient assistance */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|AI")
    void ReleaseTacticalCommand();

    /** Returns the active operational autonomy mode */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Constructs|AI")
    EConstructAutonomyMode GetAutonomyMode() const { return Arbiter.GetAutonomyMode(); }

    /** Returns current tactical order if under player command */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Constructs|AI")
    EConstructCommandOrder GetActiveCommand() const { return Arbiter.GetActiveCommand(); }

    /** Returns active triage decision */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Constructs|AI")
    const FConstructTriageDecision& GetActiveDecision() const { return Arbiter.GetActiveDecision(); }

    /** Whether the construct is actively performing a hazard remediation action */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Constructs|AI")
    bool IsRemediatingHazard() const { return Arbiter.IsExecutingRemediation(); }

    /** Delegate fired when a new triage remediation action is dispatched */
    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Constructs|AI")
    FOnTriageDecisionDispatched OnTriageDecisionDispatched;

    /** Delegate fired when the autonomy mode changes */
    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Constructs|AI")
    FOnAutonomyModeChanged OnAutonomyModeChanged;

    /** Delegate fired when a tactical command order is issued */
    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Constructs|AI")
    FOnTacticalCommandIssued OnTacticalCommandIssued;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    FConstructHazardScanner Scanner;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|Constructs|AI")
    FConstructTriageArbiter Arbiter;
};
