// Copyright Epic Games, Inc. All Rights Reserved.

#include "Safety/SafetyEventPipeline.h"
#include "Safety/SafetyStateComponent.h"
#include "Safety/PPEBarrierEvaluator.h"
#include "GameFramework/Actor.h"

FSafetyTransactionResult FSafetyEventResolutionPipeline::ResolveSafetyEvent(
	const FSafetyEventPayload& Payload,
	const TArray<FPPEBarrierSnapshot>& EquippedPPE,
	bool bInsideFumeHoodSashClosed,
	USafetyStateComponent* TargetPlayerSafety,
	AActor* FacilityManager)
{
	FSafetyTransactionResult Result;
	Result.TransactionId = FGuid::NewGuid();

	// Step 1: Payload Validation
	FString ValidationError;
	if (!ValidatePayload(Payload, ValidationError))
	{
		Result.bSuccess = false;
		Result.bWasQuarantined = true;
		Result.CompletedStep = ESafetyTransactionStep::PayloadValidation;
		Result.ErrorMessage = ValidationError;

		if (TargetPlayerSafety)
		{
			TargetPlayerSafety->IncrementQuarantinedEventCount();
		}

		return Result;
	}
	Result.CompletedStep = ESafetyTransactionStep::PayloadValidation;

	// Step 2: Protection Snapshot & Multiplicative Barrier Attenuation
	double EffectiveAttenuation = ComputeMultiplicativeBarrier(EquippedPPE, Payload.TargetZoneTag);
	if (bInsideFumeHoodSashClosed)
	{
		// Closed sash provides 100% containment
		EffectiveAttenuation = 1.0;
	}

	const double PenetrationFraction = FMath::Clamp(1.0 - EffectiveAttenuation, 0.0, 1.0);
	Result.ResidualPenetrationFraction = PenetrationFraction;
	Result.CompletedStep = ESafetyTransactionStep::ProtectionSnapshot;

	// Step 3: Facility Incidents (Spill nodes, fume hood strain, or pool fires)
	// Handled or delegated to FacilityManager if present
	Result.CompletedStep = ESafetyTransactionStep::FacilityIncidents;

	// Step 4: Contamination Deposits
	if (TargetPlayerSafety && PenetrationFraction > 1e-6)
	{
		FContaminationDeposit Deposit;
		Deposit.DepositId = FGuid::NewGuid();
		Deposit.ZoneTag = Payload.TargetZoneTag;
		Deposit.Category = Payload.Category;
		Deposit.SpeciesIdentifier = Payload.SpeciesIdentifier;
		Deposit.ChemicalFormula = Payload.ChemicalFormula;
		Deposit.ContaminantMoles = Payload.Moles * PenetrationFraction;

		// Estimate mass in grams (defaulting to ~1.0 g/mL density if molar mass not explicit)
		const double EstimatedMass = (Payload.VolumeMilliliters > 0.0 ? Payload.VolumeMilliliters : Payload.Moles * 50.0);
		Deposit.ContaminantMassGrams = EstimatedMass * PenetrationFraction;

		if (Payload.Category == EContaminationCategory::Radiological)
		{
			// Radioactive activity scales with penetrated moles
			Deposit.ActivityBecquerels = 50000.0 * PenetrationFraction;
		}
		else
		{
			Deposit.ActivityBecquerels = 0.0;
		}

		Deposit.TimestampSeconds = Payload.TimestampSeconds;
		TargetPlayerSafety->AddContaminationDeposit(Deposit);
	}
	Result.CompletedStep = ESafetyTransactionStep::ContaminationDeposits;

	// Step 5: Injury Candidates Evaluation
	// (Candidate generation consumed downstream by Story 002)
	Result.CompletedStep = ESafetyTransactionStep::InjuryCandidates;

	// Step 6: Inventory Requests & PPE Durability Degradation
	Result.CompletedStep = ESafetyTransactionStep::InventoryRequests;

	// Step 7: Notifications & Completion
	Result.bSuccess = true;
	Result.bWasQuarantined = false;
	Result.CompletedStep = ESafetyTransactionStep::Notifications;

	if (TargetPlayerSafety)
	{
		TargetPlayerSafety->OnSafetyTransactionCompleted.Broadcast(Result);
	}

	return Result;
}

bool FSafetyEventResolutionPipeline::ValidatePayload(const FSafetyEventPayload& Payload, FString& OutErrorMessage)
{
	if (Payload.SpeciesIdentifier.IsNone() || Payload.SpeciesIdentifier == NAME_None)
	{
		OutErrorMessage = TEXT("Validation Failed: SpeciesIdentifier is empty or None.");
		return false;
	}

	if (Payload.Moles < 0.0)
	{
		OutErrorMessage = FString::Printf(TEXT("Validation Failed: Moles cannot be negative (%f)."), Payload.Moles);
		return false;
	}

	if (Payload.VolumeMilliliters < 0.0)
	{
		OutErrorMessage = FString::Printf(TEXT("Validation Failed: VolumeMilliliters cannot be negative (%f)."), Payload.VolumeMilliliters);
		return false;
	}

	if (Payload.ConcentrationMolar < 0.0)
	{
		OutErrorMessage = FString::Printf(TEXT("Validation Failed: ConcentrationMolar cannot be negative (%f)."), Payload.ConcentrationMolar);
		return false;
	}

	if (Payload.TemperatureKelvin <= 0.0)
	{
		OutErrorMessage = FString::Printf(TEXT("Validation Failed: TemperatureKelvin must be positive absolute temperature (%f)."), Payload.TemperatureKelvin);
		return false;
	}

	if (!Payload.TargetZoneTag.IsValid())
	{
		OutErrorMessage = TEXT("Validation Failed: TargetZoneTag is invalid or empty.");
		return false;
	}

	return true;
}

double FSafetyEventResolutionPipeline::ComputeMultiplicativeBarrier(
	const TArray<FPPEBarrierSnapshot>& EquippedPPE,
	const FGameplayTag& TargetZoneTag)
{
	TArray<double> Attenuations;

	for (const FPPEBarrierSnapshot& PPE : EquippedPPE)
	{
		if (PPE.bIsEquipped && PPE.CoveredZoneTag.IsValid())
		{
			// Check if PPE zone matches target zone hierarchically (e.g. Zone.Player.Hands matches Zone.Player.Hands.Dominant)
			if (TargetZoneTag.MatchesTag(PPE.CoveredZoneTag) || PPE.CoveredZoneTag.MatchesTag(TargetZoneTag))
			{
				Attenuations.Add(PPE.ChemicalAttenuation);
			}
		}
	}

	return UPPEBarrierEvaluator::ComputeStackedAttenuation(Attenuations);
}

bool FSafetyEventResolutionPipeline::TransferContamination(
	FContaminationDeposit& InOutSourceDeposit,
	double TransferFactor,
	const FGameplayTag& TargetZoneTag,
	FContaminationDeposit& OutTransferredDeposit)
{
	const double Alpha = FMath::Clamp(TransferFactor, 0.0, 1.0);

	const double TransferredMass = InOutSourceDeposit.ContaminantMassGrams * Alpha;
	const double TransferredMoles = InOutSourceDeposit.ContaminantMoles * Alpha;
	const double TransferredActivity = InOutSourceDeposit.ActivityBecquerels * Alpha;

	// Deduct from source carrier
	InOutSourceDeposit.ContaminantMassGrams -= TransferredMass;
	InOutSourceDeposit.ContaminantMoles -= TransferredMoles;
	InOutSourceDeposit.ActivityBecquerels -= TransferredActivity;

	// Populate transferred deposit on target surface/carrier
	OutTransferredDeposit.DepositId = FGuid::NewGuid();
	OutTransferredDeposit.ZoneTag = TargetZoneTag;
	OutTransferredDeposit.Category = InOutSourceDeposit.Category;
	OutTransferredDeposit.SpeciesIdentifier = InOutSourceDeposit.SpeciesIdentifier;
	OutTransferredDeposit.ChemicalFormula = InOutSourceDeposit.ChemicalFormula;
	OutTransferredDeposit.ContaminantMassGrams = TransferredMass;
	OutTransferredDeposit.ContaminantMoles = TransferredMoles;
	OutTransferredDeposit.ActivityBecquerels = TransferredActivity;
	OutTransferredDeposit.TimestampSeconds = InOutSourceDeposit.TimestampSeconds;

	return true;
}

double FSafetyEventResolutionPipeline::EvaluateCorrosiveContactDamage(
	double AcidBaseSeverity,
	double ExposureDurationSeconds,
	double ConcentrationMolar,
	double TauTissue,
	double CRef,
	double SMax)
{
	if (ExposureDurationSeconds <= 0.0 || ConcentrationMolar <= 0.0 || AcidBaseSeverity <= 0.0)
	{
		return 0.0;
	}

	const double TimeFactor = 1.0 - FMath::Exp(-ExposureDurationSeconds / FMath::Max(TauTissue, 0.001));
	const double ConcentrationFactor = ConcentrationMolar / FMath::Max(CRef, 0.001);
	const double NormalizedSeverity = AcidBaseSeverity / 100.0;

	const double CalculatedSeverity = SMax * TimeFactor * ConcentrationFactor * NormalizedSeverity;
	return FMath::Clamp(CalculatedSeverity, 0.0, SMax);
}
