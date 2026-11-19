// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Safety/InjuryConditionTypes.h"
#include "InjuryConditionEvaluator.generated.h"

/**
 * Mathematical evaluation engine for tissue corrosion kinetics, toxic vapor inhalation,
 * physical capability debuffs, and consciousness state transitions.
 */
UCLASS()
class LABCRAFT_API UInjuryConditionEvaluator : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Compute chemical corrosion contact damage based on logarithmic tissue kinetics:
	 * S_corr(t) = S_max * (1 - exp(-t / tau_tissue)) * (C_molar / C_ref)
	 */
	UFUNCTION(BlueprintPure, Category = "Safety|InjuryKinetics")
	static double ComputeCorrosiveKinetics(
		double ExposureDurationSeconds,
		double ConcentrationMolar,
		double TauTissue,
		double CRef = 1.0,
		double SMax = 100.0);

	/**
	 * Evaluate toxic airborne vapor inhalation dose exceeding Immediately Dangerous to Life or Health (IDLH):
	 * Dose = (VaporPpm - IdlhPpm) * (BreathingRate / 20.0) * ExposureSeconds * 0.2
	 */
	UFUNCTION(BlueprintPure, Category = "Safety|InjuryKinetics")
	static double EvaluateInhalationDose(
		double VaporPpm,
		double IdlhPpm,
		double ExposureSeconds,
		double BreathingRateLPerMin = 20.0);

	/**
	 * Calculate procedural pipette / tool dexterity tremor jitter amplitude [0.0, 1.0]
	 * Active when hand/forearm burn or laceration severity exceeds 50.0.
	 */
	UFUNCTION(BlueprintPure, Category = "Safety|Debuffs")
	static double CalculateDexterityTremorJitter(double HandInjurySeverity);

	/**
	 * Calculate visual blur intensity [0.0, 1.0] for camera post-processing.
	 * Active when ocular injury severity exceeds 40.0.
	 */
	UFUNCTION(BlueprintPure, Category = "Safety|Debuffs")
	static double CalculateVisualBlur(double OcularSeverity);

	/**
	 * Calculate stamina drain multiplier (1.0 to 2.5) based on respiratory inhalation severity.
	 */
	UFUNCTION(BlueprintPure, Category = "Safety|Debuffs")
	static double CalculateStaminaDrainMultiplier(double InhalationSeverity);

	/**
	 * Determine consciousness state enforcing the No-Game-Over design rule.
	 */
	UFUNCTION(BlueprintPure, Category = "Safety|Consciousness")
	static EPlayerConsciousnessState EvaluateConsciousness(
		const TArray<FInjuryConditionRecord>& Conditions,
		double CumulativeSystemicToxicity);

	/**
	 * Update debuff multipliers on an individual injury condition record based on its current severity.
	 */
	static void UpdateConditionDebuffs(FInjuryConditionRecord& InOutRecord);
};
