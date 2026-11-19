// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "ConstructBehaviorTypes.generated.h"

/**
 * Environmental laboratory hazard categories monitored by companion construct perception.
 */
UENUM(BlueprintType)
enum class EHazardCategory : uint8
{
    CorrosiveSpill  UMETA(DisplayName = "Corrosive Chemical Spill (Acid/Base Pool)"),
    ThermalRunaway  UMETA(DisplayName = "Thermal Runaway Reaction (>120°C Vessel)"),
    ToxicPlume      UMETA(DisplayName = "Toxic Vapor / Gas Contaminant Plume"),
    BrokenGlass     UMETA(DisplayName = "Shattered Glassware Apparatus Sharps")
};

/**
 * Remediation actions dispatched to companion constructs to neutralize hazards.
 */
UENUM(BlueprintType)
enum class ERemediationActionType : uint8
{
    None                    UMETA(DisplayName = "None / Idle"),
    DispenseNeutralizer     UMETA(DisplayName = "Dispense Chemical Neutralizer (Bicarbonate/Citric Acid)"),
    ApplyCryogenicCooling   UMETA(DisplayName = "Apply Cryogenic Cooling Jacket / Ice Bath"),
    ActivateVaporScrubber   UMETA(DisplayName = "Activate Carbon / Acid Vacuum Scrubber"),
    CollectSharpsDebris     UMETA(DisplayName = "Collect & Secure Glass Sharps Debris"),
    ExecuteTacticalCommand  UMETA(DisplayName = "Execute Tactical Radial Wheel Order")
};

/**
 * Perceived hazard record containing distance and calculated threat metrics.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructPerceivedHazard
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    FName HazardId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    EHazardCategory Category = EHazardCategory::CorrosiveSpill;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    FVector Location = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    float DistanceMeters = 0.0f;

    /** Computed triage priority: P = W_type / max(1.0, D_meters) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    float CalculatedPriority = 0.0f;
};

/**
 * Action decision packet dispatched to the construct's motion and interaction controller.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructTriageDecision
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    FName TargetHazardId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    ERemediationActionType ActionType = ERemediationActionType::None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    FVector TargetLocation = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    float AssignedPriority = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    bool bIsTacticalOverride = false;
};

/**
 * Pure C++ hazard perception scanner and priority sorter.
 * Decoupled from Unreal physics and rendering for deterministic unit testability.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructHazardScanner
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Constructs|AI")
    float PerceptionRadiusMeters = 15.0f;

    static float GetThreatWeight(EHazardCategory Category)
    {
        switch (Category)
        {
        case EHazardCategory::CorrosiveSpill: return 100.0f;
        case EHazardCategory::ThermalRunaway: return 80.0f;
        case EHazardCategory::ToxicPlume:     return 60.0f;
        case EHazardCategory::BrokenGlass:    return 40.0f;
        default:                              return 10.0f;
        }
    }

    static ERemediationActionType GetActionForCategory(EHazardCategory Category)
    {
        switch (Category)
        {
        case EHazardCategory::CorrosiveSpill: return ERemediationActionType::DispenseNeutralizer;
        case EHazardCategory::ThermalRunaway: return ERemediationActionType::ApplyCryogenicCooling;
        case EHazardCategory::ToxicPlume:     return ERemediationActionType::ActivateVaporScrubber;
        case EHazardCategory::BrokenGlass:    return ERemediationActionType::CollectSharpsDebris;
        default:                              return ERemediationActionType::None;
        }
    }

    /** Scans world hazards within radius, computes priority, and sorts descending */
    void ScanHazards(const FVector& ConstructLoc, const TArray<FConstructPerceivedHazard>& InWorldHazards, TArray<FConstructPerceivedHazard>& OutPerceived) const
    {
        OutPerceived.Empty();

        for (const FConstructPerceivedHazard& Hazard : InWorldHazards)
        {
            // Unreal units are in centimeters; convert to meters
            const float DistMeters = FVector::Distance(ConstructLoc, Hazard.Location) / 100.0f;

            if (DistMeters <= PerceptionRadiusMeters)
            {
                FConstructPerceivedHazard Perceived = Hazard;
                Perceived.DistanceMeters = DistMeters;

                // Priority: P = W_type / max(1.0, D_meters)
                const float Weight = GetThreatWeight(Hazard.Category);
                Perceived.CalculatedPriority = Weight / FMath::Max(1.0f, DistMeters);

                OutPerceived.Add(Perceived);
            }
        }

        // Deterministic sort: highest priority first
        OutPerceived.Sort([](const FConstructPerceivedHazard& A, const FConstructPerceivedHazard& B)
        {
            return A.CalculatedPriority > B.CalculatedPriority;
        });
    }

    /** Selects the top-ranked hazard and constructs a remediation triage decision */
    bool SelectHighestPriorityHazard(const TArray<FConstructPerceivedHazard>& PerceivedHazards, FConstructTriageDecision& OutDecision) const
    {
        if (PerceivedHazards.Num() == 0)
        {
            OutDecision = FConstructTriageDecision();
            return false;
        }

        const FConstructPerceivedHazard& TopHazard = PerceivedHazards[0];
        OutDecision.TargetHazardId = TopHazard.HazardId;
        OutDecision.ActionType = GetActionForCategory(TopHazard.Category);
        OutDecision.TargetLocation = TopHazard.Location;
        OutDecision.AssignedPriority = TopHazard.CalculatedPriority;
        OutDecision.bIsTacticalOverride = false;
        return true;
    }
};

/**
 * Pure C++ behavior arbiter enforcing tactical command preemption over autonomous ambient tasks.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructTriageArbiter
{
    GENERATED_BODY()

    FConstructTriageArbiter()
        : AutonomyMode(EConstructAutonomyMode::AutonomousAssist)
        , ActiveCommand(EConstructCommandOrder::FollowAndGuard)
        , bExecutingRemediation(false)
    {
    }

    void Initialize()
    {
        AutonomyMode = EConstructAutonomyMode::AutonomousAssist;
        ActiveCommand = EConstructCommandOrder::FollowAndGuard;
        ActiveDecision = FConstructTriageDecision();
        bExecutingRemediation = false;
    }

    /** Sets an ambient remediation decision during AutonomousAssist mode */
    void SetActiveTriageDecision(const FConstructTriageDecision& InDecision)
    {
        if (AutonomyMode == EConstructAutonomyMode::AutonomousAssist)
        {
            ActiveDecision = InDecision;
            bExecutingRemediation = (InDecision.ActionType != ERemediationActionType::None);
        }
    }

    /** Preempts all ambient tasks with a player tactical radial wheel command */
    bool IssueTacticalCommand(EConstructCommandOrder InCommand)
    {
        // Cancel ambient remediation
        ActiveDecision = FConstructTriageDecision();
        bExecutingRemediation = false;

        // Force tactical command mode
        AutonomyMode = EConstructAutonomyMode::CommandDirect;
        ActiveCommand = InCommand;
        return true;
    }

    /** Releases player tactical command and returns to AutonomousAssist */
    void ReleaseTacticalCommand()
    {
        AutonomyMode = EConstructAutonomyMode::AutonomousAssist;
        ActiveDecision = FConstructTriageDecision();
        bExecutingRemediation = false;
    }

    EConstructAutonomyMode GetAutonomyMode() const { return AutonomyMode; }
    EConstructCommandOrder GetActiveCommand() const { return ActiveCommand; }
    const FConstructTriageDecision& GetActiveDecision() const { return ActiveDecision; }
    bool IsExecutingRemediation() const { return bExecutingRemediation; }

private:
    UPROPERTY()
    EConstructAutonomyMode AutonomyMode;

    UPROPERTY()
    EConstructCommandOrder ActiveCommand;

    UPROPERTY()
    FConstructTriageDecision ActiveDecision;

    UPROPERTY()
    bool bExecutingRemediation;
};
