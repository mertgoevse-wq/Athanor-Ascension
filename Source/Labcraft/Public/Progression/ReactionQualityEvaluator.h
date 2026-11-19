// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Progression/SkillProgressionTypes.h"
#include "ReactionQualityEvaluator.generated.h"

/**
 * Input parameters evaluating the holistic physical quality of a chemical or alchemical reaction.
 * Values are expected in percentage format [0.0, 100.0].
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FReactionQualityParameters
{
	GENERATED_BODY()

	/** Chemical yield of target compound [0.0, 100.0]% (Weight: 40%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction|Quality", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	double YieldPercentage = 0.0;

	/** Enantiomeric / chemical purity of product [0.0, 100.0]% (Weight: 30%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction|Quality", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	double PurityPercentage = 0.0;

	/** Thermodynamic stability and absence of runaway side reactions [0.0, 100.0]% (Weight: 15%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction|Quality", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	double StabilityPercentage = 0.0;

	/** Synthetic novelty / discovery factor of the synthetic route [0.0, 100.0]% (Weight: 10%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction|Quality", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	double NoveltyPercentage = 0.0;

	/** Experimental rigor: compliance with stoichiometry, temperature gradients, and inerting [0.0, 100.0]% (Weight: 5%) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reaction|Quality", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	double RigorPercentage = 0.0;
};

/**
 * Parameters used to compute raw discipline experience points from an experiment.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FXPCalculationParameters
{
	GENERATED_BODY()

	/** Base XP assigned to the specific chemical recipe (Default: 100.0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|XP")
	double BaseXP = 100.0;

	/** Computed 5-factor reaction quality score Q in [0.0, 100.0] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|XP")
	double QualityScore = 0.0;

	/** Hazard and synthetic complexity weight [0.5, 2.0] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|XP")
	double DifficultyWeight = 1.0;

	/** Global progression multiplier (e.g. facility tier buffs, equipment perks) [0.5, 2.0] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|XP")
	double Multiplier = 1.0;
};

/**
 * Pure mathematical library for evaluating experimental reaction quality and exponential XP progression curves.
 */
UCLASS()
class LABCRAFT_API UReactionQualityEvaluator : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Computes holistic reaction quality Q = 0.40*Y + 0.30*P + 0.15*S + 0.10*N + 0.05*E.
	 * Clamps inputs to [0.0, 100.0] and sanitizes non-finite floats.
	 */
	UFUNCTION(BlueprintPure, Category = "Progression|Evaluation")
	static double EvaluateReactionQuality(const FReactionQualityParameters& Params);

	/**
	 * Computes raw earned XP: X_raw = BaseXP * (Quality / 100.0) * DifficultyWeight * Multiplier.
	 */
	UFUNCTION(BlueprintPure, Category = "Progression|Evaluation")
	static double CalculateRawXP(const FXPCalculationParameters& Params);

	/**
	 * Retrieves the cumulative banked XP required to reach the specified mastery tier.
	 */
	UFUNCTION(BlueprintPure, Category = "Progression|Curves")
	static double GetRequiredXPForTier(EDisciplineMasteryTier Tier);

	/**
	 * Computes completion percentage [0.0, 1.0] toward the next tier threshold.
	 */
	UFUNCTION(BlueprintPure, Category = "Progression|Curves")
	static double CalculateProgressFraction(double CurrentBankedXP, EDisciplineMasteryTier CurrentTier);
};
