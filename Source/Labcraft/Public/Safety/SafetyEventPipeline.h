// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Safety/SafetyTypes.h"

class USafetyStateComponent;
class AActor;

/**
 * 7-Step Atomic Transaction Pipeline executing safety, contamination, and hazard resolution.
 * Strictly adheres to ADR-0006 Three-Track Safety Architecture.
 */
class LABCRAFT_API FSafetyEventResolutionPipeline
{
public:
	/**
	 * Execute the 7-step atomic transaction pipeline for an incoming safety hazard.
	 *
	 * @param Payload The validated or incoming hazard payload.
	 * @param EquippedPPE Snapshot of protective equipment currently donned by target.
	 * @param bInsideFumeHoodSashClosed Whether hazard occurred inside closed containment.
	 * @param TargetPlayerSafety The target safety component to receive contamination/injury.
	 * @param FacilityManager Optional facility incident manager actor.
	 * @return FSafetyTransactionResult details of transaction completion or quarantine.
	 */
	static FSafetyTransactionResult ResolveSafetyEvent(
		const FSafetyEventPayload& Payload,
		const TArray<FPPEBarrierSnapshot>& EquippedPPE,
		bool bInsideFumeHoodSashClosed,
		USafetyStateComponent* TargetPlayerSafety,
		AActor* FacilityManager = nullptr
	);

	/**
	 * Step 1: Validate payload data integrity, non-negative values, and valid tags.
	 */
	static bool ValidatePayload(const FSafetyEventPayload& Payload, FString& OutErrorMessage);

	/**
	 * Calculate effective multiplicative barrier attenuation across stacked PPE layers.
	 * Formula: P_eff = 1 - Product(1 - B_i)
	 */
	static double ComputeMultiplicativeBarrier(
		const TArray<FPPEBarrierSnapshot>& EquippedPPE,
		const FGameplayTag& TargetZoneTag
	);

	/**
	 * Step 4 Carrier Transfer: Transfer contamination between surface/glove and object.
	 * Formula: C_target = C_source * alpha; C_source_new = C_source * (1 - alpha)
	 * Total contaminant mass is strictly conserved.
	 */
	static bool TransferContamination(
		FContaminationDeposit& InOutSourceDeposit,
		double TransferFactor,
		const FGameplayTag& TargetZoneTag,
		FContaminationDeposit& OutTransferredDeposit
	);

	/**
	 * Evaluate corrosive tissue damage kinetic curve.
	 * Formula: S_corr(t) = S_max * (1 - exp(-t / tau_tissue)) * (C_molar / C_ref)
	 */
	static double EvaluateCorrosiveContactDamage(
		double AcidBaseSeverity,
		double ExposureDurationSeconds,
		double ConcentrationMolar,
		double TauTissue = 10.0,
		double CRef = 1.0,
		double SMax = 100.0
	);
};
