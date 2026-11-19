// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "Safety/PPEBarrierEvaluator.h"

double UPPEBarrierEvaluator::ComputeStackedAttenuation(const TArray<double>& AttenuationFactors, double MaxCap)
{
	if (AttenuationFactors.Num() == 0)
	{
		return 0.0;
	}

	const double EffectiveCap = FMath::Clamp(MaxCap, 0.0, 1.0);
	double PenetrationProduct = 1.0;

	for (double Factor : AttenuationFactors)
	{
		const double ClampedFactor = FMath::Clamp(Factor, 0.0, 1.0);
		PenetrationProduct *= (1.0 - ClampedFactor);
	}

	const double UncappedAttenuation = 1.0 - PenetrationProduct;
	return FMath::Clamp(FMath::Min(UncappedAttenuation, EffectiveCap), 0.0, EffectiveCap);
}

double UPPEBarrierEvaluator::ComputeMultiLayerZoneAttenuation(
	const TArray<FPPELayerState>& LayerStates,
	const FGameplayTag& TargetZoneTag,
	double MaxCap)
{
	TArray<double> EligibleAttenuations;

	for (const FPPELayerState& Layer : LayerStates)
	{
		if (!Layer.bIsEquipped || Layer.bIsBreached)
		{
			continue;
		}

		if (Layer.CoveredZoneTag.IsValid())
		{
			// Hierarchical gameplay tag match (e.g. Zone.Player.Hands matches Zone.Player.Hands.Dominant)
			if (TargetZoneTag.MatchesTag(Layer.CoveredZoneTag) || Layer.CoveredZoneTag.MatchesTag(TargetZoneTag))
			{
				EligibleAttenuations.Add(Layer.CurrentAttenuation);
			}
		}
	}

	return ComputeStackedAttenuation(EligibleAttenuations, MaxCap);
}

void UPPEBarrierEvaluator::TickPPEDurabilityDegradation(
	FPPELayerState& InOutLayer,
	FName ExposureSpecies,
	double DeltaTimeSeconds,
	double ConcentrationMolar)
{
	if (DeltaTimeSeconds <= 0.0 || InOutLayer.bIsBreached)
	{
		return;
	}

	const FChemicalCompatibilityEntry Compat = GetMaterialCompatibility(InOutLayer.MaterialType, ExposureSpecies);

	double DegradationRate = Compat.DegradationRatePerSecond;
	if (DegradationRate <= 0.0)
	{
		if (Compat.BreakthroughTimeSeconds > 0.0)
		{
			DegradationRate = InOutLayer.InitialDurabilitySeconds / Compat.BreakthroughTimeSeconds;
		}
		else
		{
			DegradationRate = 1.0;
		}
	}

	const double ConcentrationFactor = (ConcentrationMolar > 0.0) ? FMath::Max(1.0, ConcentrationMolar / 1.0) : 1.0;
	const double DeltaDurability = DegradationRate * DeltaTimeSeconds * ConcentrationFactor;

	InOutLayer.CurrentDurabilitySeconds = FMath::Max(0.0, InOutLayer.CurrentDurabilitySeconds - DeltaDurability);

	if (InOutLayer.CurrentDurabilitySeconds <= 0.0)
	{
		InOutLayer.bIsBreached = true;
		InOutLayer.CurrentAttenuation = 0.0;
	}
}

FChemicalCompatibilityEntry UPPEBarrierEvaluator::GetMaterialCompatibility(EPPEMaterialType Material, FName SpeciesId)
{
	FChemicalCompatibilityEntry Entry;
	Entry.SpeciesIdentifier = SpeciesId;

	const FString SpeciesStr = SpeciesId.ToString();

	switch (Material)
	{
	case EPPEMaterialType::Nitrile:
		if (SpeciesStr.Contains(TEXT("Dichloromethane")) || SpeciesStr.Contains(TEXT("CH2Cl2")) || SpeciesStr.Contains(TEXT("MethyleneChloride")))
		{
			// High vulnerability: Nitrile dissolves in chlorinated hydrocarbons rapidly
			Entry.AttenuationRating = 0.05;
			Entry.BreakthroughTimeSeconds = 8.0;
			Entry.DegradationRatePerSecond = 2.0;
		}
		else if (SpeciesStr.Contains(TEXT("Acetone")))
		{
			// Moderate swelling and permeation under ketones
			Entry.AttenuationRating = 0.70;
			Entry.BreakthroughTimeSeconds = 15.0;
			Entry.DegradationRatePerSecond = 1.0;
		}
		else if (SpeciesStr.Contains(TEXT("Heptane")) || SpeciesStr.Contains(TEXT("Hexane")))
		{
			// High resistance against aliphatic hydrocarbons
			Entry.AttenuationRating = 0.95;
			Entry.BreakthroughTimeSeconds = 2400.0;
			Entry.DegradationRatePerSecond = 0.01;
		}
		else if (SpeciesStr.Contains(TEXT("HCl")) || SpeciesStr.Contains(TEXT("HydrochloricAcid")))
		{
			Entry.AttenuationRating = 0.95;
			Entry.BreakthroughTimeSeconds = 3600.0;
			Entry.DegradationRatePerSecond = 0.01;
		}
		else
		{
			Entry.AttenuationRating = 0.90;
			Entry.BreakthroughTimeSeconds = 1800.0;
			Entry.DegradationRatePerSecond = 0.05;
		}
		break;

	case EPPEMaterialType::ButylRubber:
		if (SpeciesStr.Contains(TEXT("Dichloromethane")) || SpeciesStr.Contains(TEXT("CH2Cl2")))
		{
			// Heavy elastomer impervious to halogenated hydrocarbons
			Entry.AttenuationRating = 0.98;
			Entry.BreakthroughTimeSeconds = 3600.0;
			Entry.DegradationRatePerSecond = 0.005;
		}
		else if (SpeciesStr.Contains(TEXT("Acetone")))
		{
			// Excellent resistance against ketones
			Entry.AttenuationRating = 0.95;
			Entry.BreakthroughTimeSeconds = 3600.0;
			Entry.DegradationRatePerSecond = 0.005;
		}
		else
		{
			Entry.AttenuationRating = 0.95;
			Entry.BreakthroughTimeSeconds = 3600.0;
			Entry.DegradationRatePerSecond = 0.01;
		}
		break;

	case EPPEMaterialType::Neoprene:
		Entry.AttenuationRating = 0.88;
		Entry.BreakthroughTimeSeconds = 2400.0;
		Entry.DegradationRatePerSecond = 0.02;
		break;

	case EPPEMaterialType::NaturalLatex:
		if (SpeciesStr.Contains(TEXT("Acetone")))
		{
			Entry.AttenuationRating = 0.40;
			Entry.BreakthroughTimeSeconds = 30.0;
			Entry.DegradationRatePerSecond = 0.5;
		}
		else
		{
			Entry.AttenuationRating = 0.75;
			Entry.BreakthroughTimeSeconds = 900.0;
			Entry.DegradationRatePerSecond = 0.1;
		}
		break;

	case EPPEMaterialType::Viton:
		Entry.AttenuationRating = 0.98;
		Entry.BreakthroughTimeSeconds = 7200.0;
		Entry.DegradationRatePerSecond = 0.002;
		break;

	case EPPEMaterialType::Polycarbonate:
		Entry.AttenuationRating = 0.99;
		Entry.BreakthroughTimeSeconds = 7200.0;
		Entry.DegradationRatePerSecond = 0.001;
		break;

	case EPPEMaterialType::CottonTwill:
	case EPPEMaterialType::Tyvek:
	default:
		Entry.AttenuationRating = 0.75;
		Entry.BreakthroughTimeSeconds = 600.0;
		Entry.DegradationRatePerSecond = 0.1;
		break;
	}

	return Entry;
}

double UPPEBarrierEvaluator::EvaluateFumeHoodContainment(const FFumeHoodControlState& HoodState)
{
	if (HoodState.HoodState == EFumeHoodState::Failed)
	{
		return 0.0;
	}

	const double StateMultiplier = (HoodState.HoodState == EFumeHoodState::Degraded) ? 0.50 : 1.0;

	// Sash height containment calculation:
	// Working height: <= 30 cm yields 1.0 (100% containment)
	// Transition: 30 cm to 45 cm drops from 1.0 down to 0.80
	// Dangerous height: > 45 cm induces roll-vortices; at 60 cm containment reaches 0.40
	double SashContainment = 1.0;
	if (HoodState.SashHeightCm <= 30.0)
	{
		SashContainment = 1.0;
	}
	else if (HoodState.SashHeightCm <= 45.0)
	{
		const double Fraction = (HoodState.SashHeightCm - 30.0) / 15.0;
		SashContainment = 1.0 - (0.20 * Fraction);
	}
	else
	{
		const double Fraction = (HoodState.SashHeightCm - 45.0) / 15.0;
		SashContainment = FMath::Max(0.10, 0.80 - (0.40 * Fraction));
	}

	// Face velocity factor: Nominal is ~0.5 m/s. Velocities below 0.3 m/s fail to capture.
	double VelocityFactor = 1.0;
	if (HoodState.FaceVelocityMPerS < 0.30)
	{
		VelocityFactor = FMath::Clamp(HoodState.FaceVelocityMPerS / 0.30, 0.10, 1.0);
	}
	else if (HoodState.FaceVelocityMPerS > 0.80)
	{
		// Excessive velocity induces turbulent eddies that pull vapors outward
		VelocityFactor = FMath::Clamp(1.0 - ((HoodState.FaceVelocityMPerS - 0.80) * 0.5), 0.50, 1.0);
	}

	// Cross-draft penalty: Room currents strip laminar flow
	const double CrossDraftFactor = FMath::Clamp(1.0 - (HoodState.CrossDraftMPerS / 2.0), 0.50, 1.0);

	return FMath::Clamp(StateMultiplier * SashContainment * VelocityFactor * CrossDraftFactor, 0.0, 1.0);
}

double UPPEBarrierEvaluator::EvaluateBlastShieldAttenuation(
	FBlastShieldState& InOutShieldState,
	double IncidentOverpressureBar,
	int32 IncidentShardCount,
	int32& OutPenetratingShards)
{
	if (InOutShieldState.bIsShattered)
	{
		OutPenetratingShards = IncidentShardCount;
		return 0.0;
	}

	if (IncidentOverpressureBar > InOutShieldState.BurstPressureThresholdBar)
	{
		// High overpressure shatters the blast shield
		InOutShieldState.bIsShattered = true;
		OutPenetratingShards = FMath::Max(1, FMath::RoundToInt(static_cast<double>(IncidentShardCount) * 0.85));
		return 0.0;
	}

	// Shield holds: attenuates 99.5% of incident kinetic energy and stops all shards
	OutPenetratingShards = FMath::RoundToInt(static_cast<double>(IncidentShardCount) * (1.0 - 0.995));
	return 0.995;
}
